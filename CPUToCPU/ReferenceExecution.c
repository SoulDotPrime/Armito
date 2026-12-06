#include "Includes/ReferenceExecution.h"

typedef struct {
    uint64_t value[ARMITO_IR_MAX_VALUES + 1u];
    uint8_t defined[ARMITO_IR_MAX_VALUES + 1u];
    uint8_t dirty[ARMITO_IR_MAX_VALUES + 1u];
} ReferenceFrame;

static void Clear(void *memory, size_t size)
{
    unsigned char *p = memory;
    while (size--)
        *p++ = 0;
}

static void Copy(void *destination, const void *source, size_t size)
{
    unsigned char *d = destination;
    const unsigned char *s = source;
    while (size--)
        *d++ = *s++;
}

static uint64_t Mask(unsigned width)
{
    return width == 64u
        ? UINT64_MAX
        : (UINT64_C(1) << width) - 1u;
}

static uint64_t Sign(unsigned width)
{
    return UINT64_C(1) << (width - 1u);
}

static unsigned Width(
    const ArmitoIRContext *ir,
    ArmitoIRValueID id)
{
    if (!id || id > ir->value_count)
        return 0;

    ArmitoIRTypeID tid = ir->values[id - 1u].type_id;

    if (!tid || tid > ir->type_count)
        return 0;

    const ArmitoIRType *t = &ir->types[tid - 1u];

    if (t->type_class != ARMITO_IR_CLASS_INT ||
        t->lane_count != 1u ||
        t->is_pointer)
        return 0;

    switch (t->bit_width) {
        case 8:
        case 16:
        case 32:
        case 64:
            return t->bit_width;
        default:
            return 0;
    }
}

static uint64_t SignedDivide(
    uint64_t a, uint64_t b, unsigned width,
    unsigned remainder)
{
    uint64_t mask = Mask(width);
    uint64_t sign = Sign(width);

    if (!b)
        return remainder ? a : 0;

    unsigned negative_a = (a & sign) != 0;
    unsigned negative_b = (b & sign) != 0;

    uint64_t ma = negative_a ? (-a & mask) : a;
    uint64_t mb = negative_b ? (-b & mask) : b;

    uint64_t r = remainder ? ma % mb : ma / mb;

    unsigned negative = remainder
        ? negative_a
        : negative_a ^ negative_b;

    return negative ? (-r & mask) : r;
}

static uint8_t FlagMask(uint8_t mask)
{
    uint8_t result = 0;

    if (mask & ARMITO_IR_FLAG_N)
        result |= AARCH64_NZCV_N;
    if (mask & ARMITO_IR_FLAG_Z)
        result |= AARCH64_NZCV_Z;
    if (mask & ARMITO_IR_FLAG_C)
        result |= AARCH64_NZCV_C;
    if (mask & ARMITO_IR_FLAG_V)
        result |= AARCH64_NZCV_V;

    return result;
}

static uint8_t NZ(uint64_t value, unsigned width)
{
    uint8_t flags = 0;

    if (value & Sign(width))
        flags |= AARCH64_NZCV_N;

    if (!value)
        flags |= AARCH64_NZCV_Z;

    return flags;
}

