#include <efi.h>
#include <efilib.h>

#include "HOSTSpecGUEST.h"

typedef struct {
    UINT32 A;
    UINT32 B;
    UINT32 C;
    UINT32 D;
} HSG_CPUID;

typedef struct HSG_MP_PROTOCOL HSG_MP_PROTOCOL;

typedef EFI_STATUS (EFIAPI *HSG_MP_GET_COUNT)(
    HSG_MP_PROTOCOL *,
    UINTN *,
    UINTN *
);

struct HSG_MP_PROTOCOL {
    HSG_MP_GET_COUNT GetNumberOfProcessors;
};

static EFI_GUID HsgMpGuid = {
    0x3fdda605, 0xa76e, 0x4f46,
    {0xad,0x29,0x12,0xf4,0x53,0x1b,0x3d,0x08}
};

static EFI_GUID HsgGopGuid = {
    0x9042a9de, 0x23dc, 0x4a38,
    {0x96,0xfb,0x7a,0xde,0xd0,0x80,0x51,0x6a}
};

static EFI_GUID HsgPciGuid = {
    0x4cf5b200, 0x68b8, 0x4ca5,
    {0x9e,0xec,0xb2,0x3e,0x3f,0x50,0x02,0x9a}
};

static HSG_CPUID Cpuid(UINT32 Leaf, UINT32 Subleaf)
{
    HSG_CPUID R;

    __asm__ volatile(
        "cpuid"
        : "=a"(R.A), "=b"(R.B),
          "=c"(R.C), "=d"(R.D)
        : "a"(Leaf), "c"(Subleaf)
    );

    return R;
}

static UINT64 Xgetbv0(VOID)
{
    UINT32 Low, High;

    __asm__ volatile(
        ".byte 0x0f,0x01,0xd0"
        : "=a"(Low), "=d"(High)
        : "c"(0)
    );

    return ((UINT64)High << 32) | Low;
}

static VOID Copy32(CHAR8 *Destination, UINT32 Value)
{
    for (UINTN I = 0; I < 4; I++)
        Destination[I] = (CHAR8)(Value >> (I * 8));
}

static VOID GatherCPU(ARMITO_HOST_SPEC *S)
{
    HSG_CPUID R = Cpuid(0, 0);

    S->MaxBasicLeaf = R.A;

    Copy32(S->Vendor + 0, R.B);
    Copy32(S->Vendor + 4, R.D);
    Copy32(S->Vendor + 8, R.C);

    S->Vendor[12] = 0;

    R = Cpuid(0x80000000, 0);
    S->MaxExtendedLeaf = R.A;

    if (S->MaxExtendedLeaf >= 0x80000004) {
        for (UINT32 I = 0; I < 3; I++) {
            R = Cpuid(0x80000002 + I, 0);

            Copy32(S->Brand + I*16 + 0, R.A);
            Copy32(S->Brand + I*16 + 4, R.B);
            Copy32(S->Brand + I*16 + 8, R.C);
            Copy32(S->Brand + I*16 + 12, R.D);
        }

        S->Brand[48] = 0;
    }

    if (S->MaxBasicLeaf >= 1) {
        R = Cpuid(1, 0);

        UINT32 BaseFamily = (R.A >> 8) & 15;
        UINT32 BaseModel = (R.A >> 4) & 15;

        S->Family = BaseFamily;
        S->Model = BaseModel;
        S->Stepping = R.A & 15;

        if (BaseFamily == 15)
            S->Family += (R.A >> 20) & 255;

        if (BaseFamily == 6 || BaseFamily == 15)
            S->Model |= ((R.A >> 16) & 15) << 4;

        S->LogicalProcessors = (R.B >> 16) & 255;

        S->SSE       = !!(R.D & (1u << 25));
        S->SSE2      = !!(R.D & (1u << 26));
        S->SSE3      = !!(R.C & (1u << 0));
        S->PCLMUL    = !!(R.C & (1u << 1));
        S->SSSE3     = !!(R.C & (1u << 9));
        S->FMA       = !!(R.C & (1u << 12));
        S->SSE41     = !!(R.C & (1u << 19));
        S->SSE42     = !!(R.C & (1u << 20));
        S->POPCNT    = !!(R.C & (1u << 23));
        S->AES       = !!(R.C & (1u << 25));
        S->XSAVE     = !!(R.C & (1u << 26));
        S->OSXSAVE   = !!(R.C & (1u << 27));
        S->AVX       = !!(R.C & (1u << 28));
        S->Hypervisor = !!(R.C & (1u << 31));
    }

    if (S->MaxBasicLeaf >= 7) {
        R = Cpuid(7, 0);

        S->BMI1 = !!(R.B & (1u << 3));
        S->AVX2 = !!(R.B & (1u << 5));
        S->BMI2 = !!(R.B & (1u << 8));
        S->SHA  = !!(R.B & (1u << 29));
    }

    if (S->MaxExtendedLeaf >= 0x80000001) {
        R = Cpuid(0x80000001, 0);

        S->NX = !!(R.D & (1u << 20));
        S->LongMode = !!(R.D & (1u << 29));
    }

    if (S->XSAVE && S->OSXSAVE)
        S->XCR0 = Xgetbv0();

    S->AVXUsable =
        S->AVX &&
        S->XSAVE &&
        S->OSXSAVE &&
        ((S->XCR0 & 6) == 6);

    S->AVX2Usable = S->AVX2 && S->AVXUsable;
}

