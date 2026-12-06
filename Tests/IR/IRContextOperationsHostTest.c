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
    unsigned int i;
    unsigned int j;
    unsigned int round;

    ArmitoIRTypeID type_id;
    ArmitoIRValueID value_id;
    ArmitoIROperationID operation_id;
    ArmitoIROperation operation;

    const ArmitoIRValueID inputs[2] = {1, 2};

    for (i = 0; i < CONTEXTS; i++) {
        ArmitoIRContext *c = &contexts[i];

        CHECK(ArmitoIRContextInitialize(c) ==
              ARMITO_IR_SUCCESS);

        CHECK(ArmitoIRContextTypesRegister(
            c, ARMITO_IR_CLASS_INT,
            64, 1, 0, 0, "i64", &type_id
        ) == ARMITO_IR_SUCCESS);

        CHECK(type_id == 1);

        for (j = 0; j < 3; j++) {
            CHECK(ArmitoIRContextValuesDeclare(
                c, ARMITO_IR_VALUE_VIRTUAL_REGISTER,
                1, "register", &value_id
            ) == ARMITO_IR_SUCCESS);

            CHECK(value_id == j + 1);
        }
    }

    for (round = 0; round < ROUNDS; round++) {
        for (i = 0; i < CONTEXTS; i++) {
            ArmitoIRContext *c = &contexts[i];

            CHECK(ArmitoIRContextOperationsReset(c) ==
                  ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextOperationEmit(
                c, ARMITO_IR_OP_ADD,
                1, 3, inputs, 2, &operation_id
            ) == ARMITO_IR_SUCCESS);

            CHECK(operation_id == 1);

            CHECK(ArmitoIRContextOperationSetFlags(
                c, 1, (uint8_t)i
            ) == ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextOperationSetSource(
                c, 1, round * 4,
                0x8B000000u | i, 4
            ) == ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextOperationSetAux(
                c, 1, (uint16_t)i
            ) == ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextOperationEmit(
                c, ARMITO_IR_OP_PAC_SIGN,
                1, 3, inputs, 2, &operation_id
            ) == ARMITO_IR_SUCCESS);

            CHECK(operation_id == 2);

            CHECK(ArmitoIRContextOperationSetPointerAuth(
                c, 2,
                (ArmitoIRPointerAuthKey)(i % 4),
                ARMITO_IR_PAC_FLAG_FAIL_CLOSED,
                (uint16_t)(round + i)
            ) == ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextOperationSetEffectRegister(
                c, 2, ARMITO_IR_REG_GPR, (uint8_t)i
            ) == ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextOperationEmit(
                c, ARMITO_IR_OP_BRANCH,
                0, 0, NULL, 0, &operation_id
            ) == ARMITO_IR_SUCCESS);

            CHECK(operation_id == 3);

            CHECK(ArmitoIRContextOperationSetTarget(
                c, 3, i + 1, 0
            ) == ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextOperationsCount(c) == 3);
        }

        for (i = 0; i < CONTEXTS; i++) {
            ArmitoIRContext *c = &contexts[i];

            CHECK(ArmitoIRContextOperationGet(
                c, 1, &operation
            ) == ARMITO_IR_SUCCESS);

            CHECK(operation.kind == ARMITO_IR_OP_ADD);
            CHECK(operation.result_type == 1);
            CHECK(operation.result == 3);
            CHECK(operation.input_count == 2);
            CHECK(operation.inputs[0] == 1);
            CHECK(operation.inputs[1] == 2);
            CHECK(operation.flag_mask == i);
            CHECK(operation.source_offset == round * 4);
            CHECK(operation.source_encoding ==
                  (0x8B000000u | i));
            CHECK(operation.source_length == 4);
            CHECK(operation.aux == i);

            CHECK(ArmitoIRContextOperationGet(
                c, 2, &operation
            ) == ARMITO_IR_SUCCESS);

            CHECK(operation.kind ==
                  ARMITO_IR_OP_PAC_SIGN);

            CHECK(operation.pointer_auth_key == i % 4);

            CHECK(operation.pointer_auth_flags ==
                  ARMITO_IR_PAC_FLAG_FAIL_CLOSED);

            CHECK(operation.pointer_auth_discriminator ==
                  (uint16_t)(round + i));

            CHECK(operation.has_effect_register == 1);
            CHECK(operation.effect_register_class ==
                  ARMITO_IR_REG_GPR);
            CHECK(operation.effect_register_index == i);

            CHECK(ArmitoIRContextOperationGet(
                c, 3, &operation
            ) == ARMITO_IR_SUCCESS);

            CHECK(operation.kind == ARMITO_IR_OP_BRANCH);
            CHECK(operation.target == i + 1);
            CHECK(operation.target_false == 0);

            CHECK(ArmitoIRContextOperationsReset(c) ==
                  ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextOperationsCount(c) == 0);
            CHECK(ArmitoIRContextValuesCount(c) == 3);
            CHECK(ArmitoIRContextTypesCount(c) == 1);

            for (j = i + 1; j < CONTEXTS; j++) {
                CHECK(ArmitoIRContextOperationsCount(
                    &contexts[j]
                ) == 3);
            }
        }
    }

    CHECK(ArmitoIRContextOperationEmit(
        &contexts[0], ARMITO_IR_OP_ADD,
        2, 3, inputs, 2, &operation_id
    ) == ARMITO_IR_OUT_OF_RANGE);

    CHECK(ArmitoIRContextOperationEmit(
        &contexts[0], ARMITO_IR_OP_ADD,
        1, 4, inputs, 2, &operation_id
    ) == ARMITO_IR_OUT_OF_RANGE);

    CHECK(ArmitoIRContextOperationEmit(
        &contexts[0], ARMITO_IR_OP_ADD,
        1, 3, NULL, 2, &operation_id
    ) == ARMITO_IR_INVALID_ARGUMENT);

    for (i = 0; i < ARMITO_IR_MAX_OPERATIONS; i++) {
        CHECK(ArmitoIRContextOperationEmit(
            &contexts[0], ARMITO_IR_OP_NOP,
            0, 0, NULL, 0, &operation_id
        ) == ARMITO_IR_SUCCESS);

        CHECK(operation_id == i + 1);
    }

    CHECK(ArmitoIRContextOperationEmit(
        &contexts[0], ARMITO_IR_OP_NOP,
        0, 0, NULL, 0, &operation_id
    ) == ARMITO_IR_OUT_OF_RESOURCES);

    CHECK(ArmitoIRContextOperationSetFlags(
        &contexts[0], 1, 0x80
    ) == ARMITO_IR_INVALID_ARGUMENT);

    CHECK(ArmitoIRContextOperationSetSource(
        &contexts[0], 1, 0, 0,
        ARMITO_IR_MAX_SOURCE_BYTES + 1
    ) == ARMITO_IR_OUT_OF_RANGE);

    CHECK(ArmitoIRContextOperationSetPointerAuth(
        &contexts[0], 1, ARMITO_IR_PAC_KEY_IA, 0, 0
    ) == ARMITO_IR_INVALID_STATE);

    CHECK(ArmitoIRContextOperationSetEffectRegister(
        &contexts[0], 1, ARMITO_IR_REG_GPR, 0
    ) == ARMITO_IR_INVALID_STATE);

    contexts[0].state = ARMITO_IR_FINALIZED;

    CHECK(ArmitoIRContextOperationsReset(
        &contexts[0]
    ) == ARMITO_IR_INVALID_STATE);

    CHECK(ArmitoIRContextOperationEmit(
        &contexts[0], ARMITO_IR_OP_NOP,
        0, 0, NULL, 0, &operation_id
    ) == ARMITO_IR_INVALID_STATE);

    CHECK(ArmitoIRContextOperationSetFlags(
        &contexts[0], 1, 0
    ) == ARMITO_IR_INVALID_STATE);

    CHECK(ArmitoIRContextOperationSetTarget(
        &contexts[0], 1, 1, 0
    ) == ARMITO_IR_INVALID_STATE);

    CHECK(ArmitoIRContextOperationSetSource(
        &contexts[0], 1, 0, 0, 4
    ) == ARMITO_IR_INVALID_STATE);

    CHECK(ArmitoIRContextOperationSetAux(
        &contexts[0], 1, 0
    ) == ARMITO_IR_INVALID_STATE);

    CHECK(ArmitoIRContextOperationSetPointerAuth(
        &contexts[0], 1, ARMITO_IR_PAC_KEY_IA, 0, 0
    ) == ARMITO_IR_INVALID_STATE);

    CHECK(ArmitoIRContextOperationSetEffectRegister(
        &contexts[0], 1, ARMITO_IR_REG_GPR, 0
    ) == ARMITO_IR_INVALID_STATE);

    CHECK(ArmitoIRContextOperationGet(
        &contexts[0], 1, &operation
    ) == ARMITO_IR_SUCCESS);

    CHECK(ArmitoIRContextOperationGet(
        NULL, 1, &operation
    ) == ARMITO_IR_INVALID_ARGUMENT);

    CHECK(ArmitoIRContextOperationsCount(NULL) == 0);

    printf("UIR_OPERATION_CONTEXTS=%u\n", CONTEXTS);
    printf("UIR_OPERATION_ROUNDS=%u\n", ROUNDS);
    printf("UIR_OPERATION_CAPACITY=%u\n",
           ARMITO_IR_MAX_OPERATIONS);

    printf("UIR_OPERATION_METADATA_ISOLATION=PASS\n");
    printf("UIR_OPERATION_PAC_METADATA=PASS\n");
    printf("UIR_OPERATION_FINALIZED_PROTECTION=PASS\n");
    printf("UIR_CONTEXT_OPERATION_TEST=%lu PASS / 0 FAIL\n",
           passed);

    return EXIT_SUCCESS;
}
