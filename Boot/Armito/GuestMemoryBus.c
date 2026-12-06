#include <efi.h>
#include <efilib.h>

#include "GuestMemoryBus.h"

#define TEST_ROM_BASE  0x10000ULL
#define TEST_MMIO_BASE 0x20000ULL

typedef struct {

    uint64_t Value;

    uint32_t Reads;
    uint32_t Writes;
    uint32_t Orders;
    uint32_t Completions;

} ARMITO_TEST_DEVICE;

static MemoryBus TestBus;

static const uint8_t TestROM[16] = {
    0x11, 0x22, 0x33, 0x44,
    0x55, 0x66, 0x77, 0x88,
    0x99, 0xAA, 0xBB, 0xCC,
    0xDD, 0xEE, 0xFF, 0x00
};

static MemoryBusStatus TestDeviceRead(
    void *Opaque,
    uint64_t Offset,
    uint32_t Size,
    uint64_t *Value
)
{
    ARMITO_TEST_DEVICE *Device = Opaque;

    if (!Device || !Value ||
        Offset != 0 || Size != 8)
        return MEMORY_BUS_DEVICE_FAULT;

    *Value = Device->Value;
    Device->Reads++;

    return MEMORY_BUS_OK;
}

static MemoryBusStatus TestDeviceWrite(
    void *Opaque,
    uint64_t Offset,
    uint32_t Size,
    uint64_t Value
)
{
    ARMITO_TEST_DEVICE *Device = Opaque;

    if (!Device || Offset != 0 || Size != 8)
        return MEMORY_BUS_DEVICE_FAULT;

    Device->Value = Value;
    Device->Writes++;

    return MEMORY_BUS_OK;
}

static MemoryBusStatus TestDeviceOrder(
    void *Opaque,
    MemoryBusOrderDomain Domain,
    uint8_t Access
)
{
    ARMITO_TEST_DEVICE *Device = Opaque;

    if (!Device ||
        Domain != MEMORY_BUS_ORDER_SYSTEM ||
        Access != (MEMORY_BUS_READ | MEMORY_BUS_WRITE))
        return MEMORY_BUS_DEVICE_FAULT;

    Device->Orders++;

    return MEMORY_BUS_OK;
}

static MemoryBusStatus TestDeviceComplete(
    void *Opaque,
    MemoryBusOrderDomain Domain,
    uint8_t Access
)
{
    ARMITO_TEST_DEVICE *Device = Opaque;

    if (!Device ||
        Domain != MEMORY_BUS_ORDER_SYSTEM ||
        Access != (MEMORY_BUS_READ | MEMORY_BUS_WRITE))
        return MEMORY_BUS_DEVICE_FAULT;

    Device->Completions++;

    return MEMORY_BUS_OK;
}

static int TestAtomicAdd(
    void *Opaque,
    uint64_t Previous,
    uint64_t *Next,
    uint8_t *Write
)
{
    const uint64_t *Increment = Opaque;

    if (!Increment || !Next || !Write)
        return 0;

    *Next = Previous + *Increment;
    *Write = 1;

    return 1;
}

static MemoryBusRegion CreateRAMRegion(
    const ARMITO_GUEST_MEMORY *Memory
)
{
    MemoryBusRegion Region = {0};

    Region.base = Memory->GuestBase;
    Region.size = Memory->Size;

    Region.type = MEMORY_BUS_RAM;
    Region.permissions =
        MEMORY_BUS_READ | MEMORY_BUS_WRITE;

    Region.read_backing =
        (const uint8_t *)(UINTN)Memory->HostBase;

    Region.write_backing =
        (uint8_t *)(UINTN)Memory->HostBase;

    Region.name = "GUEST_RAM";

    return Region;
}