static ArmitoReferenceStatus LoadFrame(
    const ArmitoIRContext *ir,
    const AARCH64CPUState *cpu,
    ReferenceFrame *frame)
{
    for (uint32_t i = 0; i < ir->value_count; ++i) {
        const ArmitoIRValue *v = &ir->values[i];
        unsigned width = Width(ir, v->id);

        if (v->kind == ARMITO_IR_VALUE_IMMEDIATE && width) {
            frame->value[v->id] = v->immediate & Mask(width);
            frame->defined[v->id] = 1;
        }
    }

    for (uint32_t i = 0; i < ir->register_count; ++i) {
        const ArmitoIRCPURegister *r = &ir->registers[i];
        unsigned width = Width(ir, r->value);
        uint64_t value = 0;

        if (!width || width != r->bit_width ||
            ir->values[r->value - 1u].kind !=
                ARMITO_IR_VALUE_VIRTUAL_REGISTER ||
            frame->defined[r->value])
            return ARMITO_REF_UNSUPPORTED;

        switch (r->reg_class) {
            case ARMITO_IR_REG_GPR:
                if (r->index >= 31u ||
                    (width != 32u && width != 64u))
                    return ARMITO_REF_UNSUPPORTED;

                if (AARCH64CPUStateReadGPR(
                        cpu, r->index, (uint8_t)width,
                        AARCH64_GPR31_IS_ZERO, &value)
                    != AARCH64_CPU_STATE_SUCCESS)
                    return ARMITO_REF_INVALID_STATE;
                break;

            case ARMITO_IR_REG_STACK_POINTER:
                if (r->index != 31u ||
                    (width != 32u && width != 64u))
                    return ARMITO_REF_UNSUPPORTED;

                if (AARCH64CPUStateReadGPR(
                        cpu, 31u, (uint8_t)width,
                        AARCH64_GPR31_IS_SP, &value)
                    != AARCH64_CPU_STATE_SUCCESS)
                    return ARMITO_REF_INVALID_STATE;
                break;

            default:
                return ARMITO_REF_UNSUPPORTED;
        }

        frame->value[r->value] = value;
        frame->defined[r->value] = 1;
    }

    return ARMITO_REF_SUCCESS;
}

static ArmitoReferenceStatus StoreFrame(
    const ArmitoIRContext *ir,
    AARCH64CPUState *cpu,
    const ReferenceFrame *frame)
{
    for (uint32_t i = 0; i < ir->register_count; ++i) {
        const ArmitoIRCPURegister *r = &ir->registers[i];

        if (!frame->dirty[r->value])
            continue;

        if (AARCH64CPUStateWriteGPR(
                cpu, r->index, (uint8_t)r->bit_width,
                r->reg_class == ARMITO_IR_REG_STACK_POINTER
                    ? AARCH64_GPR31_IS_SP
                    : AARCH64_GPR31_IS_ZERO,
                frame->value[r->value])
            != AARCH64_CPU_STATE_SUCCESS)
            return ARMITO_REF_INVALID_STATE;
    }

    return ARMITO_REF_SUCCESS;
}


/*
 * Controlled UIR control flow.
 *
 * Direct branch targets identify UIR blocks.
 * Indirect branches and returns require explicit
 * 64-bit target operands.
 *
 * Only the selected block is executed. The caller
 * dispatches the next block using the resulting PC.
 */

static ArmitoReferenceStatus ExecuteMemory(
    const ArmitoIRContext *ir,
    const ArmitoIROperation *op,
    ReferenceFrame *frame,
    ArmitoReferenceMemory *memory,
    uint8_t terminal)
{
    if (!memory || op->flag_mask || op->has_effect_register)
        return ARMITO_REF_UNSUPPORTED;

    if (op->kind == ARMITO_IR_OP_LOAD) {
        if (op->input_count != 1)
            return ARMITO_REF_UNSUPPORTED;

        ArmitoIRValueID address = op->inputs[0];

        unsigned width = Width(ir, op->result);

        if (!width || Width(ir, address) != 64 ||
            ir->values[op->result - 1u].kind !=
                ARMITO_IR_VALUE_VIRTUAL_REGISTER)
            return ARMITO_REF_UNSUPPORTED;

        if (!frame->defined[address])
            return ARMITO_REF_UNDEFINED_VALUE;

        uint64_t value = 0;

        if (ArmitoReferenceMemoryRead(
                memory, frame->value[address],
                width / 8u, &value)
            != ARMITO_REFMEM_OK)
            return ARMITO_REF_MEMORY_FAULT;

        frame->value[op->result] = value & Mask(width);
        frame->defined[op->result] = 1;
        frame->dirty[op->result] = 1;

        return ARMITO_REF_SUCCESS;
    }

    /*
     * STORE is deferred until register-state validation
     * has succeeded. Only terminal stores are supported.
     */
    if (op->kind == ARMITO_IR_OP_STORE) {
        if (!terminal || op->input_count != 2)
            return ARMITO_REF_UNSUPPORTED;

        ArmitoIRValueID address = op->inputs[0];
        ArmitoIRValueID value = op->inputs[1];

        unsigned width = Width(ir, value);

        if (!width || Width(ir, address) != 64)
            return ARMITO_REF_UNSUPPORTED;

        if (!frame->defined[address] ||
            !frame->defined[value])
            return ARMITO_REF_UNDEFINED_VALUE;

        return ARMITO_REF_SUCCESS;
    }

    return ARMITO_REF_UNSUPPORTED;
}

