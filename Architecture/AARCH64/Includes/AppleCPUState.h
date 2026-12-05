#ifndef ARMITO_APPLE_CPU_STATE_H
#define ARMITO_APPLE_CPU_STATE_H

#include <stdint.h>
#include "AppleSysReg.h"
#include "AppleFastIPI.h"
#include "../../../Core/Includes/MemoryBus.h"

#define APPLE_CPU_MAX_SYSREGS 2048u

typedef enum {
    APPLE_CPU_OK = 0,
    APPLE_CPU_INVALID,
    APPLE_CPU_UNKNOWN_REGISTER,
    APPLE_CPU_ACCESS_DENIED,
    APPLE_CPU_UNIMPLEMENTED,
    APPLE_CPU_CAPACITY_EXCEEDED
} AppleCPUStatus;

typedef struct {
    uint64_t values[APPLE_CPU_MAX_SYSREGS];
    uint32_t cpu_id;
    uint32_t affinity;
    uint32_t register_count;
    uint8_t initialized;
    AppleFastIPI *fast_ipi;
    MemoryBusReservation exclusive;
} AppleCPUState;

AppleCPUStatus AppleCPUStateInit(
    AppleCPUState *state,
    uint32_t cpu_id,
    uint32_t affinity
);

AppleCPUStatus AppleCPUStateBindIPI(
    AppleCPUState *state,
    AppleFastIPI *ipi
);

AppleCPUStatus AppleCPUStateRead(
    const AppleCPUState *state,
    uint16_t encoding,
    uint8_t el,
    uint64_t *value
);

AppleCPUStatus AppleCPUStateWrite(
    AppleCPUState *state,
    uint16_t encoding,
    uint8_t el,
    uint64_t value
);


/* M3-0005D4E1R: per-CPU exclusive monitor. */

static inline void AppleCPUExclusiveClear(
    AppleCPUState *state
)
{
    if (state)
        MemoryBusReservationClear(&state->exclusive);
}

static inline MemoryBusStatus AppleCPUExclusiveLoad(
    AppleCPUState *state,
    const MemoryBus *bus,
    uint64_t address,
    uint32_t size,
    uint64_t *value
)
{
    if (!state || !state->initialized)
        return MEMORY_BUS_INVALID;

    return MemoryBusExclusiveLoad(
        bus, address, size,
        &state->exclusive, value
    );
}

static inline MemoryBusStatus AppleCPUExclusiveStore(
    AppleCPUState *state,
    const MemoryBus *bus,
    uint64_t address,
    uint32_t size,
    uint64_t value,
    uint32_t *status
)
{
    if (!state || !state->initialized)
        return MEMORY_BUS_INVALID;

    return MemoryBusExclusiveStore(
        bus, address, size, value,
        &state->exclusive, status
    );
}

static inline MemoryBusStatus AppleCPUExclusiveLoadPair(
    AppleCPUState *state,
    const MemoryBus *bus,
    uint64_t address,
    uint32_t element_size,
    MemoryBusPair *value
)
{
    if (!state || !state->initialized)
        return MEMORY_BUS_INVALID;

    return MemoryBusExclusiveLoadPair(
        bus, address, element_size,
        &state->exclusive, value
    );
}

static inline MemoryBusStatus AppleCPUExclusiveStorePair(
    AppleCPUState *state,
    const MemoryBus *bus,
    uint64_t address,
    uint32_t element_size,
    MemoryBusPair value,
    uint32_t *status
)
{
    if (!state || !state->initialized)
        return MEMORY_BUS_INVALID;

    return MemoryBusExclusiveStorePair(
        bus, address, element_size, value,
        &state->exclusive, status
    );
}

#endif