static VOID GatherTopology(ARMITO_HOST_SPEC *S)
{
    HSG_MP_PROTOCOL *MP = NULL;

    EFI_STATUS Status = uefi_call_wrapper(
        BS->LocateProtocol, 3,
        &HsgMpGuid, NULL, (VOID **)&MP
    );

    if (EFI_ERROR(Status) || !MP)
        return;

    Status = uefi_call_wrapper(
        MP->GetNumberOfProcessors, 3,
        MP,
        &S->TotalProcessors,
        &S->EnabledProcessors
    );

    S->MPServicesAvailable = !EFI_ERROR(Status);
}

static VOID GatherMemory(ARMITO_HOST_SPEC *S)
{
    UINTN Size = 0;
    UINTN Key = 0;
    UINTN DescriptorSize = 0;
    UINT32 Version = 0;

    EFI_MEMORY_DESCRIPTOR *Map = NULL;

    EFI_STATUS Status = uefi_call_wrapper(
        BS->GetMemoryMap, 5,
        &Size, NULL, &Key,
        &DescriptorSize, &Version
    );

    if (Status != EFI_BUFFER_TOO_SMALL)
        return;

    for (UINTN Attempt = 0; Attempt < 4; Attempt++) {

        Size += 4096;

        Status = uefi_call_wrapper(
            BS->AllocatePool, 3,
            EfiLoaderData, Size, (VOID **)&Map
        );

        if (EFI_ERROR(Status))
            return;

        Status = uefi_call_wrapper(
            BS->GetMemoryMap, 5,
            &Size, Map, &Key,
            &DescriptorSize, &Version
        );

        if (Status == EFI_BUFFER_TOO_SMALL) {
            FreePool(Map);
            Map = NULL;
            continue;
        }

        if (EFI_ERROR(Status) ||
            DescriptorSize < sizeof(EFI_MEMORY_DESCRIPTOR)) {
            FreePool(Map);
            return;
        }

        S->MemoryDescriptors = Size / DescriptorSize;

        for (UINTN I = 0; I < S->MemoryDescriptors; I++) {

            EFI_MEMORY_DESCRIPTOR *D =
                (EFI_MEMORY_DESCRIPTOR *)
                ((UINT8 *)Map + I * DescriptorSize);

            UINT64 Bytes = D->NumberOfPages * 4096ULL;

            switch (D->Type) {

            case EfiConventionalMemory:
                S->ConventionalMemory += Bytes;
                break;

            case EfiBootServicesCode:
            case EfiBootServicesData:
                S->BootServicesMemory += Bytes;
                break;

            case EfiLoaderCode:
            case EfiLoaderData:
                S->LoaderMemory += Bytes;
                break;

            case EfiRuntimeServicesCode:
            case EfiRuntimeServicesData:
                S->RuntimeMemory += Bytes;
                break;

            case EfiACPIReclaimMemory:
                S->ACPIReclaimMemory += Bytes;
                break;

            case EfiACPIMemoryNVS:
                S->ACPINvsMemory += Bytes;
                break;

            case EfiMemoryMappedIO:
            case EfiMemoryMappedIOPortSpace:
                S->MMIOBytes += Bytes;
                break;

            default:
                S->ReservedMemory += Bytes;
                break;
            }
        }

        S->MemoryMapAvailable = TRUE;

        FreePool(Map);
        return;
    }
}

