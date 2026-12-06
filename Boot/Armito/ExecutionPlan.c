#include <efi.h>
#include <efilib.h>

#include "ExecutionPlan.h"

#define C8(X) ((const CHAR8 *)(X))
#define BIT(X) (1ULL << (X))
#define MIB (1024ULL * 1024ULL)

_Static_assert(
    PlanNodeCount < 64,
    "Dependency bitmap capacity exceeded"
);

static BOOLEAN Equal8(
    const CHAR8 *A,
    const CHAR8 *B
)
{
    if (!A || !B)
        return FALSE;

    while (*A && *B) {

        if (*A++ != *B++)
            return FALSE;
    }

    return *A == *B;
}

static BOOLEAN MatrixBackendReady(
    const ARMITO_CORRELATION_MATRIX *M,
    const CHAR8 *Component,
    const CHAR8 *Domain
)
{
    for (UINTN I = 0; I < M->Count; I++) {

        const ARMITO_CORRELATION_ENTRY *E =
            &M->Entries[I];

        if (Equal8(E->Component, Component) &&
            Equal8(E->Domain, Domain)) {

            return E->BackendReady &&
                   E->HostAvailable;
        }
    }

    return FALSE;
}

static VOID DefineNode(
    ARMITO_EXECUTION_PLAN *P,
    ARMITO_PLAN_NODE_ID ID,
    const CHAR8 *Name,
    UINT64 Dependencies,
    BOOLEAN Required,
    BOOLEAN BackendReady
)
{
    ARMITO_PLAN_NODE *N = &P->Nodes[ID];

    N->ID = ID;
    N->Name = Name;
    N->Dependencies = Dependencies;
    N->Required = Required;
    N->BackendReady = BackendReady;
    N->State = PlanPending;
}

EFI_STATUS ArmitoExecutionPlanResolve(
    ARMITO_EXECUTION_PLAN *P
)
{
    if (!P || P->Count != PlanNodeCount)
        return EFI_INVALID_PARAMETER;

    UINT64 ValidMask =
        BIT(PlanNodeCount) - 1ULL;

    UINT64 SortedMask = 0;
    UINT64 ReadyMask = 0;

    P->GraphValid = FALSE;
    P->ExecutionAuthorized = FALSE;

    P->OrderCount = 0;
    P->ReadyCount = 0;
    P->PendingCount = 0;
    P->BlockedCount = 0;
    P->DeferredCount = 0;

    for (UINTN I = 0; I < P->Count; I++) {

        ARMITO_PLAN_NODE *N = &P->Nodes[I];

        if (N->ID != I ||
            !N->Name ||
            (N->Dependencies & ~ValidMask) ||
            (N->Dependencies & BIT(I))) {

            return EFI_COMPROMISED_DATA;
        }

        N->State = PlanPending;
    }

    /*
     * Deterministic topological ordering.
     * A graph without progress contains a cycle.
     */

    while (P->OrderCount < P->Count) {

        BOOLEAN Progress = FALSE;

        for (UINTN I = 0; I < P->Count; I++) {

            if (SortedMask & BIT(I))
                continue;

            ARMITO_PLAN_NODE *N = &P->Nodes[I];

            if (N->Dependencies & ~SortedMask)
                continue;

            P->Order[P->OrderCount++] =
                (ARMITO_PLAN_NODE_ID)I;

            SortedMask |= BIT(I);
            Progress = TRUE;
        }

        if (!Progress)
            return EFI_COMPROMISED_DATA;
    }

    /*
     * Evaluate readiness only after dependencies
     * have been placed in topological order.
     */

    for (UINTN I = 0; I < P->OrderCount; I++) {

        ARMITO_PLAN_NODE_ID ID = P->Order[I];

        ARMITO_PLAN_NODE *N = &P->Nodes[ID];

        if (!N->Required && !N->BackendReady) {

            N->State = PlanDeferred;
            P->DeferredCount++;

        } else if (N->Dependencies & ~ReadyMask) {

            N->State = PlanBlocked;
            P->BlockedCount++;

        } else if (!N->BackendReady) {

            N->State = PlanPending;
            P->PendingCount++;

        } else {

            N->State = PlanReady;
            ReadyMask |= BIT(ID);
            P->ReadyCount++;
        }
    }

    if (P->ReadyCount +
        P->PendingCount +
        P->BlockedCount +
        P->DeferredCount != P->Count) {

        return EFI_COMPROMISED_DATA;
    }

    P->GraphValid = TRUE;

    /*
     * B2.4 never authorizes firmware execution.
     * A valid plan is not a running guest.
     */

    P->ExecutionAuthorized = FALSE;

    return EFI_SUCCESS;
}

