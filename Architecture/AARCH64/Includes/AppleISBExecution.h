#ifndef APPLE_ISB_EXECUTION_H
#define APPLE_ISB_EXECUTION_H

#include "AppleMemoryOrderingExecution.h"

/*
 * The synchronization callback must establish:
 *
 * - Visibility of relevant architectural context changes.
 * - Termination of the current translated execution block.
 * - Correct context for subsequent instruction execution.
 *
 * OK permits continuation at the next guest instruction.
 * DEFERRED prevents guest execution from advancing.
 *
 * A host memory fence alone is not a guest ISB.
 */

typedef AppleOrderExecutionStatus
(*AppleISBSynchronize)(void *opaque);

typedef struct {
    AppleISBSynchronize synchronize;
    void *opaque;
} AppleISBExecutionContext;

static inline AppleOrderExecutionStatus
AppleISBValidate(const AppleMemoryBarrier *barrier)
{
    if (!barrier)
        return APPLE_ORDER_EXECUTION_INVALID;

    if (barrier->operation != APPLE_BARRIER_ISB ||
        barrier->immediate != 15u ||
        barrier->domain != APPLE_BARRIER_DOMAIN_NONE ||
        barrier->access != APPLE_BARRIER_ACCESS_NONE ||
        barrier->orders_memory != 0u ||
        barrier->waits_for_completion != 0u ||
        barrier->synchronizes_instruction_stream != 1u)
        return APPLE_ORDER_EXECUTION_INVALID;

    return APPLE_ORDER_EXECUTION_OK;
}

static inline AppleOrderExecutionStatus
AppleISBExecute(
    const AppleMemoryBarrier *barrier,
    const AppleISBExecutionContext *context
)
{
    if (!context ||
        AppleISBValidate(barrier) !=
            APPLE_ORDER_EXECUTION_OK)
        return APPLE_ORDER_EXECUTION_INVALID;

    if (!context->synchronize)
        return APPLE_ORDER_EXECUTION_DEFERRED;

    AppleHostFenceExecute(APPLE_HOST_FENCE_FULL);

    AppleOrderExecutionStatus status =
        context->synchronize(context->opaque);

    switch (status) {

    case APPLE_ORDER_EXECUTION_OK:
        AppleHostFenceExecute(APPLE_HOST_FENCE_FULL);
        return APPLE_ORDER_EXECUTION_OK;

    case APPLE_ORDER_EXECUTION_DEFERRED:
        return APPLE_ORDER_EXECUTION_DEFERRED;

    default:
        return APPLE_ORDER_EXECUTION_INVALID;
    }
}

#endif
