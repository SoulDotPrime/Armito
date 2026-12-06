#include <stdio.h>
#include <stdint.h>
#include "Architecture/AARCH64/Includes/AppleTimer.h"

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
    AppleTimerBank bank = {0};
    uint64_t value;
    uint32_t control;
    uint32_t tval;

    CHECK(!AppleTimerBankInit(0, 1000000000, 0));
    CHECK(!AppleTimerBankInit(&bank, 0, 0));

    CHECK(AppleTimerBankInit(
        &bank, 1000000000, 1000000));

    for (uint32_t cpu = 0;
         cpu < APPLE_TIMER_CPU_COUNT; ++cpu) {

        CHECK(AppleTimerSetOffset(
            &bank, cpu, cpu * 100));

        CHECK(AppleTimerReadCounter(
            &bank, cpu, APPLE_TIMER_PHYSICAL, &value));

        CHECK(value == 1000000);

        CHECK(AppleTimerReadCounter(
            &bank, cpu, APPLE_TIMER_VIRTUAL, &value));

        CHECK(value == 1000000 - cpu * 100);
    }

    for (uint32_t round = 0; round < 10000; ++round) {

        for (uint32_t cpu = 0;
             cpu < APPLE_TIMER_CPU_COUNT; ++cpu) {

            for (unsigned k = 0; k < 2; ++k) {

                AppleTimerKind kind = (AppleTimerKind)k;

                CHECK(AppleTimerWriteTVAL(
                    &bank, cpu, kind, 100));

                CHECK(AppleTimerWriteControl(
                    &bank, cpu, kind, APPLE_TIMER_ENABLE));

                CHECK(AppleTimerReadTVAL(
                    &bank, cpu, kind, &tval));

                CHECK(tval == 100);

                CHECK(AppleTimerIRQLevel(
                    &bank, cpu, kind) == 0);
            }
        }

        CHECK(AppleTimerBankAdvance(&bank, 99));

        for (uint32_t cpu = 0;
             cpu < APPLE_TIMER_CPU_COUNT; ++cpu)
            for (unsigned k = 0; k < 2; ++k)
                CHECK(AppleTimerIRQLevel(
                    &bank, cpu, (AppleTimerKind)k) == 0);

        CHECK(AppleTimerBankAdvance(&bank, 1));

        for (uint32_t cpu = 0;
             cpu < APPLE_TIMER_CPU_COUNT; ++cpu) {

            for (unsigned k = 0; k < 2; ++k) {

                AppleTimerKind kind = (AppleTimerKind)k;

                CHECK(AppleTimerIRQLevel(
                    &bank, cpu, kind) == 1);

                CHECK(AppleTimerWriteControl(
                    &bank, cpu, kind,
                    APPLE_TIMER_ENABLE | APPLE_TIMER_IMASK));

                CHECK(AppleTimerIRQLevel(
                    &bank, cpu, kind) == 0);

                CHECK(AppleTimerReadControl(
                    &bank, cpu, kind, &control));

                CHECK(control & APPLE_TIMER_ISTATUS);

                CHECK(AppleTimerWriteControl(
                    &bank, cpu, kind, APPLE_TIMER_ENABLE));

                CHECK(AppleTimerIRQLevel(
                    &bank, cpu, kind) == 1);

                CHECK(AppleTimerWriteTVAL(
                    &bank, cpu, kind, UINT32_MAX));

                CHECK(AppleTimerReadTVAL(
                    &bank, cpu, kind, &tval));

                CHECK(tval == UINT32_MAX);

                CHECK(AppleTimerIRQLevel(
                    &bank, cpu, kind) == 1);

                CHECK(AppleTimerWriteControl(
                    &bank, cpu, kind, 0));

                CHECK(AppleTimerIRQLevel(
                    &bank, cpu, kind) == 0);
            }
        }
    }

    CHECK(!AppleTimerWriteCompare(
        &bank, 8, APPLE_TIMER_PHYSICAL, 0));

    CHECK(!AppleTimerSetOffset(&bank, 8, 0));

    CHECK(!AppleTimerReadCounter(
        &bank, 0, (AppleTimerKind)2, &value));

    CHECK(AppleTimerIRQLevel(
        &bank, 8, APPLE_TIMER_PHYSICAL) == -1);

    CHECK(AppleTimerBankInit(
        &bank, 1000000000, 1000));

    CHECK(AppleTimerWriteTVAL(
        &bank, 0, APPLE_TIMER_PHYSICAL, 1));

    CHECK(AppleTimerWriteControl(
        &bank, 0, APPLE_TIMER_PHYSICAL,
        APPLE_TIMER_ENABLE));

    CHECK(AppleTimerBankAdvance(&bank, 1));

    CHECK(AppleTimerIRQLevel(
        &bank, 0, APPLE_TIMER_PHYSICAL) == 1);

    CHECK(AppleTimerIRQLevel(
        &bank, 0, APPLE_TIMER_VIRTUAL) == 0);

    for (uint32_t cpu = 1;
         cpu < APPLE_TIMER_CPU_COUNT; ++cpu) {

        CHECK(AppleTimerIRQLevel(
            &bank, cpu, APPLE_TIMER_PHYSICAL) == 0);

        CHECK(AppleTimerIRQLevel(
            &bank, cpu, APPLE_TIMER_VIRTUAL) == 0);
    }

    printf("TIMER_CPUS=8\n");
    printf("TIMER_CHANNELS=16\n");
    printf("TIMER_ROUNDS=10000\n");
    printf("TIMER_CPU_CHANNEL_ROUNDS=160000\n");
    printf("APPLE_TIMER_TEST=%lu PASS / %lu FAIL\n",
           passed, failed);

    return failed != 0;
}
