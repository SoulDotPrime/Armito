#include "FirmwareRuntime.h"
#include "GuestReferenceExecution.h"
#include <efi.h>
#include <efilib.h>

#include "HOSTSpecGUEST.h"
#include "GuestSpec.h"
#include "CorrelationMatrix.h"
#include "ExecutionPlan.h"
#include "GuestMemory.h"
#include "GuestMemoryBus.h"
#include "GuestCPUState.h"
#include "GuestMMU.h"
#include "GuestAIC.h"
#include "GuestTimer.h"
#include "GuestUIR.h"
#include "GuestCPUToCPU.h"

static ARMITO_HOST_CLOCK_EFI RuntimeHostClock;
static ARMITO_GUEST_TIMER RuntimeGuestTimer;


static ARMITO_HOST_SPEC HostSpec;
static ARMITO_GUEST_SPEC GuestSpec;
static ARMITO_CORRELATION_MATRIX Matrix;
static ARMITO_EXECUTION_PLAN ExecutionPlan;
static ARMITO_GUEST_MEMORY GuestMemory;
static ARMITO_FIRMWARE_RUNTIME FirmwareRuntime;
static ARMITO_GUEST_MEMORY_BUS GuestBus;
static ARMITO_GUEST_CPU_STATE GuestCPUState;
static ARMITO_GUEST_CPU_TO_CPU CPUToCPU;
static ARMITO_GUEST_MMU GuestMMU;
static ARMITO_GUEST_AIC GuestAIC;

