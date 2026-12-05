#ifndef APPLE_ORDERED_ATOMIC_H
#define APPLE_ORDERED_ATOMIC_H

#include "AppleAtomic.h"
#include "AppleMemoryOrderingExecution.h"

static inline AppleOrderExecutionStatus
AppleAtomicOrderingPlan(
    AppleMemoryOrder order,
    AppleMemoryFencePlan *plan
)
{
    if (!plan)
        return APPLE_ORDER_EXECUTION_INVALID;

    *plan = (AppleMemoryFencePlan){0};

    switch (order) {
    case APPLE_MEMORY_ORDER_RELAXED:
    case APPLE_MEMORY_ORDER_ACQUIRE_RCSC:
    case APPLE_MEMORY_ORDER_RELEASE:
    case APPLE_MEMORY_ORDER_ACQUIRE_RELEASE:
        return AppleMemoryFencePlanBuild(order, plan);

    default:
        return APPLE_ORDER_EXECUTION_INVALID;
    }
}

static inline MemoryBusStatus
AppleOrderedAtomicMemory(
    const MemoryBus *bus,
    uint64_t physical,
    AppleAtomicOperation operation,
    unsigned int bits,
    uint64_t operand,
    uint64_t expected,
    AppleMemoryOrder order,
    AppleAtomicResult *result
)
{
    if (!result)
        return MEMORY_BUS_INVALID;

    *result = (AppleAtomicResult){0};

    AppleMemoryFencePlan plan;

    if (AppleAtomicOrderingPlan(order, &plan) !=
        APPLE_ORDER_EXECUTION_OK)
        return MEMORY_BUS_INVALID;

    AppleMemoryOrderingExecuteBefore(&plan);

    MemoryBusStatus status = AppleAtomicMemory(
        bus, physical, operation, bits,
        operand, expected, result);

    if (status != MEMORY_BUS_OK)
        return status;

    /*
     * Completed unsuccessful CAS comparisons
     * also retain acquire ordering.
     */

    AppleMemoryOrderingExecuteAfter(&plan);

    return MEMORY_BUS_OK;
}

static inline MemoryBusStatus
AppleOrderedAtomicMemoryPair(
    const MemoryBus *bus,
    uint64_t physical,
    unsigned int element_bits,
    MemoryBusPair expected,
    MemoryBusPair desired,
    AppleMemoryOrder order,
    MemoryBusPairResult *result
)
{
    if (!result)
        return MEMORY_BUS_INVALID;

    *result = (MemoryBusPairResult){0};

    AppleMemoryFencePlan plan;

    if (AppleAtomicOrderingPlan(order, &plan) !=
        APPLE_ORDER_EXECUTION_OK)
        return MEMORY_BUS_INVALID;

    AppleMemoryOrderingExecuteBefore(&plan);

    MemoryBusStatus status = AppleAtomicMemoryPair(
        bus, physical, element_bits,
        expected, desired, result);

    if (status != MEMORY_BUS_OK)
        return status;

    AppleMemoryOrderingExecuteAfter(&plan);

    return MEMORY_BUS_OK;
}

#endif