static ArmitoReferenceStatus ExecuteControlFlow(
    const ArmitoIRContext *ir,
    const ArmitoIROperation *op,
    const ReferenceFrame *frame,
    AARCH64CPUState *cpu,
    uint8_t *handled)
{
    uint64_t target = 0;
    ArmitoIRLabelID label = 0;

    *handled = 1;

    if (op->flag_mask || op->has_effect_register)
        return ARMITO_REF_UNSUPPORTED;

    switch (op->kind) {
        case ARMITO_IR_OP_BRANCH:
            if (op->input_count != 0)
                return ARMITO_REF_INVALID_IR;

            label = op->target;
            break;

        case ARMITO_IR_OP_BRANCH_CONDITIONAL: {
            if (op->input_count != 1)
                return ARMITO_REF_INVALID_IR;

            ArmitoIRValueID condition = op->inputs[0];

            if (!Width(ir, condition))
                return ARMITO_REF_UNSUPPORTED;

            if (!frame->defined[condition])
                return ARMITO_REF_UNDEFINED_VALUE;

            label = frame->value[condition]
                ? op->target
                : op->target_false;
            break;
        }

        case ARMITO_IR_OP_BRANCH_INDIRECT:
        case ARMITO_IR_OP_RETURN: {
            if (op->input_count != 1)
                return ARMITO_REF_UNSUPPORTED;

            ArmitoIRValueID address = op->inputs[0];

            if (Width(ir, address) != 64)
                return ARMITO_REF_UNSUPPORTED;

            if (!frame->defined[address])
                return ARMITO_REF_UNDEFINED_VALUE;

            target = frame->value[address];
            break;
        }

        default:
            *handled = 0;
            return ARMITO_REF_SUCCESS;
    }

    if (op->kind == ARMITO_IR_OP_BRANCH ||
        op->kind == ARMITO_IR_OP_BRANCH_CONDITIONAL) {

        if (!label || label > ir->block_count)
            return ARMITO_REF_INVALID_IR;

        target = ir->blocks[label - 1u].guest_address;
    }

    if (target & UINT64_C(3))
        return ARMITO_REF_INVALID_STATE;

    cpu->pc = target;

    return ARMITO_REF_SUCCESS;
}


