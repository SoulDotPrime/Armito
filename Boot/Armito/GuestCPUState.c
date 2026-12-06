#include <efi.h>
#include <efilib.h>

#include "GuestCPUState.h"

#define REQUIRE(X) do {                       \
    if (!(X))                                 \
        return EFI_COMPROMISED_DATA;          \
    Context->TestsPassed++;                   \
} while (0)

EFI_STATUS ArmitoGuestCPUStateInitialize(
    ARMITO_GUEST_CPU_STATE *Context
)
{
    if (!Context)
        return EFI_INVALID_PARAMETER;

    SetMem(Context, sizeof(*Context), 0);

    REQUIRE(AppleSMPInit(&Context->SMP));
    REQUIRE(AppleSysRegCount() == 267u);
    REQUIRE(AppleM3SysRegCandidateCount() == 153u);

    for (UINT32 I = 0; I < ARMITO_GUEST_CPU_COUNT; I++) {

        UINT32 Affinity =
            ((I / 4u) << 8) | (I % 4u);

        AppleCPUState *CPU = &Context->SMP.cpu[I].apple;

        REQUIRE(CPU->fast_ipi == &Context->SMP.ipi);

        REQUIRE(CPU->initialized);
        REQUIRE(CPU->cpu_id == I);
        REQUIRE(CPU->affinity == Affinity);
        REQUIRE(CPU->register_count == 267u);
        REQUIRE(CPU->fast_ipi == &Context->SMP.ipi);

        for (UINT32 R = 0; R < APPLE_CPU_MAX_SYSREGS; R++)
            REQUIRE(CPU->values[R] == 0);

        Context->CPUCount++;
    }

    /*
     * Validate independent storage.
     * This does not authorize architectural register writes.
     */

    for (UINT32 I = 0; I < ARMITO_GUEST_CPU_COUNT; I++) {

        Context->SMP.cpu[I].apple.values[0] =
            0x41524D49544F0000ULL | I;
    }

    for (UINT32 I = 0; I < ARMITO_GUEST_CPU_COUNT; I++) {

        REQUIRE(
            Context->SMP.cpu[I].apple.values[0] ==
            (0x41524D49544F0000ULL | I)
        );

        Context->SMP.cpu[I].apple.values[0] = 0;
    }

    AppleCPUState InvalidCPU;

    REQUIRE(
        AppleCPUStateInit(&InvalidCPU, 8u, 0u)
            == APPLE_CPU_INVALID
    );

    REQUIRE(
        AppleCPUStateInit(&InvalidCPU, 0u, 1u)
            == APPLE_CPU_INVALID
    );

    /*
     * Validate every original catalog entry.
     */

    for (UINT32 I = 0; I < AppleSysRegCount(); I++) {

        const AppleSysRegDescriptor *R =
            AppleSysRegAt(I);

        REQUIRE(R != NULL);
        REQUIRE(R->name != NULL);
        REQUIRE(AppleSysRegResolve(R->encoding) == R);

        if (I > 0) {
            REQUIRE(
                AppleSysRegAt(I - 1u)->encoding <
                R->encoding
            );
        }
    }

    /*
     * Validate candidate metadata without granting
     * register execution permissions.
     */

    for (UINTN I = 0;
         I < AppleM3SysRegCandidateCount();
         I++) {

        const AppleM3SysRegCandidate *R =
            AppleM3SysRegCandidateAt(I);

        REQUIRE(R != NULL);
        REQUIRE(R->name != NULL);

        REQUIRE(
            AppleM3SysRegCandidateResolve(R->selector)
                == R
        );

        REQUIRE(AppleSysRegResolve(R->selector) == NULL);

        if (I > 0) {
            REQUIRE(
                AppleM3SysRegCandidateAt(I - 1u)->selector
                    < R->selector
            );
        }
    }

    /*
     * Exhaustive selector classification.
     */

    for (UINT32 S = 0; S < 65536u; S++) {

        AppleM3SysRegAccessInfo Info =
            AppleM3SysRegClassify((uint16_t)S);

        REQUIRE(!Info.semantic_execution_verified);

        switch (Info.classification) {

        case APPLE_M3_SYSREG_LEGACY_DESCRIPTOR:

            REQUIRE(Info.legacy != NULL);
            REQUIRE(Info.candidate == NULL);
            REQUIRE(Info.legacy->encoding == S);

            Context->LegacyRegisters++;
            break;

        case APPLE_M3_SYSREG_METADATA_ONLY:

            REQUIRE(Info.legacy == NULL);
            REQUIRE(Info.candidate != NULL);
            REQUIRE(Info.candidate->selector == S);

            Context->CandidateRegisters++;
            break;

        case APPLE_M3_SYSREG_UNKNOWN_SELECTOR:

            REQUIRE(Info.legacy == NULL);
            REQUIRE(Info.candidate == NULL);

            Context->UnknownSelectors++;
            break;

        default:
            return EFI_COMPROMISED_DATA;
        }

        Context->SelectorsTested++;
    }

    REQUIRE(Context->CPUCount == 8u);
    REQUIRE(Context->LegacyRegisters == 267u);
    REQUIRE(Context->CandidateRegisters == 153u);
    REQUIRE(Context->UnknownSelectors == 65116u);
    REQUIRE(Context->SelectorsTested == 65536u);

    /*
     * Confirm that metadata-only registers cannot
     * be accessed through AppleCPUState.
     */

    for (UINTN I = 0;
         I < AppleM3SysRegCandidateCount();
         I++) {

        UINT16 Selector =
            AppleM3SysRegCandidateAt(I)->selector;

        for (UINT32 C = 0; C < ARMITO_GUEST_CPU_COUNT; C++) {

            uint64_t Value = 0;

            REQUIRE(
                AppleCPUStateRead(
                    &Context->SMP.cpu[C].apple,
                    Selector, 3u, &Value
                ) == APPLE_CPU_UNKNOWN_REGISTER
            );

            REQUIRE(
                AppleCPUStateWrite(
                    &Context->SMP.cpu[C].apple,
                    Selector, 3u, 1u
                ) == APPLE_CPU_UNKNOWN_REGISTER
            );
        }
    }

    Context->Initialized = TRUE;
    Context->Validated = TRUE;

    Context->ArchitecturalStateComplete = FALSE;
    Context->SemanticExecutionAuthorized = FALSE;

    return EFI_SUCCESS;
}

