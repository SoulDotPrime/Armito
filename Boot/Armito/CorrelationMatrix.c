#include <efi.h>
#include <efilib.h>

#include "CorrelationMatrix.h"

#define C8(X) ((const CHAR8 *)(X))

static const CHAR8 *StrategyName(
    ARMITO_STRATEGY Strategy
)
{
    switch (Strategy) {

    case ArmitoNative:
        return C8("NATIVE");

    case ArmitoTranslated:
        return C8("TRANSLATED");

    case ArmitoEmulated:
        return C8("EMULATED");

    case ArmitoHybrid:
        return C8("HYBRID");

    case ArmitoDeferred:
        return C8("DEFERRED");

    default:
        return C8("UNSUPPORTED");
    }
}

static EFI_STATUS AddEntry(
    ARMITO_CORRELATION_MATRIX *M,
    const CHAR8 *Component,
    const CHAR8 *Domain,
    const CHAR8 *Backend,
    const CHAR8 *Reason,
    ARMITO_STRATEGY Strategy,
    BOOLEAN HostAvailable,
    BOOLEAN BackendReady
)
{
    if (M->Count >= ARMITO_MATRIX_CAPACITY)
        return EFI_OUT_OF_RESOURCES;

    ARMITO_CORRELATION_ENTRY *E =
        &M->Entries[M->Count++];

    E->Component = Component;
    E->Domain = Domain;
    E->Backend = Backend;
    E->Reason = Reason;
    E->Strategy = Strategy;

    E->HostAvailable = HostAvailable;
    E->BackendReady = BackendReady;

    /*
     * B2.3 selects prospective strategies.
     * Guest execution is not authorized.
     */

    E->ExecutionAuthorized = FALSE;

    switch (Strategy) {

    case ArmitoNative:
        M->NativeCount++;
        break;

    case ArmitoTranslated:
        M->TranslatedCount++;
        break;

    case ArmitoEmulated:
        M->EmulatedCount++;
        break;

    case ArmitoHybrid:
        M->HybridCount++;
        break;

    case ArmitoDeferred:
        M->DeferredCount++;
        break;

    case ArmitoUnsupported:
        M->UnsupportedCount++;
        break;
    }

    if (BackendReady)
        M->ReadyCount++;

    return EFI_SUCCESS;
}

#define ADD(C,D,B,R,S,H,A) do { \
    EFI_STATUS Result = AddEntry( \
        M, C8(C), C8(D), C8(B), C8(R), \
        S, H, A \
    ); \
    if (EFI_ERROR(Result)) \
        return Result; \
} while (0)

