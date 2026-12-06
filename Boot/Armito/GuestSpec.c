#include <efi.h>
#include <efilib.h>

#include "GuestSpec.h"
#include "GuestSpecGenerated.h"

#define C8(Value) ((const CHAR8 *)(Value))

#define COMPONENT(Key) { \
    C8(#Key), \
    C8(GUEST_##Key##_PATH), \
    C8(GUEST_##Key##_SHA256), \
    GUEST_##Key##_BYTES \
}

static const ARMITO_GUEST_COMPONENT Components[] = {

    COMPONENT(LLB),
    COMPONENT(IBOOT),
    COMPONENT(DEVICETREE),
    COMPONENT(SPTM),
    COMPONENT(TXM),
    COMPONENT(KERNEL),
    COMPONENT(AGX),
    COMPONENT(ANE),
    COMPONENT(ANS),
    COMPONENT(DCP),
    COMPONENT(SEP)
};

_Static_assert(
    sizeof(Components) / sizeof(Components[0])
        == ArmitoGuestComponentCount,
    "Guest component count mismatch"
);

EFI_STATUS ArmitoGuestSpecInitialize(
    ARMITO_GUEST_SPEC *S
)
{
    if (!S)
        return EFI_INVALID_PARAMETER;

    SetMem(S, sizeof(*S), 0);

    S->Architecture = C8("ARM64e");
    S->SoC = C8(GUEST_SOC_NAME);
    S->DeviceClass = C8(GUEST_DEVICE_CLASS);
    S->MacOSVersion = C8(GUEST_MACOS_VERSION);
    S->MacOSBuild = C8(GUEST_MACOS_BUILD);

    S->SoCID = GUEST_SOC_ID;

    /*
     * Initial T8122 target configuration.
     * DeviceTree reconciliation remains pending.
     */

    S->TargetCPUs = 8;
    S->TargetPerformanceCPUs = 4;
    S->TargetEfficiencyCPUs = 4;
    S->TargetClusters = 2;
    S->TargetPageBytes = 16384;

    S->FirmwareIdentityCount =
        GUEST_IDENTITY_COUNT;

    S->FirmwareFileCount =
        GUEST_FIRMWARE_COUNT;

    S->FirmwareBytes =
        GUEST_FIRMWARE_BYTES;

    S->RequiresARM64e = TRUE;
    S->RequiresPointerAuthentication = TRUE;
    S->RequiresAppleSysReg = TRUE;
    S->RequiresAppleFastIPI = TRUE;
    S->RequiresAppleSMP = TRUE;
    S->RequiresAppleAIC = TRUE;
    S->RequiresAppleMMU = TRUE;
    S->RequiresMemoryBus = TRUE;
    S->RequiresSPTM = TRUE;
    S->RequiresTXM = TRUE;

    S->BuildInventoryVerified = TRUE;

    S->RuntimeInventoryVerified = FALSE;
    S->FirmwareExecutionAuthorized = FALSE;

    S->Components = Components;
    S->ComponentCount =
        sizeof(Components) / sizeof(Components[0]);

    if (S->TargetPerformanceCPUs +
        S->TargetEfficiencyCPUs != S->TargetCPUs)
        return EFI_COMPROMISED_DATA;

    if (S->FirmwareFileCount < S->ComponentCount)
        return EFI_COMPROMISED_DATA;

    for (UINTN I = 0; I < S->ComponentCount; I++) {

        if (!S->Components[I].Bytes ||
            !S->Components[I].Path ||
            !S->Components[I].SHA256)
            return EFI_COMPROMISED_DATA;
    }

    return EFI_SUCCESS;
}

VOID ArmitoGuestSpecPrint(
    const ARMITO_GUEST_SPEC *S
)
{
    Print(L"\r\n========== APPLE GUEST SPEC ==========\r\n");

    Print(L"GUEST_ARCH=%a\r\n", S->Architecture);
    Print(L"GUEST_SOC=%a\r\n", S->SoC);
    Print(L"GUEST_SOC_ID=0x%x\r\n", (UINTN)S->SoCID);

    Print(L"GUEST_BOARD=%a\r\n", S->DeviceClass);
    Print(L"MACOS_VERSION=%a\r\n", S->MacOSVersion);
    Print(L"MACOS_BUILD=%a\r\n", S->MacOSBuild);

    Print(L"TARGET_CPUS=%d\r\n", (UINTN)S->TargetCPUs);

    Print(
        L"TARGET_P_CORES=%d\r\n",
        (UINTN)S->TargetPerformanceCPUs
    );

    Print(
        L"TARGET_E_CORES=%d\r\n",
        (UINTN)S->TargetEfficiencyCPUs
    );

    Print(
        L"TARGET_CLUSTERS=%d\r\n",
        (UINTN)S->TargetClusters
    );

    Print(
        L"TARGET_PAGE_BYTES=%d\r\n",
        (UINTN)S->TargetPageBytes
    );

    Print(L"TARGET_TOPOLOGY_DT_CHECK=PENDING\r\n");

    Print(
        L"FIRMWARE_IDENTITIES=%d\r\n",
        (UINTN)S->FirmwareIdentityCount
    );

    Print(
        L"FIRMWARE_FILES=%d\r\n",
        (UINTN)S->FirmwareFileCount
    );

    Print(
        L"FIRMWARE_BYTES=%ld\r\n",
        S->FirmwareBytes
    );

    Print(
        L"BUILD_INVENTORY_VERIFIED=%s\r\n",
        S->BuildInventoryVerified ? L"YES" : L"NO"
    );

    Print(L"RUNTIME_INVENTORY_VERIFIED=NO\r\n");

    Print(L"\r\n========== GUEST REQUIREMENTS ==========\r\n");

    Print(L"ARM64E=REQUIRED\r\n");
    Print(L"POINTER_AUTH=REQUIRED\r\n");
    Print(L"APPLE_SYSREG=REQUIRED\r\n");
    Print(L"APPLE_FAST_IPI=REQUIRED\r\n");
    Print(L"APPLE_SMP=REQUIRED\r\n");
    Print(L"APPLE_AIC=REQUIRED\r\n");
    Print(L"APPLE_MMU=REQUIRED\r\n");
    Print(L"MEMORY_BUS=REQUIRED\r\n");
    Print(L"SPTM=REQUIRED\r\n");
    Print(L"TXM=REQUIRED\r\n");

    Print(L"\r\n========== FIRMWARE CONTRACT ==========\r\n");

    for (UINTN I = 0; I < S->ComponentCount; I++) {

        const ARMITO_GUEST_COMPONENT *C =
            &S->Components[I];

        Print(
            L"%a: %ld bytes\r\n",
            C->Name,
            C->Bytes
        );
    }

    Print(L"FIRMWARE_EXECUTION_AUTHORIZED=NO\r\n");
}
