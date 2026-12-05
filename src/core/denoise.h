#ifndef GAT_DENOISE_H
#define GAT_DENOISE_H

#include <stddef.h>
#include <stdint.h>

#define DENOISER_SAMPLE_RATE 48000
#define DENOISER_FRAME_SIZE 480 /* 10 ms at 48 kHz, fixed by RNNoise */

/* Filter on/off crossfade: the first 5 ms fade from the old selection */
#define DENOISER_CROSSFADE 240

typedef struct Denoiser Denoiser;

/* Returns NULL on allocation failure or if the required C11 atomics are not lock-free. */
Denoiser *denoiser_create(void);
void denoiser_destroy(Denoiser *d);

/*
 * Denoises one frame of exactly DENOISER_FRAME_SIZE mono int16 samples at
 * 48 kHz; `in` and `out` may alias. The output is the just-denoised frame
 * (no added latency) or, while bypassed, the raw input frame itself.
 */
void denoiser_process(Denoiser *d, const int16_t *in, int16_t *out);

/*
 * Any thread: asks denoiser_process() to apply the filter (enabled non-zero)
 * or to pass the input through unchanged. Applied at the next frame boundary
 * with a short crossfade. RNNoise keeps processing while bypassed, so the
 * VAD and the denoised frame stay warm for switching back.
 */
void denoiser_set_enabled(Denoiser *d, int enabled);

/* Non-zero while denoiser_process() applies the filter. */
int denoiser_enabled(const Denoiser *d);

/* Number of frames RNNoise has processed. */
unsigned long denoiser_frames_processed(const Denoiser *d);

/* Voice activity probability (0..1) of the most recent frame. */
float denoiser_last_vad(const Denoiser *d);

#endif
