#include "Includes/IRContext.h"

static void ArmitoIRContextClear(
    ArmitoIRContext *context
)
{
    unsigned char *bytes = (unsigned char *)context;
    size_t i;

    for (i = 0; i < sizeof(*context); i++)
        bytes[i] = 0;
}

ArmitoIRStatus ArmitoIRContextInitialize(
    ArmitoIRContext *context
)
{
    if (context == NULL)
        return ARMITO_IR_INVALID_ARGUMENT;

    ArmitoIRContextClear(context);

    context->signature = ARMITO_IR_CONTEXT_SIGNATURE;
    context->version = ARMITO_IR_CONTEXT_VERSION;
    context->state = ARMITO_IR_READY;
    context->open_block_index = ARMITO_IR_INDEX_INVALID;

    return ARMITO_IR_SUCCESS;
}

ArmitoIRStatus ArmitoIRContextCheck(
    const ArmitoIRContext *context
)
{
    if (context == NULL)
        return ARMITO_IR_INVALID_ARGUMENT;

    if (context->signature != ARMITO_IR_CONTEXT_SIGNATURE ||
        context->version != ARMITO_IR_CONTEXT_VERSION)
        return ARMITO_IR_INVALID_STATE;

    if ((uint32_t)context->state < ARMITO_IR_READY ||
        (uint32_t)context->state > ARMITO_IR_FAILED)
        return ARMITO_IR_INVALID_STATE;

    if (context->type_count > ARMITO_IR_MAX_TYPES ||
        context->value_count > ARMITO_IR_MAX_VALUES ||
        context->operation_count > ARMITO_IR_MAX_OPERATIONS ||
        context->block_count > ARMITO_IR_MAX_BLOCKS ||
        context->register_count > ARMITO_IR_MAX_CPU_REGISTERS)
        return ARMITO_IR_OUT_OF_RANGE;

    if (context->open_block_index != ARMITO_IR_INDEX_INVALID &&
        context->open_block_index >= context->block_count)
        return ARMITO_IR_INVALID_STATE;

    return ARMITO_IR_SUCCESS;
}

ArmitoIRStatus ArmitoIRContextReset(
    ArmitoIRContext *context
)
{
    ArmitoIRStatus status;

    status = ArmitoIRContextCheck(context);

    if (status != ARMITO_IR_SUCCESS)
        return status;

    return ArmitoIRContextInitialize(context);
}

size_t ArmitoIRContextSize(void)
{
    return sizeof(ArmitoIRContext);
}


ArmitoIRStatus ArmitoIRContextResetDependencies(
    ArmitoIRContext *context,
    ArmitoIRResetScope scope)
{
    ArmitoIRStatus status = ArmitoIRContextCheck(context);

    if (status != ARMITO_IR_SUCCESS)
        return status;

    if (context->state != ARMITO_IR_READY &&
        context->state != ARMITO_IR_EMITTING)
        return ARMITO_IR_INVALID_STATE;

    if ((unsigned)scope > ARMITO_IR_RESET_REGISTERS)
        return ARMITO_IR_INVALID_ARGUMENT;

    if (scope == ARMITO_IR_RESET_TYPES)
        return ArmitoIRContextReset(context);

    if (scope == ARMITO_IR_RESET_VALUES ||
        scope == ARMITO_IR_RESET_OPERATIONS ||
        scope == ARMITO_IR_RESET_BLOCKS) {
        ArmitoIRContextBlocksReset(context);
        ArmitoIRContextOperationsReset(context);
        context->state = ARMITO_IR_READY;
    }

    if (scope == ARMITO_IR_RESET_VALUES ||
        scope == ARMITO_IR_RESET_REGISTERS)
        ArmitoIRContextCPUStateReset(context);

    if (scope == ARMITO_IR_RESET_VALUES)
        ArmitoIRContextValuesReset(context);

    return ARMITO_IR_SUCCESS;
}