static VOID GatherGOP(ARMITO_HOST_SPEC *S)
{
    EFI_GRAPHICS_OUTPUT_PROTOCOL *GOP = NULL;

    EFI_STATUS Status = uefi_call_wrapper(
        BS->LocateProtocol, 3,
        &HsgGopGuid, NULL, (VOID **)&GOP
    );

    if (EFI_ERROR(Status) ||
        !GOP || !GOP->Mode || !GOP->Mode->Info)
        return;

    S->GOPAvailable = TRUE;

    S->Width = GOP->Mode->Info->HorizontalResolution;
    S->Height = GOP->Mode->Info->VerticalResolution;
    S->PixelsPerScanLine =
        GOP->Mode->Info->PixelsPerScanLine;

    S->PixelFormat = GOP->Mode->Info->PixelFormat;

    S->FrameBufferBase = GOP->Mode->FrameBufferBase;
    S->FrameBufferSize = GOP->Mode->FrameBufferSize;
}

static VOID GatherPCI(ARMITO_HOST_SPEC *S)
{
    EFI_HANDLE *Handles = NULL;
    UINTN Count = 0;

    EFI_STATUS Status = uefi_call_wrapper(
        BS->LocateHandleBuffer, 5,
        ByProtocol, &HsgPciGuid,
        NULL, &Count, &Handles
    );

    if (EFI_ERROR(Status))
        return;

    S->PCIInventoryAvailable = TRUE;

    for (UINTN I = 0; I < Count; I++) {

        EFI_PCI_IO_PROTOCOL *PCI = NULL;

        Status = uefi_call_wrapper(
            BS->HandleProtocol, 3,
            Handles[I], &HsgPciGuid,
            (VOID **)&PCI
        );

        if (EFI_ERROR(Status) || !PCI)
            continue;

        UINT32 Identity = 0;
        UINT32 Class = 0;

        Status = uefi_call_wrapper(
            PCI->Pci.Read, 5,
            PCI, EfiPciIoWidthUint32,
            0, 1, &Identity
        );

        if (EFI_ERROR(Status) ||
            (Identity & 0xffffu) == 0xffffu)
            continue;

        Status = uefi_call_wrapper(
            PCI->Pci.Read, 5,
            PCI, EfiPciIoWidthUint32,
            8, 1, &Class
        );

        if (EFI_ERROR(Status))
            continue;

        UINT8 Base = (UINT8)(Class >> 24);
        UINT8 Sub = (UINT8)(Class >> 16);

        S->PCIDevices++;

        if (Base == 0x03) S->DisplayControllers++;
        if (Base == 0x01) S->StorageControllers++;
        if (Base == 0x02) S->NetworkControllers++;

        if (Base == 0x0c && Sub == 0x03)
            S->USBControllers++;

        UINTN Segment = 0;
        UINTN Bus = 0;
        UINTN Device = 0;
        UINTN Function = 0;

        Status = uefi_call_wrapper(
            PCI->GetLocation, 5,
            PCI, &Segment, &Bus,
            &Device, &Function
        );

        if (!EFI_ERROR(Status)) {
            Print(
                L"PCI %04x:%02x:%02x.%x "
                L"ID=%04x:%04x CLASS=%06x\r\n",
                Segment, Bus, Device, Function,
                (UINTN)(Identity & 0xffff),
                (UINTN)(Identity >> 16),
                (UINTN)(Class >> 8)
            );
        }
    }

    FreePool(Handles);
}

EFI_STATUS ArmitoHostSpecGather(ARMITO_HOST_SPEC *S)
{
    if (!S)
        return EFI_INVALID_PARAMETER;

    SetMem(S, sizeof(*S), 0);

    GatherCPU(S);
    GatherTopology(S);
    GatherMemory(S);
    GatherGOP(S);

    Print(L"\r\n========== PCI INVENTORY ==========\r\n");

    GatherPCI(S);

    if (!S->LongMode || !S->MemoryMapAvailable)
        return EFI_UNSUPPORTED;

    return EFI_SUCCESS;
}

