#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../CPUToCPU/Includes/ReferenceMemory.h"

static MemoryBus bus;
static AppleMMU mmu;
static uint8_t ram[APPLE_MMU_PAGE_SIZE];
static unsigned checks;

#define CHECK(x) do { \
    ++checks; \
    if (!(x)) { \
        fprintf(stderr, "MEMORY_FAIL=%d: %s\n", \
            __LINE__, #x); \
        exit(1); \
    } \
} while (0)

static int ReadPhysical(
    void *opaque,
    uint64_t address,
    uint64_t *value
)
{
    return MemoryBusRead(
        opaque, address, 8, value
    ) == MEMORY_BUS_OK;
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
        .name = "ReferenceRAM"
    };

    CHECK(MemoryBusRegister(&bus, &region)
        == MEMORY_BUS_OK);

    CHECK(MemoryBusSeal(&bus));

    CHECK(AppleMMUInit(
        &mmu, ReadPhysical, &bus));

    AppleMMURegisters regs = {0};

    CHECK(AppleMMUConfigure(&mmu, &regs));

    ArmitoReferenceMemory memory = {
        .mmu = &mmu,
        .bus = &bus,
        .el = 1
    };

    for (uint32_t size = 1; size <= 8; size *= 2) {
        uint64_t mask = size == 8
            ? UINT64_MAX
            : (UINT64_C(1) << (size * 8)) - 1;

        for (uint64_t i = 0; i < 128; ++i) {
            uint64_t address = 0x10000 + i * 8;
            uint64_t expected =
                (i * UINT64_C(0x123456789abcdef)) & mask;

            uint64_t result = UINT64_MAX;

            CHECK(ArmitoReferenceMemoryWrite(
                &memory, address, size, expected)
                == ARMITO_REFMEM_OK);

            CHECK(ArmitoReferenceMemoryRead(
                &memory, address, size, &result)
                == ARMITO_REFMEM_OK);

            CHECK(result == expected);
        }
    }

    uint64_t result = 0xabcdef;

    CHECK(ArmitoReferenceMemoryRead(
        &memory, 0x20000, 8, &result)
        == ARMITO_REFMEM_ACCESS_FAULT);

    CHECK(result == 0xabcdef);

    CHECK(ArmitoReferenceMemoryWrite(
        &memory, 0x10001, 8, 0)
        == ARMITO_REFMEM_UNSUPPORTED);

    CHECK(ArmitoReferenceMemoryRead(
        &memory, UINT64_MAX, 8, &result)
        == ARMITO_REFMEM_INVALID);

    CHECK(ArmitoReferenceMemoryRead(
        &memory, 0x10000, 3, &result)
        == ARMITO_REFMEM_INVALID);

    printf("C2_REFERENCE_MEMORY_CHECKS=%u\n", checks);
    printf("C2_REFERENCE_MEMORY_FAILURES=0\n");
    printf("C2_REFERENCE_RAM_ACCESS=PASS\n");
    printf("C2_REFERENCE_MEMORY_FAULTS=PASS\n");

    return 0;
}
