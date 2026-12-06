#ifndef ARMITO_EXECUTION_PLAN_H
#define ARMITO_EXECUTION_PLAN_H

#include <efi.h>

#include "CorrelationMatrix.h"

typedef enum {

    PlanHostRuntime,
    PlanHostMemory,
    PlanGuestRAM,
    PlanMemoryBus,
    PlanCPUState,
    PlanSysReg,
    PlanMMU,
    PlanSMP,
    PlanFastIPI,
    PlanAIC,
    PlanTimer,
    PlanDecoder,
    PlanUIR,
    PlanX86Backend,
    PlanCPUToCPU,
    PlanFirmwareIntegrity,
    PlanFirmwareLoader,
    PlanDeviceTree,
    PlanStorage,
    PlanDisplay,
    PlanAGX,
    PlanANE,
    PlanSEP,
    PlanSPTM,
    PlanTXM,
    PlanLLB,
    PlanIBoot,
    PlanXNU,
    PlanRestoreRamDisk,
    PlanGuestExecution,

    PlanNodeCount

} ARMITO_PLAN_NODE_ID;

typedef enum {

    PlanReady,
    PlanPending,
    PlanBlocked,
    PlanDeferred

} ARMITO_PLAN_STATE;

typedef struct {

    ARMITO_PLAN_NODE_ID ID;

    const CHAR8 *Name;

    UINT64 Dependencies;

    BOOLEAN Required;
    BOOLEAN BackendReady;

    ARMITO_PLAN_STATE State;

} ARMITO_PLAN_NODE;

typedef struct {

    ARMITO_PLAN_NODE Nodes[PlanNodeCount];

    ARMITO_PLAN_NODE_ID Order[PlanNodeCount];

    UINTN Count;
    UINTN OrderCount;

    UINTN ReadyCount;
    UINTN PendingCount;
    UINTN BlockedCount;
    UINTN DeferredCount;

    UINTN HostWorkers;
    UINTN GuestCPUs;

    UINT64 AvailableMemory;
    UINT64 HostReserve;
    UINT64 GuestRAMBudget;
    UINT64 GuestRAMAllocated;

    UINT64 FirmwareInventoryBytes;

    BOOLEAN MemoryBudgetValid;
    BOOLEAN GraphValid;
    BOOLEAN ExecutionAuthorized;

} ARMITO_EXECUTION_PLAN;

EFI_STATUS ArmitoExecutionPlanBuild(
    const ARMITO_HOST_SPEC *Host,
    const ARMITO_GUEST_SPEC *Guest,
    const ARMITO_CORRELATION_MATRIX *Matrix,
    ARMITO_EXECUTION_PLAN *Plan
);

EFI_STATUS ArmitoExecutionPlanResolve(
    ARMITO_EXECUTION_PLAN *Plan
);

EFI_STATUS ArmitoExecutionPlanSelfTest(VOID);

VOID ArmitoExecutionPlanPrint(
    const ARMITO_EXECUTION_PLAN *Plan
);

#endif