#define FEATURE(Name) \
    Print(L#Name L"=%s\r\n", S->Name ? L"YES" : L"NO")

/* Use a two-stage macro for wide-string conversion. */
#define HSG_WIDE_IMPL(X) L##X
#define HSG_WIDE(X) HSG_WIDE_IMPL(X)

#undef FEATURE
#define FEATURE(Name) \
    Print(HSG_WIDE(#Name) L"=%s\r\n", \
          S->Name ? L"YES" : L"NO")

VOID ArmitoHostSpecPrint(const ARMITO_HOST_SPEC *S)
{
    Print(L"\r\n========== HOSTSpecGUEST ==========\r\n");

    Print(L"CPU_VENDOR=%a\r\n", S->Vendor);
    Print(L"CPU_BRAND=%a\r\n", S->Brand);

    Print(L"CPU_FAMILY=%d\r\n", (UINTN)S->Family);
    Print(L"CPU_MODEL=%d\r\n", (UINTN)S->Model);
    Print(L"CPU_STEPPING=%d\r\n", (UINTN)S->Stepping);

    Print(
        L"CPUID_LOGICAL_PROCESSORS=%d\r\n",
        (UINTN)S->LogicalProcessors
    );

    FEATURE(MPServicesAvailable);

    Print(L"UEFI_PROCESSORS=%d\r\n", S->TotalProcessors);
    Print(L"UEFI_ENABLED_PROCESSORS=%d\r\n",
          S->EnabledProcessors);

    Print(L"\r\n========== CPU CAPABILITIES ==========\r\n");

    FEATURE(LongMode);
    FEATURE(NX);
    FEATURE(Hypervisor);

    FEATURE(SSE);
    FEATURE(SSE2);
    FEATURE(SSE3);
    FEATURE(SSSE3);
    FEATURE(SSE41);
    FEATURE(SSE42);

    FEATURE(AES);
    FEATURE(PCLMUL);
    FEATURE(POPCNT);
    FEATURE(FMA);
    FEATURE(BMI1);
    FEATURE(BMI2);
    FEATURE(SHA);

    FEATURE(XSAVE);
    FEATURE(OSXSAVE);
    FEATURE(AVX);
    FEATURE(AVX2);
    FEATURE(AVXUsable);
    FEATURE(AVX2Usable);

    Print(L"XCR0=0x%lx\r\n", S->XCR0);

    Print(L"\r\n========== MEMORY MAP ==========\r\n");

    FEATURE(MemoryMapAvailable);

    Print(L"DESCRIPTORS=%d\r\n", S->MemoryDescriptors);

    Print(L"CONVENTIONAL_MIB=%ld\r\n",
          S->ConventionalMemory >> 20);

    Print(L"BOOT_SERVICES_MIB=%ld\r\n",
          S->BootServicesMemory >> 20);

    Print(L"LOADER_MIB=%ld\r\n", S->LoaderMemory >> 20);

    Print(L"RUNTIME_MIB=%ld\r\n", S->RuntimeMemory >> 20);

    Print(L"ACPI_RECLAIM_MIB=%ld\r\n",
          S->ACPIReclaimMemory >> 20);

    Print(L"ACPI_NVS_MIB=%ld\r\n", S->ACPINvsMemory >> 20);

    Print(L"RESERVED_MIB=%ld\r\n", S->ReservedMemory >> 20);

    Print(L"MMIO_MIB=%ld\r\n", S->MMIOBytes >> 20);

    Print(L"\r\n========== GRAPHICS ==========\r\n");

    FEATURE(GOPAvailable);

    Print(L"GOP_RESOLUTION=%dx%d\r\n",
          (UINTN)S->Width, (UINTN)S->Height);

    Print(L"GOP_STRIDE=%d\r\n",
          (UINTN)S->PixelsPerScanLine);

    Print(L"GOP_PIXEL_FORMAT=%d\r\n",
          (UINTN)S->PixelFormat);

    Print(L"FRAMEBUFFER_BASE=0x%lx\r\n",
          S->FrameBufferBase);

    Print(L"FRAMEBUFFER_BYTES=%d\r\n",
          S->FrameBufferSize);

    Print(L"\r\n========== PLATFORM DEVICES ==========\r\n");

    FEATURE(PCIInventoryAvailable);

    Print(L"PCI_DEVICES=%d\r\n", S->PCIDevices);
    Print(L"DISPLAY_CONTROLLERS=%d\r\n",
          S->DisplayControllers);

    Print(L"STORAGE_CONTROLLERS=%d\r\n",
          S->StorageControllers);

    Print(L"NETWORK_CONTROLLERS=%d\r\n",
          S->NetworkControllers);

    Print(L"USB_CONTROLLERS=%d\r\n",
          S->USBControllers);
}
