#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../CPUToCPU/Includes/ReferenceExecution.h"

static unsigned checks;
static ArmitoIRContext ir;

#define CHECK(x) do { \
    ++checks; \
    if (!(x)) { \
        fprintf(stderr, "C2_FAIL_LINE=%d: %s\n", __LINE__, #x); \
        exit(1); \
    } \
} while (0)

#define IR_OK(x) CHECK((x) == ARMITO_IR_SUCCESS)

static uint64_t Execute(
    ArmitoIROperationKind kind,
    unsigned width,
    uint64_t a,
    uint64_t b,
    uint8_t flag_mask,
    uint8_t expected_flags,
    uint64_t expected)
{
    AARCH64CPUState cpu;
    ArmitoReferenceResult result;
    ArmitoIRTypeID type;
    ArmitoIRValueID va, vb, vr;
    ArmitoIROperationID op;
    ArmitoIRLabelID block;

    CHECK(AARCH64CPUStateReset(&cpu)
        == AARCH64_CPU_STATE_SUCCESS);

    cpu.pc = 0x1000;
    cpu.x[0] = UINT64_MAX;

    IR_OK(ArmitoIRContextInitialize(&ir));

    IR_OK(ArmitoIRContextTypesRegister(
        &ir, ARMITO_IR_CLASS_INT,
        (uint16_t)width, 1, 0, 0, "integer", &type));

    IR_OK(ArmitoIRContextValuesDeclare(
        &ir, ARMITO_IR_VALUE_IMMEDIATE,
        type, "a", &va));

    IR_OK(ArmitoIRContextValuesDeclare(
        &ir, ARMITO_IR_VALUE_IMMEDIATE,
        type, "b", &vb));

    IR_OK(ArmitoIRContextValuesDeclare(
        &ir, ARMITO_IR_VALUE_VIRTUAL_REGISTER,
        type, "result", &vr));

    IR_OK(ArmitoIRContextValuesSetImmediate(&ir, va, a));
    IR_OK(ArmitoIRContextValuesSetImmediate(&ir, vb, b));

    IR_OK(ArmitoIRContextCPUStateMap(
        &ir, ARMITO_IR_REG_GPR, 0,
        (uint16_t)width, "X0", vr));

    IR_OK(ArmitoIRContextBlockBegin(
        &ir, cpu.pc, "scalar", &block));

    ArmitoIRValueID inputs[] = {va, vb};

    unsigned count =
        kind == ARMITO_IR_OP_NEG ||
        kind == ARMITO_IR_OP_NOT ||
        kind == ARMITO_IR_OP_MOVE ||
        kind == ARMITO_IR_OP_CMP_ZERO
            ? 1u : 2u;

    IR_OK(ArmitoIRContextOperationEmit(
        &ir, kind, type, vr,
        inputs, (uint8_t)count, &op));

    if (flag_mask)
        IR_OK(ArmitoIRContextOperationSetFlags(
            &ir, op, flag_mask));

    IR_OK(ArmitoIRContextBlockEnd(&ir));
    IR_OK(ArmitoIRContextFinalize(&ir));

    CHECK(ArmitoReferenceExecute(
        &ir, block, &cpu, &result)
        == ARMITO_REF_SUCCESS);

    CHECK(result.committed == 1);
    CHECK(result.completed_operations == 1);
    CHECK(cpu.x[0] == expected);
    CHECK(cpu.nzcv == expected_flags);
    CHECK(cpu.pc == 0x1000);

    return cpu.x[0];
}

