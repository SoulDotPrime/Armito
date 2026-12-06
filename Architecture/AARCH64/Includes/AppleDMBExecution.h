#ifndef APPLE_DMB_EXECUTION_H
#define APPLE_DMB_EXECUTION_H

#include "AppleMemoryOrderingExecution.h"

typedef enum {
    APPLE_DMB_RAM_ONLY = 0,
    APPLE_DMB_DEVICE_AWARE
} AppleDMBExecutionMode;

/*
 * Establish ordering of device transactions across
 * the barrier, preserving the guest domain and access
 * class.
 *
 * This is not a DSB completion callback.
 */

typedef AppleOrderExecutionStatus
(*AppleDMBDeviceOrder)(
    void *opaque,
    AppleBarrierDomain domain,
    AppleBarrierAccess access
);

typedef struct {
    AppleDMBExecutionMode mode;
    AppleDMBDeviceOrder device_order;
    void *opaque;
} AppleDMBExecutionContext;

static inline AppleOrderExecutionStatus
AppleDMBValidate(const AppleMemoryBarrier *barrier)
{
    if (!barrier)
        return APPLE_ORDER_EXECUTION_INVALID;

    if (barrier->operation != APPLE_BARRIER_DMB)
        return APPLE_ORDER_EXECUTION_INVALID;

    if (barrier->immediate > 15u)
        return APPLE_ORDER_EXECUTION_INVALID;

    AppleMemoryBarrier canonical;

    if (AppleMemoryBarrierDecode(
        0xd50330bfu |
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
AppleDMBExecute(
    const AppleMemoryBarrier *barrier,
    const AppleDMBExecutionContext *context
)
{
    if (!context)
        return APPLE_ORDER_EXECUTION_INVALID;

    if (AppleDMBValidate(barrier) !=
        APPLE_ORDER_EXECUTION_OK)
        return APPLE_ORDER_EXECUTION_INVALID;

    switch (context->mode) {

    case APPLE_DMB_RAM_ONLY:

        if (context->device_order)
            return APPLE_ORDER_EXECUTION_INVALID;

        return AppleMemoryBarrierHostFence(barrier);

    case APPLE_DMB_DEVICE_AWARE:

        if (!context->device_order)
            return APPLE_ORDER_EXECUTION_DEFERRED;

        break;

    default:
        return APPLE_ORDER_EXECUTION_INVALID;
    }

    AppleOrderExecutionStatus status =
        AppleMemoryBarrierHostFence(barrier);

    if (status != APPLE_ORDER_EXECUTION_OK)
        return status;

    status = context->device_order(
        context->opaque,
        barrier->domain,
        barrier->access);

    if (status == APPLE_ORDER_EXECUTION_DEFERRED)
        return status;

    if (status != APPLE_ORDER_EXECUTION_OK)
        return APPLE_ORDER_EXECUTION_INVALID;

    return AppleMemoryBarrierHostFence(barrier);
}

#endif
