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
    ARMITO_IR_OP_MOVE,
    ARMITO_IR_OP_NEG,
    ARMITO_IR_OP_NOT,
    ARMITO_IR_OP_EXTEND_SIGNED,
    ARMITO_IR_OP_EXTEND_UNSIGNED,
    ARMITO_IR_OP_TRUNCATE,
    ARMITO_IR_OP_BITCAST
};

static void populate(ArmitoIRContext *c, unsigned kind)
{
    ArmitoIRTypeID t32, t64, tf64;
    ArmitoIRValueID v32, v64, vf64, src, dst;
    ArmitoIRTypeID result_type;
    ArmitoIROperationID op;
    ArmitoIRLabelID block;

    C(ArmitoIRContextInitialize(c) == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextTypesRegister(c, ARMITO_IR_CLASS_INT,
        32, 1, 0, 0, "i32", &t32) == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextTypesRegister(c, ARMITO_IR_CLASS_INT,
        64, 1, 0, 0, "i64", &t64) == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextTypesRegister(c, ARMITO_IR_CLASS_FLOAT,
        64, 1, 0, 0, "f64", &tf64) == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextValuesDeclare(c,
        ARMITO_IR_VALUE_VIRTUAL_REGISTER,
        t32, "v32", &v32) == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextValuesDeclare(c,
        ARMITO_IR_VALUE_VIRTUAL_REGISTER,
        t64, "v64", &v64) == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextValuesDeclare(c,
        ARMITO_IR_VALUE_VIRTUAL_REGISTER,
        tf64, "vf64", &vf64) == ARMITO_IR_SUCCESS);

    kind %= 7u;

    src = v64;
    dst = v64;
    result_type = t64;

    switch (kinds[kind]) {
    case ARMITO_IR_OP_EXTEND_SIGNED:
    case ARMITO_IR_OP_EXTEND_UNSIGNED:
        src = v32;
        break;

    case ARMITO_IR_OP_TRUNCATE:
        dst = v32;
        result_type = t32;
        break;

    case ARMITO_IR_OP_BITCAST:
        dst = vf64;
        result_type = tf64;
        break;

    default:
        break;
    }

    C(ArmitoIRContextBlockBegin(c, 0x1000, "entry", &block)
        == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextOperationEmit(c, kinds[kind],
        result_type, dst, &src, 1, &op)
        == ARMITO_IR_SUCCESS);

    C(ArmitoIRContextBlockEnd(c) == ARMITO_IR_SUCCESS);
    C(ArmitoIRContextValidate(c) == ARMITO_IR_SUCCESS);
}

int main(void)
{
    for (unsigned r = 0; r < 10000; r++) {
        for (unsigned i = 0; i < 8; i++)
            populate(&contexts[i], (r + i) % 7u);

        for (unsigned i = 0; i < 8; i++) {
            ArmitoIRContext *c = &contexts[i];
            ArmitoIROperation *op = &c->operations[0];

            switch (i) {
            case 0:
                op->input_count = 0;
                break;
            case 1:
                op->result = 0;
                break;
            case 2:
                op->result_type = 0;
                break;
            case 3:
                op->inputs[0] = 0;
                break;
            case 4:
                op->kind = ARMITO_IR_OP_EXTEND_SIGNED;
                op->inputs[0] = 2;
                op->result = 1;
                op->result_type = 1;
                break;
            case 5:
                op->kind = ARMITO_IR_OP_EXTEND_UNSIGNED;
                op->inputs[0] = 3;
                op->result = 2;
                op->result_type = 2;
                break;
            case 6:
                op->kind = ARMITO_IR_OP_TRUNCATE;
                op->inputs[0] = 1;
                op->result = 2;
                op->result_type = 2;
                break;
            case 7:
                op->kind = ARMITO_IR_OP_BITCAST;
                op->inputs[0] = 1;
                op->result = 3;
                op->result_type = 3;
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

    for (unsigned i = 0; i < 3; i++) {
        populate(&contexts[i], i);

        contexts[i].operations[0].inputs[0] = 1;

        C(ArmitoIRContextValidate(&contexts[i])
            == ARMITO_IR_SEMANTIC_ERROR);
    }

    printf("UIR_CONVERSION_CONTEXTS=8\n");
    printf("UIR_CONVERSION_ROUNDS=10000\n");
    printf("UIR_UNARY_OPERATION_KINDS=3\n");
    printf("UIR_CONVERSION_OPERATION_KINDS=4\n");
    printf("UIR_UNARY_TYPE_CONTRACT=PASS\n");
    printf("UIR_EXTENSION_WIDTH_CONTRACT=PASS\n");
    printf("UIR_TRUNCATION_WIDTH_CONTRACT=PASS\n");
    printf("UIR_BITCAST_WIDTH_CONTRACT=PASS\n");
    printf("UIR_CONVERSION_CLASS_CONTRACT=PASS\n");
    printf("UIR_CONVERSION_ISOLATION=PASS\n");
    printf("UIR_CONVERSION_RECOVERY=PASS\n");
    printf("UIR_CONVERSION_TEST=%lu PASS / 0 FAIL\n", checks);

    return EXIT_SUCCESS;
}
