#ifndef APPLE_CPU_ORDERED_EXCLUSIVE_H
#define APPLE_CPU_ORDERED_EXCLUSIVE_H

#include "AppleCPUState.h"
#include "AppleOrderedExclusive.h"

/*
 * Each reservation belongs to one guest CPU.
 * The caller must serialize execution of that CPU.
 */

static inline MemoryBusStatus
AppleCPUOrderedExclusiveLoad(
    AppleCPUState *cpu,
    const MemoryBus *bus,
    uint64_t physical,
    uint32_t size,
    AppleMemoryOrder order,
    uint64_t *value
)
{
    if (value)
        *value = 0;

    if (!cpu || !cpu->initialized || !value)
        return MEMORY_BUS_INVALID;

    return AppleOrderedExclusiveLoad(
        bus, physical, size, order,
        &cpu->exclusive, value);
}

static inline MemoryBusStatus
AppleCPUOrderedExclusiveStore(
    AppleCPUState *cpu,
    const MemoryBus *bus,
    uint64_t physical,
    uint32_t size,
    uint64_t value,
    AppleMemoryOrder order,
    uint32_t *status
)
{
    if (status)
        *status = 1u;

    if (!cpu || !cpu->initialized || !status)
        return MEMORY_BUS_INVALID;

    return AppleOrderedExclusiveStore(
        bus, physical, size, value, order,
        &cpu->exclusive, status);
}

static inline MemoryBusStatus
AppleCPUOrderedExclusiveLoadPair(
    AppleCPUState *cpu,
    const MemoryBus *bus,
    uint64_t physical,
    uint32_t element_size,
    AppleMemoryOrder order,
    MemoryBusPair *value
)
{
    if (value)
        *value = (MemoryBusPair){0};

    if (!cpu || !cpu->initialized || !value)
        return MEMORY_BUS_INVALID;

    return AppleOrderedExclusiveLoadPair(
        bus, physical, element_size, order,
        &cpu->exclusive, value);
}

static inline MemoryBusStatus
AppleCPUOrderedExclusiveStorePair(
    AppleCPUState *cpu,
    const MemoryBus *bus,
    uint64_t physical,
    uint32_t element_size,
    MemoryBusPair value,
    AppleMemoryOrder order,
    uint32_t *status
)
{
    if (status)
        *status = 1u;

    if (!cpu || !cpu->initialized || !status)
        return MEMORY_BUS_INVALID;

    return AppleOrderedExclusiveStorePair(
        bus, physical, element_size, value, order,
        &cpu->exclusive, status);
}

#endif