static ArmitoReferenceStatus ExecutePointerAuth(
    const ArmitoIRContext *ir,
    const ArmitoIROperation *op,
    ReferenceFrame *frame,
    AARCH64CPUState *cpu)
{
    AARCH64PointerAuthProvider provider = {0};
    AARCH64PointerAuthContext context = {0};
    AARCH64PointerAuthStatus status;
    uint64_t output = 0;

    if (op->flag_mask ||
        op->pointer_auth_key > ARMITO_IR_PAC_KEY_DB)
        return ARMITO_REF_UNSUPPORTED;

    /*
     * Address diversity requires an explicit storage-address
     * contract. Do not invent one from the instruction PC.
     */
    if (op->pointer_auth_flags &
        (ARMITO_IR_PAC_FLAG_ADDRESS_DIVERSITY |
         ARMITO_IR_PAC_FLAG_WRITES_LINK_REGISTER))
        return ARMITO_REF_UNSUPPORTED;

    if (op->kind != ARMITO_IR_OP_PAC_SIGN &&
        op->kind != ARMITO_IR_OP_PAC_AUTHENTICATE &&
        op->kind != ARMITO_IR_OP_PAC_STRIP)
        return ARMITO_REF_UNSUPPORTED;

    unsigned expected =
        op->kind == ARMITO_IR_OP_PAC_STRIP ? 1u : 2u;

    if (op->input_count != expected ||
        Width(ir, op->result) != 64u ||
        ir->values[op->result - 1u].kind !=
            ARMITO_IR_VALUE_VIRTUAL_REGISTER)
        return ARMITO_REF_UNSUPPORTED;

    for (unsigned i = 0; i < expected; ++i) {
        if (Width(ir, op->inputs[i]) != 64u)
            return ARMITO_REF_UNSUPPORTED;
        if (!frame->defined[op->inputs[i]])
            return ARMITO_REF_UNDEFINED_VALUE;
    }

    /*
     * Effect registers must agree with the result mapping.
     * Reject ambiguous or conflicting register effects.
     */
    if (op->has_effect_register) {
        unsigned found = 0;

        for (uint32_t i = 0; i < ir->register_count; ++i) {
            const ArmitoIRCPURegister *r = &ir->registers[i];

            if (r->value == op->result &&
                r->reg_class == op->effect_register_class &&
                r->index == op->effect_register_index &&
                r->bit_width == 64u)
                found = 1;
        }

        if (!found)
            return ARMITO_REF_UNSUPPORTED;
    }

    uint64_t pointer = frame->value[op->inputs[0]];

    if (expected == 2u) {
        context.modifier = frame->value[op->inputs[1]];

        unsigned sp = !!(op->pointer_auth_flags &
            ARMITO_IR_PAC_FLAG_MODIFIER_IS_SP);

        unsigned zero = !!(op->pointer_auth_flags &
            ARMITO_IR_PAC_FLAG_MODIFIER_IS_ZERO);

        if (sp && zero)
            return ARMITO_REF_INVALID_IR;

        if (sp && context.modifier != cpu->sp)
            return ARMITO_REF_INVALID_STATE;

        if (zero && context.modifier != 0)
            return ARMITO_REF_INVALID_IR;
    }

    context.discriminator = op->pointer_auth_discriminator;

    if (op->kind == ARMITO_IR_OP_PAC_STRIP) {
        status = AARCH64PointerAuthStrip(
            cpu, pointer, &output);
    } else {
        if (AARCH64PointerAuthProviderInitSoftware(&provider)
                != AARCH64_POINTER_AUTH_SUCCESS)
            return ARMITO_REF_UNSUPPORTED;

        AARCH64PointerAuthKeyID key =
            (AARCH64PointerAuthKeyID)op->pointer_auth_key;

        if (op->kind == ARMITO_IR_OP_PAC_SIGN)
            status = AARCH64PointerAuthSign(
                cpu, &provider, key, pointer,
                &context, &output);
        else
            status = AARCH64PointerAuthAuthenticate(
                cpu, &provider, key, pointer,
                &context, &output);
    }

    if (status != AARCH64_POINTER_AUTH_SUCCESS)
        return ARMITO_REF_AUTHENTICATION_FAULT;

    frame->value[op->result] = output;
    frame->defined[op->result] = 1;
    frame->dirty[op->result] = 1;

    return ARMITO_REF_SUCCESS;
}

