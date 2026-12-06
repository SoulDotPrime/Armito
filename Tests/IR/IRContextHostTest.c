#include <stdio.h>
#include <stdlib.h>
#include "IR/Includes/IRContext.h"

#define CONTEXT_COUNT 8u
#define ROUNDS 10000u

static ArmitoIRContext contexts[CONTEXT_COUNT];
static unsigned long passed;

#define CHECK(expression) do { \
    if (!(expression)) { \
        fprintf(stderr, "FAIL line %d: %s\n", \
                __LINE__, #expression); \
        return EXIT_FAILURE; \
    } \
    passed++; \
} while (0)

int main(void)
{
    unsigned int i;
    unsigned int j;
    unsigned int round;

    CHECK(ArmitoIRContextInitialize(NULL) ==
          ARMITO_IR_INVALID_ARGUMENT);

    CHECK(ArmitoIRContextCheck(NULL) ==
          ARMITO_IR_INVALID_ARGUMENT);

    CHECK(ArmitoIRContextCheck(&contexts[0]) ==
          ARMITO_IR_INVALID_STATE);

    CHECK(ArmitoIRContextSize() ==
          sizeof(ArmitoIRContext));

    for (i = 0; i < CONTEXT_COUNT; i++) {
        CHECK(ArmitoIRContextInitialize(&contexts[i]) ==
              ARMITO_IR_SUCCESS);
    }

    for (round = 0; round < ROUNDS; round++) {
        for (i = 0; i < CONTEXT_COUNT; i++) {
            ArmitoIRContext *c = &contexts[i];

            CHECK(ArmitoIRContextCheck(c) ==
                  ARMITO_IR_SUCCESS);

            c->type_count = 1;
            c->value_count = 1;
            c->operation_count = 1;
            c->block_count = 1;
            c->register_count = 1;

            c->types[0].id = i + 1;
            c->values[0].immediate =
                ((uint64_t)round << 32) | i;

            c->operations[0].source_encoding =
                round * CONTEXT_COUNT + i;

            c->blocks[0].guest_address =
                0x100000ULL + i * 0x1000ULL;

            c->registers[0].index = (uint8_t)i;
        }

        for (i = 0; i < CONTEXT_COUNT; i++) {
            ArmitoIRContext *c = &contexts[i];

            CHECK(c->types[0].id == i + 1);

            CHECK(c->values[0].immediate ==
                  (((uint64_t)round << 32) | i));

            CHECK(c->operations[0].source_encoding ==
                  round * CONTEXT_COUNT + i);

            CHECK(c->blocks[0].guest_address ==
                  0x100000ULL + i * 0x1000ULL);

            CHECK(c->registers[0].index == i);
        }

        for (i = 0; i < CONTEXT_COUNT; i++) {
            CHECK(ArmitoIRContextReset(&contexts[i]) ==
                  ARMITO_IR_SUCCESS);

            CHECK(contexts[i].type_count == 0);
            CHECK(contexts[i].value_count == 0);
            CHECK(contexts[i].operation_count == 0);
            CHECK(contexts[i].block_count == 0);
            CHECK(contexts[i].register_count == 0);

            CHECK(contexts[i].open_block_index ==
                  ARMITO_IR_INDEX_INVALID);

            for (j = i + 1; j < CONTEXT_COUNT; j++) {
                CHECK(contexts[j].value_count == 1);

                CHECK(contexts[j].values[0].immediate ==
                      (((uint64_t)round << 32) | j));
            }
        }
    }

    contexts[0].operation_count =
        ARMITO_IR_MAX_OPERATIONS + 1;

    CHECK(ArmitoIRContextCheck(&contexts[0]) ==
          ARMITO_IR_OUT_OF_RANGE);

    CHECK(ArmitoIRContextInitialize(&contexts[0]) ==
          ARMITO_IR_SUCCESS);

    contexts[0].open_block_index = 0;

    CHECK(ArmitoIRContextCheck(&contexts[0]) ==
          ARMITO_IR_INVALID_STATE);

    CHECK(ArmitoIRContextInitialize(&contexts[0]) ==
          ARMITO_IR_SUCCESS);

    contexts[0].version++;

    CHECK(ArmitoIRContextCheck(&contexts[0]) ==
          ARMITO_IR_INVALID_STATE);

    printf("UIR_CONTEXTS=%u\n", CONTEXT_COUNT);
    printf("UIR_CONTEXT_ROUNDS=%u\n", ROUNDS);
    printf("UIR_CONTEXT_BYTES=%zu\n",
           ArmitoIRContextSize());
    printf("UIR_TOTAL_CONTEXT_BYTES=%zu\n",
           sizeof(contexts));
    printf("UIR_CONTEXT_TEST=%lu PASS / 0 FAIL\n",
           passed);

    return EXIT_SUCCESS;
}