VOID ArmitoGuestCPUStatePrint(
    const ARMITO_GUEST_CPU_STATE *Context
)
{
    if (!Context)
        return;

    Print(L"\r\n========== APPLE CPU STATE ==========\r\n");

    Print(L"APPLE_CPU_COUNT=%u\r\n", Context->CPUCount);

    Print(
        L"APPLE_CPU_STATE_BYTES=%u\r\n",
        (UINTN)sizeof(AppleCPUState)
    );

    for (UINTN I = 0; I < Context->CPUCount; I++) {

        Print(
            L"CPU[%u] AFFINITY=0x%x SYSREGS=%u\r\n",
            I,
            Context->SMP.cpu[I].apple.affinity,
            Context->SMP.cpu[I].apple.register_count
        );
    }

    Print(
        L"APPLE_SYSREG_LEGACY=%u\r\n",
        Context->LegacyRegisters
    );

    Print(
        L"APPLE_SYSREG_CANDIDATES=%u\r\n",
        Context->CandidateRegisters
    );

    Print(
        L"APPLE_SYSREG_UNKNOWN=%u\r\n",
        Context->UnknownSelectors
    );

    Print(
        L"APPLE_SYSREG_SELECTORS_TESTED=%u\r\n",
        Context->SelectorsTested
    );

    Print(
        L"APPLE_CPU_SYSREG_TESTS=%u\r\n",
        Context->TestsPassed
    );

    Print(
        L"APPLE_CPU_STATE_VALIDATED=%s\r\n",
        Context->Validated ? L"YES" : L"NO"
    );

    Print(L"APPLE_CPU_ARCHITECTURAL_COMPLETE=NO\r\n");
    Print(L"APPLE_SYSREG_SEMANTIC_EXECUTION=BLOCKED\r\n");
    Print(L"APPLE_FAST_IPI_BOUND=YES\r\n");
}


