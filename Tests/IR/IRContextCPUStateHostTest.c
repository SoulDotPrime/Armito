#include <stdio.h>
#include <stdlib.h>
#include "IR/Includes/IRContext.h"

#define CONTEXTS 8u
#define ROUNDS 10000u
#define CLASSES 5u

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
    ArmitoIRValueID found;
    ArmitoIRCPURegister reg;

    for (i = 0; i < CONTEXTS; i++) {
        ArmitoIRContext *c = &contexts[i];

        CHECK(ArmitoIRContextInitialize(c) ==
              ARMITO_IR_SUCCESS);

        CHECK(ArmitoIRContextTypesRegister(
            c, ARMITO_IR_CLASS_INT,
            64, 1, 0, 0, "i64", &type_id
        ) == ARMITO_IR_SUCCESS);

        CHECK(type_id == 1);

        for (j = 0; j < 16; j++) {
            CHECK(ArmitoIRContextValuesDeclare(
                c, ARMITO_IR_VALUE_VIRTUAL_REGISTER,
                type_id, "register", &value_id
            ) == ARMITO_IR_SUCCESS);

            CHECK(value_id == j + 1);
        }
    }

    for (round = 0; round < ROUNDS; round++) {
        for (i = 0; i < CONTEXTS; i++) {
            ArmitoIRContext *c = &contexts[i];

            CHECK(ArmitoIRContextCPUStateReset(c) ==
                  ARMITO_IR_SUCCESS);

            for (j = 0; j < CLASSES; j++) {
                ArmitoIRValueID expected =
                    ((round + i + j) % 16) + 1;

                CHECK(ArmitoIRContextCPUStateMap(
                    c,
                    (ArmitoIRRegisterClass)j,
                    0, 64, "guest", expected
                ) == ARMITO_IR_SUCCESS);

                CHECK(ArmitoIRContextCPUStateMap(
                    c,
                    (ArmitoIRRegisterClass)j,
                    0, 64, "duplicate", expected
                ) == ARMITO_IR_INVALID_STATE);
            }

            CHECK(ArmitoIRContextCPUStateCount(c) ==
                  CLASSES);
        }

        for (i = 0; i < CONTEXTS; i++) {
            ArmitoIRContext *c = &contexts[i];

            for (j = 0; j < CLASSES; j++) {
                ArmitoIRValueID expected =
                    ((round + i + j) % 16) + 1;

                CHECK(ArmitoIRContextCPUStateLookup(
                    c,
                    (ArmitoIRRegisterClass)j,
                    0, &found
                ) == ARMITO_IR_SUCCESS);

                CHECK(found == expected);

                CHECK(ArmitoIRContextCPUStateGet(
                    c, (uint8_t)j, &reg
                ) == ARMITO_IR_SUCCESS);

                CHECK(reg.reg_class ==
                      (ArmitoIRRegisterClass)j);

                CHECK(reg.index == 0);
                CHECK(reg.value == expected);
                CHECK(reg.bit_width == 64);
                CHECK(reg.source_name[0] == 'g');
            }

            CHECK(ArmitoIRContextCPUStateLookup(
                c, ARMITO_IR_REG_GPR, 1, &found
            ) == ARMITO_IR_NOT_SUPPORTED);

            CHECK(found == ARMITO_IR_VALUE_INVALID);

            CHECK(ArmitoIRContextCPUStateReset(c) ==
                  ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextCPUStateCount(c) == 0);
            CHECK(ArmitoIRContextValuesCount(c) == 16);
            CHECK(ArmitoIRContextTypesCount(c) == 1);

            for (j = i + 1; j < CONTEXTS; j++) {
                CHECK(ArmitoIRContextCPUStateCount(
                    &contexts[j]
                ) == CLASSES);
            }
        }
    }

    ArmitoIRContext *c = &contexts[0];

    CHECK(ArmitoIRContextCPUStateMap(
        c, ARMITO_IR_REG_GPR, 0, 0, "invalid", 1
    ) == ARMITO_IR_INVALID_ARGUMENT);

    CHECK(ArmitoIRContextCPUStateMap(
        c, (ArmitoIRRegisterClass)255,
        0, 64, "invalid", 1
    ) == ARMITO_IR_INVALID_ARGUMENT);

    CHECK(ArmitoIRContextCPUStateMap(
        c, ARMITO_IR_REG_GPR, 0, 64, "invalid", 17
    ) == ARMITO_IR_OUT_OF_RANGE);

    for (i = 0; i < ARMITO_IR_MAX_CPU_REGISTERS; i++) {
        CHECK(ArmitoIRContextCPUStateMap(
            c,
            i < 32 ? ARMITO_IR_REG_GPR :
                     ARMITO_IR_REG_VECTOR,
            (uint8_t)(i % 32),
            64, "capacity", 1
        ) == ARMITO_IR_SUCCESS);
    }

    CHECK(ArmitoIRContextCPUStateCount(c) ==
          ARMITO_IR_MAX_CPU_REGISTERS);

    CHECK(ArmitoIRContextCPUStateMap(
        c, ARMITO_IR_REG_PC, 0, 64, "overflow", 1
    ) == ARMITO_IR_OUT_OF_RESOURCES);

    CHECK(ArmitoIRContextCPUStateGet(
        c, ARMITO_IR_MAX_CPU_REGISTERS, &reg
    ) == ARMITO_IR_OUT_OF_RANGE);

    CHECK(ArmitoIRContextValuesReset(c) ==
          ARMITO_IR_SUCCESS);

    CHECK(ArmitoIRContextCPUStateLookup(
        c, ARMITO_IR_REG_GPR, 0, &found
    ) == ARMITO_IR_SEMANTIC_ERROR);

    CHECK(found == ARMITO_IR_VALUE_INVALID);

    CHECK(ArmitoIRContextCPUStateGet(
        c, 0, &reg
    ) == ARMITO_IR_SEMANTIC_ERROR);

    CHECK(ArmitoIRContextCPUStateReset(c) ==
          ARMITO_IR_SUCCESS);

    CHECK(ArmitoIRContextValuesDeclare(
        c, ARMITO_IR_VALUE_VIRTUAL_REGISTER,
        1, "register", &value_id
    ) == ARMITO_IR_SUCCESS);

    CHECK(ArmitoIRContextCPUStateMap(
        c, ARMITO_IR_REG_GPR, 0, 64, "x0", value_id
    ) == ARMITO_IR_SUCCESS);

    c->state = ARMITO_IR_FINALIZED;

    CHECK(ArmitoIRContextCPUStateReset(c) ==
          ARMITO_IR_INVALID_STATE);

    CHECK(ArmitoIRContextCPUStateMap(
        c, ARMITO_IR_REG_GPR, 1, 64, "x1", value_id
    ) == ARMITO_IR_INVALID_STATE);

    CHECK(ArmitoIRContextCPUStateGet(
        c, 0, &reg
    ) == ARMITO_IR_SUCCESS);

    CHECK(ArmitoIRContextCPUStateLookup(
        c, ARMITO_IR_REG_GPR, 0, &found
    ) == ARMITO_IR_SUCCESS);

    CHECK(found == value_id);

    CHECK(ArmitoIRContextCPUStateGet(
        NULL, 0, &reg
    ) == ARMITO_IR_INVALID_ARGUMENT);

    CHECK(ArmitoIRContextCPUStateCount(NULL) == 0);

    printf("UIR_CPU_STATE_CONTEXTS=%u\n", CONTEXTS);
    printf("UIR_CPU_STATE_ROUNDS=%u\n", ROUNDS);
    printf("UIR_CPU_REGISTER_CLASSES=%u\n", CLASSES);
    printf("UIR_CPU_REGISTER_CAPACITY=%u\n",
           ARMITO_IR_MAX_CPU_REGISTERS);

    printf("UIR_CPU_REGISTER_ISOLATION=PASS\n");
    printf("UIR_CPU_REGISTER_REFERENCE_PROTECTION=PASS\n");
    printf("UIR_CPU_STATE_FINALIZED_PROTECTION=PASS\n");

    printf("UIR_CONTEXT_CPU_STATE_TEST=%lu PASS / 0 FAIL\n",
           passed);

    return EXIT_SUCCESS;
}
