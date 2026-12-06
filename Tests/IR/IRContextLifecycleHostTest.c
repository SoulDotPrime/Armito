#include <stdio.h>
#include <stdlib.h>
#include "IR/Includes/IRContext.h"

#define CONTEXTS 8u
#define ROUNDS 10000u

static ArmitoIRContext contexts[CONTEXTS];
static unsigned long passed;

#define CHECK(x) do { \
    if (!(x)) { \
        fprintf(stderr, "FAIL line %d: %s\n", \
                __LINE__, #x); \
        return EXIT_FAILURE; \
    } \
    passed++; \
} while (0)

int main(void)
{
    unsigned int round;
    unsigned int i;

    ArmitoIRTypeID type;
    ArmitoIRValueID a, b, result;
    ArmitoIRValueID inputs[2];
    ArmitoIROperationID operation;
    ArmitoIRLabelID label;

    for (round = 0; round < ROUNDS; round++) {
        for (i = 0; i < CONTEXTS; i++) {
            ArmitoIRContext *c = &contexts[i];

            CHECK(ArmitoIRContextInitialize(c) ==
                  ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextGetState(c) ==
                  ARMITO_IR_READY);

            CHECK(ArmitoIRContextTypesRegister(
                c, ARMITO_IR_CLASS_INT,
                64, 1, 0, 0, "i64", &type
            ) == ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextValuesDeclare(
                c, ARMITO_IR_VALUE_VIRTUAL_REGISTER,
                type, "x0", &a
            ) == ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextValuesDeclare(
                c, ARMITO_IR_VALUE_VIRTUAL_REGISTER,
                type, "x1", &b
            ) == ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextValuesDeclare(
                c, ARMITO_IR_VALUE_VIRTUAL_REGISTER,
                type, "result", &result
            ) == ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextCPUStateMap(
                c, ARMITO_IR_REG_GPR,
                0, 64, "x0", a
            ) == ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextBlockBegin(
                c, 0x1000 + i * 4,
                "entry", &label
            ) == ARMITO_IR_SUCCESS);

            inputs[0] = a;
            inputs[1] = b;

            CHECK(ArmitoIRContextOperationEmit(
                c, ARMITO_IR_OP_ADD,
                type, result, inputs, 2, &operation
            ) == ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextValidate(c) ==
                  ARMITO_IR_INVALID_STATE);

            CHECK(ArmitoIRContextBlockEnd(c) ==
                  ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextValidate(c) ==
                  ARMITO_IR_SUCCESS);
        }

        for (i = 0; i < CONTEXTS; i++) {
            ArmitoIRContext *c = &contexts[i];

            switch (i) {
            case 0:
                CHECK(ArmitoIRContextFinalize(c) ==
                      ARMITO_IR_SUCCESS);

                CHECK(ArmitoIRContextGetState(c) ==
                      ARMITO_IR_FINALIZED);

                CHECK(ArmitoIRContextValidate(c) ==
                      ARMITO_IR_SUCCESS);

                CHECK(ArmitoIRContextFinalize(c) ==
                      ARMITO_IR_INVALID_STATE);

                CHECK(ArmitoIRContextOperationsReset(c) ==
                      ARMITO_IR_INVALID_STATE);
                continue;

            case 1:
                c->values[0].type_id =
                    ARMITO_IR_MAX_TYPES + 1;
                break;

            case 2:
                c->operations[0].input_count = 255;
                break;

            case 3:
                c->operations[0].inputs[0] =
                    ARMITO_IR_MAX_VALUES + 1;
                break;

            case 4:
                c->blocks[0].operation_count =
                    ARMITO_IR_MAX_OPERATIONS + 1;
                break;

            case 5:
                c->registers[0].value =
                    ARMITO_IR_MAX_VALUES + 1;
                break;

            case 6:
                c->operations[0].kind =
                    ARMITO_IR_OP_PAC_SIGN;

                c->operations[0].input_count = 1;
                break;

            case 7:
                c->operations[0].kind =
                    ARMITO_IR_OP_BRANCH;

                c->operations[0].target =
                    ARMITO_IR_MAX_BLOCKS + 1;
                break;
            }

            CHECK(ArmitoIRContextValidate(c) ==
                  ARMITO_IR_SEMANTIC_ERROR);

            CHECK(ArmitoIRContextFinalize(c) ==
                  ARMITO_IR_SEMANTIC_ERROR);

            CHECK(ArmitoIRContextGetState(c) ==
                  ARMITO_IR_FAILED);

            CHECK(ArmitoIRContextFinalize(c) ==
                  ARMITO_IR_INVALID_STATE);
        }

        CHECK(ArmitoIRContextGetState(&contexts[0]) ==
              ARMITO_IR_FINALIZED);

        CHECK(ArmitoIRContextValidate(&contexts[0]) ==
              ARMITO_IR_SUCCESS);
    }

    CHECK(ArmitoIRContextValidate(NULL) ==
          ARMITO_IR_INVALID_ARGUMENT);

    CHECK(ArmitoIRContextFinalize(NULL) ==
          ARMITO_IR_INVALID_ARGUMENT);

    CHECK(ArmitoIRContextGetState(NULL) ==
          ARMITO_IR_UNINITIALIZED);

    printf("UIR_LIFECYCLE_CONTEXTS=%u\n", CONTEXTS);
    printf("UIR_LIFECYCLE_ROUNDS=%u\n", ROUNDS);
    printf("UIR_FINALIZATION_ISOLATION=PASS\n");
    printf("UIR_INVALID_REFERENCE_REJECTION=PASS\n");
    printf("UIR_INPUT_BOUNDS_PROTECTION=PASS\n");
    printf("UIR_PAC_VALIDATION=PASS\n");
    printf("UIR_OPEN_BLOCK_PROTECTION=PASS\n");
    printf("UIR_FAILED_STATE_PROTECTION=PASS\n");
    printf("UIR_CONTEXT_LIFECYCLE_TEST=%lu PASS / 0 FAIL\n",
           passed);

    return EXIT_SUCCESS;
}
