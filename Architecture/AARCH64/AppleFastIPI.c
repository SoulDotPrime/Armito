#include "Includes/AppleFastIPI.h"

void AppleFastIPIInit(AppleFastIPI *ipi)
{
    uint32_t i;

    if (!ipi)
        return;

    for (i = 0; i < APPLE_IPI_CPU_COUNT; i++)
        __atomic_store_n(
            &ipi->signals[i],
            0u,
            __ATOMIC_RELAXED
        );
}

int AppleFastIPISend(
    AppleFastIPI *ipi,
    uint32_t source,
    uint64_t value,
    uint8_t global
)
{
    uint32_t core;
    uint32_t cluster;
    uint32_t target;

    if (!ipi || source >= APPLE_IPI_CPU_COUNT)
        return 0;

    core = (uint32_t)(value & 0xffu);

    cluster = global
        ? (uint32_t)((value >> 16) & 0xffu)
        : source / 4u;

    if (core >= 4u || cluster >= 2u)
        return 0;

    target = cluster * 4u + core;

    __atomic_fetch_or(
        &ipi->signals[target],
        APPLE_IPI_PENDING_BIT,
        __ATOMIC_ACQ_REL
    );

    return 1;
}

int AppleFastIPIAcknowledge(
    AppleFastIPI *ipi,
    uint32_t cpu,
    uint64_t value
)
{
    if (!ipi || cpu >= APPLE_IPI_CPU_COUNT)
        return 0;

    if (value & 1u)
        __atomic_fetch_and(
            &ipi->signals[cpu],
            ~APPLE_IPI_PENDING_BIT,
            __ATOMIC_ACQ_REL
        );

    return 1;
}

uint64_t AppleFastIPIRead(
    const AppleFastIPI *ipi,
    uint32_t cpu
)
{
    if (!ipi || cpu >= APPLE_IPI_CPU_COUNT)
        return 0;

    return __atomic_load_n(
        &ipi->signals[cpu],
        __ATOMIC_ACQUIRE
    ) & APPLE_IPI_PENDING_BIT;
}

int AppleFastIPISetTimer(
    AppleFastIPI *ipi,
    uint32_t cpu,
    uint8_t level
)
{
    if (!ipi || cpu >= APPLE_IPI_CPU_COUNT)
        return 0;

    if (level)
        __atomic_fetch_or(
            &ipi->signals[cpu],
            APPLE_IPI_TIMER_BIT,
            __ATOMIC_ACQ_REL
        );
    else
        __atomic_fetch_and(
            &ipi->signals[cpu],
            ~APPLE_IPI_TIMER_BIT,
            __ATOMIC_ACQ_REL
        );

    return 1;
}

int AppleFastIPIFIQ(
    const AppleFastIPI *ipi,
    uint32_t cpu
)
{
    if (!ipi || cpu >= APPLE_IPI_CPU_COUNT)
        return 0;

    return __atomic_load_n(
        &ipi->signals[cpu],
        __ATOMIC_ACQUIRE
    ) != 0u;
}
