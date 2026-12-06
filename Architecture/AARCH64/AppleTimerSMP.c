#include "Includes/AppleTimerSMP.h"

_Static_assert(
    APPLE_TIMER_CPU_COUNT == APPLE_SMP_CPU_COUNT,
    "Timer and SMP topology mismatch"
);

int AppleTimerSMPAttach(
    AppleTimerSMP *bridge,
    AppleTimerBank *timer,
    AppleSMP *smp
)
{
    if (!bridge || bridge->initialized ||
        !timer || !timer->clock.initialized || !smp)
        return 0;

    bridge->timer = timer;
    bridge->smp = smp;
    bridge->initialized = 1;

    return 1;
}

int AppleTimerSMPSync(
    AppleTimerSMP *bridge,
    uint32_t *woken
)
{
    uint32_t cpu;
    uint32_t physical = 0;
    uint32_t virtual_timer = 0;

    if (!bridge || !bridge->initialized ||
        !bridge->timer || !bridge->smp || !woken)
        return 0;

    for (cpu = 0; cpu < APPLE_TIMER_CPU_COUNT; ++cpu) {
        int p = AppleTimerIRQLevel(
            bridge->timer, cpu, APPLE_TIMER_PHYSICAL);

        int v = AppleTimerIRQLevel(
            bridge->timer, cpu, APPLE_TIMER_VIRTUAL);

        if (p < 0 || v < 0)
            return 0;

        if (p)
            physical |= 1u << cpu;

        if (v)
            virtual_timer |= 1u << cpu;
    }

    for (cpu = 0; cpu < APPLE_TIMER_CPU_COUNT; ++cpu) {
        if (!AppleSMPSetIRQSource(
                bridge->smp,
                cpu,
                APPLE_SMP_IRQ_TIMER_PHYSICAL,
                (physical >> cpu) & 1u))
            return 0;

        if (!AppleSMPSetIRQSource(
                bridge->smp,
                cpu,
                APPLE_SMP_IRQ_TIMER_VIRTUAL,
                (virtual_timer >> cpu) & 1u))
            return 0;
    }

    *woken = AppleSMPPollInterrupts(bridge->smp);

    return 1;
}

int AppleTimerSMPAdvance(
    AppleTimerSMP *bridge,
    uint64_t elapsed_ns,
    uint32_t *woken
)
{
    if (!bridge || !bridge->initialized ||
        !bridge->timer || !bridge->smp || !woken)
        return 0;

    if (!AppleTimerBankAdvance(
            bridge->timer, elapsed_ns))
        return 0;

    return AppleTimerSMPSync(bridge, woken);
}
