#ifndef APPLE_ORDERED_MEMORY_H
#define APPLE_ORDERED_MEMORY_H

#include <stdint.h>

#include "../../../Core/Includes/MemoryBus.h"
#include "AppleMemoryOrderingExecution.h"

/*
 * Conservative ordered access to physical RAM.
 *
 * Bus topology must be sealed and remain immutable.
 * MMIO and device completion are separate contracts.
 */

static inline MemoryBusStatus
AppleOrderedMemoryRead(
    const MemoryBus *bus,
    uint64_t physical,
    uint32_t size,
    AppleMemoryOrder order,
    uint64_t *value
)
{
    if (!value)
        return MEMORY_BUS_INVALID;

    *value = 0;

    if (!bus || !bus->sealed)
        return MEMORY_BUS_INVALID;

    switch (order) {
    case APPLE_MEMORY_ORDER_RELAXED:
    case APPLE_MEMORY_ORDER_ACQUIRE_RCSC:
    case APPLE_MEMORY_ORDER_ACQUIRE_RCPC:
    case APPLE_MEMORY_ORDER_LIMITED_ACQUIRE:
        break;

    default:
        return MEMORY_BUS_INVALID;
    }

    AppleMemoryFencePlan plan;

    if (AppleMemoryFencePlanBuild(order, &plan) !=
        APPLE_ORDER_EXECUTION_OK)
        return MEMORY_BUS_INVALID;

    const MemoryBusRegion *region =
        MemoryBusFind(bus, physical);

    if (!region)
        return MEMORY_BUS_UNMAPPED;

    if (region->type == MEMORY_BUS_MMIO)
        return MEMORY_BUS_DEVICE_FAULT;

    AppleMemoryOrderingExecuteBefore(&plan);

    MemoryBusStatus status =
        MemoryBusRead(bus, physical, size, value);

    if (status != MEMORY_BUS_OK)
        return status;

    AppleMemoryOrderingExecuteAfter(&plan);

    return MEMORY_BUS_OK;
}

static inline MemoryBusStatus
AppleOrderedMemoryWrite(
    const MemoryBus *bus,
    uint64_t physical,
    uint32_t size,
    AppleMemoryOrder order,
    uint64_t value
)
{
    if (!bus || !bus->sealed)
        return MEMORY_BUS_INVALID;

    switch (order) {
    case APPLE_MEMORY_ORDER_RELAXED:
    case APPLE_MEMORY_ORDER_RELEASE:
    case APPLE_MEMORY_ORDER_LIMITED_RELEASE:
        break;

    default:
        return MEMORY_BUS_INVALID;
    }

    AppleMemoryFencePlan plan;

    if (AppleMemoryFencePlanBuild(order, &plan) !=
        APPLE_ORDER_EXECUTION_OK)
        return MEMORY_BUS_INVALID;

    const MemoryBusRegion *region =
        MemoryBusFind(bus, physical);

    if (!region)
        return MEMORY_BUS_UNMAPPED;

    if (region->type == MEMORY_BUS_MMIO)
        return MEMORY_BUS_DEVICE_FAULT;

    AppleMemoryOrderingExecuteBefore(&plan);

    MemoryBusStatus status =
        MemoryBusWrite(bus, physical, size, value);

    if (status != MEMORY_BUS_OK)
        return status;

    AppleMemoryOrderingExecuteAfter(&plan);

    return MEMORY_BUS_OK;
}

#endif
