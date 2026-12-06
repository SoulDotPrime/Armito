#include <stdio.h>
#include <stdlib.h>
#include "IR/Includes/IRContext.h"

static ArmitoIRContext ctx;
static unsigned long checks;

#define C(x) do { \
    if (!(x)) { \
        fprintf(stderr, "FAIL line=%d: %s\n", __LINE__, #x); \
        exit(EXIT_FAILURE); \
    } \
    checks++; \
} while (0)

static void populate(void)
{
    ArmitoIRTypeID t;
    ArmitoIRValueID v[3];
    ArmitoIROperationID op;
    ArmitoIRLabelID block;

    C(ArmitoIRContextInitialize(&ctx) == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextTypesRegister(&ctx,
        ARMITO_IR_CLASS_INT, 64, 1, 0, 0, "i64", &t)
        == ARMITO_IR_SUCCESS);

    for (unsigned i = 0; i < 3; i++)
        C(ArmitoIRContextValuesDeclare(&ctx,
            ARMITO_IR_VALUE_VIRTUAL_REGISTER,
            t, "v", &v[i]) == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextCPUStateMap(&ctx,
        ARMITO_IR_REG_GPR, 0, 64, "x0", v[0])
        == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextBlockBegin(&ctx,
        0x1000, "entry", &block) == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextOperationEmit(&ctx,
        ARMITO_IR_OP_ADD, t, v[2], v, 2, &op)
        == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextOperationEmit(&ctx,
        ARMITO_IR_OP_BRANCH, 0, 0, NULL, 0, &op)
        == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextOperationSetTarget(&ctx,
        op, 2, 0) == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextBlockEnd(&ctx) == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextBlockBegin(&ctx,
        0x1004, "exit", &block) == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextOperationEmit(&ctx,
        ARMITO_IR_OP_RETURN, 0, 0, NULL, 0, &op)
        == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextBlockEnd(&ctx) == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextValidateForExecution(&ctx)
        == ARMITO_IR_INVALID_STATE);

    C(ArmitoIRContextFinalize(&ctx) == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextValidateForExecution(&ctx)
        == ARMITO_IR_SUCCESS);
}

int main(void)
{
    for (unsigned r = 0; r < 128; r++) {
        populate();
        ctx.operations[1].target = 0;

        C(ArmitoIRContextValidateForExecution(&ctx)
            == ARMITO_IR_SEMANTIC_ERROR);

        populate();
        ctx.registers[0].bit_width = 32;

        C(ArmitoIRContextValidateForExecution(&ctx)
            == ARMITO_IR_SEMANTIC_ERROR);

        populate();
        ctx.blocks[1].operation_count = 0;

        C(ArmitoIRContextValidateForExecution(&ctx)
            == ARMITO_IR_SEMANTIC_ERROR);

        populate();
        ctx.operations[0].kind = ARMITO_IR_OP_UNSUPPORTED;

        C(ArmitoIRContextValidateForExecution(&ctx)
            == ARMITO_IR_NOT_SUPPORTED);

        populate();
        ctx.operations[0].source_offset = UINT32_MAX;
        ctx.operations[0].source_length = 4;

        C(ArmitoIRContextValidateForExecution(&ctx)
            == ARMITO_IR_SEMANTIC_ERROR);

        populate();
        ctx.operations[0].has_effect_register = 2;

        C(ArmitoIRContextValidateForExecution(&ctx)
            == ARMITO_IR_SEMANTIC_ERROR);

        populate();
        ctx.operations[0].kind = ARMITO_IR_OP_TRAP;
        ctx.operations[0].result = 0;
        ctx.operations[0].result_type = 0;
        ctx.operations[0].input_count = 0;

        C(ArmitoIRContextValidateForExecution(&ctx)
            == ARMITO_IR_SEMANTIC_ERROR);
    }

    C(ArmitoIRContextInitialize(&ctx) == ARMITO_IR_SUCCESS);
    C(ArmitoIRContextFinalize(&ctx) == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextValidateForExecution(&ctx)
        == ARMITO_IR_INVALID_STATE);

    printf("UIR_BLOCK_COVERAGE=PASS\n");
    printf("UIR_BRANCH_DESTINATION=PASS\n");
    printf("UIR_TERMINATOR_PLACEMENT=PASS\n");
    printf("UIR_REGISTER_WIDTH=PASS\n");
    printf("UIR_METADATA_PROTECTION=PASS\n");
    printf("UIR_UNSUPPORTED_REJECTION=PASS\n");
    printf("UIR_EXECUTION_STRUCTURE_TEST=%lu PASS / 0 FAIL\n", checks);

    return EXIT_SUCCESS;
}