EFI_STATUS efi_main(
    EFI_HANDLE ImageHandle,
    EFI_SYSTEM_TABLE *SystemTable
)
{
    InitializeLib(ImageHandle, SystemTable);

    if (ST->ConOut) {
        uefi_call_wrapper(
            ST->ConOut->ClearScreen,
            1, ST->ConOut
        );
    }

    Print(L"========== ARMITO CORE ==========\r\n");
    Print(L"EXECUTABLE=Armito.efi\r\n");
    Print(L"ARMITO_ENTRY=PASS\r\n");
    Print(L"ARMITO_CONTROL=ACTIVE\r\n");
    Print(L"HOST_ARCHITECTURE=X86_64\r\n");
    Print(L"GUEST_TARGET=APPLE_M3_T8122\r\n");
    Print(L"UEFI_BOOT_SERVICES=AVAILABLE\r\n");

    EFI_STATUS Status = ArmitoHostSpecGather(&HostSpec);

    ArmitoHostSpecPrint(&HostSpec);

    Print(L"\r\n========== HOST ADAPTATION ==========\r\n");

    if (EFI_ERROR(Status)) {
        Print(L"HOSTSpecGUEST=FAIL: %r\r\n", Status);
    } else {
        Print(L"HOSTSpecGUEST=GATHERED\r\n");
    }

    EFI_STATUS GuestStatus =
        ArmitoGuestSpecInitialize(&GuestSpec);

    if (EFI_ERROR(GuestStatus)) {

        Print(L"GUEST_SPEC=FAIL: %r\r\n", GuestStatus);

    } else {

        ArmitoGuestSpecPrint(&GuestSpec);

        Print(L"GUEST_SPEC=READY\r\n");
    }

    EFI_STATUS MatrixStatus = EFI_NOT_READY;

    if (!EFI_ERROR(Status) && !EFI_ERROR(GuestStatus)) {

        MatrixStatus = ArmitoCorrelationBuild(
            &HostSpec,
            &GuestSpec,
            &Matrix
        );
    }

    if (EFI_ERROR(MatrixStatus)) {

        Print(
            L"HOST_DECISION_MATRIX=FAIL: %r\r\n",
            MatrixStatus
        );

    } else {

        ArmitoCorrelationPrint(&Matrix);

        Print(L"HOST_DECISION_MATRIX=READY\r\n");
    }
    Print(
        L"CPUToCPU=%s\r\n",
        EFI_ERROR(MatrixStatus)
            ? L"PENDING" : L"STRATEGY_SELECTED"
    );
    EFI_STATUS PlanTestStatus =
        ArmitoExecutionPlanSelfTest();

    Print(
        L"EXECUTION_PLAN_SELFTEST=%s\r\n",
        EFI_ERROR(PlanTestStatus)
            ? L"FAIL" : L"PASS"
    );

    EFI_STATUS PlanStatus = EFI_NOT_READY;

    if (!EFI_ERROR(MatrixStatus) &&
        !EFI_ERROR(PlanTestStatus)) {

        PlanStatus = ArmitoExecutionPlanBuild(
            &HostSpec,
            &GuestSpec,
            &Matrix,
            &ExecutionPlan
        );
    }

    if (EFI_ERROR(PlanStatus)) {

        Print(
            L"ADAPTIVE_EXECUTION_PLAN=FAIL: %r\r\n",
            PlanStatus
        );

    } else {

        EFI_STATUS MemoryTest =
            ArmitoGuestMemorySelfTest();

        Print(
            L"GUEST_MEMORY_SELFTEST=%s\r\n",
            EFI_ERROR(MemoryTest)
                ? L"FAIL" : L"PASS"
        );

        EFI_STATUS MemoryStatus = EFI_NOT_READY;

        if (!EFI_ERROR(MemoryTest) &&
            ExecutionPlan.MemoryBudgetValid) {

            /*
             * Initial bounded allocation:
             * 64 MiB, with alignment overhead
             * included in the available budget.
             */

            UINT64 Bytes = 64ULL * 1024ULL * 1024ULL;

            if (ExecutionPlan.GuestRAMBudget >=
                Bytes + ARMITO_GUEST_GRANULE) {

                MemoryStatus = ArmitoGuestMemoryAllocate(
                    &GuestMemory,
                    0x800000000ULL,
                    Bytes
                );
            }
        }

        if (!EFI_ERROR(MemoryStatus)) {

            UINT64 Pattern = 0x41524D49544F4D33ULL;
            UINT64 Readback = 0;

            for (UINT64 Offset = 0;
                 Offset < GuestMemory.Size;
                 Offset += ARMITO_GUEST_GRANULE) {

                UINT64 Expected = Pattern ^ Offset;

                MemoryStatus = ArmitoGuestMemoryWrite(
                    &GuestMemory,
                    GuestMemory.GuestBase + Offset,
                    &Expected,
                    sizeof(Expected)
                );

                if (EFI_ERROR(MemoryStatus))
                    break;

                MemoryStatus = ArmitoGuestMemoryRead(
                    &GuestMemory,
                    GuestMemory.GuestBase + Offset,
                    &Readback,
                    sizeof(Readback)
                );

                if (EFI_ERROR(MemoryStatus) ||
                    Readback != Expected) {

                    MemoryStatus = EFI_COMPROMISED_DATA;
                    break;
                }
            }
        }

        if (!EFI_ERROR(MemoryStatus)) {

            GuestMemory.Validated = TRUE;

            ExecutionPlan.GuestRAMAllocated =
                GuestMemory.Size;

            ExecutionPlan.Nodes[
                PlanGuestRAM
            ].BackendReady = TRUE;

            MemoryStatus = ArmitoExecutionPlanResolve(
                &ExecutionPlan
            );

            if (EFI_ERROR(MemoryStatus)) {

                ExecutionPlan.Nodes[
                    PlanGuestRAM
                ].BackendReady = FALSE;

                ExecutionPlan.GuestRAMAllocated = 0;
            }
        }

        if (EFI_ERROR(MemoryStatus)) {

            if (GuestMemory.Allocated)
                ArmitoGuestMemoryRelease(&GuestMemory);

            Print(
                L"GUEST_MEMORY_BACKEND=FAIL: %r\r\n",
                MemoryStatus
            );

        } else {

            ArmitoGuestMemoryPrint(&GuestMemory);

            Print(L"GUEST_MEMORY_BACKEND=READY\r\n");

            EFI_STATUS BusStatus =
                ArmitoGuestMemoryBusInitialize(
                    &GuestBus,
                    &GuestMemory
                );

            if (!EFI_ERROR(BusStatus)) {

                ExecutionPlan.Nodes[
                    PlanMemoryBus
                ].BackendReady = TRUE;

                BusStatus = ArmitoExecutionPlanResolve(
                    &ExecutionPlan
                );

                if (EFI_ERROR(BusStatus)) {

                    ExecutionPlan.Nodes[
                        PlanMemoryBus
                    ].BackendReady = FALSE;

                    ArmitoExecutionPlanResolve(
                        &ExecutionPlan
                    );
                }
            }

            if (EFI_ERROR(BusStatus)) {

                Print(
                    L"MEMORY_BUS_BACKEND=FAIL: %r\r\n",
                    BusStatus
                );

            } else {

                ArmitoGuestMemoryBusPrint(&GuestBus);

                Print(L"MEMORY_BUS_BACKEND=READY\r\n");

                EFI_STATUS CPUStatus = EFI_NOT_READY;

                if (GuestSpec.TargetCPUs ==
                    ARMITO_GUEST_CPU_COUNT) {

                    CPUStatus =
                        ArmitoGuestCPUStateInitialize(
                            &GuestCPUState
                        );
                }

                if (!EFI_ERROR(CPUStatus)) {

                    ExecutionPlan.Nodes[
                        PlanCPUState
                    ].BackendReady = TRUE;

                    /*
                     * SysReg metadata is validated, but the
                     * semantic execution backend remains pending.
                     */

                    CPUStatus =
                        ArmitoExecutionPlanResolve(
                            &ExecutionPlan
                        );

                    if (EFI_ERROR(CPUStatus)) {

                        ExecutionPlan.Nodes[
                            PlanCPUState
                        ].BackendReady = FALSE;

                        ArmitoExecutionPlanResolve(
                            &ExecutionPlan
                        );
                    }
                }

                if (EFI_ERROR(CPUStatus)) {

                    Print(
                        L"APPLE_CPU_STATE_BACKEND=FAIL: %r\r\n",
                        CPUStatus
                    );

                } else {

                    ArmitoGuestCPUStatePrint(
                        &GuestCPUState
                    );

                    Print(L"APPLE_CPU_STATE_BACKEND=READY\r\n");
                    Print(L"APPLE_SYSREG_CATALOG=READY\r\n");
                    Print(L"APPLE_SYSREG_BACKEND=PENDING\r\n");

                    EFI_STATUS MMUStatus =
                        ArmitoGuestMMUInitialize(
                            &GuestMMU,
                            &GuestBus,
                            &GuestCPUState
                        );

                    if (EFI_ERROR(MMUStatus)) {

                        Print(
                            L"APPLE_MMU_SELFTEST=FAIL: %r\r\n",
                            MMUStatus
                        );

                    } else {

                        ArmitoGuestMMUPrint(&GuestMMU);

                        Print(L"APPLE_MMU_SELFTEST=PASS\r\n");

                        ExecutionPlan.Nodes[
                            PlanMMU
                        ].BackendReady = TRUE;

                        MMUStatus =
                            ArmitoExecutionPlanResolve(
                                &ExecutionPlan
                            );

                        if (EFI_ERROR(MMUStatus)) {

                            ExecutionPlan.Nodes[
                                PlanMMU
                            ].BackendReady = FALSE;

                            ArmitoExecutionPlanResolve(
                                &ExecutionPlan
                            );

                            Print(
                                L"APPLE_MMU_BACKEND=FAIL: %r\r\n",
                                MMUStatus
                            );

                        } else {

                            Print(
                                L"APPLE_MMU_BACKEND=VALIDATED\r\n"
                            );

                            EFI_STATUS SMPStatus =
                                ArmitoGuestSMPSelfTest(
                                    &GuestCPUState
                                );

                            if (!EFI_ERROR(SMPStatus)) {

                                ExecutionPlan.Nodes[
                                    PlanSMP
                                ].BackendReady = TRUE;

                                ExecutionPlan.Nodes[
                                    PlanFastIPI
                                ].BackendReady = TRUE;

                                SMPStatus =
                                    ArmitoExecutionPlanResolve(
                                        &ExecutionPlan
                                    );
                            }

                            if (EFI_ERROR(SMPStatus)) {

                                ExecutionPlan.Nodes[
                                    PlanSMP
                                ].BackendReady = FALSE;

                                ExecutionPlan.Nodes[
                                    PlanFastIPI
                                ].BackendReady = FALSE;

                                ArmitoExecutionPlanResolve(
                                    &ExecutionPlan
                                );

                                Print(
                                    L"APPLE_SMP_SELFTEST=FAIL: %r\r\n",
                                    SMPStatus
                                );

                            } else {

                                Print(L"APPLE_SMP_SELFTEST=PASS\r\n");
                                Print(L"APPLE_SMP_BACKEND=READY\r\n");
                                Print(L"APPLE_FAST_IPI_BACKEND=READY\r\n");

                                EFI_STATUS AICStatus =
                                    ArmitoGuestAICInitialize(
                                        &GuestAIC,
                                        &GuestBus,
                                        &GuestCPUState
                                    );

                                ArmitoGuestAICPrint(&GuestAIC);

                                if (!EFI_ERROR(AICStatus)) {

                                    ExecutionPlan.Nodes[
                                        PlanAIC
                                    ].BackendReady = TRUE;

                                    AICStatus =
                                        ArmitoExecutionPlanResolve(
                                            &ExecutionPlan
                                        );
                                }

                                if (EFI_ERROR(AICStatus)) {

                                    ExecutionPlan.Nodes[
                                        PlanAIC
                                    ].BackendReady = FALSE;

                                    ArmitoExecutionPlanResolve(
                                        &ExecutionPlan
                                    );

                                    Print(
                                        L"APPLE_AIC_BACKEND=FAIL: %r\r\n",
                                        AICStatus
                                    );

                                } else {

                                    Print(L"APPLE_AIC_SELFTEST=PASS\r\n");
                                    Print(L"APPLE_AIC_BACKEND=READY\r\n");
                                }

                            }

                        }
                    }

                }

            }
        }


    {
        EFI_STATUS TimerStatus;
        UINT64 CounterBefore;
        UINT64 CounterAfter;
        UINTN TimerIteration;
        BOOLEAN TimerPassed = TRUE;

        Print(L"\r\n========== HOST CLOCK RUNTIME ==========\r\n");

        TimerStatus = ArmitoHostClockInitialize(
            &RuntimeHostClock
        );

        ArmitoHostClockPrint(&RuntimeHostClock);

        if (EFI_ERROR(TimerStatus)) {
            Print(
                L"HOST_CLOCK_CALIBRATION=FAIL (%r)\r\n",
                TimerStatus
            );

            TimerPassed = FALSE;
        } else {
            Print(L"HOST_CLOCK_CALIBRATION=PASS\r\n");

            TimerStatus = ArmitoGuestTimerInitialize(
                &RuntimeGuestTimer,
                &RuntimeHostClock,
                &GuestCPUState,
                24000000ULL
            );

            if (EFI_ERROR(TimerStatus)) {
                Print(
                    L"APPLE_TIMER_RUNTIME_INIT=FAIL (%r)\r\n",
                    TimerStatus
                );

                TimerPassed = FALSE;
            } else {
                Print(
                    L"APPLE_TIMER_FREQUENCY_PROFILE=SYNTHETIC_TEST\r\n"
                );

                CounterBefore = AppleTimerClockRead(
                    &RuntimeGuestTimer.Timer.clock
                );

                for (TimerIteration = 0;
                     TimerIteration < 10;
                     ++TimerIteration) {

                    TimerStatus = uefi_call_wrapper(
                        BS->Stall,
                        1,
                        10000
                    );

                    if (EFI_ERROR(TimerStatus)) {
                        TimerPassed = FALSE;
                        break;
                    }

                    TimerStatus = ArmitoGuestTimerPoll(
                        &RuntimeGuestTimer
                    );

                    if (EFI_ERROR(TimerStatus)) {
                        TimerPassed = FALSE;
                        break;
                    }
                }

                CounterAfter = AppleTimerClockRead(
                    &RuntimeGuestTimer.Timer.clock
                );

                if (CounterAfter <= CounterBefore ||
                    RuntimeGuestTimer.Polls != 10 ||
                    RuntimeGuestTimer.Faulted ||
                    RuntimeGuestTimer.ElapsedNS < 80000000ULL ||
                    RuntimeGuestTimer.ElapsedNS > 2000000000ULL)
                    TimerPassed = FALSE;

                ArmitoGuestTimerPrint(&RuntimeGuestTimer);
            }
        }

        Print(
            L"APPLE_TIMER_RUNTIME_SMOKE_TEST=%s\r\n",
            TimerPassed ? L"PASS" : L"FAIL"
        );

        Print(L"APPLE_TIMER_ARCHITECTURAL_CLOSURE=PENDING\r\n");
        Print(L"APPLE_TIMER_MULTICORE_SYNC=PENDING\r\n");
        Print(L"APPLE_TIMER_SYSREG_BINDING=PENDING\r\n");
    }

ArmitoExecutionPlanPrint(&ExecutionPlan);

        Print(
            L"APPLE_AIC_RUNTIME_READY=%s\r\n",
            ExecutionPlan.Nodes[PlanAIC].BackendReady
                ? L"YES" : L"NO"
        );


        Print(L"ADAPTIVE_EXECUTION_PLAN=READY\r\n");
    }


    {
        EFI_STATUS UIRStatus = ArmitoGuestUIRSelfTest();

        Print(
            L"UIR_RUNTIME_SELFTEST=%s\r\n",
            EFI_ERROR(UIRStatus) ? L"FAIL" : L"PASS"
        );

        Print(L"UIR_DECODER_BINDING=PENDING\r\n");
        Print(L"UIR_SEMANTIC_EXECUTION=PENDING\r\n");
        Print(L"UIR_CPUToCPU_BINDING=CONTROLLED_REFERENCE_READY\r\n");
        Print(L"UIR_GUEST_EXECUTION_AUTHORIZED=NO\r\n");
    }


    {
        EFI_STATUS C2CStatus =
            ArmitoGuestCPUToCPUInitialize(
                &CPUToCPU,
                &HostSpec,
                &GuestSpec,
                &Matrix,
                &ExecutionPlan,
                &GuestCPUState
            );

        if (!EFI_ERROR(C2CStatus))
            C2CStatus = ArmitoGuestCPUToCPUSelfTest(
                &CPUToCPU
            );

        Print(L"CPUToCPU_RUNTIME_SELFTEST=%s\r\n",
            EFI_ERROR(C2CStatus) ? L"FAIL" : L"PASS");

        if (EFI_ERROR(C2CStatus))
            Print(L"CPUToCPU_RUNTIME_STATUS=%r\r\n",
                C2CStatus);
    }

    if (EFI_ERROR(ArmitoGuestReferenceExecutionSelfTest())) {
        Print(L"C2_EFI_REFERENCE_SELFTEST=FAIL\n");
        return EFI_DEVICE_ERROR;
    }


    if (GuestMemory.Allocated && GuestMemory.Validated &&
        ExecutionPlan.GuestRAMBudget >= GuestMemory.Size &&
        ExecutionPlan.GuestRAMBudget - GuestMemory.Size >=
            192ULL * 1024ULL * 1024ULL) {

        EFI_STATUS FirmwareStatus =
            ArmitoFirmwareRuntimeLoad(
                ImageHandle, &FirmwareRuntime);

        if (EFI_ERROR(FirmwareStatus))
            Print(L"C4_RUNTIME_STATUS=%r\\r\\n",
                FirmwareStatus);
    } else {
        Print(L"C4_RUNTIME_MEMORY_BUDGET=INSUFFICIENT\\r\\n");
    }

    Print(L"APPLE_FIRMWARE_EXECUTION=PENDING\r\n");
    Print(L"ARMITO_STATE=STANDBY\r\n");

    for (;;) {

        if (ST->ConIn && ST->ConIn->WaitForKey) {

            UINTN EventIndex;

            Status = uefi_call_wrapper(
                BS->WaitForEvent, 3,
                1, &ST->ConIn->WaitForKey,
                &EventIndex
            );

            if (!EFI_ERROR(Status)) {

                EFI_INPUT_KEY Key;

                Status = uefi_call_wrapper(
                    ST->ConIn->ReadKeyStroke, 2,
                    ST->ConIn, &Key
                );

                if (!EFI_ERROR(Status) &&
                    (Key.UnicodeChar == L'r' ||
                     Key.UnicodeChar == L'R')) {

                    ArmitoHostSpecPrint(&HostSpec);
                }

                if (!EFI_ERROR(Status) &&
                    !EFI_ERROR(GuestStatus) &&
                    (Key.UnicodeChar == L'g' ||
                     Key.UnicodeChar == L'G')) {

                    ArmitoGuestSpecPrint(&GuestSpec);
                }

                if (!EFI_ERROR(Status) &&
                    !EFI_ERROR(MatrixStatus) &&
                    (Key.UnicodeChar == L'm' ||
                     Key.UnicodeChar == L'M')) {

                    ArmitoCorrelationPrint(&Matrix);
                }

                if (!EFI_ERROR(Status) &&
                    !EFI_ERROR(PlanStatus) &&
                    (Key.UnicodeChar == L'p' ||
                     Key.UnicodeChar == L'P')) {

                    ArmitoExecutionPlanPrint(&ExecutionPlan);
                }

                continue;
            }
        }

        uefi_call_wrapper(BS->Stall, 1, 1000000);
    }
}
