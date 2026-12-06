#include "Includes/StateLowering.h"

static TRANSMacHOSTX86Status StateAccess(
    TRANSMacHOSTX86Code *code,
    unsigned host,
    unsigned guest,
    unsigned store)
{
    if (!code || guest >= 31 || host >= 16)
        return TRANSMACHOST_X86_INVALID;

    if (code->finalized)
        return TRANSMACHOST_X86_FINALIZED;

    if (code->size > TRANSMACHOST_X86_CODE_CAPACITY - 7)
        return TRANSMACHOST_X86_CAPACITY;

    uint32_t offset = (uint32_t)(
        offsetof(AARCH64CPUState, x) +
        guest * sizeof(uint64_t));

    code->bytes[code->size++] =
        (uint8_t)(0x48u | ((host >> 3) << 2));

    code->bytes[code->size++] =
        store ? 0x89 : 0x8b;

    code->bytes[code->size++] =
        (uint8_t)(0x87u | ((host & 7u) << 3));

    for (unsigned i = 0; i < 4; ++i)
        code->bytes[code->size++] =
            (uint8_t)(offset >> (i * 8));

    return TRANSMACHOST_X86_OK;
}

static int Register(
    const ArmitoIRContext *ir,
    ArmitoIRValueID value)
{
    int found = -1;

    for (uint32_t i = 0; i < ir->register_count; ++i) {
        ArmitoIRCPURegister reg;

        if (ArmitoIRContextCPUStateGet(
                ir, (uint8_t)i, &reg)
            != ARMITO_IR_SUCCESS)
            return -1;

        if (reg.value != value)
            continue;

        if (found >= 0 ||
            reg.reg_class != ARMITO_IR_REG_GPR ||
            reg.index >= 31 ||
            reg.bit_width != 64)
            return -1;

        found = reg.index;
    }

    return found;
}

static int Scalar64(
    const ArmitoIRContext *ir,
    ArmitoIRValueID id,
    ArmitoIRValue *value)
{
    ArmitoIRType type;

    return ArmitoIRContextValuesGet(
               ir, id, value) == ARMITO_IR_SUCCESS &&
           ArmitoIRContextTypesGet(
               ir, value->type_id, &type)
               == ARMITO_IR_SUCCESS &&
           type.type_class == ARMITO_IR_CLASS_INT &&
           type.bit_width == 64 &&
           type.lane_count == 1 &&
           !type.is_pointer;
}

static TRANSMacHOSTX86Status LoadValue(
    const ArmitoIRContext *ir,
    ArmitoIRValueID id,
    TRANSMacHOSTX86Code *code,
    TRANSMacHOSTX86Register host)
{
    ArmitoIRValue value;

    if (!Scalar64(ir, id, &value))
        return TRANSMACHOST_X86_UNSUPPORTED;

    if (value.kind == ARMITO_IR_VALUE_IMMEDIATE)
        return TRANSMacHOSTX86Immediate(
            code, host, value.immediate);

    if (value.kind != ARMITO_IR_VALUE_VIRTUAL_REGISTER)
        return TRANSMACHOST_X86_UNSUPPORTED;

    int reg = Register(ir, id);

    if (reg < 0)
        return TRANSMACHOST_X86_UNSUPPORTED;

    return StateAccess(code, host, (unsigned)reg, 0);
}

#define TRY(X) do { \
    TRANSMacHOSTX86Status status_ = (X); \
    if (status_ != TRANSMACHOST_X86_OK) \
        return status_; \
} while (0)

