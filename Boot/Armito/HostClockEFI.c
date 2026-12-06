#include <efi.h>
#include <efilib.h>

#include "HostClockEFI.h"

EFI_STATUS ArmitoHostClockInitialize(
    ARMITO_HOST_CLOCK_EFI *Context
)
{
    UINT64 Sorted[ARMITO_CLOCK_CALIBRATION_SAMPLES];
    UINT64 Start;
    UINT64 End;
    UINT64 Delta;
    UINT64 Value;
    UINTN I;
    UINTN J;
    EFI_STATUS Status;

    if (!Context)
        return EFI_INVALID_PARAMETER;

    if (Context->Initialized)
        return EFI_ALREADY_STARTED;

    if (!BS)
        return EFI_NOT_READY;

    SetMem(Context, sizeof(*Context), 0);

    if (!HostClockDetect(&Context->Capabilities))
        return EFI_DEVICE_ERROR;

    if (!Context->Capabilities.tsc ||
        !Context->Capabilities.invariant_tsc)
        return EFI_UNSUPPORTED;

    for (I = 0;
         I < ARMITO_CLOCK_CALIBRATION_SAMPLES;
         ++I) {

        Start = HostClockReadTSC();

        Status = uefi_call_wrapper(
            BS->Stall,
            1,
            ARMITO_CLOCK_CALIBRATION_US
        );

        End = HostClockReadTSC();

        if (EFI_ERROR(Status))
            return Status;

        if (End <= Start)
            return EFI_DEVICE_ERROR;

        Delta = End - Start;

        if (Delta > UINT64_MAX / 1000000ULL)
            return EFI_DEVICE_ERROR;

        Value = Delta * 1000000ULL /
                ARMITO_CLOCK_CALIBRATION_US;

        if (Value < 1000000ULL ||
            Value > 10000000000ULL)
            return EFI_UNSUPPORTED;

        Context->Samples[I] = Value;
        Sorted[I] = Value;
    }

    for (I = 1;
         I < ARMITO_CLOCK_CALIBRATION_SAMPLES;
         ++I) {

        Value = Sorted[I];
        J = I;

        while (J > 0 && Sorted[J - 1] > Value) {
            Sorted[J] = Sorted[J - 1];
            --J;
        }

        Sorted[J] = Value;
    }

    Context->Minimum = Sorted[0];

    Context->Maximum =
        Sorted[ARMITO_CLOCK_CALIBRATION_SAMPLES - 1];

    Context->Frequency =
        Sorted[ARMITO_CLOCK_CALIBRATION_SAMPLES / 2];

    Context->SpreadPPM =
        (Context->Maximum - Context->Minimum) *
        1000000ULL / Context->Frequency;

    if (Context->SpreadPPM > 50000ULL)
        return EFI_DEVICE_ERROR;

    if (!HostClockInit(
            &Context->Clock,
            Context->Frequency,
            HostClockReadTSC()))
        return EFI_DEVICE_ERROR;

    Context->Initialized = TRUE;
    Context->Validated = TRUE;

    return EFI_SUCCESS;
}

EFI_STATUS ArmitoHostClockPoll(
    ARMITO_HOST_CLOCK_EFI *Context,
    UINT64 *ElapsedNS
)
{
    uint64_t Elapsed;

    if (!Context || !ElapsedNS)
        return EFI_INVALID_PARAMETER;

    if (!Context->Initialized ||
        !Context->Validated)
        return EFI_NOT_READY;

    if (!HostClockUpdate(
            &Context->Clock,
            HostClockReadTSC(),
            &Elapsed))
        return EFI_DEVICE_ERROR;

    *ElapsedNS = Elapsed;

    return EFI_SUCCESS;
}

VOID ArmitoHostClockPrint(
    const ARMITO_HOST_CLOCK_EFI *Context
)
{
    UINTN I;

    if (!Context)
        return;

    Print(L"HOST_CLOCK_SOURCE=TSC\r\n");

    Print(
        L"HOST_CLOCK_TSC=%d\r\n",
        Context->Capabilities.tsc
    );

    Print(
        L"HOST_CLOCK_INVARIANT_TSC=%d\r\n",
        Context->Capabilities.invariant_tsc
    );

    Print(
        L"HOST_CLOCK_RDTSCP=%d\r\n",
        Context->Capabilities.rdtscp
    );

    for (I = 0;
         I < ARMITO_CLOCK_CALIBRATION_SAMPLES;
         ++I)
        Print(
            L"HOST_CLOCK_SAMPLE_%d_HZ=%lu\r\n",
            I,
            Context->Samples[I]
        );

    Print(
        L"HOST_CLOCK_FREQUENCY_HZ=%lu\r\n",
        Context->Frequency
    );

    Print(
        L"HOST_CLOCK_MINIMUM_HZ=%lu\r\n",
        Context->Minimum
    );

    Print(
        L"HOST_CLOCK_MAXIMUM_HZ=%lu\r\n",
        Context->Maximum
    );

    Print(
        L"HOST_CLOCK_SPREAD_PPM=%lu\r\n",
        Context->SpreadPPM
    );

    Print(
        L"HOST_CLOCK_INITIALIZED=%s\r\n",
        Context->Initialized ? L"YES" : L"NO"
    );

    Print(
        L"HOST_CLOCK_VALIDATED=%s\r\n",
        Context->Validated ? L"YES" : L"NO"
    );

    Print(
        L"HOST_CLOCK_MULTICORE_SYNC=PENDING\r\n"
    );
}
