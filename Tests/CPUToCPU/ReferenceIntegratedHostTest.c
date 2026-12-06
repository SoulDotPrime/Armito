#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../CPUToCPU/Includes/ReferenceDispatch.h"

static ArmitoIRContext ir;
static AppleMMU mmu;
static MemoryBus bus;
static uint8_t ram[APPLE_MMU_PAGE_SIZE];
static unsigned checks;

#define CHECK(x) do { \
    ++checks; \
    if (!(x)) { \
        fprintf(stderr, "INTEGRATED_FAIL=%d: %s\n", \
            __LINE__, #x); \
        exit(1); \
    } \
} while (0)

#define OK(x) CHECK((x) == ARMITO_IR_SUCCESS)

static int ReadPhysical(
    void *opaque, uint64_t address, uint64_t *value)
{
    return MemoryBusRead(
        opaque, address, 8, value
    ) == MEMORY_BUS_OK;
}

static ArmitoIRLabelID Build(
    ArmitoIROperationKind kind,
    uint64_t address,
    uint64_t value)
{
    ArmitoIRTypeID type;
    ArmitoIRValueID a, b, out;
    ArmitoIROperationID op;
    ArmitoIRLabelID block;

    OK(ArmitoIRContextInitialize(&ir));

    OK(ArmitoIRContextTypesRegister(
        &ir, ARMITO_IR_CLASS_INT,
        64, 1, 0, 0, "i64", &type));

    OK(ArmitoIRContextValuesDeclare(
        &ir, ARMITO_IR_VALUE_IMMEDIATE,
        type, "address", &a));

    OK(ArmitoIRContextValuesDeclare(
        &ir, ARMITO_IR_VALUE_IMMEDIATE,
        type, "value", &b));

    OK(ArmitoIRContextValuesDeclare(
        &ir, ARMITO_IR_VALUE_VIRTUAL_REGISTER,
        type, "result", &out));

    OK(ArmitoIRContextValuesSetImmediate(
        &ir, a, address));

    OK(ArmitoIRContextValuesSetImmediate(
        &ir, b, value));

    OK(ArmitoIRContextCPUStateMap(
        &ir, ARMITO_IR_REG_GPR,
        0, 64, "X0", out));

    OK(ArmitoIRContextBlockBegin(
        &ir, 0x1000, "entry", &block));

    ArmitoIRValueID inputs[] = {a, b};

    if (kind == ARMITO_IR_OP_LOAD) {
        OK(ArmitoIRContextOperationEmit(
            &ir, kind, type, out,
            inputs, 1, &op));
    } else if (kind == ARMITO_IR_OP_STORE) {
        OK(ArmitoIRContextOperationEmit(
            &ir, kind, 0, 0,
            inputs, 2, &op));
    } else {
        OK(ArmitoIRContextOperationEmit(
            &ir, kind, type, out,
            inputs, 2, &op));
    }

    OK(ArmitoIRContextBlockEnd(&ir));
    OK(ArmitoIRContextFinalize(&ir));

    return block;
}

