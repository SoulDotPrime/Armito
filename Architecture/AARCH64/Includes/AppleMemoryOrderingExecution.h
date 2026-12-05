#ifndef APPLE_MEMORY_ORDERING_EXECUTION_H
#define APPLE_MEMORY_ORDERING_EXECUTION_H

#include <stdint.h>
#include "AppleMemoryOrdering.h"
#include "AppleMemoryBarrier.h"

typedef enum {
    APPLE_HOST_FENCE_NONE = 0,
    APPLE_HOST_FENCE_ACQUIRE,
    APPLE_HOST_FENCE_RELEASE,
    APPLE_HOST_FENCE_FULL
} AppleHostFence;

typedef enum {
    APPLE_ORDER_EXECUTION_OK = 0,
    APPLE_ORDER_EXECUTION_INVALID,
    APPLE_ORDER_EXECUTION_DEFERRED
} AppleOrderExecutionStatus;

typedef struct {
    AppleHostFence before;
    AppleHostFence after;
    uint8_t conservative;
} AppleMemoryFencePlan;

/*
 * Conservative reference execution policy.
 *
 * Stronger host ordering is permitted here.
 * Exact weak-memory behavior and optimized lowering
 * remain separate responsibilities.
 */

static inline AppleOrderExecutionStatus
AppleMemoryFencePlanBuild(
    AppleMemoryOrder order,
    AppleMemoryFencePlan *result
)
{
    if (!result)
        return APPLE_ORDER_EXECUTION_INVALID;

    *result = (AppleMemoryFencePlan){0};

    switch (order) {
    case APPLE_MEMORY_ORDER_RELAXED:
        break;

    case APPLE_MEMORY_ORDER_ACQUIRE_RCSC:
        result->after = APPLE_HOST_FENCE_FULL;
        result->conservative = 1u;
        break;

    case APPLE_MEMORY_ORDER_ACQUIRE_RCPC:
        result->after = APPLE_HOST_FENCE_FULL;
        result->conservative = 1u;
        break;

    case APPLE_MEMORY_ORDER_RELEASE:
        result->before = APPLE_HOST_FENCE_FULL;
        result->conservative = 1u;
        break;

    case APPLE_MEMORY_ORDER_ACQUIRE_RELEASE:
        result->before = APPLE_HOST_FENCE_FULL;
        result->after = APPLE_HOST_FENCE_FULL;
        result->conservative = 1u;
        break;

    case APPLE_MEMORY_ORDER_LIMITED_ACQUIRE:
        result->after = APPLE_HOST_FENCE_FULL;
        result->conservative = 1u;
        break;

    case APPLE_MEMORY_ORDER_LIMITED_RELEASE:
        result->before = APPLE_HOST_FENCE_FULL;
        result->conservative = 1u;
        break;

    default:
        return APPLE_ORDER_EXECUTION_INVALID;
    }

    return APPLE_ORDER_EXECUTION_OK;
}

static inline AppleOrderExecutionStatus
AppleHostFenceExecute(AppleHostFence fence)
{
    switch (fence) {
    case APPLE_HOST_FENCE_NONE:
        return APPLE_ORDER_EXECUTION_OK;

    case APPLE_HOST_FENCE_ACQUIRE:
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
        return APPLE_ORDER_EXECUTION_OK;

    case APPLE_HOST_FENCE_RELEASE:
        __atomic_thread_fence(__ATOMIC_RELEASE);
        return APPLE_ORDER_EXECUTION_OK;

    case APPLE_HOST_FENCE_FULL:
        __atomic_thread_fence(__ATOMIC_SEQ_CST);
        return APPLE_ORDER_EXECUTION_OK;

    default:
        return APPLE_ORDER_EXECUTION_INVALID;
    }
}

static inline AppleOrderExecutionStatus
AppleMemoryOrderingExecuteBefore(
    const AppleMemoryFencePlan *plan
)
{
    if (!plan)
        return APPLE_ORDER_EXECUTION_INVALID;

    return AppleHostFenceExecute(plan->before);
}

static inline AppleOrderExecutionStatus
AppleMemoryOrderingExecuteAfter(
    const AppleMemoryFencePlan *plan
)
{
    if (!plan)
        return APPLE_ORDER_EXECUTION_INVALID;

    return AppleHostFenceExecute(plan->after);
}

/*
 * Host-memory fence component of a guest DMB.
 *
 * Device ordering, DSB completion and ISB translation
 * synchronization require additional infrastructure.
 */

static inline AppleOrderExecutionStatus
AppleMemoryBarrierHostFence(
    const AppleMemoryBarrier *barrier
)
{
    if (!barrier)
        return APPLE_ORDER_EXECUTION_INVALID;

    switch (barrier->operation) {
    case APPLE_BARRIER_DMB:
        if (!barrier->orders_memory ||
            barrier->waits_for_completion ||
            barrier->synchronizes_instruction_stream ||
            barrier->domain < APPLE_BARRIER_DOMAIN_OUTER ||
            barrier->domain > APPLE_BARRIER_DOMAIN_SYSTEM ||
            barrier->access < APPLE_BARRIER_ACCESS_LOAD ||
            barrier->access > APPLE_BARRIER_ACCESS_ALL)
            return APPLE_ORDER_EXECUTION_INVALID;

        return AppleHostFenceExecute(
            APPLE_HOST_FENCE_FULL);

    case APPLE_BARRIER_DSB:
    case APPLE_BARRIER_ISB:
        return APPLE_ORDER_EXECUTION_DEFERRED;

    default:
        return APPLE_ORDER_EXECUTION_INVALID;
    }
}

#endif
