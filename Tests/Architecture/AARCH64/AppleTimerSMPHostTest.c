#include <stdio.h>
#include <stdint.h>
#include "Architecture/AARCH64/Includes/AppleTimerSMP.h"

static AppleSMP smp;
static AppleTimerBank timer;
static AppleTimerSMP bridge;

static unsigned long passed;
static unsigned long failed;

#define CHECK(x) do { \
    if (x) ++passed; \
    else { \
        ++failed; \
        printf("FAIL_LINE=%d\n", __LINE__); \
    } \
} while (0)

int main(void)
{
    uint32_t woken = 0;

    CHECK(AppleSMPInit(&smp));

    CHECK(AppleTimerBankInit(
        &timer, 1000000000, 1000000));

    CHECK(!AppleTimerSMPAttach(0, &timer, &smp));
    CHECK(!AppleTimerSMPAttach(&bridge, 0, &smp));
    CHECK(!AppleTimerSMPSync(&bridge, &woken));

    CHECK(AppleTimerSMPAttach(
        &bridge, &timer, &smp));

    CHECK(!AppleTimerSMPAttach(
        &bridge, &timer, &smp));

    CHECK(!AppleTimerSMPAdvance(&bridge, 1, 0));

    CHECK(timer.clock.elapsed_ns == 0);

    for (uint32_t cpu = 0;
         cpu < APPLE_TIMER_CPU_COUNT; ++cpu) {

        CHECK(AppleSMPStart(&smp, cpu, 0x1000));
        CHECK(AppleSMPActivate(&smp, cpu));
        CHECK(AppleTimerSetOffset(&timer, cpu, cpu * 10));
    }

    for (unsigned round = 0;
         round < 10000; ++round) {

        for (uint32_t cpu = 0;
             cpu < APPLE_TIMER_CPU_COUNT; ++cpu) {

            CHECK(AppleTimerWriteTVAL(
                &timer, cpu, APPLE_TIMER_PHYSICAL, 10));

            CHECK(AppleTimerWriteTVAL(
                &timer, cpu, APPLE_TIMER_VIRTUAL, 20));

            CHECK(AppleTimerWriteControl(
                &timer, cpu, APPLE_TIMER_PHYSICAL,
                APPLE_TIMER_ENABLE));

            CHECK(AppleTimerWriteControl(
                &timer, cpu, APPLE_TIMER_VIRTUAL,
                APPLE_TIMER_ENABLE));

            CHECK(AppleSMPWait(&smp, cpu));
        }

        CHECK(AppleTimerSMPAdvance(
            &bridge, 9, &woken));

        CHECK(woken == 0);
        CHECK(AppleSMPRunnableMask(&smp) == 0);

        CHECK(AppleTimerSMPAdvance(
            &bridge, 1, &woken));

        CHECK(woken == 0xffu);
        CHECK(AppleSMPRunnableMask(&smp) == 0xffu);

        for (uint32_t cpu = 0;
             cpu < APPLE_TIMER_CPU_COUNT; ++cpu) {

            CHECK(AppleSMPIRQSources(&smp, cpu) ==
                APPLE_SMP_IRQ_TIMER_PHYSICAL);

            CHECK(AppleSMPSetIRQ(&smp, cpu, 1));
        }

        CHECK(AppleTimerSMPAdvance(
            &bridge, 10, &woken));

        CHECK(woken == 0);

        for (uint32_t cpu = 0;
             cpu < APPLE_TIMER_CPU_COUNT; ++cpu) {

            CHECK(AppleSMPIRQSources(&smp, cpu) ==
                APPLE_SMP_IRQ_VALID_MASK);

            CHECK(AppleSMPSetIRQ(&smp, cpu, 0));

            CHECK(AppleSMPIRQSources(&smp, cpu) ==
                (APPLE_SMP_IRQ_TIMER_PHYSICAL |
                 APPLE_SMP_IRQ_TIMER_VIRTUAL));

            CHECK(AppleSMPSetIRQ(&smp, cpu, 1));

            CHECK(AppleTimerWriteControl(
                &timer, cpu, APPLE_TIMER_PHYSICAL, 0));
        }

        CHECK(AppleTimerSMPSync(&bridge, &woken));

        for (uint32_t cpu = 0;
             cpu < APPLE_TIMER_CPU_COUNT; ++cpu) {

            CHECK(AppleSMPIRQSources(&smp, cpu) ==
                (APPLE_SMP_IRQ_AIC |
                 APPLE_SMP_IRQ_TIMER_VIRTUAL));

            CHECK(AppleTimerWriteControl(
                &timer, cpu, APPLE_TIMER_VIRTUAL,
                APPLE_TIMER_ENABLE | APPLE_TIMER_IMASK));
        }

        CHECK(AppleTimerSMPSync(&bridge, &woken));

        for (uint32_t cpu = 0;
             cpu < APPLE_TIMER_CPU_COUNT; ++cpu) {

            CHECK(AppleSMPIRQSources(&smp, cpu) ==
                APPLE_SMP_IRQ_AIC);

            CHECK(AppleSMPSetIRQ(&smp, cpu, 0));

            CHECK(AppleSMPIRQSources(&smp, cpu) == 0);
        }
    }

    printf("TIMER_SMP_CPUS=8\n");
    printf("TIMER_SMP_CHANNELS=16\n");
    printf("TIMER_SMP_ROUNDS=10000\n");
    printf("TIMER_SMP_PHYSICAL_WAKEUPS=80000\n");
    printf("TIMER_SMP_AIC_COEXISTENCE=TESTED\n");
    printf("APPLE_TIMER_SMP_TEST=%lu PASS / %lu FAIL\n",
           passed, failed);

    return failed != 0;
}
