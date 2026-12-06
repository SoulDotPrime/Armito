#ifndef ARMITO_GUEST_SPEC_H
#define ARMITO_GUEST_SPEC_H

#include <efi.h>

typedef enum {

    ArmitoGuestLLB,
    ArmitoGuestIBoot,
    ArmitoGuestDeviceTree,
    ArmitoGuestSPTM,
    ArmitoGuestTXM,
    ArmitoGuestKernel,
    ArmitoGuestAGX,
    ArmitoGuestANE,
    ArmitoGuestANS,
    ArmitoGuestDCP,
    ArmitoGuestSEP,

    ArmitoGuestComponentCount

} ARMITO_GUEST_COMPONENT_ID;

typedef struct {

    const CHAR8 *Name;
    const CHAR8 *Path;
    const CHAR8 *SHA256;

    UINT64 Bytes;

} ARMITO_GUEST_COMPONENT;

typedef struct {

    const CHAR8 *Architecture;
    const CHAR8 *SoC;
    const CHAR8 *DeviceClass;
    const CHAR8 *MacOSVersion;
    const CHAR8 *MacOSBuild;

    UINT32 SoCID;

    UINT32 TargetCPUs;
    UINT32 TargetPerformanceCPUs;
    UINT32 TargetEfficiencyCPUs;
    UINT32 TargetClusters;
    UINT32 TargetPageBytes;

    UINT32 FirmwareIdentityCount;
    UINT32 FirmwareFileCount;
    UINT64 FirmwareBytes;

    BOOLEAN RequiresARM64e;
    BOOLEAN RequiresPointerAuthentication;
    BOOLEAN RequiresAppleSysReg;
    BOOLEAN RequiresAppleFastIPI;
    BOOLEAN RequiresAppleSMP;
    BOOLEAN RequiresAppleAIC;
    BOOLEAN RequiresAppleMMU;
    BOOLEAN RequiresMemoryBus;
    BOOLEAN RequiresSPTM;
    BOOLEAN RequiresTXM;

    BOOLEAN BuildInventoryVerified;
    BOOLEAN RuntimeInventoryVerified;
    BOOLEAN FirmwareExecutionAuthorized;

    const ARMITO_GUEST_COMPONENT *Components;
    UINTN ComponentCount;

} ARMITO_GUEST_SPEC;

EFI_STATUS ArmitoGuestSpecInitialize(
    ARMITO_GUEST_SPEC *Spec
);

VOID ArmitoGuestSpecPrint(
    const ARMITO_GUEST_SPEC *Spec
);

#endif
