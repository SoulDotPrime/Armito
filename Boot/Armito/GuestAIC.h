#ifndef ARMITO_GUEST_AIC_H
#define ARMITO_GUEST_AIC_H

#include <efi.h>

#include "GuestMemoryBus.h"
#include "GuestCPUState.h"

#include "../../Architecture/AARCH64/Includes/AppleMemoryBus.h"

typedef struct {

    AppleAIC Controller;
    AppleMemoryBus Bridge;

    UINTN TestsPassed;
    UINTN IRQRoutesTested;

    BOOLEAN Initialized;
    BOOLEAN Validated;

} ARMITO_GUEST_AIC;

EFI_STATUS ArmitoGuestAICInitialize(
    ARMITO_GUEST_AIC *Context,
    ARMITO_GUEST_MEMORY_BUS *Memory,
    ARMITO_GUEST_CPU_STATE *CPU
);

VOID ArmitoGuestAICPrint(
    const ARMITO_GUEST_AIC *Context
);

#endif
