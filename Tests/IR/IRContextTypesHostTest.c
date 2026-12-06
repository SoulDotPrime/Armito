#include <stdio.h>
#include <stdlib.h>
#include "IR/Includes/IRContext.h"

#define CONTEXTS 8u
#define ROUNDS 10000u

static ArmitoIRContext contexts[CONTEXTS];
static unsigned long passed;

#define CHECK(x) do { \
    if (!(x)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); \
        return EXIT_FAILURE; \
    } \
    passed++; \
} while (0)

int main(void)
{
    unsigned int i;
    unsigned int j;
    unsigned int round;
    uint32_t bytes;
    ArmitoIRTypeID id;
    ArmitoIRType type;

    for (i = 0; i < CONTEXTS; i++) {
        CHECK(ArmitoIRContextInitialize(&contexts[i]) ==
              ARMITO_IR_SUCCESS);
    }

    for (round = 0; round < ROUNDS; round++) {
        for (i = 0; i < CONTEXTS; i++) {
            ArmitoIRContext *c = &contexts[i];
            uint16_t width = (uint16_t)((i + 1) * 8);

            CHECK(ArmitoIRContextTypesReset(c) ==
                  ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextTypesRegister(
                c, ARMITO_IR_CLASS_INT,
                width, 1, 0, 0, "integer", &id
            ) == ARMITO_IR_SUCCESS);

            CHECK(id == 1);
            CHECK(ArmitoIRContextTypesCount(c) == 1);

            CHECK(ArmitoIRContextTypesGet(c, id, &type) ==
                  ARMITO_IR_SUCCESS);

            CHECK(type.bit_width == width);

            CHECK(ArmitoIRContextTypesSize(c, id, &bytes) ==
                  ARMITO_IR_SUCCESS);

            CHECK(bytes == i + 1);

            CHECK(ArmitoIRContextTypesLookup(
                c, ARMITO_IR_CLASS_INT,
                width, 1, 0, &id
            ) == ARMITO_IR_SUCCESS);

            CHECK(id == 1);
        }

        for (i = 0; i < CONTEXTS; i++) {
            CHECK(ArmitoIRContextTypesGet(
                &contexts[i], 1, &type
            ) == ARMITO_IR_SUCCESS);

            CHECK(type.bit_width == (i + 1) * 8);

            CHECK(ArmitoIRContextTypesReset(&contexts[i]) ==
                  ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextTypesCount(&contexts[i]) == 0);

            for (j = i + 1; j < CONTEXTS; j++) {
                CHECK(ArmitoIRContextTypesCount(&contexts[j]) == 1);
            }
        }
    }

    for (i = 0; i < ARMITO_IR_MAX_TYPES; i++) {
        CHECK(ArmitoIRContextTypesRegister(
            &contexts[0], ARMITO_IR_CLASS_INT,
            64, 1, 0, 0, "i64", &id
        ) == ARMITO_IR_SUCCESS);

        CHECK(id == i + 1);
    }

    CHECK(ArmitoIRContextTypesRegister(
        &contexts[0], ARMITO_IR_CLASS_INT,
        64, 1, 0, 0, "overflow", &id
    ) == ARMITO_IR_OUT_OF_RESOURCES);

    CHECK(ArmitoIRContextTypesGet(
        &contexts[1], 1, &type
    ) == ARMITO_IR_OUT_OF_RANGE);

    contexts[0].state = ARMITO_IR_FINALIZED;

    CHECK(ArmitoIRContextTypesReset(&contexts[0]) ==
          ARMITO_IR_INVALID_STATE);

    CHECK(ArmitoIRContextTypesRegister(
        &contexts[0], ARMITO_IR_CLASS_INT,
        32, 1, 0, 0, "i32", &id
    ) == ARMITO_IR_INVALID_STATE);

    CHECK(ArmitoIRContextTypesGet(
        &contexts[0], 1, &type
    ) == ARMITO_IR_SUCCESS);

    CHECK(ArmitoIRContextTypesGet(NULL, 1, &type) ==
          ARMITO_IR_INVALID_ARGUMENT);

    printf("UIR_TYPE_CONTEXTS=%u\n", CONTEXTS);
    printf("UIR_TYPE_ROUNDS=%u\n", ROUNDS);
    printf("UIR_CONTEXT_TYPE_TEST=%lu PASS / 0 FAIL\n", passed);

    return EXIT_SUCCESS;
}
