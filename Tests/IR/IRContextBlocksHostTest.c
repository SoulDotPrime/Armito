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

    ArmitoIRLabelID label;
    ArmitoIROperationID operation_id;
    ArmitoIRBlock block;

    for (i = 0; i < CONTEXTS; i++) {
        CHECK(ArmitoIRContextInitialize(
            &contexts[i]
        ) == ARMITO_IR_SUCCESS);
    }

    for (round = 0; round < ROUNDS; round++) {
        for (i = 0; i < CONTEXTS; i++) {
            ArmitoIRContext *c = &contexts[i];

            uint64_t address =
                UINT64_C(0x100000000) +
                ((uint64_t)round << 12) +
                ((uint64_t)i << 4);

            CHECK(ArmitoIRContextBlocksReset(c) ==
                  ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextOperationsReset(c) ==
                  ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextBlockBegin(
                c, address, "entry", &label
            ) == ARMITO_IR_SUCCESS);

            CHECK(label == 1);

            CHECK(ArmitoIRContextBlockBegin(
                c, address, "nested", &label
            ) == ARMITO_IR_INVALID_STATE);

            for (j = 0; j <= i; j++) {
                CHECK(ArmitoIRContextOperationEmit(
                    c, ARMITO_IR_OP_NOP,
                    0, 0, NULL, 0, &operation_id
                ) == ARMITO_IR_SUCCESS);

                CHECK(operation_id == j + 1);
            }

            CHECK(ArmitoIRContextBlockGet(
                c, 1, &block
            ) == ARMITO_IR_SUCCESS);

            CHECK(block.operation_count == i + 1);

            CHECK(ArmitoIRContextBlockEnd(c) ==
                  ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextBlockEnd(c) ==
                  ARMITO_IR_INVALID_STATE);

            CHECK(ArmitoIRContextBlockBegin(
                c, address + 4, "exit", &label
            ) == ARMITO_IR_SUCCESS);

            CHECK(label == 2);

            CHECK(ArmitoIRContextOperationEmit(
                c, ARMITO_IR_OP_BRANCH,
                0, 0, NULL, 0, &operation_id
            ) == ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextOperationSetTarget(
                c, operation_id, 1, 0
            ) == ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextBlockEnd(c) ==
                  ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextBlocksCount(c) == 2);
        }

        for (i = 0; i < CONTEXTS; i++) {
            ArmitoIRContext *c = &contexts[i];

            uint64_t address =
                UINT64_C(0x100000000) +
                ((uint64_t)round << 12) +
                ((uint64_t)i << 4);

            CHECK(ArmitoIRContextBlockGet(
                c, 1, &block
            ) == ARMITO_IR_SUCCESS);

            CHECK(block.id == 1);
            CHECK(block.first_operation == 0);
            CHECK(block.operation_count == i + 1);
            CHECK(block.guest_address == address);
            CHECK(block.name[0] == 'e');

            CHECK(ArmitoIRContextBlockGet(
                c, 2, &block
            ) == ARMITO_IR_SUCCESS);

            CHECK(block.id == 2);
            CHECK(block.first_operation == i + 1);
            CHECK(block.operation_count == 1);
            CHECK(block.guest_address == address + 4);

            CHECK(ArmitoIRContextBlockOperationCount(
                c, 1
            ) == i + 1);

            CHECK(ArmitoIRContextBlockOperationCount(
                c, 2
            ) == 1);

            CHECK(ArmitoIRContextBlocksReset(c) ==
                  ARMITO_IR_SUCCESS);

            CHECK(ArmitoIRContextBlocksCount(c) == 0);

            CHECK(ArmitoIRContextOperationsCount(c) ==
                  i + 2);

            for (j = i + 1; j < CONTEXTS; j++) {
                CHECK(ArmitoIRContextBlocksCount(
                    &contexts[j]
                ) == 2);
            }
        }
    }

    ArmitoIRContext *c = &contexts[0];

    CHECK(ArmitoIRContextOperationsReset(c) ==
          ARMITO_IR_SUCCESS);

    for (i = 0; i < ARMITO_IR_MAX_BLOCKS; i++) {
        CHECK(ArmitoIRContextBlockBegin(
            c, i * 4, "capacity", &label
        ) == ARMITO_IR_SUCCESS);

        CHECK(label == i + 1);

        CHECK(ArmitoIRContextBlockEnd(c) ==
              ARMITO_IR_SUCCESS);
    }

    CHECK(ArmitoIRContextBlockBegin(
        c, 0, "overflow", &label
    ) == ARMITO_IR_OUT_OF_RESOURCES);

    CHECK(ArmitoIRContextBlocksReset(c) ==
          ARMITO_IR_SUCCESS);

    CHECK(ArmitoIRContextOperationEmit(
        c, ARMITO_IR_OP_NOP,
        0, 0, NULL, 0, &operation_id
    ) == ARMITO_IR_SUCCESS);

    CHECK(ArmitoIRContextBlockBegin(
        c, 0, "range", &label
    ) == ARMITO_IR_SUCCESS);

    CHECK(ArmitoIRContextOperationsReset(c) ==
          ARMITO_IR_SUCCESS);

    CHECK(ArmitoIRContextBlockGet(
        c, 1, &block
    ) == ARMITO_IR_SEMANTIC_ERROR);

    CHECK(ArmitoIRContextBlockEnd(c) ==
          ARMITO_IR_SEMANTIC_ERROR);

    CHECK(ArmitoIRContextBlocksReset(c) ==
          ARMITO_IR_SUCCESS);

    CHECK(ArmitoIRContextBlockBegin(
        c, 0, "finalized", &label
    ) == ARMITO_IR_SUCCESS);

    CHECK(ArmitoIRContextBlockEnd(c) ==
          ARMITO_IR_SUCCESS);

    c->state = ARMITO_IR_FINALIZED;

    CHECK(ArmitoIRContextBlocksReset(c) ==
          ARMITO_IR_INVALID_STATE);

    CHECK(ArmitoIRContextBlockBegin(
        c, 0, "blocked", &label
    ) == ARMITO_IR_INVALID_STATE);

    CHECK(ArmitoIRContextBlockEnd(c) ==
          ARMITO_IR_INVALID_STATE);

    CHECK(ArmitoIRContextBlockGet(
        c, 1, &block
    ) == ARMITO_IR_SUCCESS);

    CHECK(ArmitoIRContextBlockGet(
        NULL, 1, &block
    ) == ARMITO_IR_INVALID_ARGUMENT);

    CHECK(ArmitoIRContextBlocksCount(NULL) == 0);

    printf("UIR_BLOCK_CONTEXTS=%u\n", CONTEXTS);
    printf("UIR_BLOCK_ROUNDS=%u\n", ROUNDS);
    printf("UIR_BLOCK_CAPACITY=%u\n",
           ARMITO_IR_MAX_BLOCKS);
    printf("UIR_BLOCK_RANGE_PROTECTION=PASS\n");
    printf("UIR_BLOCK_OPERATION_ISOLATION=PASS\n");
    printf("UIR_BLOCK_FINALIZED_PROTECTION=PASS\n");
    printf("UIR_CONTEXT_BLOCK_TEST=%lu PASS / 0 FAIL\n",
           passed);

    return EXIT_SUCCESS;
}
