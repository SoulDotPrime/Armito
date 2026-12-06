#ifndef ARMITO_GUEST_CPU_STATE_H
#define ARMITO_GUEST_CPU_STATE_H

#include <efi.h>

#include "../../Architecture/AARCH64/Includes/AppleSMP.h"
#include "../../Architecture/AARCH64/Includes/AppleM3SysRegAccess.h"

#define ARMITO_GUEST_CPU_COUNT 8u

typedef struct {
    AppleSMP SMP;
    UINTN SMPTestsPassed;
    BOOLEAN SMPValidated;

    UINTN CPUCount;
    UINTN LegacyRegisters;
    UINTN CandidateRegisters;
    UINTN UnknownSelectors;
    UINTN SelectorsTested;
    UINTN TestsPassed;

    BOOLEAN Initialized;
    BOOLEAN Validated;
    BOOLEAN ArchitecturalStateComplete;
    BOOLEAN SemanticExecutionAuthorized;

} ARMITO_GUEST_CPU_STATE;

EFI_STATUS ArmitoGuestCPUStateInitialize(
    ARMITO_GUEST_CPU_STATE *Context
);

VOID ArmitoGuestCPUStatePrint(
    const ARMITO_GUEST_CPU_STATE *Context
);

EFI_STATUS ArmitoGuestSMPSelfTest(
    ARMITO_GUEST_CPU_STATE *Context
);

#endif
