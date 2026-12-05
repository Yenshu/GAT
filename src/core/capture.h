#ifndef GAT_CAPTURE_H
#define GAT_CAPTURE_H

#include <stdatomic.h>

#include <portaudio.h>

#include "ringbuf.h"

typedef struct {
    PaStream *stream;
    RingBuf *ring;
    atomic_ulong overflows; /* samples dropped because the ring was full */
} Capture;

/* Opens a 48 kHz mono int16 input stream on `device` that feeds `ring`. */
PaError capture_open(Capture *c, PaDeviceIndex device, RingBuf *ring);
PaError capture_start(Capture *c);
PaError capture_stop(Capture *c);
void capture_close(Capture *c);

#endif
