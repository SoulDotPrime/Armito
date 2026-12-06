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
    ArmitoIRValueID immediate_id;
    ArmitoIRValueID memory_id;
    ArmitoIRValue value;

    for (i = 0; i < CONTEXTS; i++) {
        CHECK(ArmitoIRContextInitialize(
            &contexts[i]
        ) == ARMITO_IR_SUCCESS);

        CHECK(ArmitoIRContextTypesRegister(
            &contexts[i],
            ARMITO_IR_CLASS_INT,
            64, 1, 0, 0,
            "i64", &type_id
        ) == ARMITO_IR_SUCCESS);

        CHECK(type_id == 1);
    }

    for (round = 0; round < ROUNDS; round++) {
        for (i = 0; i < CONTEXTS; i++) {
            ArmitoIRContext *c = &contexts[i];

            uint64_t immediate =
                ((uint64_t)round << 32) | i;

            CHECK(ArmitoIRContextValuesReset(c) ==
                  ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextValuesDeclare(
                c, ARMITO_IR_VALUE_IMMEDIATE,
                1, "constant", &immediate_id
            ) == ARMITO_IR_SUCCESS);

            CHECK(immediate_id == 1);

            CHECK(ArmitoIRContextValuesSetImmediate(
                c, immediate_id, immediate
            ) == ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextValuesDeclare(
                c, ARMITO_IR_VALUE_MEMORY,
                1, "memory", &memory_id
            ) == ARMITO_IR_SUCCESS);

            CHECK(memory_id == 2);

            CHECK(ArmitoIRContextValuesSetMemory(
                c, memory_id, ARMITO_IR_MEM_LOAD,
                immediate_id, (int64_t)i * 8
            ) == ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextValuesCount(c) == 2);
        }

        for (i = 0; i < CONTEXTS; i++) {
            ArmitoIRContext *c = &contexts[i];

            CHECK(ArmitoIRContextValuesGet(
                c, 1, &value
            ) == ARMITO_IR_SUCCESS);

            CHECK(value.id == 1);
            CHECK(value.type_id == 1);
            CHECK(value.kind == ARMITO_IR_VALUE_IMMEDIATE);

            CHECK(value.immediate ==
                  (((uint64_t)round << 32) | i));

            CHECK(ArmitoIRContextValuesGet(
                c, 2, &value
            ) == ARMITO_IR_SUCCESS);

            CHECK(value.kind == ARMITO_IR_VALUE_MEMORY);
            CHECK(value.memory_kind == ARMITO_IR_MEM_LOAD);
            CHECK(value.address == 1);
            CHECK(value.displacement == (int64_t)i * 8);

            CHECK(ArmitoIRContextValuesReset(c) ==
                  ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextValuesCount(c) == 0);
            CHECK(ArmitoIRContextTypesCount(c) == 1);

            for (j = i + 1; j < CONTEXTS; j++) {
                CHECK(ArmitoIRContextValuesCount(
                    &contexts[j]
                ) == 2);
            }
        }
    }

    CHECK(ArmitoIRContextTypesRegister(
        &contexts[0],
        ARMITO_IR_CLASS_INT,
        32, 1, 0, 0,
        "i32", &type_id
    ) == ARMITO_IR_SUCCESS);

    CHECK(type_id == 2);

    CHECK(ArmitoIRContextValuesDeclare(
        &contexts[0], ARMITO_IR_VALUE_IMMEDIATE,
        type_id, "local", &immediate_id
    ) == ARMITO_IR_SUCCESS);

    CHECK(ArmitoIRContextValuesDeclare(
        &contexts[1], ARMITO_IR_VALUE_IMMEDIATE,
        type_id, "foreign", &immediate_id
    ) == ARMITO_IR_OUT_OF_RANGE);

    CHECK(ArmitoIRContextValuesReset(
        &contexts[0]
    ) == ARMITO_IR_SUCCESS);

    for (i = 0; i < ARMITO_IR_MAX_VALUES; i++) {
        CHECK(ArmitoIRContextValuesDeclare(
            &contexts[0], ARMITO_IR_VALUE_IMMEDIATE,
            1, "capacity", &immediate_id
        ) == ARMITO_IR_SUCCESS);

        CHECK(immediate_id == i + 1);
    }

    CHECK(ArmitoIRContextValuesDeclare(
        &contexts[0], ARMITO_IR_VALUE_IMMEDIATE,
        1, "overflow", &immediate_id
    ) == ARMITO_IR_OUT_OF_RESOURCES);

    contexts[0].state = ARMITO_IR_FINALIZED;

    CHECK(ArmitoIRContextValuesReset(
        &contexts[0]
    ) == ARMITO_IR_INVALID_STATE);

    CHECK(ArmitoIRContextValuesSetImmediate(
        &contexts[0], 1, 123
    ) == ARMITO_IR_INVALID_STATE);

    CHECK(ArmitoIRContextValuesSetMemory(
        &contexts[0], 1, ARMITO_IR_MEM_LOAD, 2, 0
    ) == ARMITO_IR_INVALID_STATE);

    CHECK(ArmitoIRContextValuesDeclare(
        &contexts[0], ARMITO_IR_VALUE_IMMEDIATE,
        1, "blocked", &immediate_id
    ) == ARMITO_IR_INVALID_STATE);

    CHECK(ArmitoIRContextValuesGet(
        &contexts[0], 1, &value
    ) == ARMITO_IR_SUCCESS);

    CHECK(ArmitoIRContextValuesGet(
        NULL, 1, &value
    ) == ARMITO_IR_INVALID_ARGUMENT);

    CHECK(ArmitoIRContextValuesCount(NULL) == 0);

    printf("UIR_VALUE_CONTEXTS=%u\n", CONTEXTS);
    printf("UIR_VALUE_ROUNDS=%u\n", ROUNDS);
    printf("UIR_VALUE_TYPE_ISOLATION=PASS\n");
    printf("UIR_VALUE_CAPACITY=%u\n", ARMITO_IR_MAX_VALUES);
    printf("UIR_VALUE_FINALIZED_PROTECTION=PASS\n");
    printf("UIR_CONTEXT_VALUE_TEST=%lu PASS / 0 FAIL\n", passed);

    return EXIT_SUCCESS;
}
