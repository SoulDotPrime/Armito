#include "Includes/UIRLowering.h"

TRANSMacHOSTX86Status TRANSMacHOSTLowerScalar(
    const ArmitoIRContext *ir,
    ArmitoIROperationID operation,
    uint64_t left,
    uint64_t right,
    TRANSMacHOSTX86Code *code)
{
    if (!ir || !code)
        return TRANSMACHOST_X86_INVALID;

    if (ArmitoIRContextValidateForExecution(ir)
        != ARMITO_IR_SUCCESS)
        return TRANSMACHOST_X86_INVALID;

    ArmitoIROperation op;
    ArmitoIRType type;

    if (ArmitoIRContextOperationGet(
            ir, operation, &op) != ARMITO_IR_SUCCESS)
        return TRANSMACHOST_X86_INVALID;

    if (ArmitoIRContextTypesGet(
            ir, op.result_type, &type) != ARMITO_IR_SUCCESS)
        return TRANSMACHOST_X86_INVALID;

    if (type.type_class != ARMITO_IR_CLASS_INT ||
        type.bit_width != 64 ||
        type.lane_count != 1 ||
        type.is_pointer ||
        op.flag_mask ||
        op.has_effect_register ||
        op.input_count != 2)
        return TRANSMACHOST_X86_UNSUPPORTED;

    TRANSMacHOSTX86Operation native;

    switch (op.kind) {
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

    TRANSMacHOSTX86Code temporary;
    TRANSMacHOSTX86Initialize(&temporary);

    if (TRANSMacHOSTX86Immediate(
            &temporary, TRANSMACHOST_X86_RAX, left)
        != TRANSMACHOST_X86_OK)
        return TRANSMACHOST_X86_CAPACITY;

    if (TRANSMacHOSTX86Immediate(
            &temporary, TRANSMACHOST_X86_R10, right)
        != TRANSMACHOST_X86_OK)
        return TRANSMACHOST_X86_CAPACITY;

    if (TRANSMacHOSTX86Emit(
            &temporary, native,
            TRANSMACHOST_X86_RAX,
            TRANSMACHOST_X86_R10)
        != TRANSMACHOST_X86_OK)
        return TRANSMACHOST_X86_CAPACITY;

    if (TRANSMacHOSTX86Return(&temporary)
        != TRANSMACHOST_X86_OK)
        return TRANSMACHOST_X86_CAPACITY;

    TRANSMacHOSTX86Initialize(code);

    for (size_t i = 0; i < temporary.size; ++i)
        code->bytes[i] = temporary.bytes[i];

    code->size = temporary.size;
    code->finalized = temporary.finalized;

    return TRANSMACHOST_X86_OK;
}
