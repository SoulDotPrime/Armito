#include <efi.h>
#include <efilib.h>

#include "GuestMMU.h"

#define PAGE ((uint64_t)APPLE_MMU_PAGE_SIZE)
#define BIT64(N) (1ULL << (N))

#define TEST_PAGES (ARMITO_GUEST_CPU_COUNT + 2u)

static int ReadPhysical64(
    void *Opaque,
    uint64_t Address,
    uint64_t *Value
)
{
    ARMITO_GUEST_MEMORY_BUS *Bus = Opaque;

    if (!Bus || !Value || (Address & 7u))
        return 0;

    const MemoryBusRegion *Region =
        MemoryBusFind(&Bus->Bus, Address);

    if (!Region || Region->type != MEMORY_BUS_RAM)
        return 0;

    return MemoryBusRead(
        &Bus->Bus, Address, 8, Value
    ) == MEMORY_BUS_OK;
}

static EFI_STATUS RunMMUTests(
    ARMITO_GUEST_MMU *Context,
    ARMITO_GUEST_MEMORY_BUS *Bus
)
{
    uint64_t Base = Bus->RAMBase;
    uint64_t TargetA =
        Base + ARMITO_GUEST_CPU_COUNT * PAGE;
    uint64_t TargetB = TargetA + PAGE;

    uint64_t VA = 0x1234;
    uint64_t Value = 0;

    AppleMMURegisters Regs = {0};
    AppleMMUResult Result = {0};

    EFI_STATUS Status = EFI_SUCCESS;

#define CHECK(X) do { \
    if (!(X)) { \
        Print(L"APPLE_MMU_FAILED_LINE=%d\r\n", \
              __LINE__); \
        Status = EFI_COMPROMISED_DATA; \
        goto Cleanup; \
    } \
    Context->TestsPassed++; \
} while (0)