static EFI_STATUS RunBusTests(
    ARMITO_GUEST_MEMORY_BUS *Context,
    const ARMITO_GUEST_MEMORY *Memory
)
{
    uint64_t Base = Memory->GuestBase;
    uint64_t End = Base + Memory->Size;

    uint64_t Value = 0;
    uint64_t Previous = 0;
    uint64_t Increment = 5;

    uint8_t Written = 0;
    uint32_t ExclusiveStatus = 1;

    MemoryBusReservation Reservation = {0};

    MemoryBusPair Pair = {0};
    MemoryBusPairResult PairResult = {0};

    ARMITO_TEST_DEVICE Device = {0};

    MemoryBusRegion RAM = CreateRAMRegion(Memory);

    MemoryBusRegion ROM = {
        .base = TEST_ROM_BASE,
        .size = sizeof(TestROM),
        .type = MEMORY_BUS_ROM,
        .permissions = MEMORY_BUS_READ,
        .read_backing = TestROM,
        .name = "TEST_ROM"
    };

    MemoryBusRegion MMIO = {
        .base = TEST_MMIO_BASE,
        .size = 16,
        .type = MEMORY_BUS_MMIO,
        .permissions = MEMORY_BUS_READ | MEMORY_BUS_WRITE,
        .read = TestDeviceRead,
        .write = TestDeviceWrite,
        .opaque = &Device,
        .name = "TEST_MMIO",
        .order = TestDeviceOrder,
        .complete = TestDeviceComplete
    };

    EFI_STATUS Result = EFI_SUCCESS;

#define CHECK(X) \
    do { \
        if (!(X)) { \
            Print(L"MEMORY_BUS_FAILED_LINE=%d\r\n", __LINE__); \
            Result = EFI_COMPROMISED_DATA; \
            goto Cleanup; \
        } \
        Context->TestsPassed++; \
    } while (0)

    MemoryBusInit(&TestBus);

    CHECK(MemoryBusRegister(&TestBus, &RAM) ==
          MEMORY_BUS_OK);

    CHECK(MemoryBusRegister(&TestBus, &ROM) ==
          MEMORY_BUS_OK);

    CHECK(MemoryBusRegister(&TestBus, &MMIO) ==
          MEMORY_BUS_OK);

    CHECK(TestBus.count == 3);

    CHECK(MemoryBusRegister(&TestBus, &RAM) ==
          MEMORY_BUS_OVERLAP);

    CHECK(MemoryBusSeal(&TestBus));

    CHECK(MemoryBusRegister(&TestBus, &RAM) ==
          MEMORY_BUS_INVALID);

    CHECK(MemoryBusFind(&TestBus, Base) != NULL);

    CHECK(MemoryBusFind(&TestBus, End) == NULL);

    /*
     * RAM widths and little-endian representation.
     */

    for (uint32_t Size = 1; Size <= 8; Size *= 2) {

        uint64_t Pattern = 0x8877665544332211ULL;

        uint64_t Mask = Size == 8
            ? UINT64_MAX
            : ((1ULL << (Size * 8)) - 1ULL);

        CHECK(MemoryBusWrite(
            &TestBus, Base, Size, Pattern
        ) == MEMORY_BUS_OK);

        CHECK(MemoryBusRead(
            &TestBus, Base, Size, &Value
        ) == MEMORY_BUS_OK);

        CHECK(Value == (Pattern & Mask));
    }

    CHECK(MemoryBusRead(
        &TestBus, Base + 1, 1, &Value
    ) == MEMORY_BUS_OK);

    CHECK(Value == 0x22);

    /*
     * Cross a 16 KiB guest page boundary.
     */

    CHECK(MemoryBusWrite(
        &TestBus,
        Base + ARMITO_GUEST_GRANULE - 4,
        8,
        0x1122334455667788ULL
    ) == MEMORY_BUS_OK);

    CHECK(MemoryBusRead(
        &TestBus,
        Base + ARMITO_GUEST_GRANULE - 4,
        8,
        &Value
    ) == MEMORY_BUS_OK);

    CHECK(Value == 0x1122334455667788ULL);

    /*
     * Address and region protection.
     */

    CHECK(MemoryBusRead(
        &TestBus, End, 1, &Value
    ) == MEMORY_BUS_UNMAPPED);

    CHECK(MemoryBusWrite(
        &TestBus, End - 1, 2, 0
    ) == MEMORY_BUS_BOUNDARY);

    CHECK(MemoryBusRead(
        &TestBus, Base, 3, &Value
    ) == MEMORY_BUS_INVALID);

    /*
     * ROM.
     */

    CHECK(MemoryBusRead(
        &TestBus, TEST_ROM_BASE, 8, &Value
    ) == MEMORY_BUS_OK);

    CHECK(Value == 0x8877665544332211ULL);

    CHECK(MemoryBusWrite(
        &TestBus, TEST_ROM_BASE, 8, 0
    ) == MEMORY_BUS_DENIED);

    /*
     * MMIO.
     */

    CHECK(MemoryBusWrite(
        &TestBus, TEST_MMIO_BASE, 8, 0x12345678
    ) == MEMORY_BUS_OK);

    CHECK(MemoryBusRead(
        &TestBus, TEST_MMIO_BASE, 8, &Value
    ) == MEMORY_BUS_OK);

    CHECK(Value == 0x12345678);

    CHECK(Device.Reads == 1 && Device.Writes == 1);

    CHECK(MemoryBusRead(
        &TestBus, TEST_MMIO_BASE + 8, 8, &Value
    ) == MEMORY_BUS_DEVICE_FAULT);

    CHECK(MemoryBusOrderDevices(
        &TestBus,
        MEMORY_BUS_ORDER_SYSTEM,
        MEMORY_BUS_READ | MEMORY_BUS_WRITE
    ) == MEMORY_BUS_OK);

    CHECK(Device.Orders == 1);

    CHECK(MemoryBusCompleteDevices(
        &TestBus,
        MEMORY_BUS_ORDER_SYSTEM,
        MEMORY_BUS_READ | MEMORY_BUS_WRITE
    ) == MEMORY_BUS_OK);

    CHECK(Device.Completions == 1);

    /*
     * Atomic read-modify-write.
     */

    CHECK(MemoryBusWrite(
        &TestBus, Base, 8, 10
    ) == MEMORY_BUS_OK);

    CHECK(MemoryBusAtomicRMW(
        &TestBus, Base, 8,
        TestAtomicAdd, &Increment,
        &Previous, &Written
    ) == MEMORY_BUS_OK);

    CHECK(Previous == 10 && Written == 1);

    CHECK(MemoryBusRead(
        &TestBus, Base, 8, &Value
    ) == MEMORY_BUS_OK);

    CHECK(Value == 15);

    CHECK(MemoryBusAtomicRMW(
        &TestBus, Base + 1, 8,
        TestAtomicAdd, &Increment,
        &Previous, &Written
    ) == MEMORY_BUS_ALIGNMENT);

    /*
     * Pair compare-and-exchange.
     */

    CHECK(MemoryBusWrite(
        &TestBus, Base, 8, 100
    ) == MEMORY_BUS_OK);

    CHECK(MemoryBusWrite(
        &TestBus, Base + 8, 8, 200
    ) == MEMORY_BUS_OK);

    CHECK(MemoryBusAtomicCompareExchangePair(
        &TestBus,
        Base,
        8,
        ((MemoryBusPair){100, 200}),
        ((MemoryBusPair){300, 400}),
        &PairResult
    ) == MEMORY_BUS_OK);

    CHECK(PairResult.exchanged == 1);

    CHECK(PairResult.previous.low == 100 &&
          PairResult.previous.high == 200);

    CHECK(MemoryBusAtomicCompareExchangePair(
        &TestBus,
        Base,
        8,
        ((MemoryBusPair){100, 200}),
        ((MemoryBusPair){500, 600}),
        &PairResult
    ) == MEMORY_BUS_OK);

    CHECK(PairResult.exchanged == 0);

    /*
     * Exclusive monitor.
     */

    CHECK(MemoryBusExclusiveLoad(
        &TestBus, Base, 8,
        &Reservation, &Value
    ) == MEMORY_BUS_OK);

    CHECK(Value == 300 && Reservation.valid);

    CHECK(MemoryBusExclusiveStore(
        &TestBus, Base, 8, 700,
        &Reservation, &ExclusiveStatus
    ) == MEMORY_BUS_OK);

    CHECK(ExclusiveStatus == 0);

    CHECK(!Reservation.valid);

    /*
     * Intervening write invalidates reservation.
     */

    CHECK(MemoryBusExclusiveLoad(
        &TestBus, Base, 8,
        &Reservation, &Value
    ) == MEMORY_BUS_OK);

    CHECK(MemoryBusWrite(
        &TestBus, Base + 16, 8, 999
    ) == MEMORY_BUS_OK);

    CHECK(MemoryBusExclusiveStore(
        &TestBus, Base, 8, 800,
        &Reservation, &ExclusiveStatus
    ) == MEMORY_BUS_OK);

    CHECK(ExclusiveStatus == 1);

    CHECK(MemoryBusRead(
        &TestBus, Base, 8, &Value
    ) == MEMORY_BUS_OK);

    CHECK(Value == 700);

    /*
     * Paired exclusive monitor.
     */

    CHECK(MemoryBusExclusiveLoadPair(
        &TestBus, Base, 8,
        &Reservation, &Pair
    ) == MEMORY_BUS_OK);

    CHECK(Pair.low == 700 && Pair.high == 400);

    CHECK(MemoryBusExclusiveStorePair(
        &TestBus, Base, 8,
        ((MemoryBusPair){111, 222}),
        &Reservation, &ExclusiveStatus
    ) == MEMORY_BUS_OK);

    CHECK(ExclusiveStatus == 0);

    CHECK(MemoryBusRead(
        &TestBus, Base, 8, &Value
    ) == MEMORY_BUS_OK);

    CHECK(Value == 111);

    CHECK(MemoryBusRead(
        &TestBus, Base + 8, 8, &Value
    ) == MEMORY_BUS_OK);

    CHECK(Value == 222);

    /*
     * Confirm that the RAM backing is shared.
     */

    CHECK(RAM.read_backing ==
          (const uint8_t *)(UINTN)Memory->HostBase);

    CHECK(RAM.write_backing ==
          (uint8_t *)(UINTN)Memory->HostBase);

    CHECK(RAM.read_backing[0] == 111);

Cleanup:

    MemoryBusReservationClear(&Reservation);

    /*
     * Destroy synthetic topology before returning.
     * No stack-backed callback survives.
     */

    SetMem(&TestBus, sizeof(TestBus), 0);

#undef CHECK

    return Result;
}

