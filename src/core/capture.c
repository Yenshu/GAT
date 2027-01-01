#include "capture.h"

#include <math.h>
#include <string.h>

#include "clock.h"
#include "denoise.h"


/*
 * Estimated capture time of the packet's first sample on the monotonic
 * clock. adcTime and currentTime share PortAudio's time domain, so their
 * difference is a true offset from "now"; no PortAudio call is needed
 * inside the callback at all. Never exact hardware time - hence
 * TIMESTAMP_ESTIMATED everywhere. Falls back to plain clock_mono_ns()
 * when the timing info is unusable; the callback never blocks or fails
 * over timing.
 */
int64_t capture_time_ns(const PaStreamCallbackTimeInfo *time_info)
{
    int64_t now_ns = clock_mono_ns();
    double offset_s;

    if (!time_info || time_info->inputBufferAdcTime <= 0.0)
        return now_ns;
    offset_s = time_info->inputBufferAdcTime - time_info->currentTime;
    if (!isfinite(offset_s) || offset_s < -3600.0 || offset_s > 3600.0)
        return now_ns;
    return now_ns + (int64_t)llrint(offset_s * 1e9);
}

static int capture_callback(const void *input, void *output, unsigned long frames,
                            const PaStreamCallbackTimeInfo *time_info,
                            PaStreamCallbackFlags status, void *user)
{
    Capture *c = (Capture *)user;
    uint32_t packet_flags = 0;
    size_t emitted;
    size_t i;

    (void)output;

    if (!input)
        return paContinue;
    if (status & paInputOverflow)
        packet_flags |= FRAME_CAPTURE_OVERFLOW_BEFORE;

    emitted = frame_assembler_feed(&c->assembler, (const int16_t *)input, (size_t)frames,
                                   capture_time_ns(time_info), packet_flags,
                                   TIMESTAMP_ESTIMATED, c->out_frames,
                                   CAPTURE_MAX_PACKET_FRAMES);
    for (i = 0; i < emitted; i++) {
        if (frame_ring_write(c->ring, &c->out_frames[i]) == 0)
            atomic_fetch_add_explicit(&c->overflows, DENOISER_FRAME_SIZE,
                                      memory_order_relaxed);
    }
    return paContinue;
}

PaError capture_open(Capture *c, PaDeviceIndex device, FrameRing *ring)
{
    PaStreamParameters params;
    const PaDeviceInfo *info = Pa_GetDeviceInfo(device);

    memset(c, 0, sizeof(*c));
    atomic_init(&c->overflows, 0UL);
    frame_assembler_init(&c->assembler);
    c->ring = ring;
    if (!info)
        return paInvalidDevice;

    memset(&params, 0, sizeof(params));
    params.device = device;
    params.channelCount = 1;
    params.sampleFormat = paInt16;
    params.suggestedLatency = info->defaultLowInputLatency;

    return Pa_OpenStream(&c->stream, &params, NULL, DENOISER_SAMPLE_RATE,
                         DENOISER_FRAME_SIZE, paClipOff, capture_callback, c);
}

PaError capture_start(Capture *c)
{
    return Pa_StartStream(c->stream);
}

PaError capture_stop(Capture *c)
{
    if (!c->stream || Pa_IsStreamStopped(c->stream) == 1)
        return paNoError;
    return Pa_StopStream(c->stream);
}

void capture_close(Capture *c)
{
    if (c->stream) {
        Pa_CloseStream(c->stream);
        c->stream = NULL;
    }
}
