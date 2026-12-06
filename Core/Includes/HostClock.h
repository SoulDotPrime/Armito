#ifndef ARMITO_HOST_CLOCK_H
#define ARMITO_HOST_CLOCK_H

#include <stdint.h>

#define HOST_CLOCK_NS_PER_SECOND UINT64_C(1000000000)

typedef struct {
    uint64_t frequency;
    uint64_t last_counter;
    uint64_t remainder;
    uint64_t elapsed_ns;
    uint8_t initialized;
} HostClock;

typedef struct {
    uint8_t tsc;
    uint8_t invariant_tsc;
    uint8_t rdtscp;
} HostClockCapabilities;

int HostClockDetect(
    HostClockCapabilities *capabilities
);

uint64_t HostClockReadTSC(void);

int HostClockInit(
    HostClock *clock,
    uint64_t frequency,
    uint64_t initial_counter
);

int HostClockUpdate(
    HostClock *clock,
    uint64_t counter,
    uint64_t *elapsed_ns
);

#endif
