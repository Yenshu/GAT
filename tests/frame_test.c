#include "test_util.h"

#include <string.h>

#include "core/frame.h"

static void test_flags_distinct(void)
{
    unsigned all =
        FRAME_CAPTURE_OVERFLOW_BEFORE | FRAME_LATENCY_DROP_BEFORE | FRAME_DISCONTINUITY;

    CHECK((FRAME_CAPTURE_OVERFLOW_BEFORE & FRAME_LATENCY_DROP_BEFORE) == 0,
          "overflow and latency-drop flags overlap");
    CHECK((FRAME_CAPTURE_OVERFLOW_BEFORE & FRAME_DISCONTINUITY) == 0,
          "overflow and discontinuity flags overlap");
    CHECK(all == 0x7, "flags must occupy the low 3 bits, got %#x", all);
}

static void test_timestamp_sources_distinct(void)
{
    CHECK(TIMESTAMP_NONE != TIMESTAMP_DEVICE &&
              TIMESTAMP_DEVICE != TIMESTAMP_ESTIMATED &&
              TIMESTAMP_NONE != TIMESTAMP_ESTIMATED,
          "timestamp sources must be distinct");
    CHECK(TIMESTAMP_NONE == 0, "TIMESTAMP_NONE must be zero");
}

static void test_frame_layout(void)
{
    Frame frame;

    memset(&frame, 0, sizeof(frame));
    CHECK(sizeof(frame.samples) == DENOISER_FRAME_SIZE * sizeof(int16_t),
          "frame sample storage must match the RNNoise frame size");
    frame.info.timestamp_source = TIMESTAMP_ESTIMATED;
    frame.info.capture_time_ns = 1000000;
    frame.info.sequence = 7;
    frame.info.flags = FRAME_CAPTURE_OVERFLOW_BEFORE | FRAME_DISCONTINUITY;
    CHECK(frame.info.sequence == 7, "sequence roundtrip failed");
    CHECK(frame.info.capture_time_ns == 1000000, "capture_time roundtrip failed");
    CHECK((frame.info.flags & FRAME_CAPTURE_OVERFLOW_BEFORE) != 0,
          "flags roundtrip failed");
}

int main(void)
{
    test_flags_distinct();
    test_timestamp_sources_distinct();
    test_frame_layout();
    TEST_SUMMARY("frame");
    printf("frame tests passed\n");
    return 0;
}
