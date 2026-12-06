#include <efi.h>
#include <efilib.h>

#include "GuestAIC.h"

static AppleAIC TestController;
static AppleMemoryBus TestBridge;
static MemoryBus TestBus;
static AppleSMP TestSMP;

static EFI_STATUS RunAICTests(
    ARMITO_GUEST_AIC *Context
)
{
    uint64_t Value = 0;

    EFI_STATUS Result = EFI_SUCCESS;

#define CHECK(X) \
    do { \
        if (!(X)) { \
            Print(L"APPLE_AIC_FAILED_LINE=%d\r\n", __LINE__); \
            Result = EFI_COMPROMISED_DATA; \
            goto Cleanup; \
        } \
        Context->TestsPassed++; \
    } while (0)

    MemoryBusInit(&TestBus);
    AppleAICInit(&TestController);

    CHECK(AppleSMPInit(&TestSMP));

    CHECK(AppleMemoryBusAttachAIC(
        &TestBridge,
        &TestBus,
        &TestController,
        &TestSMP,
        0
    ) == MEMORY_BUS_OK);

    CHECK(TestBus.count == 1);

    CHECK(MemoryBusOrderDevices(
        &TestBus,
        MEMORY_BUS_ORDER_SYSTEM,
        MEMORY_BUS_READ | MEMORY_BUS_WRITE
    ) == MEMORY_BUS_INVALID);

    CHECK(MemoryBusCompleteDevices(
        &TestBus,
        MEMORY_BUS_ORDER_SYSTEM,
        MEMORY_BUS_READ | MEMORY_BUS_WRITE
    ) == MEMORY_BUS_INVALID);

    CHECK(MemoryBusSeal(&TestBus));
    CHECK(TestBus.sealed);


    CHECK(MemoryBusRead(
        &TestBus,
        APPLE_AIC_BASE + APPLE_AIC_MAX_IRQ,
        4,
        &Value
    ) == MEMORY_BUS_OK);

    CHECK(Value == APPLE_AIC_IRQS);

    CHECK(AppleAICPending(&TestController) == -1);

    CHECK(MemoryBusWrite(
        &TestBus,
        APPLE_AIC_BASE + APPLE_AIC_CONFIG,
        4,
        APPLE_AIC_ENABLE
    ) == MEMORY_BUS_OK);

    for (uint32_t IRQ = 0; IRQ < APPLE_AIC_IRQS; IRQ++) {

        uint32_t Word = IRQ / 32u;
        uint32_t Bit = 1u << (IRQ % 32u);

        CHECK(MemoryBusWrite(
            &TestBus,
            APPLE_AIC_BASE +
            APPLE_AIC_MASK_CLEAR + Word * 4u,
            4,
            Bit
        ) == MEMORY_BUS_OK);

        CHECK(AppleMemoryBusSetIRQ(
            &TestBridge,
            IRQ,
            1
        ) == MEMORY_BUS_OK);

        CHECK(AppleAICPending(&TestController) ==
              (int32_t)IRQ);

        CHECK(AppleSMPIRQLevel(&TestSMP, 0) == 1);

        CHECK(MemoryBusOrderDevices(
            &TestBus,
            MEMORY_BUS_ORDER_SYSTEM,
            MEMORY_BUS_READ | MEMORY_BUS_WRITE
        ) == MEMORY_BUS_OK);

        CHECK(MemoryBusCompleteDevices(
            &TestBus,
            MEMORY_BUS_ORDER_SYSTEM,
            MEMORY_BUS_READ | MEMORY_BUS_WRITE
        ) == MEMORY_BUS_OK);

        CHECK(AppleAICPending(&TestController) ==
              (int32_t)IRQ);

        CHECK(MemoryBusRead(
            &TestBus,
            APPLE_AIC_BASE + APPLE_AIC_IACK,
            4,
            &Value
        ) == MEMORY_BUS_OK);

        CHECK(Value == (APPLE_AIC_EVENT_IRQ | IRQ));

        CHECK(AppleAICPending(&TestController) == -1);

        CHECK(AppleSMPIRQLevel(&TestSMP, 0) == 0);

        CHECK(AppleMemoryBusSetIRQ(
            &TestBridge,
            IRQ,
            0
        ) == MEMORY_BUS_OK);

        Context->IRQRoutesTested++;
    }

    CHECK(AppleMemoryBusSetIRQ(
        &TestBridge,
        APPLE_AIC_IRQS,
        1
    ) != MEMORY_BUS_OK);

    CHECK(MemoryBusRead(
        &TestBus,
        APPLE_AIC_BASE + APPLE_AIC_CONFIG,
        8,
        &Value
    ) != MEMORY_BUS_OK);

    CHECK(MemoryBusRead(
        &TestBus,
        APPLE_AIC_BASE + APPLE_AIC_MMIO_SIZE,
        4,
        &Value
    ) == MEMORY_BUS_UNMAPPED);

Cleanup:

    SetMem(&TestBus, sizeof(TestBus), 0);
    SetMem(&TestBridge, sizeof(TestBridge), 0);
    SetMem(&TestController, sizeof(TestController), 0);
    SetMem(&TestSMP, sizeof(TestSMP), 0);

#undef CHECK

    return Result;
}

