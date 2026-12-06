#ifndef ARMITO_GUEST_CPU_TO_CPU_H
#define ARMITO_GUEST_CPU_TO_CPU_H

#include <efi.h>
#include "HOSTSpecGUEST.h"
#include "GuestSpec.h"
#include "GuestCPUState.h"
#include "CorrelationMatrix.h"
#include "ExecutionPlan.h"
#include "../../CPUToCPU/Includes/CPUToCPU.h"

typedef struct {
    ArmitoC2CContext Communication;

    const ARMITO_HOST_SPEC *Host;
    const ARMITO_GUEST_SPEC *Guest;
    const ARMITO_CORRELATION_MATRIX *Matrix;
    const ARMITO_EXECUTION_PLAN *Plan;

    ARMITO_GUEST_CPU_STATE *GuestCPU;

    UINT64 Capabilities;
    UINTN Checks;
    BOOLEAN Initialized;
    BOOLEAN Validated;
} ARMITO_GUEST_CPU_TO_CPU;

EFI_STATUS ArmitoGuestCPUToCPUInitialize(
    ARMITO_GUEST_CPU_TO_CPU *Context,
    const ARMITO_HOST_SPEC *Host,
    const ARMITO_GUEST_SPEC *Guest,
    const ARMITO_CORRELATION_MATRIX *Matrix,
    const ARMITO_EXECUTION_PLAN *Plan,
    ARMITO_GUEST_CPU_STATE *GuestCPU
);

EFI_STATUS ArmitoGuestCPUToCPUSelfTest(
    ARMITO_GUEST_CPU_TO_CPU *Context
);

#endif
