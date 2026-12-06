#include "Includes/DecoderBinding.h"
#include "Decoder/Includes/Decoder.h"
#include "IR/Includes/IR.h"

#define IMPORT_CHECK(X) do { \
    ArmitoIRStatus status_ = (X); \
    if (status_ != ARMITO_IR_SUCCESS) { \
        context->state = ARMITO_IR_FAILED; \
        return status_; \
    } \
} while (0)

ArmitoIRStatus TRANSMacHOSTImportDecodedIR(
    ArmitoIRContext *context)
{
    if (context == NULL)
        return ARMITO_IR_INVALID_ARGUMENT;

    IMPORT_CHECK(ArmitoIRContextInitialize(context));

    if (ArmitoIRGetState() != ARMITO_IR_FINALIZED)
        return ARMITO_IR_INVALID_STATE;

    context->type_count = ArmitoIRTypesCount();
    context->value_count = ArmitoIRValuesCount();
    context->operation_count = ArmitoIROperationsCount();
    context->block_count = ArmitoIRBlocksCount();
    context->register_count = ArmitoIRCPUStateCount();

    if (context->type_count > ARMITO_IR_MAX_TYPES ||
        context->value_count > ARMITO_IR_MAX_VALUES ||
        context->operation_count > ARMITO_IR_MAX_OPERATIONS ||
        context->block_count > ARMITO_IR_MAX_BLOCKS ||
        context->register_count > ARMITO_IR_MAX_CPU_REGISTERS) {
        context->state = ARMITO_IR_FAILED;
        return ARMITO_IR_OUT_OF_RESOURCES;
    }

    for (uint32_t i = 0; i < context->type_count; ++i)
        IMPORT_CHECK(ArmitoIRTypesGet(
            i + 1, &context->types[i]));

    for (uint32_t i = 0; i < context->value_count; ++i)
        IMPORT_CHECK(ArmitoIRValuesGet(
            i + 1, &context->values[i]));

    for (uint32_t i = 0; i < context->operation_count; ++i)
        IMPORT_CHECK(ArmitoIROperationGet(
            i + 1, &context->operations[i]));

    for (uint32_t i = 0; i < context->block_count; ++i)
        IMPORT_CHECK(ArmitoIRBlockGet(
            i + 1, &context->blocks[i]));

    for (uint32_t i = 0; i < context->register_count; ++i)
        IMPORT_CHECK(ArmitoIRCPUStateGet(
            i, &context->registers[i]));


    /*
     * C4_EXTERNAL_BRANCH_BINDING
     *
     * The legacy decoder represents direct branches using
     * an immediate address. Contextual UIR represents
     * internal direct branches using block labels.
     *
     * External targets use the existing address-based
     * control-transfer operation.
     */

    for (uint32_t i = 0; i < context->operation_count; ++i) {

        ArmitoIROperation *op = &context->operations[i];

        if (op->kind != ARMITO_IR_OP_BRANCH ||
            op->target != 0 ||
            op->target_false != 0 ||
            op->input_count != 1)
            continue;

        ArmitoIRValueID id = op->inputs[0];

        if (id == 0 || id > context->value_count) {
            context->state = ARMITO_IR_FAILED;
            return ARMITO_IR_SEMANTIC_ERROR;
        }

        ArmitoIRValue *value = &context->values[id - 1];

        if (value->kind != ARMITO_IR_VALUE_IMMEDIATE ||
            (value->immediate & 3u) ||
            (op->source_encoding & 0xfc000000u) !=
                0x14000000u) {
            context->state = ARMITO_IR_FAILED;
            return ARMITO_IR_SEMANTIC_ERROR;
        }

        ArmitoIRTypeID address_type = 0;

        for (uint32_t t = 0; t < context->type_count; ++t) {

            const ArmitoIRType *type = &context->types[t];

            if (type->type_class == ARMITO_IR_CLASS_INT &&
                type->bit_width == 64 &&
                type->lane_count == 1 &&
                !type->is_pointer) {

                address_type = type->id;
                break;
            }
        }

        if (!address_type) {
            context->state = ARMITO_IR_FAILED;
            return ARMITO_IR_SEMANTIC_ERROR;
        }

        value->type_id = address_type;

        ArmitoIRLabelID label = 0;

        for (uint32_t b = 0; b < context->block_count; ++b) {

            if (context->blocks[b].guest_address ==
                    value->immediate) {

                label = context->blocks[b].id;
                break;
            }
        }

        if (label) {

            op->target = label;
            op->input_count = 0;
            op->inputs[0] = 0;

        } else {

            op->kind = ARMITO_IR_OP_BRANCH_INDIRECT;
        }
    }

    IMPORT_CHECK(ArmitoIRContextFinalize(context));
    IMPORT_CHECK(ArmitoIRContextValidateForExecution(context));

    return ARMITO_IR_SUCCESS;
}

ArmitoIRStatus TRANSMacHOSTDecodeBuffer(
    const uint8_t *bytes,
    uint64_t size,
    uint64_t guest_address,
    ArmitoIRContext *context)
{
    if (!bytes || !context || !size ||
        (size & 3u) || (guest_address & 3u) ||
        size > ARMITO_IR_MAX_SOURCE_BYTES ||
        guest_address > UINT64_MAX - size)
        return ARMITO_IR_INVALID_ARGUMENT;

    IMPORT_CHECK(ArmitoIRContextInitialize(context));

    ArmitoDecoderConfig config = {
        .isa = ARMITO_ISA_AARCH64,
        .entry_address = guest_address,
        .max_instructions = size / 4,
        .stop_at_branch = 1,
        .record_unsupported = 1
    };

    ArmitoDecoderSummary summary;
    ArmitoIRStatus result = ARMITO_IR_NOT_SUPPORTED;

    if (ArmitoDecoderGetState() != ARMITO_DECODER_UNINITIALIZED)
        return ARMITO_IR_INVALID_STATE;

    if (ArmitoDecoderInitialize(&config) !=
        ARMITO_DECODER_SUCCESS)
        goto Cleanup;

    if (ArmitoDecoderSourceSet(
        bytes, size, guest_address, 1, 1) !=
        ARMITO_DECODER_SUCCESS)
        goto Cleanup;

    if (ArmitoDecoderDecodeBlock(
        guest_address, &summary) !=
        ARMITO_DECODER_SUCCESS)
        goto Cleanup;

    if (summary.instructions_invalid ||
        summary.instructions_unsupported ||
        summary.bytes_consumed != size ||
        summary.instructions_decoded != size / 4)
        goto Cleanup;

    if (ArmitoIRFinalize() != ARMITO_IR_SUCCESS)
        goto Cleanup;

    result = TRANSMacHOSTImportDecodedIR(context);

Cleanup:

    ArmitoDecoderShutdown();

    if (result != ARMITO_IR_SUCCESS)
        context->state = ARMITO_IR_FAILED;

    return result;
}
