#ifndef GAT_CAPTURE_H
#define GAT_CAPTURE_H

#include <stdint.h>
#include <stdatomic.h>

#include <portaudio.h>

#include "frame_ring.h"
#include "framebuf.h"

/* Room for one callback packet of ~320 ms; larger packets drop whole frames
 * (counted, sequence-gapped) rather than allocating in the callback. */
#define CAPTURE_MAX_PACKET_FRAMES 32

typedef struct {
    PaStream *stream;
    FrameRing *ring;
    FrameAssembler assembler;
    Frame out_frames[CAPTURE_MAX_PACKET_FRAMES];
    atomic_ulong overflows; /* samples dropped because the ring was full */
} Capture;

/* Opens a 48 kHz mono int16 input stream on `device` that feeds `ring`. */
PaError capture_open(Capture *c, PaDeviceIndex device, FrameRing *ring);
/* Estimated capture time conversion. Exposed for tests. */
int64_t capture_time_ns(const PaStreamCallbackTimeInfo *time_info);
PaError capture_start(Capture *c);
PaError capture_stop(Capture *c);
void capture_close(Capture *c);

#endif
