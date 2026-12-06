#include <stdio.h>
#include <stdint.h>
#include "Architecture/AARCH64/Includes/AppleTimer.h"

static unsigned long passed;
static unsigned long failed;

#define CHECK(x) do { \
    if (x) { \
        ++passed; \
    } else { \
        ++failed; \
        printf("FAIL_LINE=%d\n", __LINE__); \
    } \
} while (0)

int main(void)
{
    const uint64_t frequencies[] = {
        1, 1000, 32768, 1000000,
        19200000, 24000000,
        1000000000, UINT32_MAX
    };

    AppleTimerClock a = {0};
    AppleTimerClock b = {0};

    CHECK(!AppleTimerClockInit(0, 1, 0));
    CHECK(!AppleTimerClockInit(&a, 0, 0));
    CHECK(!AppleTimerClockInit(
        &a, UINT64_C(4294967296), 0));
    CHECK(!AppleTimerClockAdvance(&a, 1));
    CHECK(AppleTimerClockRead(0) == 0);

    for (unsigned i = 0;
         i < sizeof(frequencies) / sizeof(frequencies[0]);
         ++i) {

        uint64_t f = frequencies[i];

        CHECK(AppleTimerClockInit(&a, f, 0));
        CHECK(AppleTimerClockInit(&b, f, 0));

        for (unsigned j = 0; j < 100000; ++j)
            CHECK(AppleTimerClockAdvance(&a, 10000));

        CHECK(AppleTimerClockAdvance(
            &b, UINT64_C(1000000000)));

        CHECK(AppleTimerClockRead(&a) == f);
        CHECK(AppleTimerClockRead(&b) == f);
        CHECK(a.counter == b.counter);
        CHECK(a.remainder == b.remainder);
        CHECK(a.elapsed_ns == b.elapsed_ns);
        CHECK(a.remainder == 0);

        CHECK(AppleTimerClockAdvance(&a, 0));
        CHECK(a.counter == f);

        CHECK(AppleTimerClockInit(
            &a, f, UINT64_MAX - f + 1));

        CHECK(AppleTimerClockAdvance(
            &a, UINT64_C(1000000000)));

        CHECK(a.counter == 0);
    }

    CHECK(AppleTimerClockInit(&a, 1, 0));
    CHECK(AppleTimerClockAdvance(&a, UINT64_MAX));

    uint64_t before = a.counter;
    uint64_t remainder = a.remainder;

    CHECK(!AppleTimerClockAdvance(&a, 1));
    CHECK(a.counter == before);
    CHECK(a.remainder == remainder);
    CHECK(a.elapsed_ns == UINT64_MAX);

    printf("TIMER_FREQUENCIES_TESTED=8\n");
    printf("TIMER_INCREMENTAL_SAMPLES=800000\n");
    printf("TIMER_CLOCK_TEST=%lu PASS / %lu FAIL\n",
           passed, failed);

    return failed != 0;
}
