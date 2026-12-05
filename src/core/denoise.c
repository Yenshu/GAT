#include "denoise.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <stdatomic.h>

#include "rnnoise.h"

struct Denoiser {
    DenoiseState *st;
    float in_frame[DENOISER_FRAME_SIZE];
    int16_t last_out[DENOISER_FRAME_SIZE]; /* most recently processed frame */
    _Atomic float last_vad;
    atomic_int enabled_req; /* written by the main thread with release ordering */
    /* Written only by denoiser_process(), read by the main thread. */
    atomic_int enabled;
    atomic_ulong frames_processed;
};

static int16_t float_to_s16(float x)
{
    if (x > 32767.0f)
        return 32767;
    if (x < -32768.0f)
        return -32768;
    return (int16_t)lrintf(x);
}

/* Denoises in_frame into last_out. */
static void process_frame(Denoiser *d)
{
    float out[DENOISER_FRAME_SIZE];
    size_t i;

    /* RNNoise expects float samples in the int16 range, not [-1, 1]. */
    atomic_store_explicit(&d->last_vad, rnnoise_process_frame(d->st, out, d->in_frame),
                          memory_order_relaxed);
    for (i = 0; i < DENOISER_FRAME_SIZE; i++)
        d->last_out[i] = float_to_s16(out[i]);
    atomic_fetch_add_explicit(&d->frames_processed, 1UL, memory_order_relaxed);
}

/* Linear fade over the first DENOISER_CROSSFADE samples from `from` into `to`. */
static void crossfade(const int16_t *from, const int16_t *to, int16_t *out)
{
    size_t i;

    for (i = 0; i < DENOISER_CROSSFADE; i++) {
        float w = ((float)i + 0.5f) / (float)DENOISER_CROSSFADE;
        out[i] = float_to_s16((1.0f - w) * (float)from[i] + w * (float)to[i]);
    }
    if (to != out)
        memcpy(out + DENOISER_CROSSFADE, to + DENOISER_CROSSFADE,
               (DENOISER_FRAME_SIZE - DENOISER_CROSSFADE) * sizeof(int16_t));
}

Denoiser *denoiser_create(void)
{
    Denoiser *d = (Denoiser *)calloc(1, sizeof(*d));
    if (!d)
        return NULL;
    atomic_init(&d->last_vad, 0.0f);
    atomic_init(&d->enabled_req, 1);
    atomic_init(&d->enabled, 1);
    atomic_init(&d->frames_processed, 0UL);
    if (!atomic_is_lock_free(&d->enabled_req) || !atomic_is_lock_free(&d->frames_processed) ||
        !atomic_is_lock_free(&d->last_vad)) {
        free(d);
        return NULL;
    }
    d->st = rnnoise_create(NULL);
    if (!d->st) {
        free(d);
        return NULL;
    }
    return d;
}

void denoiser_destroy(Denoiser *d)
{
    if (!d)
        return;
    rnnoise_destroy(d->st);
    free(d);
}

/*
 * One whole frame. RNNoise always runs, so the VAD and the denoised frame
 * stay warm while bypassed. The output is the just-denoised frame or the
 * raw input frame itself (no added latency either way); `in` may alias
 * `out`, in which case the passthrough needs no copy at all. A filter
 * toggle crossfades from the old selection into the new one within the
 * frame it takes effect.
 */
void denoiser_process(Denoiser *d, const int16_t *in, int16_t *out)
{
    const int16_t *cur_out, *new_out;
    int req_en = atomic_load_explicit(&d->enabled_req, memory_order_acquire);
    int enabled = atomic_load_explicit(&d->enabled, memory_order_relaxed);
    size_t i;

    for (i = 0; i < DENOISER_FRAME_SIZE; i++)
        d->in_frame[i] = (float)in[i];
    process_frame(d);

    cur_out = enabled ? d->last_out : in;
    new_out = req_en ? d->last_out : in;
    atomic_store_explicit(&d->enabled, req_en, memory_order_relaxed);
    if (new_out != cur_out)
        crossfade(cur_out, new_out, out);
    else if (out != new_out)
        memcpy(out, new_out, DENOISER_FRAME_SIZE * sizeof(int16_t));
}

void denoiser_set_enabled(Denoiser *d, int enabled)
{
    atomic_store_explicit(&d->enabled_req, enabled != 0, memory_order_release);
}

int denoiser_enabled(const Denoiser *d)
{
    return atomic_load_explicit(&d->enabled, memory_order_relaxed);
}

unsigned long denoiser_frames_processed(const Denoiser *d)
{
    return atomic_load_explicit(&d->frames_processed, memory_order_relaxed);
}

float denoiser_last_vad(const Denoiser *d)
{
    return atomic_load_explicit(&d->last_vad, memory_order_relaxed);
}
