#include <stdio.h>
#include <stdlib.h>
#include "IR/Includes/IRContext.h"

static ArmitoIRContext contexts[8];
static unsigned long checks;

#define C(x) do { \
    if (!(x)) { \
        fprintf(stderr, "FAIL %d: %s\n", __LINE__, #x); \
        exit(EXIT_FAILURE); \
    } \
    checks++; \
} while (0)

static void populate(ArmitoIRContext *c)
{
    ArmitoIRTypeID t;
    ArmitoIRValueID v;

    C(ArmitoIRContextInitialize(c) == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextTypesRegister(c,
        ARMITO_IR_CLASS_INT, 64, 1, 0, 0, "i64", &t)
        == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextValuesDeclare(c,
        ARMITO_IR_VALUE_VIRTUAL_REGISTER,
        t, "value", &v) == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextValidate(c) == ARMITO_IR_SUCCESS);
}

int main(void)
{
    for (unsigned r = 0; r < 10000; r++) {
        for (unsigned i = 0; i < 8; i++)
            populate(&contexts[i]);

        for (unsigned i = 0; i < 8; i++) {
            ArmitoIRContext *c = &contexts[i];

            switch (i) {
            case 0:
                c->types[0].type_class = 255;
                break;
            case 1:
                c->types[0].is_signed = 2;
                break;
            case 2:
                c->types[0].is_pointer = 2;
                break;
            case 3:
                c->types[0].lane_count = 0;
                break;
            case 4:
                c->types[0].bit_width = 0;
                break;
            case 5:
                c->types[0].lane_count = 2;
                break;
            case 6:
                c->values[0].kind = 255;
                break;
            case 7:
                c->values[0].memory_kind = 255;
                break;
            }

            C(ArmitoIRContextValidate(c)
                == ARMITO_IR_SEMANTIC_ERROR);

            C(ArmitoIRContextFinalize(c)
                == ARMITO_IR_SEMANTIC_ERROR);

            C(ArmitoIRContextGetState(c) == ARMITO_IR_FAILED);

            for (unsigned j = i + 1; j < 8; j++)
                C(ArmitoIRContextValidate(&contexts[j])
                    == ARMITO_IR_SUCCESS);

            C(ArmitoIRContextReset(c) == ARMITO_IR_SUCCESS);
            C(ArmitoIRContextGetState(c) == ARMITO_IR_READY);
            C(ArmitoIRContextValidate(c) == ARMITO_IR_SUCCESS);
        }
    }

    ArmitoIRContext *c = &contexts[0];
    ArmitoIRTypeID t;

    C(ArmitoIRContextInitialize(c) == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextTypesRegister(c,
        ARMITO_IR_CLASS_VOID, 0, 1, 0, 0, "void", &t)
        == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextTypesRegister(c,
        ARMITO_IR_CLASS_VECTOR, 32, 4, 0, 0, "v4i32", &t)
        == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextValidate(c) == ARMITO_IR_SUCCESS);

    c->types[0].bit_width = 64;

    C(ArmitoIRContextValidate(c) == ARMITO_IR_SEMANTIC_ERROR);

    printf("UIR_CONSISTENCY_CONTEXTS=8\n");
    printf("UIR_CONSISTENCY_ROUNDS=10000\n");
    printf("UIR_TYPE_CLASS_VALIDATION=PASS\n");
    printf("UIR_TYPE_ATTRIBUTE_VALIDATION=PASS\n");
    printf("UIR_TYPE_WIDTH_VALIDATION=PASS\n");
    printf("UIR_TYPE_LANE_VALIDATION=PASS\n");
    printf("UIR_VALUE_KIND_VALIDATION=PASS\n");
    printf("UIR_MEMORY_KIND_VALIDATION=PASS\n");
    printf("UIR_VOID_VECTOR_VALIDATION=PASS\n");
    printf("UIR_CONSISTENCY_ISOLATION=PASS\n");
    printf("UIR_CONSISTENCY_RECOVERY=PASS\n");
    printf("UIR_CONSISTENCY_TEST=%lu PASS / 0 FAIL\n", checks);

    return EXIT_SUCCESS;
}
