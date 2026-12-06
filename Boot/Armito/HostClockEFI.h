#ifndef ARMITO_HOST_CLOCK_EFI_H
#define ARMITO_HOST_CLOCK_EFI_H

#include <efi.h>
#include "../../Core/Includes/HostClock.h"

#define ARMITO_CLOCK_CALIBRATION_SAMPLES 5u
#define ARMITO_CLOCK_CALIBRATION_US 50000u

typedef struct {
    HostClock Clock;
    HostClockCapabilities Capabilities;

    UINT64 Samples[ARMITO_CLOCK_CALIBRATION_SAMPLES];
    UINT64 Frequency;
    UINT64 Minimum;
    UINT64 Maximum;
    UINT64 SpreadPPM;

    BOOLEAN Initialized;
    BOOLEAN Validated;
} ARMITO_HOST_CLOCK_EFI;

EFI_STATUS ArmitoHostClockInitialize(
    ARMITO_HOST_CLOCK_EFI *Context
);

EFI_STATUS ArmitoHostClockPoll(
    ARMITO_HOST_CLOCK_EFI *Context,
    UINT64 *ElapsedNS
);

VOID ArmitoHostClockPrint(
    const ARMITO_HOST_CLOCK_EFI *Context
);

#endif
