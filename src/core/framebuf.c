#include "framebuf.h"

#include <string.h>

/* Integer interpolation: offset samples at 48 kHz in nanoseconds. Offsets
 * are always small (within one packet), so the multiplication cannot
 * overflow in practice; use 64-bit math throughout. */
static int64_t samples_to_ns(uint64_t offset)
{
    return (int64_t)(offset * UINT64_C(1000000000) / DENOISER_SAMPLE_RATE);
}

void frame_assembler_init(FrameAssembler *a)
{
    memset(a, 0, sizeof(*a));
}

void frame_assembler_reset(FrameAssembler *a)
{
    frame_assembler_init(a);
}

/*
 * Completes one frame: stores it when there is room, drops it otherwise.
 * The sequence advances either way, so loss is visible as gaps.
 * Returns 1 when the frame was stored.
 */
static int complete_frame(FrameAssembler *a, Frame *out, size_t out_capacity,
                          size_t emitted, const int16_t *samples, int64_t time_ns,
                          TimestampSource time_source)
{
    uint64_t sequence = a->sequence++;
    uint32_t flags = a->pending_flags;

    a->pending_flags = 0;
    /* FRAME_DISCONTINUITY is a summary bit: never let a cause go out
     * without it, whoever the caller is. */
    if (flags & (FRAME_CAPTURE_OVERFLOW_BEFORE | FRAME_LATENCY_DROP_BEFORE))
        flags |= FRAME_DISCONTINUITY;
    if (emitted >= out_capacity)
        return 0;
    memcpy(out[emitted].samples, samples, DENOISER_FRAME_SIZE * sizeof(int16_t));
    out[emitted].info.capture_time_ns = time_ns;
    out[emitted].info.sequence = sequence;
    out[emitted].info.flags = flags;
    out[emitted].info.timestamp_source = time_source;
    return 1;
}

size_t frame_assembler_feed(FrameAssembler *a, const int16_t *samples, size_t count,
                            int64_t packet_time_ns, uint32_t packet_flags,
                            TimestampSource packet_time_source, Frame *out,
                            size_t out_capacity)
{
    size_t emitted = 0;
    size_t pos = 0;

    a->pending_flags |= packet_flags;
    if (count == 0)
        return 0;

    /* Top up the carry first: samples captured earlier must leave before
     * anything in this packet. */
    if (a->carry_count > 0) {
        size_t need = DENOISER_FRAME_SIZE - a->carry_count;
        size_t take = need < count ? need : count;

        memcpy(a->carry + a->carry_count, samples, take * sizeof(int16_t));
        a->carry_count += take;
        pos += take;
        if (a->carry_count == DENOISER_FRAME_SIZE) {
            emitted += complete_frame(a, out, out_capacity, emitted, a->carry,
                                      a->carry_time_ns, a->carry_time_source);
            a->carry_count = 0;
        }
    }

    while (pos + DENOISER_FRAME_SIZE <= count) {
        emitted += complete_frame(a, out, out_capacity, emitted, samples + pos,
                                  packet_time_ns + samples_to_ns(pos), packet_time_source);
        pos += DENOISER_FRAME_SIZE;
    }

    /* Whatever remains starts the next frame. */
    if (pos < count) {
        size_t leftover = count - pos;

        memcpy(a->carry, samples + pos, leftover * sizeof(int16_t));
        a->carry_count = leftover;
        a->carry_time_ns = packet_time_ns + samples_to_ns(pos);
        a->carry_time_source = packet_time_source;
    }

    return emitted;
}

void frame_serializer_init(FrameSerializer *s, Denoiser *denoiser,
                           size_t max_buffered_frames)
{
    memset(s, 0, sizeof(*s));
    s->denoiser = denoiser;
    s->max_buffered_frames = max_buffered_frames;
}

/* Pops the next frame into current, applying latency-drop flags and the
 * denoiser. Returns 1 when a frame was popped. */
static int pop_frame(FrameSerializer *s, FrameRing *ring)
{
    if (frame_ring_read(ring, &s->current) == 0)
        return 0;
    if (s->latency_drop_pending) {
        s->current.info.flags |= FRAME_LATENCY_DROP_BEFORE | FRAME_DISCONTINUITY;
        s->latency_drop_pending = 0;
    }
    denoiser_process(s->denoiser, s->current.samples, s->current.samples);
    s->position = 0;
    s->has_frame = 1;
    return 1;
}

void frame_serializer_read(FrameSerializer *s, FrameRing *ring, int16_t *out,
                           size_t count)
{
    size_t written = 0;
    size_t avail;

    /* Latency cap, once per output packet: drop the oldest whole frames
     * rather than letting queued audio grow stale. Best effort: buffered
     * audio counts the ring plus the undrained remainder of the current
     * frame, and whole-frame skipping can undershoot by up to one frame. */
    avail = frame_ring_available(ring) + (s->has_frame ? 1u : 0u);
    if (avail > s->max_buffered_frames) {
        size_t excess = avail - s->max_buffered_frames;
        size_t dropped = frame_ring_skip(ring, excess);

        if (dropped > 0) {
            s->latency_dropped_frames += dropped;
            s->latency_drop_pending = 1;
        }
    }

    s->first_sample_valid = 0;
    while (written < count) {
        size_t take;

        if (!s->has_frame && !pop_frame(s, ring))
            break;
        take = DENOISER_FRAME_SIZE - s->position;
        if (take > count - written)
            take = count - written;
        if (written == 0 && s->current.info.timestamp_source != TIMESTAMP_NONE) {
            /* The first served sample: the only place that knows exactly
             * which frame survived the latency cap and at what position. */
            s->first_sample_capture_ns =
                s->current.info.capture_time_ns +
                (int64_t)((uint64_t)s->position * UINT64_C(1000000000) / DENOISER_SAMPLE_RATE);
            s->first_sample_valid = 1;
        }
        memcpy(out + written, s->current.samples + s->position,
               take * sizeof(int16_t));
        s->position += take;
        written += take;
        if (s->position == DENOISER_FRAME_SIZE)
            s->has_frame = 0;
    }

    if (written < count) {
        memset(out + written, 0, (count - written) * sizeof(int16_t));
        s->underflow_samples += count - written;
    }
}

const FrameInfo *frame_serializer_current_info(const FrameSerializer *s)
{
    return s->has_frame ? &s->current.info : NULL;
}
