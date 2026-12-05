#ifndef APPLE_MEMORY_ORDERING_H
#define APPLE_MEMORY_ORDERING_H

#include <stdint.h>
#include "../../../Decoder/AARCH64/Includes/AARCH64Operands.h"

typedef enum {
    APPLE_MEMORY_ORDER_RELAXED = 0,
    APPLE_MEMORY_ORDER_ACQUIRE_RCSC,
    APPLE_MEMORY_ORDER_ACQUIRE_RCPC,
    APPLE_MEMORY_ORDER_RELEASE,
    APPLE_MEMORY_ORDER_ACQUIRE_RELEASE,
    APPLE_MEMORY_ORDER_LIMITED_ACQUIRE,
    APPLE_MEMORY_ORDER_LIMITED_RELEASE
} AppleMemoryOrder;

typedef enum {
    APPLE_MEMORY_ACCESS_NONE = 0,
    APPLE_MEMORY_ACCESS_LOAD,
    APPLE_MEMORY_ACCESS_STORE,
    APPLE_MEMORY_ACCESS_ATOMIC,
    APPLE_MEMORY_ACCESS_EXCLUSIVE_LOAD,
    APPLE_MEMORY_ACCESS_EXCLUSIVE_STORE
} AppleMemoryAccess;

typedef enum {
    APPLE_MEMORY_ORDER_OK = 0,
    APPLE_MEMORY_ORDER_INVALID
} AppleMemoryOrderStatus;

typedef struct {
    AppleMemoryOrder order;
    AppleMemoryAccess access;

    uint16_t access_bits;
    uint16_t element_bits;
    uint16_t total_bytes;

    uint8_t element_count;
    uint8_t acquire;
    uint8_t release;
    uint8_t atomic;
    uint8_t exclusive;
    uint8_t sign_extend;
    uint8_t zero_extend;
} AppleMemoryOrdering;

static inline AppleMemoryOrderStatus
AppleMemoryOrderingFromOperands(
    const AARCH64OperandSet *set,
    AppleMemoryOrdering *result
)
{
    if (!result)
        return APPLE_MEMORY_ORDER_INVALID;

    *result = (AppleMemoryOrdering){0};

    if (!set)
        return APPLE_MEMORY_ORDER_INVALID;

    if (set->memory_direction != 1u &&
        set->memory_direction != 2u &&
        set->memory_direction != 4u)
        return APPLE_MEMORY_ORDER_INVALID;

    if (!set->memory_total_bytes ||
        !set->memory_access_width ||
        !set->memory_element_width ||
        !set->memory_element_count)
        return APPLE_MEMORY_ORDER_INVALID;

    if (set->memory_atomic &&
        set->memory_exclusive)
        return APPLE_MEMORY_ORDER_INVALID;

    if (set->memory_acquire > 1u ||
        set->memory_release > 1u ||
        set->memory_atomic > 1u ||
        set->memory_exclusive > 1u)
        return APPLE_MEMORY_ORDER_INVALID;

    AppleMemoryOrdering out = {0};

    if (set->memory_atomic) {
        if (set->memory_direction != 4u)
            return APPLE_MEMORY_ORDER_INVALID;

        out.access = APPLE_MEMORY_ACCESS_ATOMIC;

    } else if (set->memory_exclusive) {
        if (set->memory_direction == 1u)
            out.access =
                APPLE_MEMORY_ACCESS_EXCLUSIVE_LOAD;
        else if (set->memory_direction == 2u)
            out.access =
                APPLE_MEMORY_ACCESS_EXCLUSIVE_STORE;
        else
            return APPLE_MEMORY_ORDER_INVALID;

    } else {
        if (set->memory_direction == 1u)
            out.access = APPLE_MEMORY_ACCESS_LOAD;
        else if (set->memory_direction == 2u)
            out.access = APPLE_MEMORY_ACCESS_STORE;
        else
            return APPLE_MEMORY_ORDER_INVALID;
    }

    if (set->memory_direction == 1u &&
        set->memory_release)
        return APPLE_MEMORY_ORDER_INVALID;

    if (set->memory_direction == 2u &&
        set->memory_acquire)
        return APPLE_MEMORY_ORDER_INVALID;

    if (set->memory_kind ==
        AARCH64_MEMORY_KIND_LIMITED_ORDERED) {

        if (out.access == APPLE_MEMORY_ACCESS_LOAD &&
            set->memory_acquire &&
            !set->memory_release) {

            out.order =
                APPLE_MEMORY_ORDER_LIMITED_ACQUIRE;

        } else if (
            out.access == APPLE_MEMORY_ACCESS_STORE &&
            set->memory_release &&
            !set->memory_acquire) {

            out.order =
                APPLE_MEMORY_ORDER_LIMITED_RELEASE;

        } else {
            return APPLE_MEMORY_ORDER_INVALID;
        }

    } else if (
        set->memory_kind ==
        AARCH64_MEMORY_KIND_RCPC_ORDERED) {

        if (out.access != APPLE_MEMORY_ACCESS_LOAD ||
            !set->memory_acquire ||
            set->memory_release)
            return APPLE_MEMORY_ORDER_INVALID;

        out.order = APPLE_MEMORY_ORDER_ACQUIRE_RCPC;

    } else if (
        set->memory_acquire &&
        set->memory_release) {

        out.order =
            APPLE_MEMORY_ORDER_ACQUIRE_RELEASE;

    } else if (set->memory_acquire) {

        out.order =
            APPLE_MEMORY_ORDER_ACQUIRE_RCSC;

    } else if (set->memory_release) {

        out.order = APPLE_MEMORY_ORDER_RELEASE;

    } else {

        out.order = APPLE_MEMORY_ORDER_RELAXED;
    }

    out.access_bits = set->memory_access_width;
    out.element_bits = set->memory_element_width;
    out.total_bytes = set->memory_total_bytes;
    out.element_count = set->memory_element_count;

    out.acquire = set->memory_acquire;
    out.release = set->memory_release;
    out.atomic = set->memory_atomic;
    out.exclusive = set->memory_exclusive;

    out.sign_extend = set->memory_sign_extend;
    out.zero_extend = set->memory_zero_extend;

    *result = out;

    return APPLE_MEMORY_ORDER_OK;
}

#endif
