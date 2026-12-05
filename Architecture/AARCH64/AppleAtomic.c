#include "Includes/AppleAtomic.h"

AppleAtomicStatus AppleAtomicEvaluate(
    AppleAtomicOperation operation,
    unsigned int bits,
    uint64_t previous,
    uint64_t operand,
    uint64_t expected,
    AppleAtomicResult *result
)
{
    uint64_t mask;
    uint64_t sign;

    if (!result)
        return APPLE_ATOMIC_INVALID;

    *result = (AppleAtomicResult){0};

    if (bits != 8u && bits != 16u &&
        bits != 32u && bits != 64u)
        return APPLE_ATOMIC_INVALID;

    if ((unsigned int)operation >=
        APPLE_ATOMIC_OPERATION_COUNT)
        return APPLE_ATOMIC_INVALID;

    mask = bits == 64u
        ? UINT64_MAX
        : (UINT64_C(1) << bits) - 1u;

    sign = UINT64_C(1) << (bits - 1u);

    previous &= mask;
    operand &= mask;
    expected &= mask;

    result->previous = previous;
    result->next = previous;
    result->write = 1u;

    switch (operation) {

    case APPLE_ATOMIC_ADD:
        result->next = previous + operand;
        break;

    case APPLE_ATOMIC_CLR:
        result->next = previous & ~operand;
        break;

    case APPLE_ATOMIC_EOR:
        result->next = previous ^ operand;
        break;

    case APPLE_ATOMIC_SET:
        result->next = previous | operand;
        break;

    case APPLE_ATOMIC_SMAX:
        result->next =
            (previous ^ sign) >= (operand ^ sign)
            ? previous : operand;
        break;

    case APPLE_ATOMIC_SMIN:
        result->next =
            (previous ^ sign) <= (operand ^ sign)
            ? previous : operand;
        break;

    case APPLE_ATOMIC_UMAX:
        result->next =
            previous >= operand ? previous : operand;
        break;

    case APPLE_ATOMIC_UMIN:
        result->next =
            previous <= operand ? previous : operand;
        break;

    case APPLE_ATOMIC_SWP:
        result->next = operand;
        break;

    case APPLE_ATOMIC_CAS:
        if (previous == expected)
            result->next = operand;
        else
            result->write = 0u;
        break;

    default:
        return APPLE_ATOMIC_INVALID;
    }

    result->next &= mask;

    return APPLE_ATOMIC_OK;
}


AppleAtomicStatus AppleAtomicDecodeScalar(
    uint32_t encoding,
    AppleAtomicInstruction *instruction
)
{
    static const AppleAtomicOperation operations[] = {
        APPLE_ATOMIC_ADD,
        APPLE_ATOMIC_CLR,
        APPLE_ATOMIC_EOR,
        APPLE_ATOMIC_SET,
        APPLE_ATOMIC_SMAX,
        APPLE_ATOMIC_SMIN,
        APPLE_ATOMIC_UMAX,
        APPLE_ATOMIC_UMIN,
        APPLE_ATOMIC_SWP
    };

    unsigned int op;

    if (!instruction)
        return APPLE_ATOMIC_INVALID;

    *instruction = (AppleAtomicInstruction){0};

    if ((encoding & 0x3F200C00u) == 0x38200000u) {

        op = (encoding >> 12u) & 15u;

        if (op >= sizeof(operations) / sizeof(operations[0]))
            return APPLE_ATOMIC_INVALID;

        instruction->operation = operations[op];
        instruction->source_register =
            (uint8_t)((encoding >> 16u) & 31u);
        instruction->result_register =
            (uint8_t)(encoding & 31u);

        instruction->discard_result =
            instruction->result_register == 31u;

        instruction->acquire =
            (uint8_t)(((encoding >> 23u) & 1u) &&
                      !instruction->discard_result);

        instruction->release =
            (uint8_t)((encoding >> 22u) & 1u);

    } else if ((encoding & 0x3FA07C00u) == 0x08A07C00u) {

        instruction->operation = APPLE_ATOMIC_CAS;
        instruction->compare_exchange = 1u;

        instruction->source_register =
            (uint8_t)(encoding & 31u);

        instruction->result_register =
            (uint8_t)((encoding >> 16u) & 31u);

        instruction->discard_result =
            instruction->result_register == 31u;

        instruction->acquire =
            (uint8_t)((encoding >> 22u) & 1u);

        instruction->release =
            (uint8_t)((encoding >> 15u) & 1u);

    } else {
        return APPLE_ATOMIC_INVALID;
    }

    instruction->width_bits =
        (uint8_t)(8u << ((encoding >> 30u) & 3u));

    instruction->base_register =
        (uint8_t)((encoding >> 5u) & 31u);

    instruction->base_is_sp =
        instruction->base_register == 31u;

    return APPLE_ATOMIC_OK;
}


