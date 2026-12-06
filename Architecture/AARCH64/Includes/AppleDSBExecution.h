#ifndef APPLE_DSB_EXECUTION_H
#define APPLE_DSB_EXECUTION_H

#include "AppleMemoryOrderingExecution.h"

/*
 * Completion must cover the relevant prior guest operations.
 *
 * OK:
 *     Ordering and required completion established.
 *
 * DEFERRED:
 *     Completion not yet established.
 *     Guest execution must not advance past the DSB.
 *
 * INVALID:
 *     Invalid execution contract or backend failure.
 *
 * Callbacks must tolerate repeated requests.
 * A host fence alone does not establish device completion.
 */

typedef AppleOrderExecutionStatus
(*AppleDSBCompletion)(
    void *opaque,
    AppleBarrierDomain domain,
    AppleBarrierAccess access
);

typedef struct {
    AppleDSBCompletion complete;
    void *opaque;
} AppleDSBExecutionContext;

static inline AppleOrderExecutionStatus
AppleDSBValidate(const AppleMemoryBarrier *barrier)
{
    if (!barrier ||
        barrier->operation != APPLE_BARRIER_DSB ||
        barrier->immediate > 15u)
        return APPLE_ORDER_EXECUTION_INVALID;

    AppleMemoryBarrier canonical;

    if (AppleMemoryBarrierDecode(
        0xd503309fu |
        ((uint32_t)barrier->immediate << 8u),
        &canonical) != APPLE_BARRIER_OK)
        return APPLE_ORDER_EXECUTION_INVALID;

    if (barrier->operation != canonical.operation ||
        barrier->domain != canonical.domain ||
        barrier->access != canonical.access ||
        barrier->immediate != canonical.immediate ||
        barrier->orders_memory != canonical.orders_memory ||
        barrier->waits_for_completion !=
            canonical.waits_for_completion ||
        barrier->synchronizes_instruction_stream !=
            canonical.synchronizes_instruction_stream)
        return APPLE_ORDER_EXECUTION_INVALID;

    return APPLE_ORDER_EXECUTION_OK;
}

static inline AppleOrderExecutionStatus
AppleDSBExecute(
    const AppleMemoryBarrier *barrier,
    const AppleDSBExecutionContext *context
)
{
    if (!context)
        return APPLE_ORDER_EXECUTION_INVALID;

    if (AppleDSBValidate(barrier) !=
        APPLE_ORDER_EXECUTION_OK)
        return APPLE_ORDER_EXECUTION_INVALID;

    if (!context->complete)
        return APPLE_ORDER_EXECUTION_DEFERRED;

    AppleOrderExecutionStatus status =
        AppleHostFenceExecute(APPLE_HOST_FENCE_FULL);

    if (status != APPLE_ORDER_EXECUTION_OK)
        return status;

    status = context->complete(
        context->opaque,
        barrier->domain,
        barrier->access);

    switch (status) {

    case APPLE_ORDER_EXECUTION_DEFERRED:
        return APPLE_ORDER_EXECUTION_DEFERRED;

    case APPLE_ORDER_EXECUTION_OK:
        return AppleHostFenceExecute(
            APPLE_HOST_FENCE_FULL);

    case APPLE_ORDER_EXECUTION_INVALID:
    default:
        return APPLE_ORDER_EXECUTION_INVALID;
    }
}

#endif
