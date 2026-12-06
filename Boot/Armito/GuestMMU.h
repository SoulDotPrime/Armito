#ifndef ARMITO_GUEST_MMU_H
#define ARMITO_GUEST_MMU_H

#include <efi.h>

#include "GuestMemoryBus.h"
#include "GuestCPUState.h"
#include "../../Architecture/AARCH64/Includes/AppleMMU.h"

typedef struct {
    AppleMMU Contexts[ARMITO_GUEST_CPU_COUNT];

    UINTN ContextCount;
    UINTN TestsPassed;

    UINT64 TestHits;
    UINT64 TestMisses;
    UINT64 TestWalks;
    UINT64 TestFaults;

    BOOLEAN Initialized;
    BOOLEAN Validated;
    BOOLEAN SemanticExecutionAuthorized;
} ARMITO_GUEST_MMU;

EFI_STATUS ArmitoGuestMMUInitialize(
    ARMITO_GUEST_MMU *Context,
    ARMITO_GUEST_MEMORY_BUS *Bus,
    const ARMITO_GUEST_CPU_STATE *CPUState
);

VOID ArmitoGuestMMUPrint(
    const ARMITO_GUEST_MMU *Context
);

#endif