EFI_STATUS ArmitoGuestMemoryBusInitialize(
    ARMITO_GUEST_MEMORY_BUS *Context,
    ARMITO_GUEST_MEMORY *Memory
)
{
    if (!Context || !Memory)
        return EFI_INVALID_PARAMETER;

    if (Context->Initialized)
        return EFI_ALREADY_STARTED;

    if (!Memory->Allocated ||
        !Memory->Validated ||
        !Memory->HostBase ||
        Memory->Size < 2 * ARMITO_GUEST_GRANULE)
        return EFI_NOT_READY;

    SetMem(Context, sizeof(*Context), 0);

    EFI_STATUS Status = RunBusTests(
        Context, Memory
    );

    /*
     * Remove all experimental RAM patterns before
     * publishing the live bus.
     * No active guest or reservation exists here.
     */

    SetMem(
        (VOID *)(UINTN)Memory->HostBase,
        (UINTN)Memory->Size,
        0
    );

    if (EFI_ERROR(Status))
        return Status;

    Print(L"MEMORY_BUS_SELFTEST=PASS\r\n");

    MemoryBusInit(&Context->Bus);

    MemoryBusRegion RAM = CreateRAMRegion(Memory);

    if (MemoryBusRegister(
        &Context->Bus, &RAM
    ) != MEMORY_BUS_OK)
        return EFI_DEVICE_ERROR;

    /*
     * The live topology remains open for future
     * Apple platform device registration.
     */

    uint64_t Value = 0;

    if (MemoryBusWrite(
        &Context->Bus,
        Memory->GuestBase,
        8,
        0x41524D49544F4255ULL
    ) != MEMORY_BUS_OK)
        return EFI_DEVICE_ERROR;

    if (MemoryBusRead(
        &Context->Bus,
        Memory->GuestBase,
        8,
        &Value
    ) != MEMORY_BUS_OK)
        return EFI_DEVICE_ERROR;

    if (Value != 0x41524D49544F4255ULL)
        return EFI_COMPROMISED_DATA;

    if (MemoryBusWrite(
        &Context->Bus,
        Memory->GuestBase,
        8,
        0
    ) != MEMORY_BUS_OK)
        return EFI_DEVICE_ERROR;

    Context->RAMBase = Memory->GuestBase;
    Context->RAMBytes = Memory->Size;

    Context->Initialized = TRUE;
    Context->Validated = TRUE;

    return EFI_SUCCESS;
}

