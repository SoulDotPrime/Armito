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
    ArmitoIRTypeID t1, t2;
    ArmitoIROperationID o1, o2;
    ArmitoIRLabelID block;

    C(ArmitoIRContextInitialize(c) == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextTypesRegister(c,
        ARMITO_IR_CLASS_INT, 32, 1, 0, 0, "i32", &t1)
        == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextTypesRegister(c,
        ARMITO_IR_CLASS_INT, 64, 1, 0, 0, "i64", &t2)
        == ARMITO_IR_SUCCESS);

    C(t1 == 1);
    C(t2 == 2);

    C(ArmitoIRContextBlockBegin(c, 0x1000, "entry", &block)
        == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextOperationEmit(c, ARMITO_IR_OP_NOP,
        0, 0, NULL, 0, &o1) == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextOperationEmit(c, ARMITO_IR_OP_NOP,
        0, 0, NULL, 0, &o2) == ARMITO_IR_SUCCESS);

    C(o1 == 1);
    C(o2 == 2);
    C(ArmitoIRContextBlockEnd(c) == ARMITO_IR_SUCCESS);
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
            case 0: c->types[0].id = 0; break;
            case 1: c->types[1].id = 1; break;
            case 2: c->types[0].id = 2; break;
            case 3: c->types[1].id = UINT32_MAX; break;
            case 4: c->operations[0].id = 0; break;
            case 5: c->operations[1].id = 1; break;
            case 6: c->operations[0].id = 2; break;
            case 7: c->operations[1].id = UINT32_MAX; break;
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

    printf("UIR_IDENTITY_CONTEXTS=8\n");
    printf("UIR_IDENTITY_ROUNDS=10000\n");
    printf("UIR_TYPE_IDENTITY=PASS\n");
    printf("UIR_OPERATION_IDENTITY=PASS\n");
    printf("UIR_DUPLICATE_ID_REJECTION=PASS\n");
    printf("UIR_CORRUPTED_ID_REJECTION=PASS\n");
    printf("UIR_IDENTITY_ISOLATION=PASS\n");
    printf("UIR_IDENTITY_RECOVERY=PASS\n");
    printf("UIR_IDENTITY_TEST=%lu PASS / 0 FAIL\n", checks);

    return EXIT_SUCCESS;
}
