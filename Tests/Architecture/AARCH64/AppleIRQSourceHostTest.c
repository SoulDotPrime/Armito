#include <stdio.h>
#include <stdint.h>
#include "Architecture/AARCH64/Includes/AppleSMP.h"

static AppleSMP smp;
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
    const uint32_t sources[] = {
        APPLE_SMP_IRQ_AIC,
        APPLE_SMP_IRQ_TIMER_PHYSICAL,
        APPLE_SMP_IRQ_TIMER_VIRTUAL
    };

    CHECK(AppleSMPInit(&smp));

    for (uint32_t cpu = 0;
         cpu < APPLE_SMP_CPU_COUNT; ++cpu) {

        CHECK(AppleSMPStart(
            &smp, cpu, 0x1000));

        CHECK(AppleSMPActivate(&smp, cpu));
        CHECK(AppleSMPIRQSources(&smp, cpu) == 0);
    }

    for (unsigned round = 0;
         round < 10000; ++round) {

        for (uint32_t cpu = 0;
             cpu < APPLE_SMP_CPU_COUNT; ++cpu) {

            for (uint32_t mask = 0;
                 mask < 8; ++mask) {

                for (unsigned i = 0; i < 3; ++i)
                    CHECK(AppleSMPSetIRQSource(
                        &smp, cpu, sources[i],
                        (mask & sources[i]) != 0));

                CHECK(AppleSMPIRQSources(
                    &smp, cpu) == mask);

                CHECK(AppleSMPIRQLevel(
                    &smp, cpu) == (mask != 0));

                for (uint32_t other = 0;
                     other < APPLE_SMP_CPU_COUNT;
                     ++other) {

                    if (other != cpu)
                        CHECK(AppleSMPIRQSources(
                            &smp, other) == 0);
                }

                CHECK(AppleSMPSetIRQ(
                    &smp, cpu, 0));

                CHECK(AppleSMPIRQSources(
                    &smp, cpu) ==
                    (mask & ~APPLE_SMP_IRQ_AIC));

                for (unsigned i = 0; i < 3; ++i)
                    CHECK(AppleSMPSetIRQSource(
                        &smp, cpu, sources[i], 0));

                CHECK(AppleSMPIRQLevel(
                    &smp, cpu) == 0);
            }
        }
    }

    for (uint32_t cpu = 0;
         cpu < APPLE_SMP_CPU_COUNT; ++cpu) {

        for (unsigned i = 0; i < 3; ++i) {

            CHECK(AppleSMPWait(&smp, cpu));

            CHECK(AppleSMPGetPhase(
                &smp, cpu) == APPLE_SMP_WAITING);

            CHECK(AppleSMPSetIRQSource(
                &smp, cpu, sources[i], 1));

            CHECK(AppleSMPPollInterrupts(
                &smp) == (1u << cpu));

            CHECK(AppleSMPGetPhase(
                &smp, cpu) == APPLE_SMP_RUNNING);

            CHECK(AppleSMPSetIRQSource(
                &smp, cpu, sources[i], 0));
        }
    }

    CHECK(!AppleSMPSetIRQSource(
        &smp, 8, APPLE_SMP_IRQ_AIC, 1));

    CHECK(!AppleSMPSetIRQSource(
        &smp, 0, 0, 1));

    CHECK(!AppleSMPSetIRQSource(
        &smp, 0, 8, 1));

    CHECK(!AppleSMPSetIRQSource(
        &smp, 0, 3, 1));

    CHECK(AppleSMPIRQSources(&smp, 0) == 0);

    printf("IRQ_SOURCE_CPUS=8\n");
    printf("IRQ_SOURCE_TYPES=3\n");
    printf("IRQ_SOURCE_COMBINATIONS=8\n");
    printf("IRQ_SOURCE_MATRIX_SAMPLES=640000\n");
    printf("IRQ_SOURCE_WAKEUP_ROUTES=24\n");
    printf("APPLE_IRQ_SOURCE_TEST=%lu PASS / %lu FAIL\n",
           passed, failed);

    return failed != 0;
}
