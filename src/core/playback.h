#ifndef GAT_PLAYBACK_H
#define GAT_PLAYBACK_H

#include <stddef.h>
#include <stdatomic.h>

#include <portaudio.h>

#include "denoise.h"
#include "ringbuf.h"

typedef struct {
    PaStream *stream;
    RingBuf *ring;
    Denoiser *denoiser;
    size_t max_buffered; /* older samples are dropped beyond this to bound latency */
    atomic_ulong underflows; /* samples replaced with silence */
    atomic_ulong dropped;    /* samples skipped to catch up */
} Playback;

/*
 * Opens a 48 kHz mono int16 output stream on `device` (e.g. a virtual
 * cable). Its callback requests DENOISER_FRAME_SIZE samples at a time, pops
 * them from `ring`, denoises them and writes them out; missing samples are
 * replaced with silence.
 */
PaError playback_open(Playback *p, PaDeviceIndex device, RingBuf *ring,
                      Denoiser *denoiser, size_t max_buffered);

/*
 * Body of the stream callback: fills `frames` samples of `out` from the ring
 * and denoises them in place. Real-time safe; exposed for tests.
 */
void playback_fill(Playback *p, int16_t *out, size_t frames);
PaError playback_start(Playback *p);
PaError playback_stop(Playback *p);
void playback_close(Playback *p);

#endif
