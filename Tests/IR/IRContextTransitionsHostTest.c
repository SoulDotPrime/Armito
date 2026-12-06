#include <stdio.h>
#include <stdlib.h>
#include "IR/Includes/IRContext.h"

static ArmitoIRContext contexts[8];
static unsigned long checks;

#define CHECK(x) do { \
    if (!(x)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); \
        return EXIT_FAILURE; \
    } \
    checks++; \
} while (0)

int main(void)
{
    for (unsigned r = 0; r < 10000; r++) {
        for (unsigned i = 0; i < 8; i++) {
            ArmitoIRContext *c = &contexts[i];
            ArmitoIRTypeID type;
            ArmitoIRValueID a, b, result, inputs[2];
            ArmitoIROperationID op;
            ArmitoIRLabelID block;

            CHECK(ArmitoIRContextInitialize(c) == ARMITO_IR_SUCCESS);
            CHECK(ArmitoIRContextGetState(c) == ARMITO_IR_READY);

            CHECK(ArmitoIRContextTypesRegister(c,
                ARMITO_IR_CLASS_INT, 64, 1, 0, 0,
                "i64", &type) == ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextValuesDeclare(c,
                ARMITO_IR_VALUE_VIRTUAL_REGISTER,
                type, "a", &a) == ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextValuesDeclare(c,
                ARMITO_IR_VALUE_VIRTUAL_REGISTER,
                type, "b", &b) == ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextValuesDeclare(c,
                ARMITO_IR_VALUE_VIRTUAL_REGISTER,
                type, "result", &result) == ARMITO_IR_SUCCESS);

            inputs[0] = a;
            inputs[1] = b;

            CHECK(ArmitoIRContextOperationEmit(c,
                ARMITO_IR_OP_ADD, ARMITO_IR_MAX_TYPES + 1,
                result, inputs, 2, &op) != ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextGetState(c) == ARMITO_IR_READY);
            CHECK(ArmitoIRContextOperationsCount(c) == 0);

            CHECK(ArmitoIRContextBlockBegin(c,
                0x1000 + i * 4, "entry", &block)
                == ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextOperationEmit(c,
                ARMITO_IR_OP_ADD, type, result,
                inputs, 2, &op) == ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextGetState(c) == ARMITO_IR_EMITTING);

            CHECK(ArmitoIRContextOperationEmit(c,
                ARMITO_IR_OP_ADD, ARMITO_IR_MAX_TYPES + 1,
                result, inputs, 2, &op) != ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextGetState(c) == ARMITO_IR_EMITTING);
            CHECK(ArmitoIRContextOperationsCount(c) == 1);
            CHECK(ArmitoIRContextBlockEnd(c) == ARMITO_IR_SUCCESS);
            CHECK(ArmitoIRContextGetState(c) == ARMITO_IR_EMITTING);

            if ((r + i) & 1u) {
                c->operations[0].input_count = 255;
                CHECK(ArmitoIRContextFinalize(c) == ARMITO_IR_SEMANTIC_ERROR);
                CHECK(ArmitoIRContextGetState(c) == ARMITO_IR_FAILED);
            } else {
                CHECK(ArmitoIRContextFinalize(c) == ARMITO_IR_SUCCESS);
                CHECK(ArmitoIRContextGetState(c) == ARMITO_IR_FINALIZED);
            }

            CHECK(ArmitoIRContextOperationEmit(c,
                ARMITO_IR_OP_ADD, type, result,
                inputs, 2, &op) == ARMITO_IR_INVALID_STATE);

            CHECK(ArmitoIRContextReset(c) == ARMITO_IR_SUCCESS);
            CHECK(ArmitoIRContextGetState(c) == ARMITO_IR_READY);
            CHECK(ArmitoIRContextOperationsCount(c) == 0);
            CHECK(ArmitoIRContextTypesCount(c) == 0);
            CHECK(ArmitoIRContextValuesCount(c) == 0);
            CHECK(ArmitoIRContextBlocksCount(c) == 0);
            CHECK(ArmitoIRContextCPUStateCount(c) == 0);
        }
    }

    CHECK(ArmitoIRContextFinalize(&contexts[0]) == ARMITO_IR_SUCCESS);
    CHECK(ArmitoIRContextGetState(&contexts[0]) == ARMITO_IR_FINALIZED);
    CHECK(ArmitoIRContextReset(&contexts[0]) == ARMITO_IR_SUCCESS);

    printf("UIR_READY_TO_EMITTING=PASS\n");
    printf("UIR_EMITTING_TO_FINALIZED=PASS\n");
    printf("UIR_EMITTING_TO_FAILED=PASS\n");
    printf("UIR_FINALIZED_TO_READY=PASS\n");
    printf("UIR_FAILED_TO_READY=PASS\n");
    printf("UIR_READY_TO_FINALIZED=PASS\n");
    printf("UIR_REJECTED_EMISSION_STATE=PASS\n");
    printf("UIR_CONTEXT_TRANSITION_TEST=%lu PASS / 0 FAIL\n", checks);

    return EXIT_SUCCESS;
}
