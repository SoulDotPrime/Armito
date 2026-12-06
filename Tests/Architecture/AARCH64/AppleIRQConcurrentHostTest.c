#define _XOPEN_SOURCE 700

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <pthread.h>
#include "Architecture/AARCH64/Includes/AppleSMP.h"

#define ROUNDS 100000u

static AppleSMP smp;
static pthread_barrier_t barrier;
static unsigned long failed;
static unsigned long passed;

static const uint32_t sources[] = {
    APPLE_SMP_IRQ_AIC,
    APPLE_SMP_IRQ_TIMER_PHYSICAL,
    APPLE_SMP_IRQ_TIMER_VIRTUAL
};

static void check(int condition)
{
    if (condition)
        __atomic_fetch_add(&passed, 1, __ATOMIC_RELAXED);
    else
        __atomic_fetch_add(&failed, 1, __ATOMIC_RELAXED);
}

static void sync_threads(void)
{
    int r = pthread_barrier_wait(&barrier);

    if (r != 0 && r != PTHREAD_BARRIER_SERIAL_THREAD)
        abort();
}

static void *producer(void *argument)
{
    uint32_t source = *(const uint32_t *)argument;

    for (uint32_t round = 0; round < ROUNDS; ++round) {
        uint32_t cpu = round % APPLE_SMP_CPU_COUNT;
        uint32_t selected = sources[round % 3u];

        sync_threads();

        check(AppleSMPSetIRQSource(
            &smp, cpu, source, 1));

        sync_threads();
        sync_threads();

        if (source == selected)
            check(AppleSMPSetIRQSource(
                &smp, cpu, source, 0));

        sync_threads();
        sync_threads();

        check(AppleSMPSetIRQSource(
            &smp, cpu, source, 0));

        sync_threads();
        sync_threads();
    }

    return 0;
}

int main(void)
{
    pthread_t threads[3];

    if (!AppleSMPInit(&smp))
        return 1;

    for (uint32_t cpu = 0;
         cpu < APPLE_SMP_CPU_COUNT; ++cpu) {

        if (!AppleSMPStart(&smp, cpu, 0x1000) ||
            !AppleSMPActivate(&smp, cpu))
            return 1;
    }

    if (pthread_barrier_init(&barrier, 0, 4))
        return 1;

    for (unsigned i = 0; i < 3; ++i)
        if (pthread_create(
            &threads[i], 0, producer,
            (void *)&sources[i]))
            abort();

    for (uint32_t round = 0; round < ROUNDS; ++round) {
        uint32_t cpu = round % APPLE_SMP_CPU_COUNT;
        uint32_t selected = sources[round % 3u];

        check(AppleSMPWait(&smp, cpu));

        sync_threads();
        sync_threads();

        check(AppleSMPIRQSources(&smp, cpu) ==
              APPLE_SMP_IRQ_VALID_MASK);

        check(AppleSMPPollInterrupts(&smp) ==
              (1u << cpu));

        check(AppleSMPGetPhase(&smp, cpu) ==
              APPLE_SMP_RUNNING);

        sync_threads();
        sync_threads();

        check(AppleSMPIRQSources(&smp, cpu) ==
              (APPLE_SMP_IRQ_VALID_MASK & ~selected));

        check(AppleSMPIRQLevel(&smp, cpu) == 1);

        sync_threads();
        sync_threads();

        check(AppleSMPIRQSources(&smp, cpu) == 0);
        check(AppleSMPIRQLevel(&smp, cpu) == 0);

        for (uint32_t other = 0;
             other < APPLE_SMP_CPU_COUNT; ++other)
            check(AppleSMPIRQSources(&smp, other) == 0);

        sync_threads();
    }

    for (unsigned i = 0; i < 3; ++i)
        if (pthread_join(threads[i], 0))
            abort();

    pthread_barrier_destroy(&barrier);

    printf("IRQ_CONCURRENT_PRODUCERS=3\n");
    printf("IRQ_CONCURRENT_THREADS=4\n");
    printf("IRQ_CONCURRENT_ROUNDS=%u\n", ROUNDS);
    printf("IRQ_CONCURRENT_SOURCE_UPDATES=%u\n", ROUNDS * 7u);
    printf("IRQ_CONCURRENT_WAKEUP_ROUTES=%u\n", ROUNDS);
    printf("APPLE_IRQ_CONCURRENT_TEST=%lu PASS / %lu FAIL\n",
           passed, failed);

    return failed != 0;
}
