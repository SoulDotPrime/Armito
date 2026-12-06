#ifndef ARMITO_GUEST_TIMER_H
#define ARMITO_GUEST_TIMER_H

#include <efi.h>
#include "HostClockEFI.h"
#include "GuestCPUState.h"
#include "../../Architecture/AARCH64/Includes/AppleTimerSMP.h"

typedef struct {
    AppleTimerBank Timer;
    AppleTimerSMP Bridge;
    ARMITO_HOST_CLOCK_EFI *Host;

    UINT64 GuestFrequency;
    UINT64 Polls;
    UINT64 ElapsedNS;
    UINT32 LastWakeMask;

    BOOLEAN Initialized;
    BOOLEAN Faulted;
} ARMITO_GUEST_TIMER;

EFI_STATUS ArmitoGuestTimerInitialize(
    ARMITO_GUEST_TIMER *Context,
    ARMITO_HOST_CLOCK_EFI *Host,
    ARMITO_GUEST_CPU_STATE *CPU,
    UINT64 GuestFrequency
);

EFI_STATUS ArmitoGuestTimerPoll(
    ARMITO_GUEST_TIMER *Context
);

VOID ArmitoGuestTimerPrint(
    const ARMITO_GUEST_TIMER *Context
);

#endif
