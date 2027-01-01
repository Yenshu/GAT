#include "clock.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <time.h>
#endif

int64_t clock_ticks_to_ns(int64_t ticks, int64_t frequency)
{
    int64_t q;
    int64_t r;

    if (frequency <= 0)
        return 0;
    q = ticks / frequency;
    r = ticks % frequency;
    return q * INT64_C(1000000000) + r * INT64_C(1000000000) / frequency;
}

#if defined(_WIN32)

static INIT_ONCE g_init_once = INIT_ONCE_STATIC_INIT;
static LARGE_INTEGER g_frequency;

static BOOL CALLBACK init_frequency(PINIT_ONCE once, PVOID param, PVOID *ctx)
{
    (void)once;
    (void)param;
    (void)ctx;
    QueryPerformanceFrequency(&g_frequency);
    return TRUE;
}

int64_t clock_mono_ns(void)
{
    LARGE_INTEGER counter;

    InitOnceExecuteOnce(&g_init_once, init_frequency, NULL, NULL);
    QueryPerformanceCounter(&counter);
    return clock_ticks_to_ns(counter.QuadPart, g_frequency.QuadPart);
}

#else

int64_t clock_mono_ns(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * INT64_C(1000000000) + (int64_t)ts.tv_nsec;
}

#endif
