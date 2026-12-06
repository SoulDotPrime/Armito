#include <efi.h>
#include <efilib.h>

#include "GuestMemory.h"

#define HOST_PAGE 4096ULL
#define GRANULE ARMITO_GUEST_GRANULE
#define MAX_U64 (~0ULL)

static EFI_STATUS Translate(
    const ARMITO_GUEST_MEMORY *M,
    UINT64 Address,
    UINTN Bytes,
    VOID **Pointer
)
{
    if (!M || !Pointer || !M->Allocated)
        return EFI_NOT_READY;

    if (Address < M->GuestBase)
        return EFI_INVALID_PARAMETER;

    UINT64 Offset = Address - M->GuestBase;

    if (Offset > M->Size ||
        (UINT64)Bytes > M->Size - Offset)
        return EFI_INVALID_PARAMETER;

    *Pointer = (VOID *)(UINTN)(
        M->HostBase + Offset
    );

    return EFI_SUCCESS;
}

EFI_STATUS ArmitoGuestMemoryAllocate(
    ARMITO_GUEST_MEMORY *M,
    UINT64 GuestBase,
    UINT64 Bytes
)
{
    if (!M)
        return EFI_INVALID_PARAMETER;

    if (M->Allocated)
        return EFI_ALREADY_STARTED;

    if (!Bytes ||
        (Bytes & (GRANULE - 1)) ||
        (GuestBase & (GRANULE - 1)) ||
        GuestBase > MAX_U64 - Bytes ||
        Bytes > MAX_U64 - GRANULE)
        return EFI_INVALID_PARAMETER;

    UINTN Pages = (UINTN)(
        Bytes / HOST_PAGE +
        GRANULE / HOST_PAGE - 1
    );

    EFI_PHYSICAL_ADDRESS Base = 0;

    EFI_STATUS Status = uefi_call_wrapper(
        BS->AllocatePages,
        4,
        AllocateAnyPages,
        EfiLoaderData,
        Pages,
        &Base
    );

    if (EFI_ERROR(Status))
        return Status;

    if (Base > MAX_U64 - GRANULE) {

        uefi_call_wrapper(
            BS->FreePages, 2, Base, Pages
        );

        return EFI_DEVICE_ERROR;
    }

    EFI_PHYSICAL_ADDRESS Aligned =
        (Base + GRANULE - 1) &
        ~(GRANULE - 1);

    SetMem(M, sizeof(*M), 0);

    M->AllocationBase = Base;
    M->AllocationPages = Pages;

    M->HostBase = Aligned;
    M->GuestBase = GuestBase;
    M->Size = Bytes;

    M->Allocated = TRUE;

    SetMem(
        (VOID *)(UINTN)M->HostBase,
        (UINTN)M->Size,
        0
    );

    return EFI_SUCCESS;
}

EFI_STATUS ArmitoGuestMemoryRelease(
    ARMITO_GUEST_MEMORY *M
)
{
    if (!M || !M->Allocated)
        return EFI_NOT_READY;

    EFI_STATUS Status = uefi_call_wrapper(
        BS->FreePages,
        2,
        M->AllocationBase,
        M->AllocationPages
    );

    if (!EFI_ERROR(Status))
        SetMem(M, sizeof(*M), 0);

    return Status;
}

EFI_STATUS ArmitoGuestMemoryRead(
    const ARMITO_GUEST_MEMORY *M,
    UINT64 Address,
    VOID *Buffer,
    UINTN Bytes
)
{
    if (!Buffer && Bytes)
        return EFI_INVALID_PARAMETER;

    VOID *Source;

    EFI_STATUS Status = Translate(
        M, Address, Bytes, &Source
    );

    if (EFI_ERROR(Status))
        return Status;

    if (Bytes)
        CopyMem(Buffer, Source, Bytes);

    return EFI_SUCCESS;
}

EFI_STATUS ArmitoGuestMemoryWrite(
    ARMITO_GUEST_MEMORY *M,
    UINT64 Address,
    const VOID *Buffer,
    UINTN Bytes
)
{
    if (!Buffer && Bytes)
        return EFI_INVALID_PARAMETER;

    VOID *Destination;

    EFI_STATUS Status = Translate(
        M, Address, Bytes, &Destination
    );

    if (EFI_ERROR(Status))
        return Status;

    if (Bytes)
        CopyMem(
            Destination,
            (VOID *)Buffer,
            Bytes
        );

    return EFI_SUCCESS;
}

