#ifndef ARMITO_GUEST_MEMORY_BUS_H
#define ARMITO_GUEST_MEMORY_BUS_H

#include <efi.h>

#include "GuestMemory.h"
#include "../../Core/Includes/MemoryBus.h"

typedef struct {

    MemoryBus Bus;

    UINT64 RAMBase;
    UINT64 RAMBytes;

    UINTN TestsPassed;

    BOOLEAN Initialized;
    BOOLEAN Validated;

} ARMITO_GUEST_MEMORY_BUS;

EFI_STATUS ArmitoGuestMemoryBusInitialize(
    ARMITO_GUEST_MEMORY_BUS *Context,
    ARMITO_GUEST_MEMORY *Memory
);

VOID ArmitoGuestMemoryBusPrint(
    const ARMITO_GUEST_MEMORY_BUS *Context
);

#endif
