#ifndef APPLE_ORDERED_EXCLUSIVE_H
#define APPLE_ORDERED_EXCLUSIVE_H

#include "../../../Core/Includes/MemoryBus.h"
#include "AppleMemoryOrderingExecution.h"

static inline AppleOrderExecutionStatus
AppleExclusiveOrderingPlan(
    AppleMemoryOrder order,
    uint8_t store,
    AppleMemoryFencePlan *plan
)
{
    if (!plan)
        return APPLE_ORDER_EXECUTION_INVALID;

    *plan = (AppleMemoryFencePlan){0};

    if (store > 1u)
        return APPLE_ORDER_EXECUTION_INVALID;

    if (order != APPLE_MEMORY_ORDER_RELAXED &&
        order != (store
            ? APPLE_MEMORY_ORDER_RELEASE
            : APPLE_MEMORY_ORDER_ACQUIRE_RCSC))
        return APPLE_ORDER_EXECUTION_INVALID;

    return AppleMemoryFencePlanBuild(order, plan);
}

static inline MemoryBusStatus
AppleOrderedExclusiveLoad(
    const MemoryBus *bus,
    uint64_t physical,
    uint32_t size,
    AppleMemoryOrder order,
    MemoryBusReservation *reservation,
    uint64_t *value
)
{
    AppleMemoryFencePlan plan;

    if (!reservation || !value)
        return MEMORY_BUS_INVALID;

    *value = 0;

    if (AppleExclusiveOrderingPlan(order, 0, &plan) !=
        APPLE_ORDER_EXECUTION_OK)
        return MEMORY_BUS_INVALID;

    AppleMemoryOrderingExecuteBefore(&plan);

    MemoryBusStatus status = MemoryBusExclusiveLoad(
        bus, physical, size, reservation, value);

    if (status == MEMORY_BUS_OK)
        AppleMemoryOrderingExecuteAfter(&plan);

    return status;
}

static inline MemoryBusStatus
AppleOrderedExclusiveStore(
    const MemoryBus *bus,
    uint64_t physical,
    uint32_t size,
    uint64_t value,
    AppleMemoryOrder order,
    MemoryBusReservation *reservation,
    uint32_t *status
)
{
    AppleMemoryFencePlan plan;

    if (!reservation || !status)
        return MEMORY_BUS_INVALID;

    *status = 1u;

    if (AppleExclusiveOrderingPlan(order, 1, &plan) !=
        APPLE_ORDER_EXECUTION_OK)
        return MEMORY_BUS_INVALID;

    AppleMemoryOrderingExecuteBefore(&plan);

    MemoryBusStatus result = MemoryBusExclusiveStore(
        bus, physical, size, value,
        reservation, status);

    if (result == MEMORY_BUS_OK)
        AppleMemoryOrderingExecuteAfter(&plan);

    return result;
}

static inline MemoryBusStatus
AppleOrderedExclusiveLoadPair(
    const MemoryBus *bus,
    uint64_t physical,
    uint32_t element_size,
    AppleMemoryOrder order,
    MemoryBusReservation *reservation,
    MemoryBusPair *value
)
{
    AppleMemoryFencePlan plan;

    if (!reservation || !value)
        return MEMORY_BUS_INVALID;

    *value = (MemoryBusPair){0};

    if (AppleExclusiveOrderingPlan(order, 0, &plan) !=
        APPLE_ORDER_EXECUTION_OK)
        return MEMORY_BUS_INVALID;

    AppleMemoryOrderingExecuteBefore(&plan);

    MemoryBusStatus status = MemoryBusExclusiveLoadPair(
        bus, physical, element_size,
        reservation, value);

    if (status == MEMORY_BUS_OK)
        AppleMemoryOrderingExecuteAfter(&plan);

    return status;
}

static inline MemoryBusStatus
AppleOrderedExclusiveStorePair(
    const MemoryBus *bus,
    uint64_t physical,
    uint32_t element_size,
    MemoryBusPair value,
    AppleMemoryOrder order,
    MemoryBusReservation *reservation,
    uint32_t *status
)
{
    AppleMemoryFencePlan plan;

    if (!reservation || !status)
        return MEMORY_BUS_INVALID;

    *status = 1u;

    if (AppleExclusiveOrderingPlan(order, 1, &plan) !=
        APPLE_ORDER_EXECUTION_OK)
        return MEMORY_BUS_INVALID;

    AppleMemoryOrderingExecuteBefore(&plan);

    MemoryBusStatus result = MemoryBusExclusiveStorePair(
        bus, physical, element_size, value,
        reservation, status);

    if (result == MEMORY_BUS_OK)
        AppleMemoryOrderingExecuteAfter(&plan);

    return result;
}

#endif