#define WRITE64(A,V) \
    CHECK(MemoryBusWrite( \
        &Bus->Bus, (A), 8, (V) \
    ) == MEMORY_BUS_OK)

    /*
     * 25-bit VA, 16 KiB granule, 48-bit PA.
     * A single L3 root table per CPU.
     */

    Regs.sctlr = 1;
    Regs.tcr =
        39ULL |
        (2ULL << 14) |
        (39ULL << 16) |
        (1ULL << 30) |
        (5ULL << 32);

    Regs.mair = 0xFF;

    for (UINTN I = 0;
         I < ARMITO_GUEST_CPU_COUNT;
         I++) {

        AppleMMU *MMU = &Context->Contexts[I];

        uint64_t Root = Base + I * PAGE;
        uint64_t Target = (I & 1)
            ? TargetB : TargetA;

        uint64_t Descriptor =
            Target | 3ULL |
            BIT64(10) | BIT64(6);

        CHECK(AppleMMUInit(
            MMU, ReadPhysical64, Bus
        ));

        /*
         * Translation disabled: identity mapping.
         */

        CHECK(AppleMMUTranslate(
            MMU, Target, 1,
            APPLE_MMU_READ, &Result
        ) == APPLE_MMU_OK);

        CHECK(Result.physical == Target);

        WRITE64(Root, Descriptor);

        Regs.ttbr0 = Root;
        Regs.ttbr1 = Root;

        CHECK(AppleMMUConfigure(MMU, &Regs));

        CHECK(AppleMMUTranslate(
            MMU, VA, 1,
            APPLE_MMU_READ, &Result
        ) == APPLE_MMU_OK);

        CHECK(Result.physical == Target + VA);
        CHECK(Result.mapping_size == PAGE);
        CHECK(Result.level == 3);
        CHECK(Result.attribute == 0xFF);

        CHECK(AppleMMUTranslate(
            MMU, VA, 1,
            APPLE_MMU_WRITE, &Result
        ) == APPLE_MMU_OK);

        CHECK(MMU->hits == 1);
        CHECK(MMU->walks == 1);

        CHECK(AppleMMUTranslate(
            MMU, VA, 0,
            APPLE_MMU_EXECUTE, &Result
        ) == APPLE_MMU_OK);

        /*
         * Upper virtual address range / TTBR1.
         */

        CHECK(AppleMMUTranslate(
            MMU,
            0xFFFFFFFFFE000000ULL + VA,
            1, APPLE_MMU_READ, &Result
        ) == APPLE_MMU_OK);

        CHECK(Result.physical == Target + VA);

        /*
         * Read-only page.
         */

        WRITE64(Root, Descriptor | BIT64(7));

        AppleMMUInvalidateAll(MMU);

        CHECK(AppleMMUTranslate(
            MMU, VA, 1,
            APPLE_MMU_WRITE, &Result
        ) == APPLE_MMU_PERMISSION_FAULT);

        /*
         * EL0 access denied.
         */

        WRITE64(Root, Descriptor & ~BIT64(6));

        AppleMMUInvalidateAll(MMU);

        CHECK(AppleMMUTranslate(
            MMU, VA, 0,
            APPLE_MMU_READ, &Result
        ) == APPLE_MMU_PERMISSION_FAULT);

        /*
         * Privileged execute-never.
         */

        WRITE64(Root, Descriptor | BIT64(53));

        AppleMMUInvalidateAll(MMU);

        CHECK(AppleMMUTranslate(
            MMU, VA, 1,
            APPLE_MMU_EXECUTE, &Result
        ) == APPLE_MMU_PERMISSION_FAULT);

        /*
         * Access flag fault.
         */

        WRITE64(Root, Descriptor & ~BIT64(10));

        AppleMMUInvalidateAll(MMU);

        CHECK(AppleMMUTranslate(
            MMU, VA, 1,
            APPLE_MMU_READ, &Result
        ) == APPLE_MMU_ACCESS_FAULT);

        /*
         * Invalid descriptor.
         */

        WRITE64(Root, 0);

        AppleMMUInvalidateAll(MMU);

        CHECK(AppleMMUTranslate(
            MMU, VA, 1,
            APPLE_MMU_READ, &Result
        ) == APPLE_MMU_TRANSLATION_FAULT);

        /*
         * Unmapped page table.
         */

        Regs.ttbr0 = Base + Bus->RAMBytes;

        CHECK(AppleMMUConfigure(MMU, &Regs));

        CHECK(AppleMMUTranslate(
            MMU, VA, 1,
            APPLE_MMU_READ, &Result
        ) == APPLE_MMU_EXTERNAL_FAULT);

        /*
         * Restore initial mapping.
         */

        Regs.ttbr0 = Root;

        WRITE64(Root, Descriptor);

        CHECK(AppleMMUConfigure(MMU, &Regs));

        CHECK(AppleMMUTranslate(
            MMU, VA, 1,
            APPLE_MMU_READ, &Result
        ) == APPLE_MMU_OK);

        /*
         * Verify targeted TLB invalidation.
         */

        uint64_t NewTarget =
            Target == TargetA ? TargetB : TargetA;

        WRITE64(
            Root,
            NewTarget | 3ULL |
            BIT64(10) | BIT64(6)
        );

        AppleMMUInvalidateVA(MMU, VA);

        CHECK(AppleMMUTranslate(
            MMU, VA, 1,
            APPLE_MMU_READ, &Result
        ) == APPLE_MMU_OK);

        CHECK(Result.physical == NewTarget + VA);

        /*
         * Translated physical memory access.
         */

        uint64_t Pattern =
            0x41524D49544F0000ULL | I;

        WRITE64(Result.physical, Pattern);

        CHECK(MemoryBusRead(
            &Bus->Bus,
            NewTarget + VA,
            8, &Value
        ) == MEMORY_BUS_OK);

        CHECK(Value == Pattern);

        WRITE64(Root, Descriptor);

        AppleMMUInvalidateAll(MMU);
    }

    /*
     * Verify all eight contexts remain independent
     * after every context has been configured.
     */

    for (UINTN I = 0;
         I < ARMITO_GUEST_CPU_COUNT;
         I++) {

        AppleMMU *MMU = &Context->Contexts[I];

        CHECK(MMU->regs.ttbr0 == Base + I * PAGE);

        CHECK(AppleMMUTranslate(
            MMU, VA, 1,
            APPLE_MMU_READ, &Result
        ) == APPLE_MMU_OK);

        CHECK(Result.physical ==
            ((I & 1) ? TargetB : TargetA) + VA);

        Context->TestHits += MMU->hits;
        Context->TestMisses += MMU->misses;
        Context->TestWalks += MMU->walks;
        Context->TestFaults += MMU->faults;
    }

