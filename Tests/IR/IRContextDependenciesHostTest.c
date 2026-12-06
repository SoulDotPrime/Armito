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
    ArmitoIRValueID a, b, v, in[2];
    ArmitoIROperationID op;
    ArmitoIRLabelID block;

    C(ArmitoIRContextInitialize(c) == ARMITO_IR_SUCCESS);
    C(ArmitoIRContextTypesRegister(c, ARMITO_IR_CLASS_INT,
        64, 1, 0, 0, "i64", &t) == ARMITO_IR_SUCCESS);
    C(ArmitoIRContextValuesDeclare(c,
        ARMITO_IR_VALUE_VIRTUAL_REGISTER, t, "a", &a)
        == ARMITO_IR_SUCCESS);
    C(ArmitoIRContextValuesDeclare(c,
        ARMITO_IR_VALUE_VIRTUAL_REGISTER, t, "b", &b)
        == ARMITO_IR_SUCCESS);
    C(ArmitoIRContextValuesDeclare(c,
        ARMITO_IR_VALUE_VIRTUAL_REGISTER, t, "v", &v)
        == ARMITO_IR_SUCCESS);
    C(ArmitoIRContextCPUStateMap(c,
        ARMITO_IR_REG_GPR, 0, 64, "x0", a)
        == ARMITO_IR_SUCCESS);
    C(ArmitoIRContextBlockBegin(c, 0x1000, "entry", &block)
        == ARMITO_IR_SUCCESS);
    in[0] = a;
    in[1] = b;
    C(ArmitoIRContextOperationEmit(c, ARMITO_IR_OP_ADD,
        t, v, in, 2, &op) == ARMITO_IR_SUCCESS);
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
            unsigned scope = (r + i) % 5;

            C(ArmitoIRContextResetDependencies(c,
                (ArmitoIRResetScope)scope) == ARMITO_IR_SUCCESS);

            C(c->type_count == (scope == 0 ? 0u : 1u));
            C(c->value_count == (scope <= 1 ? 0u : 3u));
            C(c->operation_count == (scope == 4 ? 1u : 0u));
            C(c->block_count == (scope == 4 ? 1u : 0u));
            C(c->register_count ==
                ((scope == 2 || scope == 3) ? 1u : 0u));
            C(c->open_block_index == ARMITO_IR_INDEX_INVALID);
            C(c->state == (scope == 4 ?
                ARMITO_IR_EMITTING : ARMITO_IR_READY));
            C(ArmitoIRContextValidate(c) == ARMITO_IR_SUCCESS);

            for (unsigned j = i + 1; j < 8; j++) {
                C(contexts[j].type_count == 1);
                C(contexts[j].value_count == 3);
                C(contexts[j].operation_count == 1);
                C(contexts[j].block_count == 1);
                C(contexts[j].register_count == 1);
            }
        }
    }

    ArmitoIRContext *c = &contexts[0];

    populate(c);
    C(ArmitoIRContextResetDependencies(c,
        (ArmitoIRResetScope)255) == ARMITO_IR_INVALID_ARGUMENT);
    C(c->operation_count == 1);
    C(c->state == ARMITO_IR_EMITTING);

    C(ArmitoIRContextFinalize(c) == ARMITO_IR_SUCCESS);
    for (unsigned i = 0; i < 5; i++)
        C(ArmitoIRContextResetDependencies(c,
            (ArmitoIRResetScope)i) == ARMITO_IR_INVALID_STATE);

    C(ArmitoIRContextReset(c) == ARMITO_IR_SUCCESS);

    populate(c);
    c->operations[0].input_count = 255;
    C(ArmitoIRContextFinalize(c) == ARMITO_IR_SEMANTIC_ERROR);

    for (unsigned i = 0; i < 5; i++)
        C(ArmitoIRContextResetDependencies(c,
            (ArmitoIRResetScope)i) == ARMITO_IR_INVALID_STATE);

    C(ArmitoIRContextReset(c) == ARMITO_IR_SUCCESS);

    printf("UIR_DEPENDENCY_SCOPES=5\n");
    printf("UIR_DEPENDENCY_CONTEXTS=8\n");
    printf("UIR_DEPENDENCY_ROUNDS=10000\n");
    printf("UIR_DEPENDENCY_ISOLATION=PASS\n");
    printf("UIR_DEPENDENCY_CASCADE=PASS\n");
    printf("UIR_DEPENDENCY_STATE_PROTECTION=PASS\n");
    printf("UIR_DEPENDENCY_TEST=%lu PASS / 0 FAIL\n", checks);
    return EXIT_SUCCESS;
}