EFI_STATUS ArmitoCorrelationBuild(
    const ARMITO_HOST_SPEC *H,
    const ARMITO_GUEST_SPEC *G,
    ARMITO_CORRELATION_MATRIX *M
)
{
    if (!H || !G || !M)
        return EFI_INVALID_PARAMETER;

    SetMem(M, sizeof(*M), 0);

    if (!H->LongMode ||
        !H->MemoryMapAvailable ||
        !G->TargetCPUs ||
        !G->BuildInventoryVerified)
        return EFI_UNSUPPORTED;

    M->HostWorkers =
        H->MPServicesAvailable
        ? H->EnabledProcessors
        : 1;

    if (!M->HostWorkers)
        M->HostWorkers = 1;

    M->GuestCPUs = G->TargetCPUs;

    M->GuestCPUsPerWorker =
        M->GuestCPUs / M->HostWorkers +
        !!(M->GuestCPUs % M->HostWorkers);

    M->RequiresGuestScheduling =
        M->GuestCPUs > M->HostWorkers;

    M->HostAVXSupported = H->AVX;
    M->HostAVXUsable = H->AVXUsable;
    M->HostAVX2Supported = H->AVX2;
    M->HostAVX2Usable = H->AVX2Usable;

    /*
     * Host services already exercised by B2.1.
     */

    ADD(
        "HOSTSpecGUEST", "CPUID",
        "X86_CPUID",
        "HOST_CPU_IDENTIFICATION",
        ArmitoNative, TRUE, TRUE
    );

    ADD(
        "HOSTSpecGUEST", "MEMORY_MAP",
        "UEFI_MEMORY_MAP",
        "HOST_ADDRESS_SPACE_INVENTORY",
        ArmitoNative,
        H->MemoryMapAvailable,
        H->MemoryMapAvailable
    );

    ADD(
        "HOSTSpecGUEST", "PCI_INVENTORY",
        "UEFI_PCI_IO",
        "HOST_DEVICE_IDENTIFICATION",
        H->PCIInventoryAvailable
            ? ArmitoNative : ArmitoDeferred,
        H->PCIInventoryAvailable,
        H->PCIInventoryAvailable
    );

    ADD(
        "HOSTSpecGUEST", "FRAMEBUFFER",
        "UEFI_GOP",
        "HOST_DISPLAY_INFORMATION",
        H->GOPAvailable
            ? ArmitoNative : ArmitoDeferred,
        H->GOPAvailable,
        H->GOPAvailable
    );

    /*
     * CPUToCPU.
     */

    ADD(
        "CPUToCPU", "ARM64E",
        "UIR_X86_64",
        "CROSS_ISA_TRANSLATION_REQUIRED",
        ArmitoTranslated, H->LongMode, FALSE
    );

    ADD(
        "CPUToCPU", "INTEGER",
        "X86_INTEGER",
        "SEMANTIC_INTEGER_LOWERING",
        ArmitoTranslated, H->LongMode, FALSE
    );

    ADD(
        "CPUToCPU", "BRANCH",
        "X86_CONTROL_FLOW",
        "GUEST_CONTROL_FLOW_TRANSLATION",
        ArmitoTranslated, H->LongMode, FALSE
    );

    ADD(
        "CPUToCPU", "NZCV",
        "X86_FLAGS_AND_SOFTWARE",
        "ARM_FLAG_SEMANTICS_REQUIRED",
        ArmitoHybrid, H->LongMode, FALSE
    );

    ADD(
        "CPUToCPU", "NEON_128",
        H->SSE2 ? "SSE2_BASELINE" : "SCALAR",
        "VECTOR_SEMANTICS_AND_LANE_MAPPING",
        H->SSE2 ? ArmitoHybrid : ArmitoEmulated,
        H->LongMode, FALSE
    );

    ADD(
        "CPUToCPU", "AES",
        H->AES ? "AES_NI" : "SOFTWARE_AES",
        "CRYPTOGRAPHIC_SEMANTIC_MAPPING",
        H->AES ? ArmitoHybrid : ArmitoEmulated,
        H->LongMode, FALSE
    );

    ADD(
        "CPUToCPU", "PMULL",
        H->PCLMUL ? "PCLMULQDQ" : "SOFTWARE_PMULL",
        "POLYNOMIAL_MULTIPLICATION",
        H->PCLMUL
            ? ArmitoHybrid : ArmitoEmulated,
        H->LongMode, FALSE
    );

    ADD(
        "CPUToCPU", "SHA",
        H->SHA ? "X86_SHA" : "SOFTWARE_SHA",
        "HASH_SEMANTICS_REQUIRED",
        H->SHA ? ArmitoHybrid : ArmitoEmulated,
        H->LongMode, FALSE
    );

    ADD(
        "CPUToCPU", "FMA",
        H->FMA && H->AVXUsable
            ? "X86_FMA" : "SOFTWARE_FMA",
        "FUSED_ROUNDING_MUST_BE_PRESERVED",
        H->FMA && H->AVXUsable
            ? ArmitoHybrid : ArmitoEmulated,
        H->LongMode, FALSE
    );

    ADD(
        "CPUToCPU", "AVX_ACCELERATION",
        H->AVXUsable ? "AVX" : "SSE2_BASELINE",
        H->AVXUsable
            ? "HOST_VECTOR_STATE_AVAILABLE"
            : "AVX_STATE_UNAVAILABLE",
        H->AVXUsable
            ? ArmitoHybrid : ArmitoDeferred,
        H->AVXUsable, FALSE
    );

    ADD(
        "CPUToCPU", "AVX2_ACCELERATION",
        H->AVX2Usable
            ? "AVX2" : "NARROW_VECTOR_LOWERING",
        H->AVX2Usable
            ? "HOST_AVX2_STATE_AVAILABLE"
            : "AVX2_UNAVAILABLE",
        H->AVX2Usable
            ? ArmitoHybrid : ArmitoDeferred,
        H->AVX2Usable, FALSE
    );

    ADD(
        "CPUToCPU", "BIT_MANIPULATION",
        H->BMI1 ? "BMI1_AND_SCALAR" : "SCALAR",
        "BMI2_NOT_REQUIRED_FOR_BASELINE",
        ArmitoHybrid, H->LongMode, FALSE
    );

    ADD(
        "CPUToCPU", "POINTER_AUTH",
        "SOFTWARE_PAUTH",
        "GUEST_KEYS_AND_AUTHENTICATION_REQUIRED",
        ArmitoEmulated, H->LongMode, FALSE
    );

    ADD(
        "CPUToCPU", "APPLE_AMX",
        "SOFTWARE_AMX",
        "APPLE_MATRIX_STATE_REQUIRED",
        ArmitoEmulated, H->LongMode, FALSE
    );

    ADD(
        "CPUToCPU", "APPLE_WKDM",
        "SOFTWARE_WKDM",
        "APPLE_COMPRESSION_SEMANTICS",
        ArmitoEmulated, H->LongMode, FALSE
    );

    ADD(
        "CPUToCPU", "APPLE_SYSREG",
        "VIRTUAL_SYSREG_STATE",
        "GUEST_REGISTER_ISOLATION",
        ArmitoEmulated, TRUE, FALSE
    );

    ADD(
        "CPUToCPU", "EXCEPTION_LEVELS",
        "VIRTUAL_EL_STATE",
        "ARM_PRIVILEGE_MODEL_REQUIRED",
        ArmitoEmulated, TRUE, FALSE
    );

    ADD(
        "CPUToCPU", "EXCEPTIONS",
        "GUEST_EXCEPTION_ENGINE",
        "GUEST_EXCEPTION_DELIVERY",
        ArmitoEmulated, TRUE, FALSE
    );

    ADD(
        "CPUToCPU", "MEMORY_ORDER",
        "X86_ORDERING_AND_BARRIERS",
        "ARM_MEMORY_MODEL_PRESERVATION",
        ArmitoHybrid, H->LongMode, FALSE
    );

    ADD(
        "CPUToCPU", "ATOMICS",
        "X86_ATOMICS_AND_SOFTWARE",
        "EXCLUSIVE_MONITOR_SEMANTICS",
        ArmitoHybrid, H->LongMode, FALSE
    );

    ADD(
        "CPUToCPU", "APPLE_MMU",
        "GUEST_PAGE_TABLE_WALKER",
        "ARM_TRANSLATION_AND_PERMISSION_MODEL",
        ArmitoHybrid, H->LongMode, FALSE
    );

    ADD(
        "CPUToCPU", "GUEST_PAGE_SIZE",
        "GUEST_MEMORY_GRANULE",
        "GUEST_HOST_PAGE_SIZE_INDEPENDENCE",
        ArmitoHybrid,
        H->MemoryMapAvailable, FALSE
    );

    ADD(
        "CPUToCPU", "APPLE_SMP",
        "GUEST_CPU_SCHEDULER",
        M->RequiresGuestScheduling
            ? "GUEST_CPU_OVERSUBSCRIPTION"
            : "HOST_WORKER_CAPACITY_AVAILABLE",
        ArmitoHybrid, TRUE, FALSE
    );

    ADD(
        "CPUToCPU", "APPLE_FAST_IPI",
        "VIRTUAL_IPI_ROUTER",
        "APPLE_INTERRUPT_SEMANTICS",
        ArmitoEmulated, TRUE, FALSE
    );

    ADD(
        "CPUToCPU", "APPLE_AIC",
        "VIRTUAL_AIC",
        "APPLE_INTERRUPT_CONTROLLER_REQUIRED",
        ArmitoEmulated, TRUE, FALSE
    );

    ADD(
        "CPUToCPU", "MEMORY_BUS",
        "GUEST_RAM_MMIO_BUS",
        "GUEST_PHYSICAL_ADDRESS_SPACE",
        ArmitoHybrid,
        H->MemoryMapAvailable, FALSE
    );

    ADD(
        "CPUToCPU", "GENERIC_TIMER",
        "VIRTUAL_ARM_TIMER",
        "GUEST_TIMEBASE_REQUIRED",
        ArmitoHybrid, TRUE, FALSE
    );

    /*
     * Graphics and neural acceleration.
     * PCI display class alone is insufficient to
     * authorize GPU compute.
     */

    ADD(
        "APPLEGPUToGPU", "BOOT_DISPLAY",
        "GOP_PRESENTATION",
        "FRAMEBUFFER_PRESENTATION_ONLY",
        H->GOPAvailable
            ? ArmitoHybrid : ArmitoDeferred,
        H->GOPAvailable, FALSE
    );

    ADD(
        "APPLEGPUToGPU", "AGX",
        "GPU_BACKEND_UNSELECTED",
        "GPU_CAPABILITY_PROBE_REQUIRED",
        ArmitoDeferred, FALSE, FALSE
    );

    ADD(
        "APPLEGPUToGPU", "DCP",
        "VIRTUAL_DISPLAY_CONTROLLER",
        "APPLE_DISPLAY_PROTOCOL_REQUIRED",
        ArmitoEmulated,
        H->GOPAvailable, FALSE
    );

    ADD(
        "ANEToGPU", "NEURAL_COMPUTE",
        "GPU_COMPUTE_UNSELECTED",
        "COMPUTE_CAPABILITY_NOT_VERIFIED",
        ArmitoDeferred, FALSE, FALSE
    );

    ADD(
        "ANEEMU", "NEURAL_FALLBACK",
        "CPU_NEURAL_BACKEND",
        "NEURAL_OPERATOR_IMPLEMENTATION_REQUIRED",
        ArmitoEmulated, H->LongMode, FALSE
    );

    /*
     * Firmware infrastructure.
     */

    ADD(
        "FIRMFIXIMP", "LLB",
        "ARM64_FIRMWARE_LOADER",
        "FIRMWARE_LOAD_CONTRACT_REQUIRED",
        ArmitoDeferred, FALSE, FALSE
    );

    ADD(
        "FIRMFIXIMP", "IBOOT",
        "ARM64_FIRMWARE_LOADER",
        "BOOT_ENVIRONMENT_REQUIRED",
        ArmitoDeferred, FALSE, FALSE
    );

    ADD(
        "FIRMFIXIMP", "DEVICETREE",
        "APPLE_DT_PARSER",
        "DEVICE_TREE_RECONCILIATION_REQUIRED",
        ArmitoDeferred, FALSE, FALSE
    );

    ADD(
        "FIRMFIXIMP", "SPTM",
        "GUEST_PROTECTION_ENGINE",
        "PROTECTED_MEMORY_SEMANTICS_REQUIRED",
        ArmitoDeferred, FALSE, FALSE
    );

    ADD(
        "FIRMFIXIMP", "TXM",
        "GUEST_TRUST_ENGINE",
        "TRUST_EXECUTION_SEMANTICS_REQUIRED",
        ArmitoDeferred, FALSE, FALSE
    );

    ADD(
        "FIRMFIXIMP", "SEP",
        "SEP_BACKEND_UNSELECTED",
        "SECURE_PROCESSOR_CONTRACT_REQUIRED",
        ArmitoDeferred, FALSE, FALSE
    );

    ADD(
        "FIRMFIXIMP", "ANS",
        "VIRTUAL_STORAGE_CONTROLLER",
        "APPLE_STORAGE_PROTOCOL_REQUIRED",
        ArmitoHybrid,
        H->StorageControllers > 0, FALSE
    );

    ADD(
        "FIRMFIXIMP", "NETWORK",
        "VIRTUAL_NETWORK_BACKEND",
        "NETWORK_DRIVER_REQUIRED",
        H->NetworkControllers
            ? ArmitoHybrid : ArmitoDeferred,
        H->NetworkControllers > 0, FALSE
    );

    ADD(
        "FIRMFIXIMP", "USB",
        "VIRTUAL_USB_BACKEND",
        "USB_DRIVER_REQUIRED",
        H->USBControllers
            ? ArmitoHybrid : ArmitoDeferred,
        H->USBControllers > 0, FALSE
    );

    ADD(
        "FIRMFIXIMP", "XNU",
        "ARM64E_EXECUTION_ENGINE",
        "CPU_AND_PLATFORM_BACKENDS_REQUIRED",
        ArmitoDeferred, FALSE, FALSE
    );

    M->FirmwareExecutionAuthorized = FALSE;

    if (M->NativeCount +
        M->TranslatedCount +
        M->EmulatedCount +
        M->HybridCount +
        M->DeferredCount +
        M->UnsupportedCount != M->Count)
        return EFI_COMPROMISED_DATA;

    return EFI_SUCCESS;
}

