#include "test_util.h"

#include <stdint.h>

#include "core/clock.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#define sleep_ms(ms) Sleep(ms)
#else
#include <time.h>
static void sleep_ms(long ms)
{
    struct timespec ts;

    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}
#endif

static void test_conversion_exact(void)
{
    CHECK(clock_ticks_to_ns(10000000, 10000000) == INT64_C(1000000000),
          "1 s at 10 MHz must be 1e9 ns");
    CHECK(clock_ticks_to_ns(1, 10000000) == 100,
          "1 tick at 10 MHz must be 100 ns");
    CHECK(clock_ticks_to_ns(10, 3) == INT64_C(3333333333),
          "10 ticks at 3 Hz: got %lld", (long long)clock_ticks_to_ns(10, 3));
    CHECK(clock_ticks_to_ns(0, 10000000) == 0, "zero ticks must be zero ns");
}

static void test_conversion_edge_cases(void)
{
    CHECK(clock_ticks_to_ns(100, 0) == 0, "zero frequency must return 0");
    CHECK(clock_ticks_to_ns(100, -5) == 0, "negative frequency must return 0");
    CHECK(clock_ticks_to_ns(-10, 3) == INT64_C(-3333333333),
          "negative ticks: got %lld", (long long)clock_ticks_to_ns(-10, 3));
    /* ~31.7 years of ticks at 1 MHz: q * 1e9 must not overflow. */
    CHECK(clock_ticks_to_ns(INT64_C(1000000000000000), 1000000) ==
              INT64_C(1000000000000000000),
          "large tick count overflowed");
    /* 3 GHz is far beyond real clock frequencies; remainder must be exact. */
    CHECK(clock_ticks_to_ns(INT64_C(2999999999), INT64_C(3000000000)) ==
              999999999,
          "3 GHz remainder: got %lld",
          (long long)clock_ticks_to_ns(INT64_C(2999999999),
                                       INT64_C(3000000000)));
}

static void test_monotonic(void)
{
    int64_t prev;
    int backwards = 0;
    int i;

    prev = clock_mono_ns();
    for (i = 0; i < 100000; i++) {
        int64_t now = clock_mono_ns();

        if (now < prev)
            backwards++;
        prev = now;
    }
    CHECK(backwards == 0, "clock moved backwards %d times", backwards);
}

static void test_realtime(void)
{
    int64_t start;
    int64_t elapsed;

    start = clock_mono_ns();
    sleep_ms(20);
    elapsed = clock_mono_ns() - start;
    CHECK(elapsed >= INT64_C(10000000),
          "20 ms sleep measured only %lld ns", (long long)elapsed);
    CHECK(elapsed < INT64_C(1000000000),
          "20 ms sleep measured %lld ns (over 1 s)", (long long)elapsed);
}

int main(void)
{
    test_conversion_exact();
    test_conversion_edge_cases();
    test_monotonic();
    test_realtime();
    TEST_SUMMARY("clock");
    printf("clock tests passed\n");
    return 0;
}

