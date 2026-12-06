#ifndef ARMITO_GUEST_MEMORY_H
#define ARMITO_GUEST_MEMORY_H

#include <efi.h>

#define ARMITO_GUEST_GRANULE 16384ULL

typedef struct {

    EFI_PHYSICAL_ADDRESS AllocationBase;
    EFI_PHYSICAL_ADDRESS HostBase;

    UINT64 GuestBase;
    UINT64 Size;

    UINTN AllocationPages;

    BOOLEAN Allocated;
    BOOLEAN Validated;

} ARMITO_GUEST_MEMORY;

EFI_STATUS ArmitoGuestMemoryAllocate(
    ARMITO_GUEST_MEMORY *Memory,
    UINT64 GuestBase,
    UINT64 Bytes
);

EFI_STATUS ArmitoGuestMemoryRelease(
    ARMITO_GUEST_MEMORY *Memory
);

EFI_STATUS ArmitoGuestMemoryRead(
    const ARMITO_GUEST_MEMORY *Memory,
    UINT64 Address,
    VOID *Buffer,
    UINTN Bytes
);

EFI_STATUS ArmitoGuestMemoryWrite(
    ARMITO_GUEST_MEMORY *Memory,
    UINT64 Address,
    const VOID *Buffer,
    UINTN Bytes
);

EFI_STATUS ArmitoGuestMemorySelfTest(VOID);

VOID ArmitoGuestMemoryPrint(
    const ARMITO_GUEST_MEMORY *Memory
);

#endif
