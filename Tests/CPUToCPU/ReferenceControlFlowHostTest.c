#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../CPUToCPU/Includes/ReferenceExecution.h"

static ArmitoIRContext ir;
static unsigned checks;

#define CHECK(x) do { \
    ++checks; \
    if (!(x)) { \
        fprintf(stderr, "FLOW_FAIL=%d: %s\n", \
            __LINE__, #x); \
        exit(1); \
    } \
} while (0)

#define OK(x) CHECK((x) == ARMITO_IR_SUCCESS)

static void TestFlow(
    ArmitoIROperationKind kind,
    uint64_t input,
    uint64_t expected,
    ArmitoReferenceStatus expected_status)
{
    AARCH64CPUState cpu, original;
    ArmitoReferenceResult result;

    ArmitoIRTypeID type;
    ArmitoIRValueID value;
    ArmitoIRLabelID entry, yes, no;
    ArmitoIROperationID operation, unused;

    memset(&cpu, 0, sizeof(cpu));

    cpu.pc = 0x1000;
    cpu.x[0] = 0x12345678;
    cpu.nzcv = 5;

    memcpy(&original, &cpu, sizeof(cpu));

    OK(ArmitoIRContextInitialize(&ir));

    OK(ArmitoIRContextTypesRegister(
        &ir, ARMITO_IR_CLASS_INT,
        64, 1, 0, 0, "i64", &type));

    OK(ArmitoIRContextValuesDeclare(
        &ir, ARMITO_IR_VALUE_IMMEDIATE,
        type, "input", &value));

    OK(ArmitoIRContextValuesSetImmediate(
        &ir, value, input));

    OK(ArmitoIRContextBlockBegin(
        &ir, 0x1000, "entry", &entry));

    unsigned count = kind == ARMITO_IR_OP_BRANCH
        ? 0u : 1u;

    OK(ArmitoIRContextOperationEmit(
        &ir, kind, 0, 0,
        count ? &value : NULL,
        (uint8_t)count, &operation));

    OK(ArmitoIRContextBlockEnd(&ir));

    OK(ArmitoIRContextBlockBegin(
        &ir, 0x2000, "true", &yes));

    OK(ArmitoIRContextOperationEmit(
        &ir, ARMITO_IR_OP_NOP,
        0, 0, NULL, 0, &unused));

    OK(ArmitoIRContextBlockEnd(&ir));

    OK(ArmitoIRContextBlockBegin(
        &ir, 0x3000, "false", &no));

    OK(ArmitoIRContextOperationEmit(
        &ir, ARMITO_IR_OP_NOP,
        0, 0, NULL, 0, &unused));

    OK(ArmitoIRContextBlockEnd(&ir));

    if (kind == ARMITO_IR_OP_BRANCH)
        OK(ArmitoIRContextOperationSetTarget(
            &ir, operation, yes, 0));

    if (kind == ARMITO_IR_OP_BRANCH_CONDITIONAL)
        OK(ArmitoIRContextOperationSetTarget(
            &ir, operation, yes, no));

    OK(ArmitoIRContextFinalize(&ir));

    CHECK(ArmitoReferenceExecute(
        &ir, entry, &cpu, &result)
        == expected_status);

    CHECK(cpu.pc == expected);
    CHECK(cpu.x[0] == original.x[0]);
    CHECK(cpu.nzcv == original.nzcv);

    if (expected_status == ARMITO_REF_SUCCESS) {
        CHECK(result.committed == 1);
        CHECK(result.completed_operations == 1);
        CHECK(result.final_pc == expected);
    } else {
        CHECK(result.committed == 0);
        CHECK(memcmp(&cpu, &original, sizeof(cpu)) == 0);
    }
}

int main(void)
{
    TestFlow(
        ARMITO_IR_OP_BRANCH,
        0, 0x2000, ARMITO_REF_SUCCESS);

    TestFlow(
        ARMITO_IR_OP_BRANCH_CONDITIONAL,
        0, 0x3000, ARMITO_REF_SUCCESS);

    TestFlow(
        ARMITO_IR_OP_BRANCH_CONDITIONAL,
        1, 0x2000, ARMITO_REF_SUCCESS);

    TestFlow(
        ARMITO_IR_OP_BRANCH_INDIRECT,
        0x4000, 0x4000, ARMITO_REF_SUCCESS);

    TestFlow(
        ARMITO_IR_OP_RETURN,
        0x5000, 0x5000, ARMITO_REF_SUCCESS);

    TestFlow(
        ARMITO_IR_OP_BRANCH_INDIRECT,
        0x4001, 0x1000, ARMITO_REF_INVALID_STATE);

    TestFlow(
        ARMITO_IR_OP_RETURN,
        0x5002, 0x1000, ARMITO_REF_INVALID_STATE);

    for (uint64_t i = 0; i < 128; ++i) {
        TestFlow(
            ARMITO_IR_OP_BRANCH_CONDITIONAL,
            i, i ? 0x2000 : 0x3000,
            ARMITO_REF_SUCCESS);

        TestFlow(
            ARMITO_IR_OP_BRANCH_INDIRECT,
            0x8000 + i * 4,
            0x8000 + i * 4,
            ARMITO_REF_SUCCESS);
    }

    printf("C2_CONTROL_FLOW_CHECKS=%u\n", checks);
    printf("C2_CONTROL_FLOW_FAILURES=0\n");
    printf("C2_DIRECT_BRANCH=PASS\n");
    printf("C2_CONDITIONAL_BRANCH=PASS\n");
    printf("C2_INDIRECT_BRANCH=PASS\n");
    printf("C2_EXPLICIT_RETURN=PASS\n");
    printf("C2_PC_ALIGNMENT=PASS\n");
    printf("C2_CONTROL_FLOW_ROLLBACK=PASS\n");

    return 0;
}