TRANSMacHOSTX86Status TRANSMacHOSTLowerStateBlock(
    const ArmitoIRContext *ir,
    ArmitoIRLabelID block,
    TRANSMacHOSTNativeBlock *output)
{
    if (!ir || !output ||
        ArmitoIRContextValidateForExecution(ir)
            != ARMITO_IR_SUCCESS)
        return TRANSMACHOST_X86_INVALID;

    ArmitoIRBlock b;

    if (ArmitoIRContextBlockGet(ir, block, &b)
        != ARMITO_IR_SUCCESS ||
        !b.operation_count ||
        (b.guest_address & 3u))
        return TRANSMACHOST_X86_INVALID;

    TRANSMacHOSTNativeBlock temp = {0};

    TRANSMacHOSTX86Initialize(&temp.code);

    temp.guest_pc = b.guest_address;

    if (b.guest_address >
        UINT64_MAX - (uint64_t)b.operation_count * 4u)
        return TRANSMACHOST_X86_INVALID;

    for (uint32_t i = 0; i < b.operation_count; ++i) {
        ArmitoIROperation op;
        ArmitoIRValue result;

        if (ArmitoIRContextOperationGet(
                ir, b.first_operation + i + 1, &op)
            != ARMITO_IR_SUCCESS)
            return TRANSMACHOST_X86_INVALID;

        if (op.flag_mask || op.has_effect_register ||
            op.target || op.target_false ||
            op.source_length != 4 ||
            op.source_offset !=
                (uint32_t)(b.guest_address + i * 4u))
            return TRANSMACHOST_X86_UNSUPPORTED;

        if (!Scalar64(ir, op.result, &result) ||
            result.kind != ARMITO_IR_VALUE_VIRTUAL_REGISTER)
            return TRANSMACHOST_X86_UNSUPPORTED;

        int destination = Register(ir, op.result);

        if (destination < 0)
            return TRANSMACHOST_X86_UNSUPPORTED;

        TRANSMacHOSTX86Operation native;

        switch (op.kind) {
        case ARMITO_IR_OP_MOVE:
            native = TRANSMACHOST_X86_MOV;
            break;
        case ARMITO_IR_OP_ADD:
            native = TRANSMACHOST_X86_ADD;
            break;
        case ARMITO_IR_OP_SUB:
            native = TRANSMACHOST_X86_SUB;
            break;
        case ARMITO_IR_OP_AND:
            native = TRANSMACHOST_X86_AND;
            break;
        case ARMITO_IR_OP_OR:
            native = TRANSMACHOST_X86_OR;
            break;
        case ARMITO_IR_OP_XOR:
            native = TRANSMACHOST_X86_XOR;
            break;
        case ARMITO_IR_OP_MUL:
            native = TRANSMACHOST_X86_MUL;
            break;
        default:
            return TRANSMACHOST_X86_UNSUPPORTED;
        }

        unsigned inputs =
            native == TRANSMACHOST_X86_MOV ? 1u : 2u;

        if (op.input_count != inputs)
            return TRANSMACHOST_X86_UNSUPPORTED;

        TRY(LoadValue(ir, op.inputs[0],
            &temp.code, TRANSMACHOST_X86_RAX));

        if (inputs == 2) {
            TRY(LoadValue(ir, op.inputs[1],
                &temp.code, TRANSMACHOST_X86_R10));

            TRY(TRANSMacHOSTX86Emit(
                &temp.code, native,
                TRANSMACHOST_X86_RAX,
                TRANSMACHOST_X86_R10));
        }

        TRY(StateAccess(
            &temp.code,
            TRANSMACHOST_X86_RAX,
            (unsigned)destination, 1));

        ++temp.operations;
        temp.instruction_bytes += 4;
    }

    TRY(TRANSMacHOSTX86Return(&temp.code));

    for (size_t i = 0; i < sizeof(temp); ++i)
        ((uint8_t *)output)[i] =
            ((const uint8_t *)&temp)[i];

    return TRANSMACHOST_X86_OK;
}

TRANSMacHOSTX86Status TRANSMacHOSTExecuteStateBlock(
    const TRANSMacHOSTNativeBlock *block,
    TRANSMacHOSTNativeEntry entry,
    AARCH64CPUState *cpu)
{
    if (!block || !entry || !cpu ||
        !block->code.finalized ||
        !block->code.size ||
        block->code.size > TRANSMACHOST_X86_CODE_CAPACITY ||
        !block->operations ||
        block->operations > UINT32_MAX / 4u ||
        block->instruction_bytes != block->operations * 4u ||
        cpu->pc != block->guest_pc ||
        cpu->exception.pending ||
        cpu->pc > UINT64_MAX - block->instruction_bytes)
        return TRANSMACHOST_X86_INVALID;

    /*
     * The caller must supply executable memory containing
     * the trusted bytes generated by LowerStateBlock.
     */
    AARCH64CPUState shadow;

    for (size_t i = 0; i < sizeof(shadow); ++i)
        ((uint8_t *)&shadow)[i] =
            ((const uint8_t *)cpu)[i];

    entry(&shadow);

    shadow.pc += block->instruction_bytes;

    for (size_t i = 0; i < sizeof(shadow); ++i)
        ((uint8_t *)cpu)[i] =
            ((const uint8_t *)&shadow)[i];

    return TRANSMACHOST_X86_OK;
}