Cleanup:

    /*
     * Destroy synthetic page tables and data.
     * No test mapping survives initialization.
     */

    for (uint64_t Offset = 0;
         Offset < TEST_PAGES * PAGE;
         Offset += 8) {

        if (MemoryBusWrite(
            &Bus->Bus, Base + Offset, 8, 0
        ) != MEMORY_BUS_OK)
            Status = EFI_DEVICE_ERROR;
    }

    for (UINTN I = 0;
         I < ARMITO_GUEST_CPU_COUNT;
         I++) {

        if (!AppleMMUInit(
            &Context->Contexts[I],
            ReadPhysical64,
            Bus
        ))
            Status = EFI_DEVICE_ERROR;
    }

#undef WRITE64
#undef CHECK

    return Status;
}

EFI_STATUS ArmitoGuestMMUInitialize(
    ARMITO_GUEST_MMU *Context,
    ARMITO_GUEST_MEMORY_BUS *Bus,
    const ARMITO_GUEST_CPU_STATE *CPUState
)
{
    if (!Context || !Bus || !CPUState)
        return EFI_INVALID_PARAMETER;

    if (Context->Initialized)
        return EFI_ALREADY_STARTED;

    if (!Bus->Initialized ||
        !Bus->Validated ||
        !CPUState->Initialized ||
        !CPUState->Validated ||
        CPUState->CPUCount != ARMITO_GUEST_CPU_COUNT ||
        Bus->RAMBytes < TEST_PAGES * PAGE)
        return EFI_NOT_READY;

    SetMem(Context, sizeof(*Context), 0);

    EFI_STATUS Status = RunMMUTests(Context, Bus);

    if (EFI_ERROR(Status))
        return Status;

    Context->ContextCount = ARMITO_GUEST_CPU_COUNT;
    Context->Initialized = TRUE;
    Context->Validated = TRUE;
    Context->SemanticExecutionAuthorized = FALSE;

    return EFI_SUCCESS;
}

VOID ArmitoGuestMMUPrint(
    const ARMITO_GUEST_MMU *Context
)
{
    Print(L"\r\n========== APPLE MMU ==========\r\n");

    Print(L"APPLE_MMU_IMPLEMENTATION=ORIGINAL\r\n");

    Print(L"APPLE_MMU_CONTEXTS=%d\r\n",
          Context->ContextCount);

    Print(L"APPLE_MMU_PAGE_BYTES=%d\r\n",
          APPLE_MMU_PAGE_SIZE);

    Print(L"APPLE_MMU_TLB_PER_CPU=%d\r\n",
          APPLE_TLB_ENTRIES);

    Print(L"APPLE_MMU_TOTAL_TLB_ENTRIES=%d\r\n",
          Context->ContextCount * APPLE_TLB_ENTRIES);

    Print(L"APPLE_MMU_STATE_BYTES=%d\r\n",
          sizeof(Context->Contexts));

    Print(L"APPLE_MMU_TESTS_PASSED=%d\r\n",
          Context->TestsPassed);

    Print(L"APPLE_MMU_TEST_HITS=%ld\r\n",
          Context->TestHits);

    Print(L"APPLE_MMU_TEST_MISSES=%ld\r\n",
          Context->TestMisses);

    Print(L"APPLE_MMU_TEST_WALKS=%ld\r\n",
          Context->TestWalks);

    Print(L"APPLE_MMU_TEST_FAULTS=%ld\r\n",
          Context->TestFaults);

    Print(L"APPLE_MMU_VALIDATED=%s\r\n",
          Context->Validated ? L"YES" : L"NO");

    Print(L"APPLE_MMU_MEMORY_BUS=CONNECTED\r\n");
    Print(L"APPLE_MMU_CONTEXT_ISOLATION=PASS\r\n");
    Print(L"APPLE_MMU_TLB_INVALIDATION=PASS\r\n");
    Print(L"APPLE_MMU_PERMISSION_SELFTEST=PASS\r\n");
    Print(L"APPLE_MMU_FAULT_SELFTEST=PASS\r\n");
    Print(L"APPLE_MMU_TEST_MAPPINGS_REMOVED=YES\r\n");
    Print(L"APPLE_MMU_SYSREG_BINDING=PENDING\r\n");
    Print(L"APPLE_MMU_EXECUTION_AUTHORIZED=NO\r\n");
}
