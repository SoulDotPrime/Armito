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

static const ArmitoIROperationKind kinds[] = {
    ARMITO_IR_OP_ADD,
    ARMITO_IR_OP_SUB,
    ARMITO_IR_OP_MUL,
    ARMITO_IR_OP_AND,
    ARMITO_IR_OP_OR,
    ARMITO_IR_OP_XOR
};

static void populate(ArmitoIRContext *c, unsigned kind)
{
    ArmitoIRTypeID t1, t2;
    ArmitoIRValueID a, b, v, other, in[2];
    ArmitoIROperationID op;
    ArmitoIRLabelID block;

    C(ArmitoIRContextInitialize(c) == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextTypesRegister(c, ARMITO_IR_CLASS_INT,
        64, 1, 0, 0, "i64", &t1) == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextTypesRegister(c, ARMITO_IR_CLASS_INT,
        32, 1, 0, 0, "i32", &t2) == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextValuesDeclare(c,
        ARMITO_IR_VALUE_VIRTUAL_REGISTER, t1, "a", &a)
        == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextValuesDeclare(c,
        ARMITO_IR_VALUE_VIRTUAL_REGISTER, t1, "b", &b)
        == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextValuesDeclare(c,
        ARMITO_IR_VALUE_VIRTUAL_REGISTER, t1, "v", &v)
        == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextValuesDeclare(c,
        ARMITO_IR_VALUE_VIRTUAL_REGISTER, t2, "other", &other)
        == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextBlockBegin(c, 0x1000, "entry", &block)
        == ARMITO_IR_SUCCESS);

    in[0] = a;
    in[1] = b;

    C(ArmitoIRContextOperationEmit(c, kinds[kind % 6],
        t1, v, in, 2, &op) == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextOperationEmit(c, ARMITO_IR_OP_NOP,
        0, 0, NULL, 0, &op) == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextBlockEnd(c) == ARMITO_IR_SUCCESS);
    C(ArmitoIRContextValidate(c) == ARMITO_IR_SUCCESS);
}

int main(void)
{
    for (unsigned r = 0; r < 10000; r++) {
        for (unsigned i = 0; i < 8; i++)
            populate(&contexts[i], r + i);

        for (unsigned i = 0; i < 8; i++) {
            ArmitoIRContext *c = &contexts[i];

            switch (i) {
            case 0:
                c->operations[0].input_count = 1;
                break;
            case 1:
                c->operations[0].result = 0;
                break;
            case 2:
                c->operations[0].result_type = 0;
                break;
            case 3:
                c->operations[0].result = 4;
                break;
            case 4:
                c->operations[0].inputs[0] = 4;
                break;
            case 5:
                c->operations[0].inputs[1] = 4;
                break;
            case 6:
                c->operations[1].result = 3;
                c->operations[1].result_type = 1;
                break;
            case 7:
                c->operations[1].input_count = 1;
                c->operations[1].inputs[0] = 1;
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

    printf("UIR_CONTRACT_CONTEXTS=8\n");
    printf("UIR_CONTRACT_ROUNDS=10000\n");
    printf("UIR_BINARY_OPERATION_KINDS=6\n");
    printf("UIR_NOP_CONTRACT=PASS\n");
    printf("UIR_OPERAND_COUNT_CONTRACT=PASS\n");
    printf("UIR_RESULT_CONTRACT=PASS\n");
    printf("UIR_OPERAND_TYPE_CONTRACT=PASS\n");
    printf("UIR_RESULT_TYPE_CONTRACT=PASS\n");
    printf("UIR_CONTRACT_ISOLATION=PASS\n");
    printf("UIR_CONTRACT_RECOVERY=PASS\n");
    printf("UIR_CONTRACT_TEST=%lu PASS / 0 FAIL\n", checks);

    return EXIT_SUCCESS;
}