int main(void)
{
    MemoryBusInit(&bus);

    MemoryBusRegion region = {
        .base = 0x10000,
        .size = sizeof(ram),
        .type = MEMORY_BUS_RAM,
        .permissions = MEMORY_BUS_READ | MEMORY_BUS_WRITE,
        .read_backing = ram,
        .write_backing = ram,
        .name = "IntegratedRAM"
    };

    CHECK(MemoryBusRegister(&bus, &region)
        == MEMORY_BUS_OK);

    CHECK(MemoryBusSeal(&bus));

    CHECK(AppleMMUInit(&mmu, ReadPhysical, &bus));

    AppleMMURegisters regs = {0};

    CHECK(AppleMMUConfigure(&mmu, &regs));

    ArmitoReferenceMemory memory = {
        .mmu = &mmu,
        .bus = &bus,
        .el = 1
    };

    AARCH64CPUState cpu = {0};
    ArmitoReferenceResult result;

    ArmitoReferenceOptions options = {
        .memory = &memory,
        .instruction_bytes = 4
    };

    for (uint64_t i = 0; i < 128; ++i) {
        uint64_t address = 0x10000 + i * 8;
        uint64_t value = i * UINT64_C(0x123456789);

        cpu.pc = 0x1000;

        ArmitoIRLabelID block = Build(
            ARMITO_IR_OP_STORE, address, value);

        CHECK(ArmitoReferenceExecuteExtended(
            &ir, block, &cpu, &options, &result)
            == ARMITO_REF_SUCCESS);

        CHECK(result.committed == 1);
        CHECK(cpu.pc == 0x1004);

        cpu.pc = 0x1000;
        cpu.x[0] = UINT64_MAX;

        block = Build(
            ARMITO_IR_OP_LOAD, address, 0);

        CHECK(ArmitoReferenceExecuteExtended(
            &ir, block, &cpu, &options, &result)
            == ARMITO_REF_SUCCESS);

        CHECK(cpu.x[0] == value);
        CHECK(cpu.pc == 0x1004);
    }

    cpu.pc = 0x1000;

    AARCH64CPUState previous = cpu;

    ArmitoIRLabelID block = Build(
        ARMITO_IR_OP_LOAD, 0x20000, 0);

    CHECK(ArmitoReferenceExecuteExtended(
        &ir, block, &cpu, &options, &result)
        == ARMITO_REF_MEMORY_FAULT);

    CHECK(!result.committed);
    CHECK(memcmp(&previous, &cpu, sizeof(cpu)) == 0);

    ArmitoReferenceDispatch backend = {
        .states = {&cpu},
        .memory = {&memory},
        .count = 1
    };

    ArmitoC2CEndpoint guest = {
        .architecture = ARMITO_C2C_ARCH_AARCH64,
        .cpu_count = 1
    };

    ArmitoC2CEndpoint host = {
        .architecture = ARMITO_C2C_ARCH_X86_64,
        .cpu_count = 1
    };

    ArmitoC2CContext context;

    CHECK(ArmitoC2CInitialize(
        &context, &guest, &host)
        == ARMITO_C2C_SUCCESS);

    CHECK(ArmitoC2CRegisterBackend(
        &context, ARMITO_C2C_EMULATION,
        ArmitoReferenceDispatchControlled,
        &backend) == ARMITO_C2C_SUCCESS);

    CHECK(ArmitoC2CSetBackendReady(
        &context, ARMITO_C2C_EMULATION, 1)
        == ARMITO_C2C_SUCCESS);

    block = Build(ARMITO_IR_OP_ADD, 100, 200);

    ArmitoC2CRequest request = {
        .sequence = 1,
        .cpu_id = 0,
        .kind = ARMITO_C2C_REQUEST_SYNCHRONIZE,
        .direction = ARMITO_C2C_GUEST_TO_HOST,
        .mode = ARMITO_C2C_EMULATION,
        .guest_pc = 0x1000,
        .argument = {block, 4},
        .ir = &ir
    };

    ArmitoC2CResponse response;

    CHECK(ArmitoC2CDispatch(
        &context, &request, &response)
        == ARMITO_C2C_SUCCESS);

    CHECK(cpu.x[0] == 300);
    CHECK(cpu.pc == 0x1004);
    CHECK(response.completed_operations == 1);
    CHECK(response.result[2] == 1);

    request.sequence++;
    request.kind = ARMITO_C2C_REQUEST_EXECUTE;
    request.guest_pc = cpu.pc;

    CHECK(ArmitoC2CDispatch(
        &context, &request, &response)
        == ARMITO_C2C_DENIED);

    CHECK(context.execution_authorized == 0);

    printf("C2_INTEGRATED_CHECKS=%u\n", checks);
    printf("C2_INTEGRATED_FAILURES=0\n");
    printf("C2_UIR_LOAD_STORE=PASS\n");
    printf("C2_SEQUENTIAL_PC=PASS\n");
    printf("C2_MEMORY_FAULT_ROLLBACK=PASS\n");
    printf("C2_CPUToCPU_CONTROLLED_DISPATCH=PASS\n");
    printf("C2_FIRMWARE_EXECUTION=DENIED\n");

    return 0;
}