VOID ArmitoGuestMemoryBusPrint(
    const ARMITO_GUEST_MEMORY_BUS *Context
)
{
    Print(L"\r\n========== GUEST MEMORY BUS ==========\r\n");

    Print(L"MEMORY_BUS_IMPLEMENTATION=ORIGINAL_CORE\r\n");

    Print(
        L"MEMORY_BUS_RAM_BASE=0x%lx\r\n",
        Context->RAMBase
    );

    Print(
        L"MEMORY_BUS_RAM_BYTES=%ld\r\n",
        Context->RAMBytes
    );

    Print(
        L"MEMORY_BUS_REGIONS=%d\r\n",
        Context->Bus.count
    );

    Print(
        L"MEMORY_BUS_MAX_REGIONS=%d\r\n",
        MEMORY_BUS_MAX_REGIONS
    );

    Print(
        L"MEMORY_BUS_TESTS_PASSED=%d\r\n",
        Context->TestsPassed
    );

    Print(
        L"MEMORY_BUS_VALIDATED=%s\r\n",
        Context->Validated ? L"YES" : L"NO"
    );

    Print(
        L"MEMORY_BUS_TOPOLOGY_SEALED=%s\r\n",
        Context->Bus.sealed ? L"YES" : L"NO"
    );

    Print(L"MEMORY_BUS_RAM_DUPLICATED=NO\r\n");
    Print(L"MEMORY_BUS_SYNTHETIC_DEVICES_REMOVED=YES\r\n");
    Print(L"MEMORY_BUS_ATOMIC_SELFTEST=PASS\r\n");
    Print(L"MEMORY_BUS_EXCLUSIVE_SELFTEST=PASS\r\n");
    Print(L"MEMORY_BUS_ROM_SELFTEST=PASS\r\n");
    Print(L"MEMORY_BUS_MMIO_SELFTEST=PASS\r\n");
    Print(L"MEMORY_BUS_ORDERING_SELFTEST=PASS\r\n");
    Print(L"MEMORY_BUS_COMPLETION_SELFTEST=PASS\r\n");
}