static void TestRollback(void)
{
    AARCH64CPUState cpu, original;
    ArmitoReferenceResult result;
    ArmitoIRTypeID type;
    ArmitoIRValueID a, b, out;
    ArmitoIRLabelID block;
    ArmitoIROperationID op;

    memset(&cpu, 0, sizeof(cpu));

    cpu.pc = 0x2000;
    cpu.x[0] = 77;
    cpu.nzcv = 5;

    memcpy(&original, &cpu, sizeof(cpu));

    IR_OK(ArmitoIRContextInitialize(&ir));

    IR_OK(ArmitoIRContextTypesRegister(
        &ir, ARMITO_IR_CLASS_INT,
        64, 1, 0, 0, "i64", &type));

    IR_OK(ArmitoIRContextValuesDeclare(
        &ir, ARMITO_IR_VALUE_IMMEDIATE, type, "a", &a));

    IR_OK(ArmitoIRContextValuesDeclare(
        &ir, ARMITO_IR_VALUE_IMMEDIATE, type, "b", &b));

    IR_OK(ArmitoIRContextValuesDeclare(
        &ir, ARMITO_IR_VALUE_VIRTUAL_REGISTER,
        type, "out", &out));

    IR_OK(ArmitoIRContextValuesSetImmediate(&ir, a, 100));
    IR_OK(ArmitoIRContextValuesSetImmediate(&ir, b, 200));

    IR_OK(ArmitoIRContextCPUStateMap(
        &ir, ARMITO_IR_REG_GPR, 0, 64, "X0", out));

    IR_OK(ArmitoIRContextBlockBegin(
        &ir, cpu.pc, "rollback", &block));

    ArmitoIRValueID inputs[] = {a, b};

    IR_OK(ArmitoIRContextOperationEmit(
        &ir, ARMITO_IR_OP_ADD,
        type, out, inputs, 2, &op));

    IR_OK(ArmitoIRContextOperationSetFlags(&ir, op, 15));

    IR_OK(ArmitoIRContextOperationEmit(
        &ir, ARMITO_IR_OP_RETURN,
        0, 0, NULL, 0, &op));

    IR_OK(ArmitoIRContextBlockEnd(&ir));
    IR_OK(ArmitoIRContextFinalize(&ir));

    CHECK(ArmitoReferenceExecute(
        &ir, block, &cpu, &result)
        == ARMITO_REF_UNSUPPORTED);

    CHECK(result.committed == 0);
    CHECK(result.completed_operations == 1);
    CHECK(result.failed_operation == op);
    CHECK(memcmp(&cpu, &original, sizeof(cpu)) == 0);

    CHECK(ArmitoReferenceExecute(
        &ir, 0, &cpu, &result)
        == ARMITO_REF_INVALID_ARGUMENT);

    CHECK(memcmp(&cpu, &original, sizeof(cpu)) == 0);
}

int main(void)
{
    Execute(ARMITO_IR_OP_ADD, 64, UINT64_MAX, 1,
        15, 6, 0);

    Execute(ARMITO_IR_OP_ADD, 64, INT64_MAX, 1,
        15, 9, UINT64_C(0x8000000000000000));

    Execute(ARMITO_IR_OP_SUB, 64, 0, 1,
        15, 8, UINT64_MAX);

    Execute(ARMITO_IR_OP_SUB, 64, 5, 5,
        15, 6, 0);

    Execute(ARMITO_IR_OP_ADD, 32, UINT32_MAX, 1,
        15, 6, 0);

    Execute(ARMITO_IR_OP_DIV_SIGNED, 64,
        UINT64_C(0x8000000000000000), UINT64_MAX,
        0, 0, UINT64_C(0x8000000000000000));

    Execute(ARMITO_IR_OP_DIV_UNSIGNED, 64,
        123, 0, 0, 0, 0);

    Execute(ARMITO_IR_OP_ASR, 64,
        UINT64_C(0x8000000000000000), 63,
        0, 0, UINT64_MAX);

    Execute(ARMITO_IR_OP_ROR, 64,
        1, 1, 0, 0, UINT64_C(0x8000000000000000));

    Execute(ARMITO_IR_OP_CMP_LT_SIGNED, 64,
        UINT64_MAX, 0, 0, 0, 1);

    Execute(ARMITO_IR_OP_CMP_LT_UNSIGNED, 64,
        UINT64_MAX, 0, 0, 0, 0);

    Execute(ARMITO_IR_OP_AND, 64,
        0xf0, 0x0f, 15, 4, 0);

    Execute(ARMITO_IR_OP_NOT, 32,
        0, 0, 0, 0, UINT32_MAX);

    for (uint64_t i = 0; i < 128; ++i) {
        uint64_t a = i * UINT64_C(0x102030405060708);
        uint64_t b = i * UINT64_C(0x987654321);

        Execute(ARMITO_IR_OP_ADD, 64,
            a, b, 0, 0, a + b);

        Execute(ARMITO_IR_OP_SUB, 64,
            a, b, 0, 0, a - b);

        Execute(ARMITO_IR_OP_MUL, 64,
            a, b, 0, 0, a * b);

        Execute(ARMITO_IR_OP_XOR, 64,
            a, b, 0, 0, a ^ b);

        Execute(ARMITO_IR_OP_OR, 64,
            a, b, 0, 0, a | b);

        Execute(ARMITO_IR_OP_SHL, 64,
            a, i, 0, 0, a << (i & 63));

        Execute(ARMITO_IR_OP_LSR, 64,
            a, i, 0, 0, a >> (i & 63));
    }

    TestRollback();

    printf("C2_REFERENCE_CHECKS=%u\n", checks);
    printf("C2_REFERENCE_FAILURES=0\n");
    printf("C2_SCALAR_REFERENCE_EXECUTION=PASS\n");
    printf("C2_TRANSACTIONAL_ROLLBACK=PASS\n");
    printf("C2_GUEST_FIRMWARE_AUTHORIZED=NO\n");

    return 0;
}
