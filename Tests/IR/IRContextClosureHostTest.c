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

static const struct {
    ArmitoIROperationKind kind;
    unsigned inputs, result, flags, bad_inputs, bad_result;
} cases[] = {
    {ARMITO_IR_OP_DIV_SIGNED, 2, 4, 0, 1, 4},
    {ARMITO_IR_OP_DIV_UNSIGNED, 2, 4, 0, 1, 4},
    {ARMITO_IR_OP_REM_SIGNED, 2, 4, 0, 1, 4},
    {ARMITO_IR_OP_REM_UNSIGNED, 2, 4, 0, 1, 4},
    {ARMITO_IR_OP_SHL, 2, 4, 0, 1, 4},
    {ARMITO_IR_OP_LSR, 2, 4, 0, 1, 4},
    {ARMITO_IR_OP_ASR, 2, 4, 0, 1, 4},
    {ARMITO_IR_OP_ROL, 2, 4, 0, 1, 4},
    {ARMITO_IR_OP_ROR, 2, 4, 0, 1, 4},
    {ARMITO_IR_OP_CMP_EQ, 2, 4, 0, 1, 4},
    {ARMITO_IR_OP_CMP_NE, 2, 4, 0, 1, 4},
    {ARMITO_IR_OP_CMP_LT_SIGNED, 2, 4, 0, 1, 4},
    {ARMITO_IR_OP_CMP_LT_UNSIGNED, 2, 4, 0, 1, 4},
    {ARMITO_IR_OP_CMP_LE_SIGNED, 2, 4, 0, 1, 4},
    {ARMITO_IR_OP_CMP_LE_UNSIGNED, 2, 4, 0, 1, 4},
    {ARMITO_IR_OP_CMP_GT_SIGNED, 2, 4, 0, 1, 4},
    {ARMITO_IR_OP_CMP_GT_UNSIGNED, 2, 4, 0, 1, 4},
    {ARMITO_IR_OP_CMP_GE_SIGNED, 2, 4, 0, 1, 4},
    {ARMITO_IR_OP_CMP_GE_UNSIGNED, 2, 4, 0, 1, 4},
    {ARMITO_IR_OP_CMP_ZERO, 1, 4, 0, 0, 4},
    {ARMITO_IR_OP_CMP_ZERO, 1, 0, ARMITO_IR_FLAG_Z, 0, 0},
    {ARMITO_IR_OP_SELECT, 3, 4, 0, 2, 4},
    {ARMITO_IR_OP_LOAD, 1, 4, 0, 0, 4},
    {ARMITO_IR_OP_STORE, 2, 0, 0, 1, 0},
    {ARMITO_IR_OP_EXTRACT, 1, 4, 0, 0, 4},
    {ARMITO_IR_OP_INSERT, 2, 4, 0, 0, 4},
    {ARMITO_IR_OP_BRANCH, 0, 0, 0, 0, 4},
    {ARMITO_IR_OP_BRANCH_CONDITIONAL, 0, 0, 0, 0, 4},
    {ARMITO_IR_OP_BRANCH_INDIRECT, 0, 0, 0, 0, 4},
    {ARMITO_IR_OP_RETURN, 0, 0, 0, 0, 4},
    {ARMITO_IR_OP_TRAP, 0, 0, 0, 0, 4},
    {ARMITO_IR_OP_BARRIER, 0, 0, 0, 0, 4}
};

int main(void)
{
    for (unsigned r = 0; r < 128; r++) {
        for (unsigned i = 0; i < sizeof(cases)/sizeof(cases[0]); i++) {
            ArmitoIRTypeID t;
            ArmitoIRValueID v, in[3] = {1, 2, 3};
            ArmitoIROperationID op;
            ArmitoIRLabelID block;

            C(ArmitoIRContextInitialize(&ctx) == ARMITO_IR_SUCCESS);

            C(ArmitoIRContextTypesRegister(&ctx,
                ARMITO_IR_CLASS_INT, 64, 1, 0, 0, "i64", &t)
                == ARMITO_IR_SUCCESS);

            for (unsigned j = 0; j < 4; j++)
                C(ArmitoIRContextValuesDeclare(&ctx,
                    ARMITO_IR_VALUE_VIRTUAL_REGISTER, t, "v", &v)
                    == ARMITO_IR_SUCCESS);

            C(ArmitoIRContextBlockBegin(&ctx, 0x1000, "entry", &block)
                == ARMITO_IR_SUCCESS);

            C(ArmitoIRContextOperationEmit(&ctx, cases[i].kind,
                cases[i].result ? t : 0, cases[i].result,
                in, cases[i].inputs, &op) == ARMITO_IR_SUCCESS);

            C(ArmitoIRContextOperationSetFlags(&ctx, op, cases[i].flags)
                == ARMITO_IR_SUCCESS);

            C(ArmitoIRContextBlockEnd(&ctx) == ARMITO_IR_SUCCESS);
            C(ArmitoIRContextValidate(&ctx) == ARMITO_IR_SUCCESS);

            ctx.operations[0].input_count = cases[i].bad_inputs;
            ctx.operations[0].result = cases[i].bad_result;
            ctx.operations[0].result_type = cases[i].bad_result ? t : 0;

            C(ArmitoIRContextValidate(&ctx) == ARMITO_IR_SEMANTIC_ERROR);
            C(ArmitoIRContextFinalize(&ctx) == ARMITO_IR_SEMANTIC_ERROR);
            C(ArmitoIRContextGetState(&ctx) == ARMITO_IR_FAILED);
        }
    }

    printf("UIR_CONTRACT_MATRIX_CASES=%zu\n",
        sizeof(cases)/sizeof(cases[0]));
    printf("UIR_COMPLEMENTARY_CONTRACT_TEST=%lu PASS / 0 FAIL\n", checks);
    return EXIT_SUCCESS;
}