EFI_STATUS ArmitoGuestAICInitialize(
    ARMITO_GUEST_AIC *Context,
    ARMITO_GUEST_MEMORY_BUS *Memory,
    ARMITO_GUEST_CPU_STATE *CPU
)
{
    if (!Context || !Memory || !CPU)
        return EFI_INVALID_PARAMETER;

    if (Context->Initialized)
        return EFI_ALREADY_STARTED;

    if (!Memory->Initialized ||
        !Memory->Validated ||
        !CPU->Initialized ||
        !CPU->Validated ||
        !CPU->SMPValidated ||
        Memory->Bus.sealed)
        return EFI_NOT_READY;

    SetMem(Context, sizeof(*Context), 0);

    EFI_STATUS Status = RunAICTests(Context);

    if (EFI_ERROR(Status))
        return Status;

    AppleAICInit(&Context->Controller);

    if (AppleMemoryBusAttachAIC(
        &Context->Bridge,
        &Memory->Bus,
        &Context->Controller,
        &CPU->SMP,
        0
    ) != MEMORY_BUS_OK)
        return EFI_DEVICE_ERROR;

    Context->Initialized = TRUE;
    Context->Validated = TRUE;

    return EFI_SUCCESS;
}

VOID ArmitoGuestAICPrint(
    const ARMITO_GUEST_AIC *Context
)
{
    Print(L"\r\n========== GUEST APPLE AIC ==========\r\n");

    Print(L"APPLE_AIC_IMPLEMENTATION=ORIGINAL_ARCHITECTURE\r\n");

    Print(L"APPLE_AIC_MMIO_BASE=0x%lx\r\n",
          (UINT64)APPLE_AIC_BASE);

    Print(L"APPLE_AIC_MMIO_BYTES=%d\r\n",
          APPLE_AIC_MMIO_SIZE);

    Print(L"APPLE_AIC_IRQ_COUNT=%d\r\n",
          APPLE_AIC_IRQS);

    Print(L"APPLE_AIC_TESTS_PASSED=%d\r\n",
          Context->TestsPassed);

    Print(L"APPLE_AIC_IRQ_ROUTES_TESTED=%d\r\n",
          Context->IRQRoutesTested);

    Print(L"APPLE_AIC_INITIALIZED=%s\r\n",
          Context->Initialized ? L"YES" : L"NO");

    Print(L"APPLE_AIC_VALIDATED=%s\r\n",
          Context->Validated ? L"YES" : L"NO");

    Print(L"APPLE_AIC_IRQ_TARGET_CPU=0\r\n");
    Print(L"APPLE_AIC_GUEST_EXECUTION_AUTHORIZED=NO\r\n");
}
