#include "Includes/IR.h"
#include "Includes/IRContext.h"

static volatile uint32_t ir_module_state = ARMITO_IR_UNINITIALIZED;

static ArmitoIRStatus ArmitoIRValidatePointerAuthOperation(
    const ArmitoIROperation *operation
)
{
    uint8_t expected_inputs;
    uint8_t requires_result;

    switch (operation->kind) {
    case ARMITO_IR_OP_PAC_SIGN:
    case ARMITO_IR_OP_PAC_AUTHENTICATE:
    case ARMITO_IR_OP_PAC_BRANCH_AUTHENTICATED:
    case ARMITO_IR_OP_PAC_CALL_AUTHENTICATED:
    case ARMITO_IR_OP_PAC_RETURN_AUTHENTICATED:
    case ARMITO_IR_OP_PAC_LOAD_AUTHENTICATED:
        expected_inputs = 2;
        requires_result =
            (uint8_t)(operation->kind == ARMITO_IR_OP_PAC_SIGN ||
                      operation->kind == ARMITO_IR_OP_PAC_AUTHENTICATE ||
                      operation->kind == ARMITO_IR_OP_PAC_LOAD_AUTHENTICATED);
        break;
    case ARMITO_IR_OP_PAC_STRIP:
        expected_inputs = 1;
        requires_result = 1;
        break;
    case ARMITO_IR_OP_PAC_AUTHENTICATION_FAILURE:
        expected_inputs = 1;
        requires_result = 0;
        break;
    default:
        return ARMITO_IR_SUCCESS;
    }

    if (operation->input_count != expected_inputs)
        return ARMITO_IR_SEMANTIC_ERROR;

    if (requires_result && operation->result == ARMITO_IR_VALUE_INVALID)
        return ARMITO_IR_SEMANTIC_ERROR;

    if ((uint32_t)operation->pointer_auth_key >
        (uint32_t)ARMITO_IR_PAC_KEY_DB)
        return ARMITO_IR_SEMANTIC_ERROR;

    if ((operation->pointer_auth_flags & (uint8_t)~0x1Fu) != 0)
        return ARMITO_IR_SEMANTIC_ERROR;

    if (operation->has_effect_register &&
        operation->effect_register_class > ARMITO_IR_REG_STACK_POINTER)
        return ARMITO_IR_SEMANTIC_ERROR;

    return ARMITO_IR_SUCCESS;
}

ArmitoIRStatus ArmitoIRReset(void)
{
    ArmitoIRStatus status;

    status = ArmitoIRTypesReset();

    if (status != ARMITO_IR_SUCCESS)
        return status;

    status = ArmitoIRValuesReset();

    if (status != ARMITO_IR_SUCCESS)
        return status;

    status = ArmitoIROperationsReset();

    if (status != ARMITO_IR_SUCCESS)
        return status;

    status = ArmitoIRBlocksReset();

    if (status != ARMITO_IR_SUCCESS)
        return status;

    status = ArmitoIRCPUStateReset();

    if (status != ARMITO_IR_SUCCESS)
        return status;

    ir_module_state = ARMITO_IR_READY;

    return ARMITO_IR_SUCCESS;
}

ArmitoIRStatus ArmitoIRInitialize(void)
{
    return ArmitoIRReset();
}

ArmitoIRStatus ArmitoIRFinalize(void)
{
    ArmitoIRStatus status;

    if (ir_module_state != ARMITO_IR_READY && ir_module_state != ARMITO_IR_EMITTING)
        return ARMITO_IR_INVALID_STATE;

    status = ArmitoIRValidate();

    if (status != ARMITO_IR_SUCCESS) {
        ir_module_state = ARMITO_IR_FAILED;
        return status;
    }

    ir_module_state = ARMITO_IR_FINALIZED;

    return ARMITO_IR_SUCCESS;
}

ArmitoIRState ArmitoIRGetState(void)
{
    return (ArmitoIRState)ir_module_state;
}

