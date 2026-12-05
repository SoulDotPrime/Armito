#ifndef APPLE_MEMORY_BARRIER_H
#define APPLE_MEMORY_BARRIER_H

#include <stdint.h>

typedef enum {
    APPLE_BARRIER_NONE = 0,
    APPLE_BARRIER_DMB,
    APPLE_BARRIER_DSB,
    APPLE_BARRIER_ISB
} AppleBarrierOperation;

typedef enum {
    APPLE_BARRIER_DOMAIN_NONE = 0,
    APPLE_BARRIER_DOMAIN_OUTER,
    APPLE_BARRIER_DOMAIN_NONSHAREABLE,
    APPLE_BARRIER_DOMAIN_INNER,
    APPLE_BARRIER_DOMAIN_SYSTEM
} AppleBarrierDomain;

typedef enum {
    APPLE_BARRIER_ACCESS_NONE = 0,
    APPLE_BARRIER_ACCESS_LOAD,
    APPLE_BARRIER_ACCESS_STORE,
    APPLE_BARRIER_ACCESS_ALL
} AppleBarrierAccess;

typedef enum {
    APPLE_BARRIER_OK = 0,
    APPLE_BARRIER_INVALID,
    APPLE_BARRIER_UNSUPPORTED_OPTION
} AppleBarrierStatus;

typedef struct {
    AppleBarrierOperation operation;
    AppleBarrierDomain domain;
    AppleBarrierAccess access;

    uint8_t immediate;
    uint8_t orders_memory;
    uint8_t waits_for_completion;
    uint8_t synchronizes_instruction_stream;
} AppleMemoryBarrier;

static inline AppleBarrierStatus
AppleMemoryBarrierDecode(
    uint32_t encoding,
    AppleMemoryBarrier *result
)
{
    if (!result)
        return APPLE_BARRIER_INVALID;

    *result = (AppleMemoryBarrier){0};

    AppleMemoryBarrier out = {0};

    uint32_t fixed = encoding & 0xfffff0ffu;
    uint8_t option = (encoding >> 8u) & 15u;

    out.immediate = option;

    switch (fixed) {
    case 0xd50330bfu:
        out.operation = APPLE_BARRIER_DMB;
        out.orders_memory = 1u;
        break;

    case 0xd503309fu:
        out.operation = APPLE_BARRIER_DSB;
        out.orders_memory = 1u;
        out.waits_for_completion = 1u;
        break;

    case 0xd50330dfu:
        out.operation = APPLE_BARRIER_ISB;

        if (option != 15u)
            return APPLE_BARRIER_UNSUPPORTED_OPTION;

        out.synchronizes_instruction_stream = 1u;
        *result = out;
        return APPLE_BARRIER_OK;

    default:
        return APPLE_BARRIER_INVALID;
    }

    switch (option & 3u) {
    case 1u:
        out.access = APPLE_BARRIER_ACCESS_LOAD;
        break;

    case 2u:
        out.access = APPLE_BARRIER_ACCESS_STORE;
        break;

    case 3u:
        out.access = APPLE_BARRIER_ACCESS_ALL;
        break;

    default:
        /*
         * Reserved or extension-specific options must
         * not silently become ordinary barriers.
         */
        return APPLE_BARRIER_UNSUPPORTED_OPTION;
    }

    switch (option >> 2u) {
    case 0u:
        out.domain = APPLE_BARRIER_DOMAIN_OUTER;
        break;

    case 1u:
        out.domain = APPLE_BARRIER_DOMAIN_NONSHAREABLE;
        break;

    case 2u:
        out.domain = APPLE_BARRIER_DOMAIN_INNER;
        break;

    case 3u:
        out.domain = APPLE_BARRIER_DOMAIN_SYSTEM;
        break;
    }

    *result = out;

    return APPLE_BARRIER_OK;
}

#endif