#define NODE(ID,NAME,DEPS,REQ,READY) \
    DefineNode(P, ID, C8(NAME), DEPS, REQ, READY)

EFI_STATUS ArmitoExecutionPlanBuild(
    const ARMITO_HOST_SPEC *H,
    const ARMITO_GUEST_SPEC *G,
    const ARMITO_CORRELATION_MATRIX *M,
    ARMITO_EXECUTION_PLAN *P
)
{
    if (!H || !G || !M || !P)
        return EFI_INVALID_PARAMETER;

    SetMem(P, sizeof(*P), 0);

    if (!H->LongMode ||
        !H->MemoryMapAvailable ||
        !G->BuildInventoryVerified ||
        !G->TargetCPUs ||
        !G->TargetPageBytes ||
        (G->TargetPageBytes &
         (G->TargetPageBytes - 1)) ||
        !M->HostWorkers ||
        M->GuestCPUs != G->TargetCPUs ||
        M->Count > ARMITO_MATRIX_CAPACITY ||
        M->FirmwareExecutionAuthorized) {

        return EFI_UNSUPPORTED;
    }

    P->Count = PlanNodeCount;

    P->HostWorkers = M->HostWorkers;
    P->GuestCPUs = G->TargetCPUs;

    /*
     * Only conventional memory is considered.
     * Reserved and MMIO regions are excluded.
     */

    P->AvailableMemory = H->ConventionalMemory;

    /*
     * Provisional budget:
     * reserve at least 128 MiB or 1/8 of
     * conventional memory, whichever is larger.
     */

    P->HostReserve = P->AvailableMemory / 8;

    if (P->HostReserve < 128 * MIB)
        P->HostReserve = 128 * MIB;

    if (P->AvailableMemory > P->HostReserve) {

        UINT64 Remaining =
            P->AvailableMemory - P->HostReserve;

        P->GuestRAMBudget =
            Remaining &
            ~((UINT64)G->TargetPageBytes - 1ULL);
    }

    P->MemoryBudgetValid =
        P->GuestRAMBudget >= G->TargetPageBytes;

    P->GuestRAMAllocated = 0;

    P->FirmwareInventoryBytes =
        G->FirmwareBytes;

    NODE(
        PlanHostRuntime,
        "HOST_RUNTIME",
        0,
        TRUE,
        MatrixBackendReady(
            M, C8("HOSTSpecGUEST"), C8("CPUID")
        )
    );

    NODE(
        PlanHostMemory,
        "HOST_MEMORY_MAP",
        BIT(PlanHostRuntime),
        TRUE,
        MatrixBackendReady(
            M, C8("HOSTSpecGUEST"), C8("MEMORY_MAP")
        )
    );

    NODE(
        PlanGuestRAM,
        "GUEST_RAM_ALLOCATOR",
        BIT(PlanHostMemory),
        TRUE, FALSE
    );

    NODE(
        PlanMemoryBus,
        "MEMORY_BUS",
        BIT(PlanGuestRAM),
        TRUE, FALSE
    );

    NODE(
        PlanCPUState,
        "APPLE_CPU_STATE",
        BIT(PlanMemoryBus),
        TRUE, FALSE
    );

    NODE(
        PlanSysReg,
        "APPLE_SYSREG",
        BIT(PlanCPUState),
        TRUE, FALSE
    );

    NODE(
        PlanMMU,
        "APPLE_MMU",
        BIT(PlanCPUState) |
        BIT(PlanSysReg) |
        BIT(PlanMemoryBus),
        TRUE, FALSE
    );

    NODE(
        PlanSMP,
        "APPLE_SMP",
        BIT(PlanCPUState),
        TRUE, FALSE
    );

    NODE(
        PlanFastIPI,
        "APPLE_FAST_IPI",
        BIT(PlanSMP),
        TRUE, FALSE
    );

    NODE(
        PlanAIC,
        "APPLE_AIC",
        BIT(PlanSMP) |
        BIT(PlanMemoryBus),
        TRUE, FALSE
    );

    NODE(
        PlanTimer,
        "APPLE_TIMER",
        BIT(PlanCPUState) |
        BIT(PlanSMP),
        TRUE, FALSE
    );

    NODE(
        PlanDecoder,
        "ARM64E_DECODER",
        BIT(PlanHostRuntime),
        TRUE, FALSE
    );

    NODE(
        PlanUIR,
        "UNIVERSAL_IR",
        BIT(PlanDecoder),
        TRUE, FALSE
    );

    NODE(
        PlanX86Backend,
        "X86_64_BACKEND",
        BIT(PlanUIR) |
        BIT(PlanHostMemory),
        TRUE, FALSE
    );

    NODE(
        PlanCPUToCPU,
        "CPUToCPU",
        BIT(PlanX86Backend) |
        BIT(PlanMMU) |
        BIT(PlanFastIPI) |
        BIT(PlanAIC) |
        BIT(PlanTimer),
        TRUE, FALSE
    );

    NODE(
        PlanFirmwareIntegrity,
        "RUNTIME_FIRMWARE_INTEGRITY",
        BIT(PlanHostRuntime),
        TRUE,
        G->RuntimeInventoryVerified
    );

    NODE(
        PlanFirmwareLoader,
        "FIRMWARE_LOADER",
        BIT(PlanMemoryBus) |
        BIT(PlanFirmwareIntegrity),
        TRUE, FALSE
    );

    NODE(
        PlanDeviceTree,
        "APPLE_DEVICE_TREE",
        BIT(PlanFirmwareLoader),
        TRUE, FALSE
    );

    NODE(
        PlanStorage,
        "APPLE_STORAGE",
        BIT(PlanMemoryBus) |
        BIT(PlanDeviceTree),
        TRUE, FALSE
    );

    NODE(
        PlanDisplay,
        "BOOT_DISPLAY",
        BIT(PlanHostRuntime),
        FALSE, FALSE
    );

    NODE(
        PlanAGX,
        "APPLEGPUToGPU",
        BIT(PlanMemoryBus) |
        BIT(PlanDeviceTree),
        FALSE, FALSE
    );

    NODE(
        PlanANE,
        "ANEToGPU_ANEEMU",
        BIT(PlanMemoryBus) |
        BIT(PlanDeviceTree),
        FALSE, FALSE
    );

    NODE(
        PlanSEP,
        "SEP_SERVICES",
        BIT(PlanFirmwareLoader) |
        BIT(PlanDeviceTree),
        FALSE, FALSE
    );

    NODE(
        PlanSPTM,
        "SPTM",
        BIT(PlanCPUToCPU) |
        BIT(PlanFirmwareLoader) |
        BIT(PlanDeviceTree),
        TRUE, FALSE
    );

    NODE(
        PlanTXM,
        "TXM",
        BIT(PlanSPTM),
        TRUE, FALSE
    );

    NODE(
        PlanLLB,
        "LLB",
        BIT(PlanCPUToCPU) |
        BIT(PlanFirmwareLoader) |
        BIT(PlanDeviceTree),
        TRUE, FALSE
    );

    NODE(
        PlanIBoot,
        "IBOOT",
        BIT(PlanLLB),
        TRUE, FALSE
    );

    NODE(
        PlanXNU,
        "XNU",
        BIT(PlanIBoot) |
        BIT(PlanSPTM) |
        BIT(PlanTXM) |
        BIT(PlanStorage),
        TRUE, FALSE
    );

    NODE(
        PlanRestoreRamDisk,
        "RESTORE_RAMDISK",
        BIT(PlanXNU) |
        BIT(PlanStorage),
        TRUE, FALSE
    );

    NODE(
        PlanGuestExecution,
        "GUEST_EXECUTION",
        BIT(PlanRestoreRamDisk) |
        BIT(PlanCPUToCPU),
        TRUE, FALSE
    );

    return ArmitoExecutionPlanResolve(P);
}

