#ifndef GAT_CLOCK_H
#define GAT_CLOCK_H

/*
 * Portable monotonic clock for audio metadata. The epoch is unspecified;
 * values are only meaningful as differences within one clock domain.
 * Windows uses QueryPerformanceCounter, other platforms CLOCK_MONOTONIC.
 */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Monotonic time in nanoseconds. Never moves backwards. */
int64_t clock_mono_ns(void);

/*
 * Converts ticks at the given frequency (ticks per second) to nanoseconds
 * without overflowing for large tick values. Frequency must be positive
 * and below ~9.2 GHz (INT64_MAX / 1e9), far beyond any real clock.
 */
int64_t clock_ticks_to_ns(int64_t ticks, int64_t frequency);

#ifdef __cplusplus
}
#endif

#endif
