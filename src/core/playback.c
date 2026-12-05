#include "playback.h"

#include <assert.h>
#include <string.h>

void playback_fill(Playback *p, int16_t *out, size_t frames)
{
    size_t avail, got;

    /* Input and output run on different clocks; keep the backlog bounded. */
    avail = ringbuf_available(p->ring);
    if (avail > p->max_buffered + frames)
        atomic_fetch_add_explicit(&p->dropped,
                                  (unsigned long)ringbuf_skip(
                                      p->ring, avail - p->max_buffered - frames),
                                  memory_order_relaxed);

    got = ringbuf_read(p->ring, out, frames);
    if (got < frames) {
        memset(out + got, 0, (frames - got) * sizeof(int16_t));
        atomic_fetch_add_explicit(&p->underflows, (unsigned long)(frames - got),
                                  memory_order_relaxed);
    }

    /* The denoiser is fixed-frame: the stream is opened for exactly
     * DENOISER_FRAME_SIZE samples per callback. A host that calls back with
     * any other size leaves the samples as read (raw), rather than overrunning
     * the denoiser's frame. */
    assert(frames == DENOISER_FRAME_SIZE);
    if (frames == DENOISER_FRAME_SIZE)
        denoiser_process(p->denoiser, out, out);
}

static int playback_callback(const void *input, void *output, unsigned long frames,
                             const PaStreamCallbackTimeInfo *time_info,
                             PaStreamCallbackFlags status, void *user)
{
    (void)input;
    (void)time_info;
    (void)status;

    playback_fill((Playback *)user, (int16_t *)output, (size_t)frames);
    return paContinue;
}

PaError playback_open(Playback *p, PaDeviceIndex device, RingBuf *ring,
                      Denoiser *denoiser, size_t max_buffered)
{
    PaStreamParameters params;
    const PaDeviceInfo *info = Pa_GetDeviceInfo(device);

    memset(p, 0, sizeof(*p));
    atomic_init(&p->underflows, 0UL);
    atomic_init(&p->dropped, 0UL);
    p->ring = ring;
    p->denoiser = denoiser;
    p->max_buffered = max_buffered;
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
