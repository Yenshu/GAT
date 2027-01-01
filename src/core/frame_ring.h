#ifndef GAT_FRAME_RING_H
#define GAT_FRAME_RING_H

#include <stdatomic.h>
#include <stddef.h>

#include "frame.h"

/*
 * Lock-free single-producer/single-consumer ring buffer of whole
 * timestamped frames. Exactly one thread may call frame_ring_write() and
 * exactly one (other) thread may call frame_ring_read()/frame_ring_skip();
 * both may call frame_ring_available().
 *
 * Frames are the atomic unit: a write either copies the whole frame or
 * drops it entirely, so a partial frame can never be observed.
 */
typedef struct {
    Frame *slots;
    size_t capacity; /* power of two */
    size_t mask;
    atomic_size_t head; /* total frames written; producer-owned */
    atomic_size_t tail; /* total frames read; consumer-owned */
} FrameRing;

/* Allocates room for at least min_capacity frames. Returns 0 on success. */
int frame_ring_init(FrameRing *fr, size_t min_capacity);
void frame_ring_free(FrameRing *fr);

/* Frames written but not yet consumed. */
size_t frame_ring_available(const FrameRing *fr);

/*
 * Producer side. Returns 1 when the frame was written, 0 when the ring
 * was full and the incoming frame was dropped (capture overflow).
 */
int frame_ring_write(FrameRing *fr, const Frame *frame);

/* Consumer side. Returns 1 when a frame was read, 0 when empty. */
int frame_ring_read(FrameRing *fr, Frame *out);

/*
 * Consumer side. Drops up to count oldest frames without copying them
 * (latency-cap enforcement). Returns the number of frames dropped.
 */
size_t frame_ring_skip(FrameRing *fr, size_t count);

#endif