EFI_STATUS ArmitoExecutionPlanSelfTest(VOID)
{
    ARMITO_EXECUTION_PLAN P;

    SetMem(&P, sizeof(P), 0);

    P.Count = PlanNodeCount;

    /*
     * Test 1: independent ready nodes.
     */

    for (UINTN I = 0; I < P.Count; I++) {

        DefineNode(
            &P,
            (ARMITO_PLAN_NODE_ID)I,
            C8("TEST_NODE"),
            0,
            TRUE,
            TRUE
        );
    }

    if (EFI_ERROR(ArmitoExecutionPlanResolve(&P)) ||
        P.ReadyCount != PlanNodeCount ||
        P.ExecutionAuthorized) {

        return EFI_COMPROMISED_DATA;
    }

    /*
     * Test 2: dependency blocking.
     */

    P.Nodes[0].BackendReady = FALSE;
    P.Nodes[1].Dependencies = BIT(0);

    if (EFI_ERROR(ArmitoExecutionPlanResolve(&P)) ||
        P.Nodes[0].State != PlanPending ||
        P.Nodes[1].State != PlanBlocked) {

        return EFI_COMPROMISED_DATA;
    }

    /*
     * Test 3: cycle rejection.
     */

    P.Nodes[0].Dependencies = BIT(1);

    if (!EFI_ERROR(ArmitoExecutionPlanResolve(&P)) ||
        P.GraphValid ||
        P.ExecutionAuthorized) {

        return EFI_COMPROMISED_DATA;
    }

    /*
     * Test 4: self-dependency rejection.
     */

    P.Nodes[0].Dependencies = BIT(0);

    if (!EFI_ERROR(ArmitoExecutionPlanResolve(&P)))
        return EFI_COMPROMISED_DATA;

    /*
     * Test 5: invalid dependency rejection.
     */

    P.Nodes[0].Dependencies = BIT(63);

    if (!EFI_ERROR(ArmitoExecutionPlanResolve(&P)))
        return EFI_COMPROMISED_DATA;

    /*
     * Test 6: optional backend deferral.
     */

    P.Nodes[0].Dependencies = 0;
    P.Nodes[1].Dependencies = 0;

    P.Nodes[0].Required = FALSE;

    if (EFI_ERROR(ArmitoExecutionPlanResolve(&P)) ||
        P.Nodes[0].State != PlanDeferred ||
        P.DeferredCount != 1) {

        return EFI_COMPROMISED_DATA;
    }

    /*
     * Test 7: reverse dependency ordering.
     */

    P.Nodes[0].Required = TRUE;
    P.Nodes[0].BackendReady = TRUE;
    P.Nodes[0].Dependencies = BIT(1);

    if (EFI_ERROR(ArmitoExecutionPlanResolve(&P)) ||
        P.Order[0] != 1 ||
        P.Nodes[0].State != PlanReady) {

        return EFI_COMPROMISED_DATA;
    }

    return EFI_SUCCESS;
}