EFI_STATUS ArmitoGuestMemorySelfTest(VOID)
{
    ARMITO_GUEST_MEMORY M;

    SetMem(&M, sizeof(M), 0);

    const UINT64 Base = 0x800000000ULL;
    const UINT64 Size = 4 * GRANULE;

    EFI_STATUS Status = ArmitoGuestMemoryAllocate(
        &M, Base, Size
    );

    if (EFI_ERROR(Status))
        return Status;

    EFI_STATUS Result = EFI_SUCCESS;

    UINT8 Data[32];
    UINT8 Readback[32];

#define CHECK(X) \
    do { \
        if (!(X)) { \
            Result = EFI_COMPROMISED_DATA; \
            goto Cleanup; \
        } \
    } while (0)

    CHECK(M.Allocated);
    CHECK(!(M.HostBase & (GRANULE - 1)));
    CHECK(M.Size == Size);

    /*
     * Validate zero initialization.
     */

    const UINT8 *RAM =
        (const UINT8 *)(UINTN)M.HostBase;

    for (UINT64 I = 0; I < Size; I++)
        CHECK(RAM[I] == 0);

    for (UINTN I = 0; I < sizeof(Data); I++)
        Data[I] = (UINT8)(I ^ 0xA5);

    /*
     * Cross a guest page boundary.
     */

    CHECK(!EFI_ERROR(
        ArmitoGuestMemoryWrite(
            &M,
            Base + GRANULE - 16,
            Data,
            sizeof(Data)
        )
    ));

    CHECK(!EFI_ERROR(
        ArmitoGuestMemoryRead(
            &M,
            Base + GRANULE - 16,
            Readback,
            sizeof(Readback)
        )
    ));

    for (UINTN I = 0; I < sizeof(Data); I++)
        CHECK(Data[I] == Readback[I]);

    /*
     * Validate every guest page.
     */

    for (UINT64 Offset = 0;
         Offset < Size;
         Offset += GRANULE) {

        UINT64 Pattern =
            0xA55A112233445566ULL ^ Offset;

        UINT64 Value = 0;

        CHECK(!EFI_ERROR(
            ArmitoGuestMemoryWrite(
                &M,
                Base + Offset,
                &Pattern,
                sizeof(Pattern)
            )
        ));

        CHECK(!EFI_ERROR(
            ArmitoGuestMemoryRead(
                &M,
                Base + Offset,
                &Value,
                sizeof(Value)
            )
        ));

        CHECK(Value == Pattern);
    }

    /*
     * Reject out-of-range operations.
     */

    CHECK(EFI_ERROR(
        ArmitoGuestMemoryRead(
            &M, Base - 1, Readback, 1
        )
    ));

    CHECK(EFI_ERROR(
        ArmitoGuestMemoryWrite(
            &M, Base + Size, Data, 1
        )
    ));

    CHECK(EFI_ERROR(
        ArmitoGuestMemoryWrite(
            &M, Base + Size - 1, Data, 2
        )
    ));

    CHECK(EFI_ERROR(
        ArmitoGuestMemoryRead(
            &M, MAX_U64, Readback, 8
        )
    ));

    CHECK(EFI_ERROR(
        ArmitoGuestMemoryAllocate(
            &M, Base, Size
        )
    ));

Cleanup:

    Status = ArmitoGuestMemoryRelease(&M);

    if (EFI_ERROR(Status))
        return Status;

    if (M.Allocated || M.Size)
        return EFI_COMPROMISED_DATA;

    if (Result == EFI_SUCCESS &&
        !EFI_ERROR(
            ArmitoGuestMemoryRead(
                &M, Base, Readback, 1
            )
        ))
        return EFI_COMPROMISED_DATA;

#undef CHECK

    return Result;
}

VOID ArmitoGuestMemoryPrint(
    const ARMITO_GUEST_MEMORY *M
)
{
    Print(L"\r\n========== GUEST PHYSICAL MEMORY ==========\r\n");

    Print(
        L"GUEST_RAM_HOST_BASE=0x%lx\r\n",
        M->HostBase
    );

    Print(
        L"GUEST_RAM_PHYSICAL_BASE=0x%lx\r\n",
        M->GuestBase
    );

    Print(
        L"GUEST_RAM_BYTES=%ld\r\n",
        M->Size
    );

    Print(
        L"GUEST_RAM_RESERVED_BYTES=%ld\r\n",
        (UINT64)M->AllocationPages * HOST_PAGE
    );

    Print(
        L"GUEST_RAM_MIB=%ld\r\n",
        M->Size / (1024ULL * 1024ULL)
    );

    Print(
        L"GUEST_RAM_GRANULE=%ld\r\n",
        GRANULE
    );

    Print(
        L"GUEST_RAM_ALIGNMENT=%s\r\n",
        M->Allocated &&
        !(M->HostBase & (GRANULE - 1))
            ? L"PASS" : L"FAIL"
    );

    Print(
        L"GUEST_RAM_ALLOCATED=%s\r\n",
        M->Allocated ? L"YES" : L"NO"
    );

    Print(
        L"GUEST_RAM_VALIDATED=%s\r\n",
        M->Validated ? L"YES" : L"NO"
    );
}