static ArmitoReferenceStatus ExecuteOperation(
    const ArmitoIRContext *ir,
    const ArmitoIROperation *op,
    ReferenceFrame *frame,
    AARCH64CPUState *cpu)
{
    uint64_t input[ARMITO_IR_MAX_INPUTS] = {0};
    unsigned widths[ARMITO_IR_MAX_INPUTS] = {0};
    uint64_t result = 0;
    uint8_t flags = 0;
    unsigned flag_operation = 0;

    if (op->has_effect_register)
        return ARMITO_REF_UNSUPPORTED;

    for (unsigned i = 0; i < op->input_count; ++i) {
        ArmitoIRValueID id = op->inputs[i];

        widths[i] = Width(ir, id);

        if (!widths[i])
            return ARMITO_REF_UNSUPPORTED;

        if (!frame->defined[id])
            return ARMITO_REF_UNDEFINED_VALUE;

        input[i] = frame->value[id] & Mask(widths[i]);
    }

    if (op->kind == ARMITO_IR_OP_NOP)
        return op->flag_mask
            ? ARMITO_REF_UNSUPPORTED
            : ARMITO_REF_SUCCESS;

    unsigned width = Width(ir, op->result);

    if (!width ||
        ir->values[op->result - 1u].kind !=
            ARMITO_IR_VALUE_VIRTUAL_REGISTER)
        return ARMITO_REF_UNSUPPORTED;

    uint64_t a = input[0];
    uint64_t b = input[1];
    uint64_t mask = Mask(width);
    uint64_t sign = Sign(width);
    unsigned shift = (unsigned)(b & (width - 1u));

    switch (op->kind) {
        case ARMITO_IR_OP_MOVE:
            result = a;
            break;

        case ARMITO_IR_OP_ADD:
            result = (a + b) & mask;
            flags = NZ(result, width);

            if (result < a)
                flags |= AARCH64_NZCV_C;

            if ((~(a ^ b) & (a ^ result) & sign) != 0)
                flags |= AARCH64_NZCV_V;

            flag_operation = 1;
            break;

        case ARMITO_IR_OP_SUB:
            result = (a - b) & mask;
            flags = NZ(result, width);

            if (a >= b)
                flags |= AARCH64_NZCV_C;

            if (((a ^ b) & (a ^ result) & sign) != 0)
                flags |= AARCH64_NZCV_V;

            flag_operation = 1;
            break;

        case ARMITO_IR_OP_MUL:
            result = a * b;
            break;

        case ARMITO_IR_OP_NEG:
            result = -a;
            break;

        case ARMITO_IR_OP_DIV_UNSIGNED:
            result = b ? a / b : 0;
            break;

        case ARMITO_IR_OP_DIV_SIGNED:
            result = SignedDivide(a, b, width, 0);
            break;

        case ARMITO_IR_OP_REM_UNSIGNED:
            result = b ? a % b : a;
            break;

        case ARMITO_IR_OP_REM_SIGNED:
            result = SignedDivide(a, b, width, 1);
            break;

        case ARMITO_IR_OP_AND:
            result = a & b;
            flags = NZ(result & mask, width);
            flag_operation = 1;
            break;

        case ARMITO_IR_OP_OR:
            result = a | b;
            break;

        case ARMITO_IR_OP_XOR:
            result = a ^ b;
            break;

        case ARMITO_IR_OP_NOT:
            result = ~a;
            break;

        case ARMITO_IR_OP_SHL:
            result = a << shift;
            break;

        case ARMITO_IR_OP_LSR:
            result = a >> shift;
            break;

        case ARMITO_IR_OP_ASR:
            result = a >> shift;

            if (shift && (a & sign))
                result |= mask ^ (mask >> shift);
            break;

        case ARMITO_IR_OP_ROR:
            result = shift
                ? (a >> shift) | (a << (width - shift))
                : a;
            break;

        case ARMITO_IR_OP_ROL:
            result = shift
                ? (a << shift) | (a >> (width - shift))
                : a;
            break;

        case ARMITO_IR_OP_EXTEND_UNSIGNED:
        case ARMITO_IR_OP_TRUNCATE:
        case ARMITO_IR_OP_BITCAST:
            result = a;
            break;

        case ARMITO_IR_OP_EXTEND_SIGNED:
            result = a;

            if (a & Sign(widths[0]))
                result |= ~Mask(widths[0]);
            break;

        case ARMITO_IR_OP_SELECT:
            result = a ? input[1] : input[2];
            break;

        case ARMITO_IR_OP_CMP_EQ:
            result = a == b;
            break;

        case ARMITO_IR_OP_CMP_NE:
            result = a != b;
            break;

        case ARMITO_IR_OP_CMP_ZERO:
            result = a == 0;
            break;

        case ARMITO_IR_OP_CMP_LT_UNSIGNED:
            result = a < b;
            break;

        case ARMITO_IR_OP_CMP_LE_UNSIGNED:
            result = a <= b;
            break;

        case ARMITO_IR_OP_CMP_GT_UNSIGNED:
            result = a > b;
            break;

        case ARMITO_IR_OP_CMP_GE_UNSIGNED:
            result = a >= b;
            break;

        case ARMITO_IR_OP_CMP_LT_SIGNED:
            result = (a ^ Sign(widths[0])) <
                     (b ^ Sign(widths[0]));
            break;

        case ARMITO_IR_OP_CMP_LE_SIGNED:
            result = (a ^ Sign(widths[0])) <=
                     (b ^ Sign(widths[0]));
            break;

        case ARMITO_IR_OP_CMP_GT_SIGNED:
            result = (a ^ Sign(widths[0])) >
                     (b ^ Sign(widths[0]));
            break;

        case ARMITO_IR_OP_CMP_GE_SIGNED:
            result = (a ^ Sign(widths[0])) >=
                     (b ^ Sign(widths[0]));
            break;

        default:
            return ARMITO_REF_UNSUPPORTED;
    }

    if (op->flag_mask) {
        if (!flag_operation)
            return ARMITO_REF_UNSUPPORTED;

        uint8_t selected = FlagMask(op->flag_mask);

        cpu->nzcv = (uint8_t)(
            (cpu->nzcv & ~selected) |
            (flags & selected)
        );
    }

    frame->value[op->result] = result & mask;
    frame->defined[op->result] = 1;
    frame->dirty[op->result] = 1;

    return ARMITO_REF_SUCCESS;
}