static const CHAR8 *StateName(
    ARMITO_PLAN_STATE State
)
{
    switch (State) {

    case PlanReady:
        return C8("READY");

    case PlanPending:
        return C8("PENDING");

    case PlanBlocked:
        return C8("BLOCKED");

    case PlanDeferred:
        return C8("DEFERRED");

    default:
        return C8("INVALID");
    }
}

VOID ArmitoExecutionPlanPrint(
    const ARMITO_EXECUTION_PLAN *P
)
{
    Print(L"\r\n========== ADAPTIVE EXECUTION PLAN ==========\r\n");

    for (UINTN I = 0; I < P->OrderCount; I++) {

        const ARMITO_PLAN_NODE *N =
            &P->Nodes[P->Order[I]];

        Print(
            L"[%02d] %a: %a\r\n",
            I + 1,
            N->Name,
            StateName(N->State)
        );

        if (N->Dependencies) {

            Print(L"     DEPENDS:");

            for (UINTN J = 0; J < P->Count; J++) {

                if (N->Dependencies & BIT(J))
                    Print(L" %a", P->Nodes[J].Name);
            }

            Print(L"\r\n");
        }
    }

    Print(L"\r\n========== RESOURCE BUDGET ==========\r\n");

    Print(
        L"HOST_AVAILABLE_BYTES=%ld\r\n",
        P->AvailableMemory
    );

    Print(
        L"HOST_RESERVE_BYTES=%ld\r\n",
        P->HostReserve
    );

    Print(
        L"GUEST_RAM_BUDGET_BYTES=%ld\r\n",
        P->GuestRAMBudget
    );

    Print(
        L"GUEST_RAM_ALLOCATED_BYTES=%ld\r\n",
        P->GuestRAMAllocated
    );

    Print(
        L"FIRMWARE_INVENTORY_BYTES=%ld\r\n",
        P->FirmwareInventoryBytes
    );

    Print(
        L"MEMORY_BUDGET_VALID=%s\r\n",
        P->MemoryBudgetValid ? L"YES" : L"NO"
    );

    Print(L"HOST_WORKERS=%d\r\n", P->HostWorkers);
    Print(L"GUEST_CPUS=%d\r\n", P->GuestCPUs);

    Print(L"\r\n========== PLAN SUMMARY ==========\r\n");

    Print(L"PLAN_NODES=%d\r\n", P->Count);
    Print(L"PLAN_ORDERED=%d\r\n", P->OrderCount);
    Print(L"PLAN_READY=%d\r\n", P->ReadyCount);
    Print(L"PLAN_PENDING=%d\r\n", P->PendingCount);
    Print(L"PLAN_BLOCKED=%d\r\n", P->BlockedCount);
    Print(L"PLAN_DEFERRED=%d\r\n", P->DeferredCount);

    Print(
        L"DEPENDENCY_GRAPH_VALID=%s\r\n",
        P->GraphValid ? L"YES" : L"NO"
    );

    Print(
        L"PLAN_EXECUTION_AUTHORIZED=%s\r\n",
        P->ExecutionAuthorized ? L"YES" : L"NO"
    );
}
