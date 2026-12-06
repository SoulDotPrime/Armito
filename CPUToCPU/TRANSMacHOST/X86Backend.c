#include "Includes/X86Backend.h"

void TRANSMacHOSTX86Initialize(
    TRANSMacHOSTX86Code *code)
{
    if (!code)
        return;

    code->size = 0;
    code->finalized = 0;
}

static TRANSMacHOSTX86Status Reserve(
    TRANSMacHOSTX86Code *code,
    size_t bytes)
{
    if (!code)
        return TRANSMACHOST_X86_INVALID;

    if (code->finalized)
        return TRANSMACHOST_X86_FINALIZED;

    if (code->size > TRANSMACHOST_X86_CODE_CAPACITY ||
        bytes > TRANSMACHOST_X86_CODE_CAPACITY - code->size)
        return TRANSMACHOST_X86_CAPACITY;

    return TRANSMACHOST_X86_OK;
}

static void Byte(
    TRANSMacHOSTX86Code *code,
    uint8_t value)
{
    code->bytes[code->size++] = value;
}

TRANSMacHOSTX86Status TRANSMacHOSTX86Immediate(
    TRANSMacHOSTX86Code *code,
    TRANSMacHOSTX86Register destination,
    uint64_t value)
{
    if ((unsigned)destination > 15u)
        return TRANSMACHOST_X86_INVALID;

    TRANSMacHOSTX86Status status = Reserve(code, 10);

    if (status != TRANSMACHOST_X86_OK)
        return status;

    Byte(code, (uint8_t)(0x48u |
        ((unsigned)destination >> 3u)));

    Byte(code, (uint8_t)(0xb8u |
        ((unsigned)destination & 7u)));

    for (unsigned i = 0; i < 8u; ++i)
        Byte(code, (uint8_t)(value >> (i * 8u)));

    return TRANSMACHOST_X86_OK;
}

TRANSMacHOSTX86Status TRANSMacHOSTX86Emit(
    TRANSMacHOSTX86Code *code,
    TRANSMacHOSTX86Operation operation,
    TRANSMacHOSTX86Register destination,
    TRANSMacHOSTX86Register source)
{
    if ((unsigned)destination > 15u ||
        (unsigned)source > 15u)
        return TRANSMACHOST_X86_INVALID;

    uint8_t opcode;

    switch (operation) {
    case TRANSMACHOST_X86_MOV:
        opcode = 0x89;
        break;
    case TRANSMACHOST_X86_ADD:
        opcode = 0x01;
        break;
    case TRANSMACHOST_X86_SUB:
        opcode = 0x29;
        break;
    case TRANSMACHOST_X86_AND:
        opcode = 0x21;
        break;
    case TRANSMACHOST_X86_OR:
        opcode = 0x09;
        break;
    case TRANSMACHOST_X86_XOR:
        opcode = 0x31;
        break;
    case TRANSMACHOST_X86_MUL:
        opcode = 0xaf;
        break;
    default:
        return TRANSMACHOST_X86_UNSUPPORTED;
    }

    unsigned mul = operation == TRANSMACHOST_X86_MUL;

    TRANSMacHOSTX86Status status =
        Reserve(code, mul ? 4u : 3u);

    if (status != TRANSMACHOST_X86_OK)
        return status;

    unsigned reg = mul ?
        (unsigned)destination : (unsigned)source;

    unsigned rm = mul ?
        (unsigned)source : (unsigned)destination;

    Byte(code, (uint8_t)(
        0x48u |
        ((reg >> 3u) << 2u) |
        (rm >> 3u)));

    if (mul)
        Byte(code, 0x0f);

    Byte(code, opcode);

    Byte(code, (uint8_t)(
        0xc0u |
        ((reg & 7u) << 3u) |
        (rm & 7u)));

    return TRANSMACHOST_X86_OK;
}

TRANSMacHOSTX86Status TRANSMacHOSTX86Return(
    TRANSMacHOSTX86Code *code)
{
    TRANSMacHOSTX86Status status = Reserve(code, 1);

    if (status != TRANSMACHOST_X86_OK)
        return status;

    Byte(code, 0xc3);
    code->finalized = 1;

    return TRANSMACHOST_X86_OK;
}
