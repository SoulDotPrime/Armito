#ifndef ARMITO_APPLE_TIMER_H
#define ARMITO_APPLE_TIMER_H

#include <stdint.h>

#define APPLE_TIMER_NS_PER_SECOND UINT64_C(1000000000)

typedef struct {
    uint64_t frequency;
    uint64_t counter;
    uint64_t remainder;
    uint64_t elapsed_ns;
    uint8_t initialized;
} AppleTimerClock;

int AppleTimerClockInit(
    AppleTimerClock *clock,
    uint64_t frequency,
    uint64_t initial_counter
);

int AppleTimerClockAdvance(
    AppleTimerClock *clock,
    uint64_t elapsed_ns
);

uint64_t AppleTimerClockRead(
    const AppleTimerClock *clock
);

#define APPLE_TIMER_CPU_COUNT 8u
#define APPLE_TIMER_ENABLE 1u
#define APPLE_TIMER_IMASK 2u
#define APPLE_TIMER_ISTATUS 4u

typedef enum {
    APPLE_TIMER_PHYSICAL = 0,
    APPLE_TIMER_VIRTUAL = 1
} AppleTimerKind;

typedef struct {
    uint64_t compare;
    uint32_t control;
} AppleTimerChannel;

typedef struct {
    AppleTimerChannel physical;
    AppleTimerChannel virtual_timer;
    uint64_t virtual_offset;
} AppleTimerCPU;

typedef struct {
    AppleTimerClock clock;
    AppleTimerCPU cpu[APPLE_TIMER_CPU_COUNT];
} AppleTimerBank;

int AppleTimerBankInit(
    AppleTimerBank *bank,
    uint64_t frequency,
    uint64_t initial_counter
);

int AppleTimerBankAdvance(
    AppleTimerBank *bank,
    uint64_t elapsed_ns
);

int AppleTimerReadCounter(
    const AppleTimerBank *bank,
    uint32_t cpu,
    AppleTimerKind kind,
    uint64_t *value
);

int AppleTimerSetOffset(
    AppleTimerBank *bank,
    uint32_t cpu,
    uint64_t offset
);

int AppleTimerWriteCompare(
    AppleTimerBank *bank,
    uint32_t cpu,
    AppleTimerKind kind,
    uint64_t value
);

int AppleTimerReadCompare(
    const AppleTimerBank *bank,
    uint32_t cpu,
    AppleTimerKind kind,
    uint64_t *value
);

int AppleTimerWriteTVAL(
    AppleTimerBank *bank,
    uint32_t cpu,
    AppleTimerKind kind,
    uint32_t value
);

int AppleTimerReadTVAL(
    const AppleTimerBank *bank,
    uint32_t cpu,
    AppleTimerKind kind,
    uint32_t *value
);

int AppleTimerWriteControl(
    AppleTimerBank *bank,
    uint32_t cpu,
    AppleTimerKind kind,
    uint32_t value
);

int AppleTimerReadControl(
    const AppleTimerBank *bank,
    uint32_t cpu,
    AppleTimerKind kind,
    uint32_t *value
);

int AppleTimerIRQLevel(
    const AppleTimerBank *bank,
    uint32_t cpu,
    AppleTimerKind kind
);

#endif
