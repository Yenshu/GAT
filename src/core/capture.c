#include "capture.h"

#include <string.h>

#include "denoise.h"

static int capture_callback(const void *input, void *output, unsigned long frames,
                            const PaStreamCallbackTimeInfo *time_info,
                            PaStreamCallbackFlags status, void *user)
{
    Capture *c = (Capture *)user;
    size_t written;

    (void)output;
    (void)time_info;
    (void)status;

    if (!input)
        return paContinue;
    written = ringbuf_write(c->ring, (const int16_t *)input, frames);
    if (written < frames)
        atomic_fetch_add_explicit(&c->overflows, (unsigned long)(frames - written),
                                  memory_order_relaxed);
    return paContinue;
}

PaError capture_open(Capture *c, PaDeviceIndex device, RingBuf *ring)
{
    PaStreamParameters params;
    const PaDeviceInfo *info = Pa_GetDeviceInfo(device);

    memset(c, 0, sizeof(*c));
    atomic_init(&c->overflows, 0UL);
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
