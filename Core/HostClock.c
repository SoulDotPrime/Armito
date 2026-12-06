#include "Includes/HostClock.h"

#if !defined(__x86_64__)
#error HostClock requires x86-64
#endif

static void cpuid(
    uint32_t leaf,
    uint32_t *a,
    uint32_t *b,
    uint32_t *c,
    uint32_t *d
)
{
    __asm__ volatile(
        "cpuid"
        : "=a"(*a), "=b"(*b),
          "=c"(*c), "=d"(*d)
        : "0"(leaf), "2"(0u)
        : "memory"
    );
}

int HostClockDetect(
    HostClockCapabilities *capabilities
)
{
    uint32_t a, b, c, d;
    uint32_t maximum;

    if (!capabilities)
        return 0;

    capabilities->tsc = 0;
    capabilities->invariant_tsc = 0;
    capabilities->rdtscp = 0;

    cpuid(0, &a, &b, &c, &d);

    if (a >= 1) {
        cpuid(1, &a, &b, &c, &d);
        capabilities->tsc = (d >> 4) & 1u;
    }

    cpuid(0x80000000u, &a, &b, &c, &d);
    maximum = a;

    if (maximum >= 0x80000001u) {
        cpuid(0x80000001u, &a, &b, &c, &d);
        capabilities->rdtscp = (d >> 27) & 1u;
    }

    if (maximum >= 0x80000007u) {
        cpuid(0x80000007u, &a, &b, &c, &d);
        capabilities->invariant_tsc = (d >> 8) & 1u;
    }

    return 1;
}

uint64_t HostClockReadTSC(void)
{
    uint32_t lo, hi;
    uint32_t a, b, c, d;

    cpuid(0, &a, &b, &c, &d);

    __asm__ volatile(
        "rdtsc"
        : "=a"(lo), "=d"(hi)
        :
        : "memory"
    );

    cpuid(0, &a, &b, &c, &d);

    return ((uint64_t)hi << 32) | lo;
}

int HostClockInit(
    HostClock *clock,
    uint64_t frequency,
    uint64_t initial_counter
)
{
    if (!clock || !frequency ||
        frequency > UINT64_MAX /
                    (HOST_CLOCK_NS_PER_SECOND + 1))
        return 0;

    clock->frequency = frequency;
    clock->last_counter = initial_counter;
    clock->remainder = 0;
    clock->elapsed_ns = 0;
    clock->initialized = 1;

    return 1;
}

int HostClockUpdate(
    HostClock *clock,
    uint64_t counter,
    uint64_t *elapsed_ns
)
{
    uint64_t delta;
    uint64_t seconds;
    uint64_t fraction;
    uint64_t scaled;
    uint64_t whole;
    uint64_t extra;
    uint64_t ns;

    if (!clock || !clock->initialized ||
        !elapsed_ns || !clock->frequency ||
        clock->frequency > UINT64_MAX /
            (HOST_CLOCK_NS_PER_SECOND + 1) ||
        clock->remainder >= clock->frequency ||
        counter < clock->last_counter)
        return 0;

    delta = counter - clock->last_counter;
    seconds = delta / clock->frequency;
    fraction = delta % clock->frequency;

    if (seconds > UINT64_MAX /
                  HOST_CLOCK_NS_PER_SECOND)
        return 0;

    whole = seconds * HOST_CLOCK_NS_PER_SECOND;

    scaled = fraction * HOST_CLOCK_NS_PER_SECOND +
             clock->remainder;

    extra = scaled / clock->frequency;

    if (extra > UINT64_MAX - whole)
        return 0;

    ns = whole + extra;

    if (ns > UINT64_MAX - clock->elapsed_ns)
        return 0;

    clock->last_counter = counter;
    clock->remainder = scaled % clock->frequency;
    clock->elapsed_ns += ns;

    *elapsed_ns = ns;

    return 1;
}
