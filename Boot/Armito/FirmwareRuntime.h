#ifndef ARMITO_FIRMWARE_RUNTIME_H
#define ARMITO_FIRMWARE_RUNTIME_H

#include <efi.h>
#include "GuestMemory.h"

typedef struct {
    ARMITO_GUEST_MEMORY Staging;
    UINTN LoadedFiles;
    UINT64 LoadedBytes;
    BOOLEAN Ready;
} ARMITO_FIRMWARE_RUNTIME;

EFI_STATUS ArmitoFirmwareRuntimeLoad(
    EFI_HANDLE ImageHandle,
    ARMITO_FIRMWARE_RUNTIME *Runtime
);

EFI_STATUS ArmitoFirmwareRuntimeRelease(
    ARMITO_FIRMWARE_RUNTIME *Runtime
);

#endif
