#ifndef GAT_FRAME_H
#define GAT_FRAME_H

/*
 * Timestamped audio frame metadata. One frame is one RNNoise unit of
 * DENOISER_FRAME_SIZE samples; the ring buffer, assembler and serializer
 * all operate on whole frames only.
 *
 * capture_time_ns uses the clock_mono_ns() monotonic domain and always
 * describes when the first input sample was captured at the microphone,
 * never when the frame was processed.
 *
 * The format is fixed at compile time (48 kHz mono int16), so frames do
 * not carry per-frame format fields: a format change would be a stream
 * restart with a discontinuity, never silent mid-stream mixing.
 */

#include <stdint.h>

#include "denoise.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    TIMESTAMP_NONE = 0, /* no usable timing information */
    TIMESTAMP_DEVICE,   /* hardware/endpoint capture time (native backend) */
    TIMESTAMP_ESTIMATED /* derived approximately, e.g. PortAudio timing */
} TimestampSource;

/*
 * Loss flags. FRAME_DISCONTINUITY is a summary bit: it is always set
 * together with the specific cause, never alone. Output-side underflow
 * is deliberately not a frame flag; it is playback statistics, since no
 * capture frame exists when it happens.
 */
enum {
    /* input was lost before this frame because the ring was full */
    FRAME_CAPTURE_OVERFLOW_BEFORE = 1u << 0,
    /* input was lost before this frame because the latency cap dropped it */
    FRAME_LATENCY_DROP_BEFORE = 1u << 1,
    /* the sample stream is not continuous with the previous frame */
    FRAME_DISCONTINUITY = 1u << 2
};

typedef struct {
    int64_t capture_time_ns;
    uint64_t sequence;
    uint32_t flags;
    TimestampSource timestamp_source;
} FrameInfo;

typedef struct {
    int16_t samples[DENOISER_FRAME_SIZE];
    FrameInfo info;
} Frame;

#ifdef __cplusplus
}
#endif

#endif
