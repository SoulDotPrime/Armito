#include <efi.h>
#include <efilib.h>

#include "GuestTimer.h"

EFI_STATUS ArmitoGuestTimerInitialize(
    ARMITO_GUEST_TIMER *Context,
    ARMITO_HOST_CLOCK_EFI *Host,
    ARMITO_GUEST_CPU_STATE *CPU,
    UINT64 GuestFrequency
)
{
    if (!Context || !Host || !CPU ||
        !GuestFrequency ||
        GuestFrequency > UINT32_MAX)
        return EFI_INVALID_PARAMETER;

    if (Context->Initialized)
        return EFI_ALREADY_STARTED;

    if (!Host->Initialized ||
        !Host->Validated ||
        !CPU->Initialized ||
        !CPU->Validated ||
        !CPU->SMPValidated)
        return EFI_NOT_READY;

    SetMem(Context, sizeof(*Context), 0);

    if (!AppleTimerBankInit(
            &Context->Timer,
            GuestFrequency,
            0))
        return EFI_DEVICE_ERROR;

    if (!AppleTimerSMPAttach(
            &Context->Bridge,
            &Context->Timer,
            &CPU->SMP))
        return EFI_DEVICE_ERROR;

    if (!HostClockInit(
            &Host->Clock,
            Host->Frequency,
            HostClockReadTSC()))
        return EFI_DEVICE_ERROR;

    Context->Host = Host;
    Context->GuestFrequency = GuestFrequency;
    Context->Initialized = TRUE;

    return EFI_SUCCESS;
}

EFI_STATUS ArmitoGuestTimerPoll(
    ARMITO_GUEST_TIMER *Context
)
{
    HostClock Previous;
    UINT64 Elapsed;
    UINT32 Woken = 0;
    EFI_STATUS Status;

    if (!Context)
        return EFI_INVALID_PARAMETER;

    if (!Context->Initialized ||
        !Context->Host ||
        Context->Faulted)
        return EFI_NOT_READY;

    if (Context->Polls == UINT64_MAX) {
        Context->Faulted = TRUE;
        return EFI_DEVICE_ERROR;
    }

    Previous = Context->Host->Clock;

    Status = ArmitoHostClockPoll(
        Context->Host,
        &Elapsed
    );

    if (EFI_ERROR(Status)) {
        Context->Faulted = TRUE;
        return Status;
    }

    if (Elapsed > UINT64_MAX -
                  Context->ElapsedNS) {
        Context->Host->Clock = Previous;
        Context->Faulted = TRUE;
        return EFI_DEVICE_ERROR;
    }

    if (!AppleTimerSMPAdvance(
            &Context->Bridge,
            Elapsed,
            &Woken)) {
        Context->Faulted = TRUE;
        return EFI_DEVICE_ERROR;
    }

    Context->ElapsedNS += Elapsed;
    Context->LastWakeMask = Woken;
    ++Context->Polls;

    return EFI_SUCCESS;
}

VOID ArmitoGuestTimerPrint(
    const ARMITO_GUEST_TIMER *Context
)
{
    if (!Context)
        return;

    Print(
        L"APPLE_TIMER_INITIALIZED=%s\r\n",
        Context->Initialized ? L"YES" : L"NO"
    );

    Print(
        L"APPLE_TIMER_FAULTED=%s\r\n",
        Context->Faulted ? L"YES" : L"NO"
    );

    Print(
        L"APPLE_TIMER_GUEST_FREQUENCY_HZ=%lu\r\n",
        Context->GuestFrequency
    );

    Print(
        L"APPLE_TIMER_PHYSICAL_CHANNELS=%d\r\n",
        APPLE_TIMER_CPU_COUNT
    );

    Print(
        L"APPLE_TIMER_VIRTUAL_CHANNELS=%d\r\n",
        APPLE_TIMER_CPU_COUNT
    );

    Print(
        L"APPLE_TIMER_COUNTER=%lu\r\n",
        AppleTimerClockRead(&Context->Timer.clock)
    );

    Print(
        L"APPLE_TIMER_ELAPSED_NS=%lu\r\n",
        Context->ElapsedNS
    );

    Print(
        L"APPLE_TIMER_POLLS=%lu\r\n",
        Context->Polls
    );

    Print(
        L"APPLE_TIMER_LAST_WAKE_MASK=0x%x\r\n",
        Context->LastWakeMask
    );

    Print(
        L"APPLE_TIMER_SYSREG_BINDING=PENDING\r\n"
    );

    Print(
        L"APPLE_TIMER_GUEST_EXECUTION_AUTHORIZED=NO\r\n"
    );
}