ArmitoIRStatus ArmitoIRValidate(void)
{
    uint32_t i;
    uint32_t j;
    ArmitoIROperation operation;

    if (ir_module_state == ARMITO_IR_UNINITIALIZED)
        return ARMITO_IR_INVALID_STATE;

    for (i = 1; i <= ArmitoIROperationsCount(); i++) {
        if (ArmitoIROperationGet(i, &operation) != ARMITO_IR_SUCCESS)
            return ARMITO_IR_OUT_OF_RANGE;

        if (operation.kind == ARMITO_IR_OP_UNSUPPORTED)
            continue;

        if (operation.result_type != ARMITO_IR_TYPE_INVALID &&
            operation.result_type > ArmitoIRTypesCount())
            return ARMITO_IR_SEMANTIC_ERROR;

        if (operation.result != ARMITO_IR_VALUE_INVALID &&
            operation.result > ArmitoIRValuesCount())
            return ARMITO_IR_SEMANTIC_ERROR;

        for (j = 0; j < operation.input_count; j++) {
            if (operation.inputs[j] == ARMITO_IR_VALUE_INVALID ||
                operation.inputs[j] > ArmitoIRValuesCount())
                return ARMITO_IR_SEMANTIC_ERROR;
        }

        if (operation.kind == ARMITO_IR_OP_BRANCH ||
            operation.kind == ARMITO_IR_OP_BRANCH_CONDITIONAL) {
            if (operation.target != ARMITO_IR_LABEL_INVALID &&
                operation.target > ArmitoIRBlocksCount())
                return ARMITO_IR_SEMANTIC_ERROR;

            if (operation.target_false != ARMITO_IR_LABEL_INVALID &&
                operation.target_false > ArmitoIRBlocksCount())
                return ARMITO_IR_SEMANTIC_ERROR;
        }

        if (operation.kind == ARMITO_IR_OP_STORE && operation.input_count < 2)
            return ARMITO_IR_SEMANTIC_ERROR;

        if (operation.kind == ARMITO_IR_OP_LOAD && operation.input_count < 1)
            return ARMITO_IR_SEMANTIC_ERROR;

        if (operation.kind == ARMITO_IR_OP_ADD && operation.input_count != 2)
            return ARMITO_IR_SEMANTIC_ERROR;

        if (ArmitoIRValidatePointerAuthOperation(&operation) !=
            ARMITO_IR_SUCCESS)
            return ARMITO_IR_SEMANTIC_ERROR;
    }

    return ARMITO_IR_SUCCESS;
}

uint32_t ArmitoIRTypeCount(void)
{
    return ArmitoIRTypesCount();
}

uint32_t ArmitoIRValueCount(void)
{
    return ArmitoIRValuesCount();
}

uint32_t ArmitoIROperationCount(void)
{
    return ArmitoIROperationsCount();
}

uint32_t ArmitoIRBlockCount(void)
{
    return ArmitoIRBlocksCount();
}

uint32_t ArmitoIRCPURegisterCount(void)
{
    return ArmitoIRCPUStateCount();
}