typedef struct {
    AppleAtomicOperation operation;
    unsigned int bits;
    uint64_t operand;
    uint64_t expected;
    AppleAtomicResult result;
} AppleAtomicMemoryContext;

static int apple_atomic_transform(
    void *opaque,
    uint64_t previous,
    uint64_t *next,
    uint8_t *write
)
{
    AppleAtomicMemoryContext *ctx = opaque;

    if (AppleAtomicEvaluate(
        ctx->operation,
        ctx->bits,
        previous,
        ctx->operand,
        ctx->expected,
        &ctx->result
    ) != APPLE_ATOMIC_OK)
        return 0;

    *next = ctx->result.next;
    *write = ctx->result.write;

    return 1;
}

MemoryBusStatus AppleAtomicMemory(
    const MemoryBus *bus,
    uint64_t physical,
    AppleAtomicOperation operation,
    unsigned int bits,
    uint64_t operand,
    uint64_t expected,
    AppleAtomicResult *result
)
{
    AppleAtomicMemoryContext ctx = {0};
    MemoryBusStatus status;
    uint64_t previous;
    uint8_t written;

    if (!result)
        return MEMORY_BUS_INVALID;

    *result = (AppleAtomicResult){0};

    if ((bits != 8u && bits != 16u &&
         bits != 32u && bits != 64u) ||
        (unsigned int)operation >=
            APPLE_ATOMIC_OPERATION_COUNT)
        return MEMORY_BUS_INVALID;

    ctx.operation = operation;
    ctx.bits = bits;
    ctx.operand = operand;
    ctx.expected = expected;

    status = MemoryBusAtomicRMW(
        bus,
        physical,
        bits / 8u,
        apple_atomic_transform,
        &ctx,
        &previous,
        &written
    );

    if (status != MEMORY_BUS_OK)
        return status;

    *result = ctx.result;
    result->previous = previous;
    result->write = written;

    return MEMORY_BUS_OK;
}


MemoryBusStatus AppleAtomicMemoryPair(
    const MemoryBus *bus,
    uint64_t physical,
    unsigned int element_bits,
    MemoryBusPair expected,
    MemoryBusPair desired,
    MemoryBusPairResult *result
)
{
    if (!result)
        return MEMORY_BUS_INVALID;

    *result = (MemoryBusPairResult){0};

    if (element_bits != 32u &&
        element_bits != 64u)
        return MEMORY_BUS_INVALID;

    return MemoryBusAtomicCompareExchangePair(
        bus,
        physical,
        element_bits / 8u,
        expected,
        desired,
        result
    );
}


AppleAtomicStatus AppleAtomicDecodePair(
    uint32_t encoding,
    AppleAtomicPairInstruction *instruction
)
{
    uint8_t rs;
    uint8_t rt;

    if (!instruction)
        return APPLE_ATOMIC_INVALID;

    *instruction = (AppleAtomicPairInstruction){0};

    if ((encoding & 0xBFA07C00u) != 0x08207C00u)
        return APPLE_ATOMIC_INVALID;

    rs = (uint8_t)((encoding >> 16u) & 31u);
    rt = (uint8_t)(encoding & 31u);

    if ((rs & 1u) || (rt & 1u))
        return APPLE_ATOMIC_INVALID;

    instruction->element_bits =
        (encoding & (1u << 30u)) ? 64u : 32u;

    instruction->total_bytes =
        instruction->element_bits / 4u;

    instruction->expected_register_low = rs;
    instruction->expected_register_high = rs + 1u;

    instruction->desired_register_low = rt;
    instruction->desired_register_high = rt + 1u;

    instruction->expected_high_is_zero = rs == 30u;
    instruction->desired_high_is_zero = rt == 30u;

    instruction->base_register =
        (uint8_t)((encoding >> 5u) & 31u);

    instruction->base_is_sp =
        instruction->base_register == 31u;

    instruction->acquire =
        (uint8_t)((encoding >> 22u) & 1u);

    instruction->release =
        (uint8_t)((encoding >> 15u) & 1u);

    return APPLE_ATOMIC_OK;
}