ArmitoReferenceStatus ArmitoReferenceExecuteExtended(
    const ArmitoIRContext *ir,
    ArmitoIRLabelID block_id,
    AARCH64CPUState *cpu,
    const ArmitoReferenceOptions *options,
    ArmitoReferenceResult *result)
{
    if (!result)
        return ARMITO_REF_INVALID_ARGUMENT;

    Clear(result, sizeof(*result));

    if (!ir || !cpu || !block_id) {
        result->status = ARMITO_REF_INVALID_ARGUMENT;
        return result->status;
    }

    result->initial_pc = cpu->pc;
    result->final_pc = cpu->pc;

    if (ArmitoIRContextValidateForExecution(ir)
            != ARMITO_IR_SUCCESS ||
        block_id > ir->block_count) {
        result->status = ARMITO_REF_INVALID_IR;
        return result->status;
    }

    const ArmitoIRBlock *block = &ir->blocks[block_id - 1u];

    if (cpu->exception.pending ||
        cpu->pc != block->guest_address ||
        (cpu->pc & 3u)) {
        result->status = ARMITO_REF_INVALID_STATE;
        return result->status;
    }

    uint64_t next_pc = cpu->pc;
    uint8_t explicit_pc = 0;

    const ArmitoIROperation *pending_store = NULL;

    if (options && options->instruction_bytes) {
        uint32_t bytes = options->instruction_bytes;

        if ((bytes & 3u) ||
            cpu->pc > UINT64_MAX - bytes) {
            result->status = ARMITO_REF_INVALID_STATE;
            return result->status;
        }

        next_pc = cpu->pc + bytes;
    }

    ReferenceFrame frame;
    AARCH64CPUState shadow;

    Clear(&frame, sizeof(frame));
    Copy(&shadow, cpu, sizeof(shadow));

    result->status = LoadFrame(ir, &shadow, &frame);

    if (result->status != ARMITO_REF_SUCCESS)
        return result->status;

    for (uint32_t i = 0; i < block->operation_count; ++i) {
        const ArmitoIROperation *op =
            &ir->operations[block->first_operation + i];

        switch (op->kind) {
            case ARMITO_IR_OP_PAC_SIGN:
            case ARMITO_IR_OP_PAC_AUTHENTICATE:
            case ARMITO_IR_OP_PAC_STRIP:
                result->status = ExecutePointerAuth(
                    ir, op, &frame, &shadow);
                break;

            case ARMITO_IR_OP_LOAD:
            case ARMITO_IR_OP_STORE:
                result->status = ExecuteMemory(
                    ir, op, &frame,
                    options ? options->memory : NULL,
                    i + 1u == block->operation_count
                );

                if (result->status == ARMITO_REF_SUCCESS &&
                    op->kind == ARMITO_IR_OP_STORE)
                    pending_store = op;

                break;

            case ARMITO_IR_OP_CALL:
                result->status = ARMITO_REF_UNSUPPORTED;

                if (options &&
                    options->instruction_bytes &&
                    i + 1u == block->operation_count &&
                    op->input_count == 0 &&
                    op->result == 0 &&
                    op->result_type == 0 &&
                    op->target_false == 0 &&
                    op->flag_mask == 0 &&
                    !op->has_effect_register &&
                    op->target &&
                    op->target <= ir->block_count) {

                    uint64_t target =
                        ir->blocks[op->target - 1u].guest_address;

                    if (target & 3u) {
                        result->status = ARMITO_REF_INVALID_STATE;
                    } else {
                        shadow.pc = target;
                        explicit_pc = 2;
                        result->status = ARMITO_REF_SUCCESS;
                    }
                }

                break;

            case ARMITO_IR_OP_BRANCH:
            case ARMITO_IR_OP_BRANCH_CONDITIONAL:
            case ARMITO_IR_OP_BRANCH_INDIRECT:
            case ARMITO_IR_OP_RETURN: {
                uint8_t handled = 0;

                result->status = ExecuteControlFlow(
                    ir, op, &frame, &shadow, &handled
                );

                if (!handled)
                    result->status = ARMITO_REF_UNSUPPORTED;

                if (result->status == ARMITO_REF_SUCCESS)
                    explicit_pc = 1;

                if (i + 1u != block->operation_count)
                    result->status = ARMITO_REF_INVALID_IR;

                break;
            }

            default:
                result->status = ExecuteOperation(
                    ir, op, &frame, &shadow
                );
                break;
        }

        if (result->status != ARMITO_REF_SUCCESS) {
            result->failed_operation = op->id;
            return result->status;
        }

        result->completed_operations++;
    }

    result->status = StoreFrame(ir, &shadow, &frame);

    if (result->status != ARMITO_REF_SUCCESS)
        return result->status;

    /*
     * PC advancement uses the explicit instruction-byte contract.
     * Automatic decoder/source mapping remains pending.
     */
    if (!explicit_pc)
        shadow.pc = next_pc;

    if (explicit_pc == 2)
        shadow.x[30] = next_pc;

    if (pending_store) {
        ArmitoIRValueID address = pending_store->inputs[0];
        ArmitoIRValueID value = pending_store->inputs[1];

        unsigned width = Width(ir, value);

        if (ArmitoReferenceMemoryWrite(
                options->memory,
                frame.value[address],
                width / 8u,
                frame.value[value])
            != ARMITO_REFMEM_OK) {

            result->status = ARMITO_REF_MEMORY_FAULT;
            result->failed_operation = pending_store->id;
            result->completed_operations--;
            return result->status;
        }
    }

    Copy(cpu, &shadow, sizeof(*cpu));

    result->committed = 1;
    result->final_pc = cpu->pc;

    return ARMITO_REF_SUCCESS;
}


ArmitoReferenceStatus ArmitoReferenceExecute(
    const ArmitoIRContext *ir,
    ArmitoIRLabelID block_id,
    AARCH64CPUState *cpu,
    ArmitoReferenceResult *result)
{
    return ArmitoReferenceExecuteExtended(
        ir, block_id, cpu, NULL, result
    );
}
