#include "Includes/AppleTimer.h"

int AppleTimerClockInit(
    AppleTimerClock *clock,
    uint64_t frequency,
    uint64_t initial_counter
)
{
    if (!clock || !frequency ||
        frequency > UINT32_MAX)
        return 0;

    clock->frequency = frequency;
    clock->counter = initial_counter;
    clock->remainder = 0;
    clock->elapsed_ns = 0;
    clock->initialized = 1;

    return 1;
}

int AppleTimerClockAdvance(
    AppleTimerClock *clock,
    uint64_t elapsed_ns
)
{
    uint64_t seconds;
    uint64_t fraction;
    uint64_t scaled;
    uint64_t ticks;

    if (!clock || !clock->initialized ||
        !clock->frequency ||
        clock->frequency > UINT32_MAX ||
        clock->remainder >= APPLE_TIMER_NS_PER_SECOND)
        return 0;

    if (elapsed_ns > UINT64_MAX - clock->elapsed_ns)
        return 0;

    seconds = elapsed_ns / APPLE_TIMER_NS_PER_SECOND;
    fraction = elapsed_ns % APPLE_TIMER_NS_PER_SECOND;

    scaled = fraction * clock->frequency +
             clock->remainder;

    ticks = seconds * clock->frequency +
            scaled / APPLE_TIMER_NS_PER_SECOND;

    clock->counter += ticks;
    clock->remainder =
        scaled % APPLE_TIMER_NS_PER_SECOND;

    clock->elapsed_ns += elapsed_ns;

    return 1;
}

uint64_t AppleTimerClockRead(
    const AppleTimerClock *clock
)
{
    if (!clock || !clock->initialized)
        return 0;

    return clock->counter;
}


static int valid_timer(
    const AppleTimerBank *bank,
    uint32_t cpu,
    AppleTimerKind kind
)
{
    return bank &&
           bank->clock.initialized &&
           cpu < APPLE_TIMER_CPU_COUNT &&
           (kind == APPLE_TIMER_PHYSICAL ||
            kind == APPLE_TIMER_VIRTUAL);
}

static const AppleTimerChannel *read_channel(
    const AppleTimerBank *bank,
    uint32_t cpu,
    AppleTimerKind kind
)
{
    return kind == APPLE_TIMER_PHYSICAL
        ? &bank->cpu[cpu].physical
        : &bank->cpu[cpu].virtual_timer;
}

static AppleTimerChannel *write_channel(
    AppleTimerBank *bank,
    uint32_t cpu,
    AppleTimerKind kind
)
{
    return kind == APPLE_TIMER_PHYSICAL
        ? &bank->cpu[cpu].physical
        : &bank->cpu[cpu].virtual_timer;
}

int AppleTimerBankInit(
    AppleTimerBank *bank,
    uint64_t frequency,
    uint64_t initial_counter
)
{
    uint32_t i;

    if (!bank ||
        !AppleTimerClockInit(
            &bank->clock, frequency, initial_counter))
        return 0;

    for (i = 0; i < APPLE_TIMER_CPU_COUNT; ++i) {
        bank->cpu[i].physical.compare = 0;
        bank->cpu[i].physical.control = 0;
        bank->cpu[i].virtual_timer.compare = 0;
        bank->cpu[i].virtual_timer.control = 0;
        bank->cpu[i].virtual_offset = 0;
    }

    return 1;
}

int AppleTimerBankAdvance(
    AppleTimerBank *bank,
    uint64_t elapsed_ns
)
{
    return bank &&
        AppleTimerClockAdvance(&bank->clock, elapsed_ns);
}

int AppleTimerReadCounter(
    const AppleTimerBank *bank,
    uint32_t cpu,
    AppleTimerKind kind,
    uint64_t *value
)
{
    if (!value || !valid_timer(bank, cpu, kind))
        return 0;

    *value = bank->clock.counter;

    if (kind == APPLE_TIMER_VIRTUAL)
        *value -= bank->cpu[cpu].virtual_offset;

    return 1;
}

int AppleTimerSetOffset(
    AppleTimerBank *bank,
    uint32_t cpu,
    uint64_t offset
)
{
    if (!valid_timer(bank, cpu, APPLE_TIMER_VIRTUAL))
        return 0;

    bank->cpu[cpu].virtual_offset = offset;

    return 1;
}

int AppleTimerWriteCompare(
    AppleTimerBank *bank,
    uint32_t cpu,
    AppleTimerKind kind,
    uint64_t value
)
{
    if (!valid_timer(bank, cpu, kind))
        return 0;

    write_channel(bank, cpu, kind)->compare = value;

    return 1;
}

int AppleTimerReadCompare(
    const AppleTimerBank *bank,
    uint32_t cpu,
    AppleTimerKind kind,
    uint64_t *value
)
{
    if (!value || !valid_timer(bank, cpu, kind))
        return 0;

    *value = read_channel(bank, cpu, kind)->compare;

    return 1;
}

int AppleTimerWriteTVAL(
    AppleTimerBank *bank,
    uint32_t cpu,
    AppleTimerKind kind,
    uint32_t value
)
{
    uint64_t counter;
    uint64_t delta = value;

    if (!AppleTimerReadCounter(bank, cpu, kind, &counter))
        return 0;

    if (value & UINT32_C(0x80000000))
        delta |= UINT64_C(0xffffffff00000000);

    return AppleTimerWriteCompare(
        bank, cpu, kind, counter + delta);
}

int AppleTimerReadTVAL(
    const AppleTimerBank *bank,
    uint32_t cpu,
    AppleTimerKind kind,
    uint32_t *value
)
{
    uint64_t counter;
    uint64_t compare;

    if (!value ||
        !AppleTimerReadCounter(bank, cpu, kind, &counter) ||
        !AppleTimerReadCompare(bank, cpu, kind, &compare))
        return 0;

    *value = (uint32_t)(compare - counter);

    return 1;
}

int AppleTimerWriteControl(
    AppleTimerBank *bank,
    uint32_t cpu,
    AppleTimerKind kind,
    uint32_t value
)
{
    if (!valid_timer(bank, cpu, kind))
        return 0;

    write_channel(bank, cpu, kind)->control =
        value & (APPLE_TIMER_ENABLE | APPLE_TIMER_IMASK);

    return 1;
}

int AppleTimerReadControl(
    const AppleTimerBank *bank,
    uint32_t cpu,
    AppleTimerKind kind,
    uint32_t *value
)
{
    uint64_t counter;
    const AppleTimerChannel *channel;

    if (!value ||
        !AppleTimerReadCounter(bank, cpu, kind, &counter))
        return 0;

    channel = read_channel(bank, cpu, kind);

    *value = channel->control;

    if ((channel->control & APPLE_TIMER_ENABLE) &&
        counter >= channel->compare)
        *value |= APPLE_TIMER_ISTATUS;

    return 1;
}

int AppleTimerIRQLevel(
    const AppleTimerBank *bank,
    uint32_t cpu,
    AppleTimerKind kind
)
{
    uint32_t control;

    if (!AppleTimerReadControl(bank, cpu, kind, &control))
        return -1;

    return (control & APPLE_TIMER_ENABLE) &&
           (control & APPLE_TIMER_ISTATUS) &&
           !(control & APPLE_TIMER_IMASK);
}
