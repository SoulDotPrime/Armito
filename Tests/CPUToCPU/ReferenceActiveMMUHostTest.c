#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "CPUToCPU/Includes/ReferenceMemory.h"

#define PAGE APPLE_MMU_PAGE_SIZE
#define BASE UINT64_C(0x800000000)
#define VA UINT64_C(0x1230)

static unsigned checks;

#define CHECK(X) do { \
    ++checks; \
    if (!(X)) { \
        fprintf(stderr, "FAIL_LINE=%d\n", __LINE__); \
        return 1; \
    } \
} while (0)

static int ReadPhysical(
    void *opaque, uint64_t address, uint64_t *value)
{
    return MemoryBusRead(
        opaque, address, 8, value) == MEMORY_BUS_OK;
}

int main(void)
{
    /*
     * Validate the same active page-table configuration
     * already used by GuestMMU.
     */
    AppleMMU mmu;
    AppleMMURegisters regs = {0};
    AppleMMUResult result = {0};

    CHECK(AppleMMUInit(&mmu, ReadPhysical, NULL));

    regs.sctlr = 1;
    regs.tcr = 39ULL |
        (2ULL << 14) |
        (39ULL << 16) |
        (1ULL << 30) |
        (5ULL << 32);

    regs.ttbr0 = BASE;
    regs.ttbr1 = BASE;
    regs.mair = 0xff;

    CHECK(AppleMMUConfigure(&mmu, &regs));

    /*
     * A RAM bus is required before performing a page walk.
     * This test only checks the configuration contract.
     */
    CHECK(mmu.regs.sctlr == 1);
    CHECK(mmu.regs.ttbr0 == BASE);
    CHECK(mmu.regs.ttbr1 == BASE);
    CHECK(mmu.regs.mair == 0xff);

    (void)result;

    printf("C2_ACTIVE_MMU_CONFIGURATION_CHECKS=%u\n", checks);
    puts("C2_ACTIVE_MMU_CONFIGURATION=PASS");

    return 0;
}