ArmitoIRStatus ArmitoIRContextValidate(const ArmitoIRContext *context)
{
    uint32_t i;
    uint32_t j;
    ArmitoIROperation operation;

    ArmitoIRStatus status = ArmitoIRContextCheck(context);

    if (status != ARMITO_IR_SUCCESS)
        return status;

    if (context->state != ARMITO_IR_READY &&
        context->state != ARMITO_IR_EMITTING &&
        context->state != ARMITO_IR_FINALIZED)
        return ARMITO_IR_INVALID_STATE;

    if (context->type_count > ARMITO_IR_MAX_TYPES ||
        context->value_count > ARMITO_IR_MAX_VALUES ||
        context->operation_count > ARMITO_IR_MAX_OPERATIONS ||
        context->block_count > ARMITO_IR_MAX_BLOCKS ||
        context->register_count > ARMITO_IR_MAX_CPU_REGISTERS)
        return ARMITO_IR_SEMANTIC_ERROR;

    if (context->open_block_index != ARMITO_IR_INDEX_INVALID)
        return ARMITO_IR_INVALID_STATE;

    for (i = 0; i < context->value_count; i++) {
        const ArmitoIRValue *value = &context->values[i];

        if (value->id != i + 1 ||
            value->type_id == ARMITO_IR_TYPE_INVALID ||
            value->type_id > context->type_count)
            return ARMITO_IR_SEMANTIC_ERROR;

        if (value->address != ARMITO_IR_VALUE_INVALID &&
            value->address > context->value_count)
            return ARMITO_IR_SEMANTIC_ERROR;
    }

    uint32_t previous_end = 0;

    for (i = 0; i < context->block_count; i++) {
        const ArmitoIRBlock *block = &context->blocks[i];

        if (block->id != i + 1 ||
            block->first_operation > context->operation_count ||
            block->first_operation < previous_end ||
            block->operation_count >
                context->operation_count - block->first_operation)
            return ARMITO_IR_SEMANTIC_ERROR;

        previous_end =
            block->first_operation + block->operation_count;
    }

    for (i = 0; i < context->register_count; i++) {
        const ArmitoIRCPURegister *reg =
            &context->registers[i];

        if (reg->value == ARMITO_IR_VALUE_INVALID ||
            reg->value > context->value_count ||
            reg->bit_width == 0 ||
            (uint32_t)reg->reg_class >
                ARMITO_IR_REG_STACK_POINTER)
            return ARMITO_IR_SEMANTIC_ERROR;

        for (j = 0; j < i; j++) {
            if (context->registers[j].reg_class ==
                    reg->reg_class &&
                context->registers[j].index == reg->index)
                return ARMITO_IR_SEMANTIC_ERROR;
        }
    }

    for (i = 1; i <= ArmitoIRContextOperationsCount(context); i++) {
        if (ArmitoIRContextOperationGet(context, i, &operation) != ARMITO_IR_SUCCESS)
            return ARMITO_IR_OUT_OF_RANGE;

        if ((uint32_t)operation.kind >
                ARMITO_IR_OP_PAC_AUTHENTICATION_FAILURE ||
            operation.input_count >
                sizeof(operation.inputs) /
                sizeof(operation.inputs[0]))
            return ARMITO_IR_SEMANTIC_ERROR;

        if (operation.kind == ARMITO_IR_OP_UNSUPPORTED)
            continue;

        if (operation.result_type != ARMITO_IR_TYPE_INVALID &&
            operation.result_type > ArmitoIRContextTypesCount(context))
            return ARMITO_IR_SEMANTIC_ERROR;

        if (operation.result != ARMITO_IR_VALUE_INVALID &&
            operation.result > ArmitoIRContextValuesCount(context))
            return ARMITO_IR_SEMANTIC_ERROR;

        for (j = 0; j < operation.input_count; j++) {
            if (operation.inputs[j] == ARMITO_IR_VALUE_INVALID ||
                operation.inputs[j] > ArmitoIRContextValuesCount(context))
                return ARMITO_IR_SEMANTIC_ERROR;
        }

        if (operation.kind == ARMITO_IR_OP_BRANCH ||
            operation.kind == ARMITO_IR_OP_BRANCH_CONDITIONAL) {
            if (operation.target != ARMITO_IR_LABEL_INVALID &&
                operation.target > ArmitoIRContextBlocksCount(context))
                return ARMITO_IR_SEMANTIC_ERROR;

            if (operation.target_false != ARMITO_IR_LABEL_INVALID &&
                operation.target_false > ArmitoIRContextBlocksCount(context))
                return ARMITO_IR_SEMANTIC_ERROR;
        }

        if (operation.kind == ARMITO_IR_OP_STORE && operation.input_count < 2)
            return ARMITO_IR_SEMANTIC_ERROR;

        if (operation.kind == ARMITO_IR_OP_LOAD && operation.input_count < 1)
            return ARMITO_IR_SEMANTIC_ERROR;

        if (operation.kind == ARMITO_IR_OP_ADD && operation.input_count != 2)
            return ARMITO_IR_SEMANTIC_ERROR;

        if (ArmitoIRValidatePointerAuthOperation(&operation) !=
            ARMITO_IR_SUCCESS)
            return ARMITO_IR_SEMANTIC_ERROR;
    }


    for (uint32_t i = 0; i < context->type_count; i++) {
        if (context->types[i].id != i + 1u)
            return ARMITO_IR_SEMANTIC_ERROR;
    }

    for (uint32_t i = 0; i < context->operation_count; i++) {
        if (context->operations[i].id != i + 1u)
            return ARMITO_IR_SEMANTIC_ERROR;
    }


    for (uint32_t i = 0; i < context->type_count; i++) {
        const ArmitoIRType *t = &context->types[i];

        if ((unsigned)t->type_class > ARMITO_IR_CLASS_FLAGS)
            return ARMITO_IR_SEMANTIC_ERROR;

        if (t->is_signed > 1u || t->is_pointer > 1u)
            return ARMITO_IR_SEMANTIC_ERROR;

        if (t->lane_count == 0)
            return ARMITO_IR_SEMANTIC_ERROR;

        if (t->type_class == ARMITO_IR_CLASS_VOID) {
            if (t->bit_width != 0)
                return ARMITO_IR_SEMANTIC_ERROR;
        } else if (t->bit_width == 0) {
            return ARMITO_IR_SEMANTIC_ERROR;
        }

        if (t->type_class != ARMITO_IR_CLASS_VECTOR &&
            t->lane_count != 1)
            return ARMITO_IR_SEMANTIC_ERROR;
    }

    for (uint32_t i = 0; i < context->value_count; i++) {
        const ArmitoIRValue *v = &context->values[i];

        if ((unsigned)v->kind > ARMITO_IR_VALUE_FLAGS)
            return ARMITO_IR_SEMANTIC_ERROR;

        if ((unsigned)v->memory_kind > ARMITO_IR_MEM_STORE)
            return ARMITO_IR_SEMANTIC_ERROR;
    }


    for (uint32_t i = 0; i < context->operation_count; i++) {
        const ArmitoIROperation *op = &context->operations[i];

        switch (op->kind) {
        case ARMITO_IR_OP_ADD:
        case ARMITO_IR_OP_SUB:
        case ARMITO_IR_OP_MUL:
        case ARMITO_IR_OP_AND:
        case ARMITO_IR_OP_OR:
        case ARMITO_IR_OP_XOR:
            if (op->input_count != 2u ||
                op->result == 0u ||
                op->result_type == 0u ||
                op->result > context->value_count ||
                op->result_type > context->type_count)
                return ARMITO_IR_SEMANTIC_ERROR;

            if (context->values[op->result - 1u].type_id !=
                op->result_type)
                return ARMITO_IR_SEMANTIC_ERROR;

            for (uint32_t j = 0; j < 2u; j++) {
                if (op->inputs[j] == 0u ||
                    op->inputs[j] > context->value_count)
                    return ARMITO_IR_SEMANTIC_ERROR;

                if (context->values[op->inputs[j] - 1u].type_id !=
                    op->result_type)
                    return ARMITO_IR_SEMANTIC_ERROR;
            }
            break;

        case ARMITO_IR_OP_NOP:
            if (op->input_count != 0u ||
                op->result != 0u ||
                op->result_type != 0u)
                return ARMITO_IR_SEMANTIC_ERROR;
            break;

        default:
            break;
        }
    }


    /* Unary and conversion contracts. */
    for (uint32_t i = 0; i < context->operation_count; i++) {
        const ArmitoIROperation *op = &context->operations[i];

        switch (op->kind) {
        case ARMITO_IR_OP_MOVE:
        case ARMITO_IR_OP_NEG:
        case ARMITO_IR_OP_NOT:
        case ARMITO_IR_OP_EXTEND_SIGNED:
        case ARMITO_IR_OP_EXTEND_UNSIGNED:
        case ARMITO_IR_OP_TRUNCATE:
        case ARMITO_IR_OP_BITCAST:
        {
            if (op->input_count != 1u ||
                op->result == 0u ||
                op->result > context->value_count ||
                op->result_type == 0u ||
                op->result_type > context->type_count ||
                op->inputs[0] == 0u ||
                op->inputs[0] > context->value_count)
                return ARMITO_IR_SEMANTIC_ERROR;

            ArmitoIRTypeID src_id =
                context->values[op->inputs[0] - 1u].type_id;

            if (src_id == 0u || src_id > context->type_count ||
                context->values[op->result - 1u].type_id !=
                op->result_type)
                return ARMITO_IR_SEMANTIC_ERROR;

            const ArmitoIRType *src =
                &context->types[src_id - 1u];

            const ArmitoIRType *dst =
                &context->types[op->result_type - 1u];

            if (src->bit_width == 0u || dst->bit_width == 0u)
                return ARMITO_IR_SEMANTIC_ERROR;

            uint64_t src_bits =
                (uint64_t)src->bit_width * src->lane_count;

            uint64_t dst_bits =
                (uint64_t)dst->bit_width * dst->lane_count;

            switch (op->kind) {
            case ARMITO_IR_OP_MOVE:
            case ARMITO_IR_OP_NEG:
            case ARMITO_IR_OP_NOT:
                if (src_id != op->result_type)
                    return ARMITO_IR_SEMANTIC_ERROR;
                break;

            case ARMITO_IR_OP_EXTEND_SIGNED:
            case ARMITO_IR_OP_EXTEND_UNSIGNED:
            case ARMITO_IR_OP_TRUNCATE:
                if (src->type_class != ARMITO_IR_CLASS_INT ||
                    dst->type_class != ARMITO_IR_CLASS_INT ||
                    src->lane_count != 1u ||
                    dst->lane_count != 1u)
                    return ARMITO_IR_SEMANTIC_ERROR;

                if (op->kind == ARMITO_IR_OP_TRUNCATE) {
                    if (dst_bits >= src_bits)
                        return ARMITO_IR_SEMANTIC_ERROR;
                } else {
                    if (dst_bits <= src_bits)
                        return ARMITO_IR_SEMANTIC_ERROR;
                }
                break;

            case ARMITO_IR_OP_BITCAST:
                if (src_bits != dst_bits)
                    return ARMITO_IR_SEMANTIC_ERROR;
                break;

            default:
                break;
            }
            break;
        }

        default:
            break;
        }
    }


    /* Consolidated operation contracts. */
    for (uint32_t i = 0; i < context->operation_count; i++) {
        const ArmitoIROperation *op = &context->operations[i];

        if (op->kind == ARMITO_IR_OP_UNSUPPORTED)
            continue;

        if ((op->result == 0u) != (op->result_type == 0u))
            return ARMITO_IR_SEMANTIC_ERROR;

        if (op->result != 0u &&
            context->values[op->result - 1u].type_id != op->result_type)
            return ARMITO_IR_SEMANTIC_ERROR;

        if ((op->flag_mask & ~(ARMITO_IR_FLAG_N | ARMITO_IR_FLAG_Z |
                               ARMITO_IR_FLAG_C | ARMITO_IR_FLAG_V)) != 0u)
            return ARMITO_IR_SEMANTIC_ERROR;

        switch (op->kind) {
        case ARMITO_IR_OP_DIV_SIGNED:
        case ARMITO_IR_OP_DIV_UNSIGNED:
        case ARMITO_IR_OP_REM_SIGNED:
        case ARMITO_IR_OP_REM_UNSIGNED:
            if (op->input_count != 2u || op->result == 0u ||
                context->values[op->inputs[0] - 1u].type_id != op->result_type ||
                context->values[op->inputs[1] - 1u].type_id != op->result_type)
                return ARMITO_IR_SEMANTIC_ERROR;
            break;

        case ARMITO_IR_OP_SHL:
        case ARMITO_IR_OP_LSR:
        case ARMITO_IR_OP_ASR:
        case ARMITO_IR_OP_ROL:
        case ARMITO_IR_OP_ROR:
            if (op->input_count != 2u || op->result == 0u ||
                context->values[op->inputs[0] - 1u].type_id != op->result_type)
                return ARMITO_IR_SEMANTIC_ERROR;
            break;

        case ARMITO_IR_OP_CMP_EQ:
        case ARMITO_IR_OP_CMP_NE:
        case ARMITO_IR_OP_CMP_LT_SIGNED:
        case ARMITO_IR_OP_CMP_LT_UNSIGNED:
        case ARMITO_IR_OP_CMP_LE_SIGNED:
        case ARMITO_IR_OP_CMP_LE_UNSIGNED:
        case ARMITO_IR_OP_CMP_GT_SIGNED:
        case ARMITO_IR_OP_CMP_GT_UNSIGNED:
        case ARMITO_IR_OP_CMP_GE_SIGNED:
        case ARMITO_IR_OP_CMP_GE_UNSIGNED:
            if (op->input_count != 2u ||
                context->values[op->inputs[0] - 1u].type_id !=
                context->values[op->inputs[1] - 1u].type_id ||
                (op->result == 0u && op->flag_mask == 0u))
                return ARMITO_IR_SEMANTIC_ERROR;
            break;

        case ARMITO_IR_OP_CMP_ZERO:
            if (op->input_count != 1u ||
                (op->result == 0u && op->flag_mask == 0u))
                return ARMITO_IR_SEMANTIC_ERROR;
            break;

        case ARMITO_IR_OP_SELECT:
            if (op->input_count != 3u || op->result == 0u ||
                context->values[op->inputs[1] - 1u].type_id != op->result_type ||
                context->values[op->inputs[2] - 1u].type_id != op->result_type)
                return ARMITO_IR_SEMANTIC_ERROR;
            break;

        case ARMITO_IR_OP_LOAD:
            if (op->input_count < 1u || op->result == 0u)
                return ARMITO_IR_SEMANTIC_ERROR;
            break;

        case ARMITO_IR_OP_STORE:
            if (op->input_count < 2u || op->result != 0u)
                return ARMITO_IR_SEMANTIC_ERROR;
            break;

        case ARMITO_IR_OP_BRANCH:
        case ARMITO_IR_OP_BRANCH_CONDITIONAL:
        case ARMITO_IR_OP_BRANCH_INDIRECT:
        case ARMITO_IR_OP_RETURN:
        case ARMITO_IR_OP_TRAP:
        case ARMITO_IR_OP_BARRIER:
            if (op->result != 0u)
                return ARMITO_IR_SEMANTIC_ERROR;
            break;

        case ARMITO_IR_OP_EXTRACT:
        case ARMITO_IR_OP_INSERT:
            if (op->input_count < 1u || op->result == 0u)
                return ARMITO_IR_SEMANTIC_ERROR;
            break;

        default:
            break;
        }
    }

    return ARMITO_IR_SUCCESS;
}

