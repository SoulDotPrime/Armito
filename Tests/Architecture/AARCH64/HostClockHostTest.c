#include <stdio.h>
#include <stdint.h>
#include "Core/Includes/HostClock.h"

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
    HostClock a = {0};
    HostClock b = {0};
    HostClockCapabilities capabilities = {0};

    uint64_t ns = 0;

    const uint64_t frequencies[] = {
        1000000,
        24000000,
        1000000000,
        3300000000ULL,
        4500000000ULL,
        6000000000ULL
    };

    CHECK(!HostClockDetect(0));
    CHECK(HostClockDetect(&capabilities));

    printf("HOST_TSC=%u\n", capabilities.tsc);
    printf("HOST_INVARIANT_TSC=%u\n",
           capabilities.invariant_tsc);
    printf("HOST_RDTSCP=%u\n", capabilities.rdtscp);

    if (capabilities.tsc) {
        uint64_t previous = HostClockReadTSC();

        for (unsigned i = 0; i < 100000; ++i) {
            uint64_t current = HostClockReadTSC();

            CHECK(current >= previous);
            previous = current;
        }
    }

    CHECK(!HostClockInit(0, 1, 0));
    CHECK(!HostClockInit(&a, 0, 0));
    CHECK(!HostClockInit(&a, UINT64_MAX, 0));
    CHECK(!HostClockUpdate(&a, 1, &ns));

    for (unsigned i = 0; i < 6; ++i) {
        uint64_t f = frequencies[i];
        uint64_t counter = 0;
        uint64_t accumulated = 0;

        CHECK(HostClockInit(&a, f, 0));
        CHECK(HostClockInit(&b, f, 0));

        for (unsigned j = 0; j < 100000; ++j) {
            counter += f / 100000;

            CHECK(HostClockUpdate(&a, counter, &ns));

            accumulated += ns;
        }

        CHECK(HostClockUpdate(&b, f, &ns));

        CHECK(accumulated == 1000000000ULL);
        CHECK(ns == accumulated);
        CHECK(a.elapsed_ns == b.elapsed_ns);
        CHECK(a.remainder == b.remainder);
        CHECK(a.remainder == 0);

        CHECK(!HostClockUpdate(&a, f - 1, &ns));
        CHECK(a.last_counter == f);
        CHECK(a.elapsed_ns == 1000000000ULL);

        CHECK(HostClockUpdate(&a, f, &ns));
        CHECK(ns == 0);
    }

    CHECK(HostClockInit(&a, 3, 0));

    CHECK(HostClockUpdate(&a, 1, &ns));
    CHECK(ns == 333333333ULL);

    CHECK(HostClockUpdate(&a, 2, &ns));
    CHECK(ns == 333333333ULL);

    CHECK(HostClockUpdate(&a, 3, &ns));
    CHECK(ns == 333333334ULL);

    CHECK(a.elapsed_ns == 1000000000ULL);
    CHECK(a.remainder == 0);

    CHECK(HostClockInit(&a, 1, 0));
    CHECK(!HostClockUpdate(&a, UINT64_MAX, &ns));
    CHECK(a.last_counter == 0);
    CHECK(a.elapsed_ns == 0);

    printf("HOST_CLOCK_FREQUENCIES_TESTED=6\n");
    printf("HOST_CLOCK_CONVERSION_SAMPLES=600000\n");
    printf("HOST_CLOCK_TEST=%lu PASS / %lu FAIL\n",
           passed, failed);

    return failed != 0;
}
