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
    uint64_t value = 0;
    uint32_t control = 0;
    uint32_t tval = 0;

    CHECK(AppleSMPInit(&smp));

    CHECK(AppleTimerBankInit(
        &timer, 1000000000, 1000000));

    CHECK(AppleTimerSMPAttach(
        &bridge, &timer, &smp));

    for (uint32_t cpu = 0; cpu < 8; ++cpu) {
        CHECK(AppleSMPStart(&smp, cpu, 0x1000));
        CHECK(AppleSMPActivate(&smp, cpu));
        CHECK(AppleTimerSetOffset(&timer, cpu, cpu * 100));
    }

    for (unsigned round = 0; round < 10000; ++round) {
        for (uint32_t cpu = 0; cpu < 8; ++cpu) {
            CHECK(AppleTimerWriteControl(
                &timer, cpu, APPLE_TIMER_PHYSICAL, 0));

            CHECK(AppleTimerWriteTVAL(
                &timer, cpu, APPLE_TIMER_VIRTUAL, 10));

            CHECK(AppleTimerWriteControl(
                &timer, cpu, APPLE_TIMER_VIRTUAL,
                APPLE_TIMER_ENABLE));

            CHECK(AppleSMPWait(&smp, cpu));
        }

        CHECK(AppleTimerSMPAdvance(&bridge, 9, &woken));
        CHECK(woken == 0);

        CHECK(AppleTimerSMPAdvance(&bridge, 1, &woken));
        CHECK(woken == 0xffu);

        for (uint32_t cpu = 0; cpu < 8; ++cpu) {
            CHECK(AppleSMPIRQSources(&smp, cpu) ==
                  APPLE_SMP_IRQ_TIMER_VIRTUAL);

            CHECK(AppleTimerWriteControl(
                &timer, cpu, APPLE_TIMER_VIRTUAL, 0));
        }

        CHECK(AppleTimerSMPSync(&bridge, &woken));

        for (uint32_t cpu = 0; cpu < 8; ++cpu)
            CHECK(AppleSMPIRQSources(&smp, cpu) == 0);
    }

    const uint32_t limits[] = {
        0,
        1,
        UINT32_C(0x7fffffff),
        UINT32_C(0x80000000),
        UINT32_MAX
    };

    for (uint32_t cpu = 0; cpu < 8; ++cpu) {
        for (unsigned k = 0; k < 2; ++k) {
            AppleTimerKind kind = (AppleTimerKind)k;

            for (unsigned i = 0; i < 5; ++i) {
                CHECK(AppleTimerWriteTVAL(
                    &timer, cpu, kind, limits[i]));

                CHECK(AppleTimerReadTVAL(
                    &timer, cpu, kind, &tval));

                CHECK(tval == limits[i]);
            }

            CHECK(AppleTimerWriteControl(
                &timer, cpu, kind, UINT32_MAX));

            CHECK(AppleTimerReadControl(
                &timer, cpu, kind, &control));

            CHECK((control & ~7u) == 0);
            CHECK(AppleTimerIRQLevel(&timer, cpu, kind) == 0);
        }
    }

    CHECK(AppleTimerBankInit(
        &timer, 1000000000, UINT64_MAX - 5));

    CHECK(AppleTimerWriteTVAL(
        &timer, 0, APPLE_TIMER_PHYSICAL, 10));

    CHECK(AppleTimerReadCompare(
        &timer, 0, APPLE_TIMER_PHYSICAL, &value));

    CHECK(value == 4);

    CHECK(AppleTimerWriteControl(
        &timer, 0, APPLE_TIMER_PHYSICAL,
        APPLE_TIMER_ENABLE));

    printf("WRAP_IRQ_BEFORE=%d\n",
        AppleTimerIRQLevel(
            &timer, 0, APPLE_TIMER_PHYSICAL));

    CHECK(AppleTimerBankAdvance(&timer, 6));

    CHECK(AppleTimerReadCounter(
        &timer, 0, APPLE_TIMER_PHYSICAL, &value));

    CHECK(value == 0);

    printf("WRAP_IRQ_AFTER=%d\n",
        AppleTimerIRQLevel(
            &timer, 0, APPLE_TIMER_PHYSICAL));

    CHECK(AppleTimerBankAdvance(&timer, 4));

    printf("WRAP_IRQ_AT_COMPARE=%d\n",
        AppleTimerIRQLevel(
            &timer, 0, APPLE_TIMER_PHYSICAL));

    printf("TIMER_VIRTUAL_WAKEUP_ROUNDS=10000\n");
    printf("TIMER_VIRTUAL_WAKEUP_ROUTES=80000\n");
    printf("TIMER_TVAL_BOUNDARY_SAMPLES=80\n");
    printf("APPLE_TIMER_BOUNDARY_TEST=%lu PASS / %lu FAIL\n",
           passed, failed);

    return failed != 0;
}
