#include "playback.h"

#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

#include "clock.h"

void playback_fill(Playback *p, int16_t *out, size_t frames, int64_t presentation_ns)
{
    frame_serializer_read(&p->serializer, p->ring, out, frames);
    atomic_store_explicit(&p->underflows, (unsigned long)p->serializer.underflow_samples,
                          memory_order_relaxed);
    atomic_store_explicit(&p->dropped,
                          (unsigned long)p->serializer.latency_dropped_frames *
                              DENOISER_FRAME_SIZE,
                          memory_order_relaxed);
    if (presentation_ns != 0 && p->serializer.first_sample_valid) {
        /* Measured exactly where the sample was served: correct across
         * latency-cap drops, mid-frame positions and silence gaps. */
        int64_t latency_ns = presentation_ns - p->serializer.first_sample_capture_ns;
        long long v;

        atomic_store_explicit(&p->latency_last_ns, latency_ns, memory_order_relaxed);
        atomic_fetch_add_explicit(&p->latency_count, 1UL, memory_order_relaxed);
        v = atomic_load_explicit(&p->latency_min_ns, memory_order_relaxed);
        if (latency_ns < v)
            atomic_store_explicit(&p->latency_min_ns, latency_ns, memory_order_relaxed);
        v = atomic_load_explicit(&p->latency_max_ns, memory_order_relaxed);
        if (latency_ns > v)
            atomic_store_explicit(&p->latency_max_ns, latency_ns, memory_order_relaxed);
    }
}

/* Same conversion as the capture side, for the DAC presentation time of
 * the block's first output sample. 0 when unusable. */
int64_t presentation_time_ns(const PaStreamCallbackTimeInfo *time_info)
{
    double offset_s;

    if (!time_info || time_info->outputBufferDacTime <= 0.0)
        return 0;
    offset_s = time_info->outputBufferDacTime - time_info->currentTime;
    if (!isfinite(offset_s) || offset_s < -3600.0 || offset_s > 3600.0)
        return 0;
    return clock_mono_ns() + (int64_t)llrint(offset_s * 1e9);
}

static int playback_callback(const void *input, void *output, unsigned long frames,
                             const PaStreamCallbackTimeInfo *time_info,
                             PaStreamCallbackFlags status, void *user)
{
    Playback *p = (Playback *)user;

    (void)input;
    (void)status;

    playback_fill(p, (int16_t *)output, (size_t)frames, presentation_time_ns(time_info));
    return paContinue;
}

PaError playback_open(Playback *p, PaDeviceIndex device, FrameRing *ring,
                      Denoiser *denoiser, size_t max_buffered_frames)
{
    PaStreamParameters params;
    const PaDeviceInfo *info = Pa_GetDeviceInfo(device);

    memset(p, 0, sizeof(*p));
    atomic_init(&p->underflows, 0UL);
    atomic_init(&p->dropped, 0UL);
    atomic_init(&p->latency_last_ns, 0);
    atomic_init(&p->latency_min_ns, LLONG_MAX);
    atomic_init(&p->latency_max_ns, LLONG_MIN);
    atomic_init(&p->latency_count, 0UL);
    p->ring = ring;
    p->denoiser = denoiser;
    frame_serializer_init(&p->serializer, denoiser, max_buffered_frames);
    if (!info)
        return paInvalidDevice;

    memset(&params, 0, sizeof(params));
    params.device = device;
    params.channelCount = 1;
    params.sampleFormat = paInt16;
    params.suggestedLatency = info->defaultLowOutputLatency;

    return Pa_OpenStream(&p->stream, NULL, &params, DENOISER_SAMPLE_RATE,
                         DENOISER_FRAME_SIZE, paClipOff, playback_callback, p);
}

PaError playback_start(Playback *p)
{
    return Pa_StartStream(p->stream);
}

PaError playback_stop(Playback *p)
{
    if (!p->stream || Pa_IsStreamStopped(p->stream) == 1)
        return paNoError;
    return Pa_StopStream(p->stream);
}

void playback_close(Playback *p)
{
    if (p->stream) {
        Pa_CloseStream(p->stream);
        p->stream = NULL;
    }
}
