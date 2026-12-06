#ifndef ARMITO_CORRELATION_MATRIX_H
#define ARMITO_CORRELATION_MATRIX_H

#include <efi.h>

#include "HOSTSpecGUEST.h"
#include "GuestSpec.h"

#define ARMITO_MATRIX_CAPACITY 64

typedef enum {

    ArmitoNative,
    ArmitoTranslated,
    ArmitoEmulated,
    ArmitoHybrid,
    ArmitoDeferred,
    ArmitoUnsupported

} ARMITO_STRATEGY;

typedef struct {

    const CHAR8 *Component;
    const CHAR8 *Domain;
    const CHAR8 *Backend;
    const CHAR8 *Reason;

    ARMITO_STRATEGY Strategy;

    BOOLEAN HostAvailable;
    BOOLEAN BackendReady;
    BOOLEAN ExecutionAuthorized;

} ARMITO_CORRELATION_ENTRY;

typedef struct {

    ARMITO_CORRELATION_ENTRY Entries[
        ARMITO_MATRIX_CAPACITY
    ];

    UINTN Count;

    UINTN NativeCount;
    UINTN TranslatedCount;
    UINTN EmulatedCount;
    UINTN HybridCount;
    UINTN DeferredCount;
    UINTN UnsupportedCount;

    UINTN ReadyCount;
    UINTN AuthorizedCount;

    UINTN HostWorkers;
    UINTN GuestCPUs;
    UINTN GuestCPUsPerWorker;

    BOOLEAN HostAVXSupported;
    BOOLEAN HostAVXUsable;
    BOOLEAN HostAVX2Supported;
    BOOLEAN HostAVX2Usable;

    BOOLEAN RequiresGuestScheduling;
    BOOLEAN FirmwareExecutionAuthorized;

} ARMITO_CORRELATION_MATRIX;

EFI_STATUS ArmitoCorrelationBuild(
    const ARMITO_HOST_SPEC *Host,
    const ARMITO_GUEST_SPEC *Guest,
    ARMITO_CORRELATION_MATRIX *Matrix
);

VOID ArmitoCorrelationPrint(
    const ARMITO_CORRELATION_MATRIX *Matrix
);

#endif
