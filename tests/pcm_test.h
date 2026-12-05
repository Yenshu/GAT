#ifndef GAT_PCM_TEST_H
#define GAT_PCM_TEST_H

/*
 * Shared internals of the PCM test binary: the input/reference/output
 * buffers and the aborting CHECK. The denoiser is fixed-frame, so the test
 * signal is a whole number of 480-sample frames.
 */

#include <stdint.h>
#include <stddef.h>

#include "core/denoise.h"

#define FRAME DENOISER_FRAME_SIZE
#define NFRAMES 300
#define TOTAL (NFRAMES * FRAME)

extern int16_t g_in[TOTAL];
extern int16_t g_ref[TOTAL]; /* immediate-output RNNoise reference */
extern int16_t g_out[TOTAL];
extern int g_failures;

#define CHECK(cond, ...)                                                    \
    do {                                                                    \
        if (!(cond)) {                                                      \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);                     \
            printf(__VA_ARGS__);                                            \
            printf("\n");                                                   \
            g_failures++;                                                   \
            return;                                                         \
        }                                                                   \
    } while (0)

/*
 * Feeds g_in through d frame by frame (in place), into g_out; start/end are
 * sample offsets and must be multiples of FRAME.
 */
void run_frames(Denoiser *d, size_t start, size_t end);

/* Index of the first differing sample, or n. */
size_t first_diff(const int16_t *a, const int16_t *b, size_t n);

#endif
