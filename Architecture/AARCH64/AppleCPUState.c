#include "Includes/AppleCPUState.h"

static int AppleCPUStateIndex(uint16_t encoding)
{
    uint32_t low = 0;
    uint32_t high = AppleSysRegCount();

    while (low < high) {
        uint32_t mid = low + (high - low) / 2u;

        const AppleSysRegDescriptor *r =
            AppleSysRegAt(mid);

        if (r->encoding < encoding)
            low = mid + 1u;
        else
            high = mid;
    }

    if (low < AppleSysRegCount() &&
        AppleSysRegAt(low)->encoding == encoding)
        return (int)low;

    return -1;
}

/*
 * Registers requiring device-specific semantics
 * must not silently behave as ordinary storage.
 *
 * No generic storage fallback is enabled yet.
 */
static int AppleCPUStateStorageSupported(
    uint16_t encoding
)
{
    (void)encoding;
    return 0;
}

AppleCPUStatus AppleCPUStateInit(
    AppleCPUState *state,
    uint32_t cpu_id,
    uint32_t affinity
)
{
    uint32_t i;

    if (!state)
        return APPLE_CPU_INVALID;

    state->initialized = 0;
    state->fast_ipi = 0;
    state->exclusive = (MemoryBusReservation){0};

    if (cpu_id >= 8u)
        return APPLE_CPU_INVALID;

    if (affinity !=
        ((cpu_id / 4u) << 8 | (cpu_id % 4u)))
        return APPLE_CPU_INVALID;

    if (AppleSysRegCount() > APPLE_CPU_MAX_SYSREGS)
        return APPLE_CPU_CAPACITY_EXCEEDED;

    for (i = 0; i < APPLE_CPU_MAX_SYSREGS; i++)
        state->values[i] = 0;

    state->cpu_id = cpu_id;
    state->affinity = affinity;
    state->register_count = AppleSysRegCount();
    state->initialized = 1;

    return APPLE_CPU_OK;
}

static AppleCPUStatus AppleCPUStateCheck(
    const AppleCPUState *state,
    uint16_t encoding,
    uint8_t el,
    uint8_t permission,
    int *index
)
{
    const AppleSysRegDescriptor *r;

    if (!state || !state->initialized || el > 3u)
        return APPLE_CPU_INVALID;

    *index = AppleCPUStateIndex(encoding);

    if (*index < 0)
        return APPLE_CPU_UNKNOWN_REGISTER;

    if ((uint32_t)*index >= state->register_count)
        return APPLE_CPU_INVALID;

    r = AppleSysRegAt((uint32_t)*index);

    if (r->minimum_el == APPLE_SYSREG_UNKNOWN_EL)
        return APPLE_CPU_UNIMPLEMENTED;

    if (el < r->minimum_el ||
        !(r->permissions & permission))
        return APPLE_CPU_ACCESS_DENIED;

    if (encoding == APPLE_IPI_LOCAL ||
        encoding == APPLE_IPI_GLOBAL ||
        encoding == APPLE_IPI_STATUS)
        return state->fast_ipi
            ? APPLE_CPU_OK
            : APPLE_CPU_UNIMPLEMENTED;

    if (!AppleCPUStateStorageSupported(encoding))
        return APPLE_CPU_UNIMPLEMENTED;

    return APPLE_CPU_OK;
}

AppleCPUStatus AppleCPUStateBindIPI(
    AppleCPUState *state,
    AppleFastIPI *ipi
)
{
    if (!state || !state->initialized || !ipi)
        return APPLE_CPU_INVALID;

    state->fast_ipi = ipi;
    return APPLE_CPU_OK;
}

AppleCPUStatus AppleCPUStateRead(
    const AppleCPUState *state,
    uint16_t encoding,
    uint8_t el,
    uint64_t *value
)
{
    int index;
    AppleCPUStatus status;

    if (!value)
        return APPLE_CPU_INVALID;

    status = AppleCPUStateCheck(
        state, encoding, el,
        APPLE_SYSREG_READ, &index
    );

    if (status != APPLE_CPU_OK)
        return status;

    if (encoding == APPLE_IPI_STATUS) {
        *value = AppleFastIPIRead(
            state->fast_ipi, state->cpu_id
        );
        return APPLE_CPU_OK;
    }

    *value = state->values[index];

    return APPLE_CPU_OK;
}

AppleCPUStatus AppleCPUStateWrite(
    AppleCPUState *state,
    uint16_t encoding,
    uint8_t el,
    uint64_t value
)
{
    int index;

    AppleCPUStatus status = AppleCPUStateCheck(
        state, encoding, el,
        APPLE_SYSREG_WRITE, &index
    );

    if (status != APPLE_CPU_OK)
        return status;

    if (encoding == APPLE_IPI_LOCAL ||
        encoding == APPLE_IPI_GLOBAL) {
        return AppleFastIPISend(
            state->fast_ipi,
            state->cpu_id,
            value,
            encoding == APPLE_IPI_GLOBAL
        ) ? APPLE_CPU_OK : APPLE_CPU_INVALID;
    }

    if (encoding == APPLE_IPI_STATUS) {
        return AppleFastIPIAcknowledge(
            state->fast_ipi,
            state->cpu_id,
            value
        ) ? APPLE_CPU_OK : APPLE_CPU_INVALID;
    }

    state->values[index] = value;

    return APPLE_CPU_OK;
}
