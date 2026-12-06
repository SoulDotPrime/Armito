#ifndef ARMITO_APPLE_TIMER_SMP_H
#define ARMITO_APPLE_TIMER_SMP_H

#include "AppleTimer.h"
#include "AppleSMP.h"

typedef struct {
    AppleTimerBank *timer;
    AppleSMP *smp;
    uint8_t initialized;
} AppleTimerSMP;

int AppleTimerSMPAttach(
    AppleTimerSMP *bridge,
    AppleTimerBank *timer,
    AppleSMP *smp
);

int AppleTimerSMPSync(
    AppleTimerSMP *bridge,
    uint32_t *woken
);

int AppleTimerSMPAdvance(
    AppleTimerSMP *bridge,
    uint64_t elapsed_ns,
    uint32_t *woken
);

#endif
