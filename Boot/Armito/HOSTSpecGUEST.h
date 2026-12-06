#ifndef ARMITO_HOST_SPEC_GUEST_H
#define ARMITO_HOST_SPEC_GUEST_H

#include <efi.h>

typedef struct {
    CHAR8 Vendor[13];
    CHAR8 Brand[49];

    UINT32 MaxBasicLeaf;
    UINT32 MaxExtendedLeaf;

    UINT32 Family;
    UINT32 Model;
    UINT32 Stepping;

    UINT32 LogicalProcessors;
    UINTN TotalProcessors;
    UINTN EnabledProcessors;

    BOOLEAN SSE;
    BOOLEAN SSE2;
    BOOLEAN SSE3;
    BOOLEAN SSSE3;
    BOOLEAN SSE41;
    BOOLEAN SSE42;

    BOOLEAN AES;
    BOOLEAN PCLMUL;
    BOOLEAN POPCNT;
    BOOLEAN FMA;
    BOOLEAN XSAVE;
    BOOLEAN OSXSAVE;
    BOOLEAN AVX;
    BOOLEAN AVX2;
    BOOLEAN AVXUsable;
    BOOLEAN AVX2Usable;
    BOOLEAN BMI1;
    BOOLEAN BMI2;
    BOOLEAN SHA;
    BOOLEAN NX;
    BOOLEAN LongMode;
    BOOLEAN Hypervisor;

    UINT64 XCR0;

    UINT64 ConventionalMemory;
    UINT64 BootServicesMemory;
    UINT64 LoaderMemory;
    UINT64 RuntimeMemory;
    UINT64 ACPIReclaimMemory;
    UINT64 ACPINvsMemory;
    UINT64 ReservedMemory;
    UINT64 MMIOBytes;

    UINTN MemoryDescriptors;

    BOOLEAN GOPAvailable;
    UINT32 Width;
    UINT32 Height;
    UINT32 PixelsPerScanLine;
    UINT32 PixelFormat;

    EFI_PHYSICAL_ADDRESS FrameBufferBase;
    UINTN FrameBufferSize;

    UINTN PCIDevices;
    UINTN DisplayControllers;
    UINTN StorageControllers;
    UINTN NetworkControllers;
    UINTN USBControllers;

    BOOLEAN MPServicesAvailable;
    BOOLEAN MemoryMapAvailable;
    BOOLEAN PCIInventoryAvailable;

} ARMITO_HOST_SPEC;

EFI_STATUS ArmitoHostSpecGather(
    ARMITO_HOST_SPEC *Spec
);

VOID ArmitoHostSpecPrint(
    const ARMITO_HOST_SPEC *Spec
);

#endif
