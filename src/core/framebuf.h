#ifndef GAT_FRAMEBUF_H
#define GAT_FRAMEBUF_H

/*
 * Input frame assembler and output frame serializer.
 *
 * Audio backends deliver and request variable-size packets, but the
 * pipeline operates on whole 480-sample frames. The assembler converts
 * capture packets into timestamped frames; the serializer (added with the
 * playback integration) serves output requests from whole frames.
 */

#include <stddef.h>
#include <stdint.h>

#include "denoise.h"
#include "frame.h"
#include "frame_ring.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Samples-to-frames transformation with a small carry state. Timestamps
 * are always computed relative to the start of the packet currently
 * being fed, so timing never accumulates drift across packets: each
 * packet re-anchors on its own timestamp. The assembler does not judge
 * timestamp quality; non-monotonic or missing backend times are a
 * caller policy concern.
 */
typedef struct {
    int16_t carry[DENOISER_FRAME_SIZE];
    size_t carry_count;
    int64_t carry_time_ns; /* capture time of the first carried sample */
    uint64_t sequence;
    uint32_t pending_flags;
    TimestampSource carry_time_source;
} FrameAssembler;

void frame_assembler_init(FrameAssembler *a);

/* Discards partial carry and restarts the sequence. Use on stream
 * restart or device change so samples never leak across epochs. */
void frame_assembler_reset(FrameAssembler *a);

/*
 * Feeds one capture packet whose first sample was captured at
 * packet_time_ns (clock_mono_ns domain). Emits whole frames into out;
 * the caller should size out for count / DENOISER_FRAME_SIZE + 1 frames.
 * Frames completed beyond out_capacity are dropped, but the sequence
 * still advances, so the loss stays visible as gaps. Returns the number
 * of frames stored in out.
 *
 * Each emitted frame's capture_time_ns is the interpolated time of its
 * first sample. The sequence increments per completed frame, whether or
 * not the caller succeeds in storing it, so ring loss is detectable as
 * sequence gaps.
 */
/*
 * packet_flags are FRAME_* loss bits describing capture loss that
 * happened BEFORE this packet (e.g. backend-reported input overflow).
 * They are stamped on the first frame completed in or after this call,
 * so the caller does not need to know packet/frame alignment.
 */
size_t frame_assembler_feed(FrameAssembler *a, const int16_t *samples, size_t count,
                            int64_t packet_time_ns, uint32_t packet_flags,
                            TimestampSource packet_time_source, Frame *out,
                            size_t out_capacity);

/*
 * Output side: serves variable-size playback requests from whole frames
 * popped out of the frame ring. Each frame is denoised exactly once, when
 * popped, independent of the output packet sizes — unlike reading raw
 * samples, where the denoiser could only run when the request size
 * happened to match the frame size.
 */
typedef struct {
    Frame current;    /* frame being drained */
    size_t position;  /* samples already consumed from current */
    int has_frame;
    Denoiser *denoiser;
    size_t max_buffered_frames; /* latency cap, in whole frames */
    uint64_t latency_dropped_frames; /* total frames dropped by the cap */
    uint64_t underflow_samples;      /* total silence samples inserted */
    int latency_drop_pending;        /* surviving frame not yet flagged */
    /* Capture time of the first sample served by the latest read, after
     * latency-cap drops; valid only when first_sample_valid is set. */
    int64_t first_sample_capture_ns;
    int first_sample_valid;
} FrameSerializer;

/* max_buffered_frames caps the ring backlog; a good default is 10
 * (100 ms at 10 ms per frame). The denoiser is not owned. */
void frame_serializer_init(FrameSerializer *s, Denoiser *denoiser,
                           size_t max_buffered_frames);

/*
 * Fills out with exactly count samples: denoised frames while the ring
 * has them, silence on underflow. Before serving, the backlog is capped
 * by skipping the oldest whole frames; the next surviving frame is then
 * flagged FRAME_LATENCY_DROP_BEFORE | FRAME_DISCONTINUITY.
 */
void frame_serializer_read(FrameSerializer *s, FrameRing *ring, int16_t *out,
                           size_t count);

/*
 * Metadata of the frame currently being drained, or NULL while playing
 * silence. Never fabricated for underflow: when there is no frame, there
 * is no timestamp.
 */
const FrameInfo *frame_serializer_current_info(const FrameSerializer *s);

#ifdef __cplusplus
}
#endif

#endif