VOID ArmitoCorrelationPrint(
    const ARMITO_CORRELATION_MATRIX *M
)
{
    Print(L"\r\n========== HOST/GUEST MATRIX ==========\r\n");

    for (UINTN I = 0; I < M->Count; I++) {

        const ARMITO_CORRELATION_ENTRY *E =
            &M->Entries[I];

        Print(
            L"%a/%a: %a\r\n",
            E->Component,
            E->Domain,
            StrategyName(E->Strategy)
        );

        Print(
            L"  BACKEND=%a HOST=%s READY=%s\r\n",
            E->Backend,
            E->HostAvailable ? L"YES" : L"NO",
            E->BackendReady ? L"YES" : L"NO"
        );

        Print(L"  REASON=%a\r\n", E->Reason);
    }

    Print(L"\r\n========== MATRIX SUMMARY ==========\r\n");

    Print(L"MATRIX_ENTRIES=%d\r\n", M->Count);
    Print(L"NATIVE=%d\r\n", M->NativeCount);
    Print(L"TRANSLATED=%d\r\n", M->TranslatedCount);
    Print(L"EMULATED=%d\r\n", M->EmulatedCount);
    Print(L"HYBRID=%d\r\n", M->HybridCount);
    Print(L"DEFERRED=%d\r\n", M->DeferredCount);
    Print(L"UNSUPPORTED=%d\r\n", M->UnsupportedCount);

    Print(L"BACKENDS_READY=%d\r\n", M->ReadyCount);
    Print(L"EXECUTION_AUTHORIZED=%d\r\n",
          M->AuthorizedCount);

    Print(L"\r\n========== CPU SCHEDULING ==========\r\n");

    Print(L"HOST_WORKER_CAPACITY=%d\r\n", M->HostWorkers);
    Print(L"GUEST_CPUS=%d\r\n", M->GuestCPUs);

    Print(
        L"GUEST_CPUS_PER_WORKER_TARGET=%d\r\n",
        M->GuestCPUsPerWorker
    );

    Print(
        L"GUEST_SCHEDULING_REQUIRED=%s\r\n",
        M->RequiresGuestScheduling ? L"YES" : L"NO"
    );

    Print(L"\r\n========== VECTOR POLICY ==========\r\n");

    Print(
        L"AVX_SUPPORTED=%s\r\n",
        M->HostAVXSupported ? L"YES" : L"NO"
    );

    Print(
        L"AVX_USABLE=%s\r\n",
        M->HostAVXUsable ? L"YES" : L"NO"
    );

    Print(
        L"AVX2_SUPPORTED=%s\r\n",
        M->HostAVX2Supported ? L"YES" : L"NO"
    );

    Print(
        L"AVX2_USABLE=%s\r\n",
        M->HostAVX2Usable ? L"YES" : L"NO"
    );

    Print(L"FIRMWARE_EXECUTION_AUTHORIZED=NO\r\n");
}