ArmitoIRStatus ArmitoIRContextFinalize(
    ArmitoIRContext *context
)
{
    ArmitoIRStatus status = ArmitoIRContextCheck(context);

    if (status != ARMITO_IR_SUCCESS)
        return status;

    if (context->state != ARMITO_IR_READY &&
        context->state != ARMITO_IR_EMITTING)
        return ARMITO_IR_INVALID_STATE;

    status = ArmitoIRContextValidate(context);

    if (status != ARMITO_IR_SUCCESS) {
        context->state = ARMITO_IR_FAILED;
        return status;
    }

    context->state = ARMITO_IR_FINALIZED;

    return ARMITO_IR_SUCCESS;
}

ArmitoIRState ArmitoIRContextGetState(
    const ArmitoIRContext *context
)
{
    if (ArmitoIRContextCheck(context) != ARMITO_IR_SUCCESS)
        return ARMITO_IR_UNINITIALIZED;

    return context->state;
}

ArmitoIRStatus ArmitoIRContextValidateForExecution(
    const ArmitoIRContext *context)
{
    ArmitoIRStatus status = ArmitoIRContextValidate(context);

    if (status != ARMITO_IR_SUCCESS)
        return status;

    if (context->state != ARMITO_IR_FINALIZED)
        return ARMITO_IR_INVALID_STATE;

    if (context->operation_count == 0u ||
        context->block_count == 0u)
        return ARMITO_IR_INVALID_STATE;

    uint32_t cursor = 0;

    for (uint32_t i = 0; i < context->block_count; i++) {
        const ArmitoIRBlock *block = &context->blocks[i];

        if (block->first_operation != cursor ||
            block->operation_count == 0u)
            return ARMITO_IR_SEMANTIC_ERROR;

        for (uint32_t j = 0; j < block->operation_count; j++) {
            const ArmitoIROperation *op =
                &context->operations[cursor + j];

            unsigned terminal = 0;

            if (op->kind == ARMITO_IR_OP_UNSUPPORTED)
                return ARMITO_IR_NOT_SUPPORTED;

            if (op->source_length != 0u &&
                op->source_offset >
                    UINT32_MAX - op->source_length)
                return ARMITO_IR_SEMANTIC_ERROR;

            if (op->has_effect_register > 1u)
                return ARMITO_IR_SEMANTIC_ERROR;

            switch (op->kind) {
            case ARMITO_IR_OP_BRANCH:
                if (op->target == 0u ||
                    op->target > context->block_count ||
                    op->target_false != 0u ||
                    op->input_count != 0u)
                    return ARMITO_IR_SEMANTIC_ERROR;

                terminal = 1;
                break;

            case ARMITO_IR_OP_BRANCH_CONDITIONAL:
                if (op->target == 0u ||
                    op->target_false == 0u ||
                    op->target > context->block_count ||
                    op->target_false > context->block_count ||
                    op->input_count != 1u)
                    return ARMITO_IR_SEMANTIC_ERROR;

                terminal = 1;
                break;

            case ARMITO_IR_OP_BRANCH_INDIRECT:
                if (op->input_count != 1u)
                    return ARMITO_IR_SEMANTIC_ERROR;

                terminal = 1;
                break;

            case ARMITO_IR_OP_RETURN:
            case ARMITO_IR_OP_TRAP:
            case ARMITO_IR_OP_PAC_BRANCH_AUTHENTICATED:
            case ARMITO_IR_OP_PAC_RETURN_AUTHENTICATED:
            case ARMITO_IR_OP_PAC_AUTHENTICATION_FAILURE:
                terminal = 1;
                break;

            default:
                break;
            }

            if (terminal && j + 1u != block->operation_count)
                return ARMITO_IR_SEMANTIC_ERROR;
        }

        cursor += block->operation_count;
    }

    if (cursor != context->operation_count)
        return ARMITO_IR_SEMANTIC_ERROR;

    for (uint32_t i = 0; i < context->register_count; i++) {
        const ArmitoIRCPURegister *reg =
            &context->registers[i];

        const ArmitoIRValue *value =
            &context->values[reg->value - 1u];

        const ArmitoIRType *type =
            &context->types[value->type_id - 1u];

        uint64_t bits =
            (uint64_t)type->bit_width * type->lane_count;

        if (bits != reg->bit_width)
            return ARMITO_IR_SEMANTIC_ERROR;
    }

    return ARMITO_IR_SUCCESS;
}
