#ifndef GAT_PLAYBACK_H
#define GAT_PLAYBACK_H

#include <stddef.h>
#include <stdatomic.h>

#include <portaudio.h>

#include "denoise.h"
#include "frame_ring.h"
#include "framebuf.h"

typedef struct {
    PaStream *stream;
    FrameRing *ring;
    Denoiser *denoiser;
    FrameSerializer serializer;
    atomic_ulong underflows; /* samples replaced with silence */
    atomic_ulong dropped;    /* samples skipped to catch up */
    /* atomic_llong because ns values do not fit Windows' 32-bit long */
    atomic_llong latency_last_ns; /* last end-to-end latency estimate */
    atomic_llong latency_min_ns;  /* LLONG_MAX until the first sample */
    atomic_llong latency_max_ns;  /* LLONG_MIN until the first sample */
    atomic_ulong latency_count;   /* blocks measured so far */
} Playback;

/*
 * Opens a 48 kHz mono int16 output stream on `device` (e.g. a virtual
 * cable). Its callback pops timestamped frames from `ring`, denoises each
 * exactly once and writes them out; missing samples are replaced with
 * silence. Backlog beyond max_buffered frames is dropped oldest-first.
 */
PaError playback_open(Playback *p, PaDeviceIndex device, FrameRing *ring,
                      Denoiser *denoiser, size_t max_buffered_frames);

/*
 * Body of the stream callback: fills `frames` samples of `out` from the
 * serializer. presentation_ns is the estimated presentation time of the
 * first output sample, or 0 when unknown: latency statistics are then
 * recorded exactly where the block serves timestamped audio.
 * Real-time safe; exposed for tests.
 */
void playback_fill(Playback *p, int16_t *out, size_t frames, int64_t presentation_ns);
/* Estimated presentation time conversion; 0 when unusable. Exposed for tests. */
int64_t presentation_time_ns(const PaStreamCallbackTimeInfo *time_info);
PaError playback_start(Playback *p);
PaError playback_stop(Playback *p);
void playback_close(Playback *p);

#endif