#define SMP_REQUIRE(X) do { \
    if (!(X)) return EFI_COMPROMISED_DATA; \
    Context->SMPTestsPassed++; \
} while (0)

EFI_STATUS ArmitoGuestSMPSelfTest(
    ARMITO_GUEST_CPU_STATE *Context
)
{
    if (!Context || !Context->Validated)
        return EFI_NOT_READY;

    AppleSMP *S = &Context->SMP;

    Context->SMPTestsPassed = 0;
    Context->SMPValidated = FALSE;

    UINT32 Performance = 0;
    UINT32 Efficiency = 0;

    SMP_REQUIRE(AppleSMPRunnableMask(S) == 0);

    for (UINT32 I = 0; I < 8; I++) {

        const AppleSMPTopology *T =
            AppleSMPGetTopology(I);

        SMP_REQUIRE(T != NULL);
        SMP_REQUIRE(T->id == I);
        SMP_REQUIRE(T->cluster == I / 4u);
        SMP_REQUIRE(T->affinity ==
                    ((I / 4u) << 8 | I % 4u));

        SMP_REQUIRE(S->cpu[I].apple.fast_ipi ==
                    &S->ipi);

        SMP_REQUIRE(AppleSMPGetPhase(S, I) ==
                    APPLE_SMP_OFFLINE);

        if (T->performance)
            Performance++;
        else
            Efficiency++;

        SMP_REQUIRE(!AppleSMPStart(S, I, 3));
        SMP_REQUIRE(AppleSMPStart(
            S, I, 0x800000000ULL + I * 4u
        ));

        SMP_REQUIRE(AppleSMPGetPhase(S, I) ==
                    APPLE_SMP_STARTING);

        SMP_REQUIRE(AppleSMPActivate(S, I));
        SMP_REQUIRE(!AppleSMPActivate(S, I));
    }

    SMP_REQUIRE(Performance == 4);
    SMP_REQUIRE(Efficiency == 4);
    SMP_REQUIRE(AppleSMPRunnableMask(S) == 0xffu);

    /* All 64 global source/destination combinations. */

    for (UINT32 Source = 0; Source < 8; Source++) {
        for (UINT32 Target = 0; Target < 8; Target++) {

            uint64_t Value = 0;
            uint64_t Route =
                ((uint64_t)(Target / 4u) << 16) |
                (Target % 4u);

            SMP_REQUIRE(AppleSMPWait(S, Target));

            SMP_REQUIRE(AppleCPUStateWrite(
                &S->cpu[Source].apple,
                APPLE_IPI_GLOBAL, 1, Route
            ) == APPLE_CPU_OK);

            for (UINT32 J = 0; J < 8; J++)
                SMP_REQUIRE(
                    AppleFastIPIRead(&S->ipi, J) ==
                    (J == Target ? 1u : 0u)
                );

            SMP_REQUIRE(AppleCPUStateRead(
                &S->cpu[Target].apple,
                APPLE_IPI_STATUS, 1, &Value
            ) == APPLE_CPU_OK);

            SMP_REQUIRE(Value == 1);
            SMP_REQUIRE(AppleFastIPIFIQ(
                &S->ipi, Target
            ));

            SMP_REQUIRE(AppleSMPPollInterrupts(S) ==
                        (1u << Target));

            SMP_REQUIRE(AppleSMPGetPhase(S, Target) ==
                        APPLE_SMP_RUNNING);

            SMP_REQUIRE(AppleCPUStateWrite(
                &S->cpu[Target].apple,
                APPLE_IPI_STATUS, 1, 1
            ) == APPLE_CPU_OK);

            SMP_REQUIRE(!AppleFastIPIFIQ(
                &S->ipi, Target
            ));
        }
    }

    /* All 32 local source/destination combinations. */

    for (UINT32 Source = 0; Source < 8; Source++) {
        for (UINT32 Core = 0; Core < 4; Core++) {

            UINT32 Target =
                (Source / 4u) * 4u + Core;

            SMP_REQUIRE(AppleSMPWait(S, Target));

            SMP_REQUIRE(AppleCPUStateWrite(
                &S->cpu[Source].apple,
                APPLE_IPI_LOCAL, 1, Core
            ) == APPLE_CPU_OK);

            SMP_REQUIRE(AppleSMPPollInterrupts(S) ==
                        (1u << Target));

            SMP_REQUIRE(AppleCPUStateWrite(
                &S->cpu[Target].apple,
                APPLE_IPI_STATUS, 1, 1
            ) == APPLE_CPU_OK);
        }
    }

    /* Independent IRQ and timer/FIQ wakeup. */

    for (UINT32 I = 0; I < 8; I++) {

        SMP_REQUIRE(AppleSMPWait(S, I));
        SMP_REQUIRE(AppleSMPSetIRQ(S, I, 1));
        SMP_REQUIRE(AppleSMPPollInterrupts(S) ==
                    (1u << I));
        SMP_REQUIRE(AppleSMPSetIRQ(S, I, 0));

        SMP_REQUIRE(AppleSMPWait(S, I));
        SMP_REQUIRE(AppleFastIPISetTimer(
            &S->ipi, I, 1
        ));

        SMP_REQUIRE(AppleFastIPIFIQ(&S->ipi, I));
        SMP_REQUIRE(AppleFastIPIRead(&S->ipi, I) == 0);

        SMP_REQUIRE(AppleSMPPollInterrupts(S) ==
                    (1u << I));

        SMP_REQUIRE(AppleFastIPISetTimer(
            &S->ipi, I, 0
        ));

        SMP_REQUIRE(!AppleFastIPIFIQ(&S->ipi, I));
        SMP_REQUIRE(AppleSMPStop(S, I));
    }

    SMP_REQUIRE(AppleSMPRunnableMask(S) == 0);

    /* Restore the same canonical CPU states in place. */

    SMP_REQUIRE(AppleSMPInit(S));

    for (UINT32 I = 0; I < 8; I++) {
        SMP_REQUIRE(AppleSMPGetPhase(S, I) ==
                    APPLE_SMP_OFFLINE);
        SMP_REQUIRE(!AppleFastIPIFIQ(&S->ipi, I));
        SMP_REQUIRE(!AppleSMPIRQLevel(S, I));
        SMP_REQUIRE(S->cpu[I].apple.fast_ipi ==
                    &S->ipi);
    }

    Context->SMPValidated = TRUE;

    Print(L"\r\n========== APPLE SMP ==========\r\n");
    Print(L"APPLE_SMP_CPUS=8\r\n");
    Print(L"APPLE_SMP_CLUSTERS=2\r\n");
    Print(L"APPLE_SMP_P_CORES=4\r\n");
    Print(L"APPLE_SMP_E_CORES=4\r\n");
    Print(L"APPLE_SMP_STATE_BYTES=%lu\r\n",
          (UINT64)sizeof(*S));
    Print(L"APPLE_SMP_TESTS_PASSED=%lu\r\n",
          (UINT64)Context->SMPTestsPassed);
    Print(L"APPLE_CPU_STATE_OWNER=APPLE_SMP\r\n");
    Print(L"APPLE_CPU_STATE_DUPLICATED=NO\r\n");
    Print(L"APPLE_FAST_IPI_GLOBAL_PAIRS=64\r\n");
    Print(L"APPLE_FAST_IPI_LOCAL_PAIRS=32\r\n");
    Print(L"APPLE_FAST_IPI_SYSREG_PATH=PASS\r\n");
    Print(L"APPLE_SMP_IRQ_WAKEUP=PASS\r\n");
    Print(L"APPLE_SMP_FIQ_WAKEUP=PASS\r\n");
    Print(L"APPLE_SMP_TEST_STATE_RESET=YES\r\n");
    Print(L"APPLE_SMP_PARALLEL_EXECUTION=NO\r\n");

    return EFI_SUCCESS;
}
