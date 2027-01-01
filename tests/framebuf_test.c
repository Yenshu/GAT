#include "test_util.h"

#include <string.h>

#include "core/framebuf.h"

#define OUT_CAP 16

static void fill_ramp(int16_t *buf, size_t count, int start)
{
    size_t i;

    for (i = 0; i < count; i++)
        buf[i] = (int16_t)(start + (int)i);
}

static void test_exact_frame(void)
{
    FrameAssembler a;
    int16_t samples[480];
    Frame out[OUT_CAP];

    frame_assembler_init(&a);
    fill_ramp(samples, 480, 0);
    CHECK(frame_assembler_feed(&a, samples, 480, 1000000, 0, TIMESTAMP_DEVICE, out, OUT_CAP) == 1,
          "exact 480 samples must emit one frame");
    CHECK(out[0].info.sequence == 0, "first sequence must be 0");
    CHECK(out[0].info.capture_time_ns == 1000000,
          "first frame time must be the packet time");
    CHECK(out[0].samples[0] == 0 && out[0].samples[479] == 479,
          "sample data broken");
}

static void test_small_packets_accumulate(void)
{
    FrameAssembler a;
    int16_t samples[160];
    Frame out[OUT_CAP];
    int call;

    frame_assembler_init(&a);
    fill_ramp(samples, 160, 0);
    for (call = 0; call < 2; call++)
        CHECK(frame_assembler_feed(&a, samples, 160, 1000000 + call * 3333333,
                                   0, TIMESTAMP_DEVICE, out, OUT_CAP) == 0,
              "incomplete carry must not emit");
    CHECK(frame_assembler_feed(&a, samples, 160, 1000000 + 2 * 3333333, 0, TIMESTAMP_DEVICE, out,
                               OUT_CAP) == 1,
          "third 160-sample packet must complete the frame");
    CHECK(out[0].info.timestamp_source == TIMESTAMP_DEVICE,
          "carry-completed frame must inherit the packet timestamp source");
    CHECK(out[0].info.capture_time_ns == 1000000,
          "frame time must be the time of its FIRST sample, got %lld",
          (long long)out[0].info.capture_time_ns);
}

static void test_large_packet_multi_frame(void)
{
    FrameAssembler a;
    int16_t samples[1440];
    Frame out[OUT_CAP];
    size_t i;

    frame_assembler_init(&a);
    fill_ramp(samples, 1440, 0);
    CHECK(frame_assembler_feed(&a, samples, 1440, 5000000, 0, TIMESTAMP_DEVICE, out, OUT_CAP) == 3,
          "1440 samples must emit 3 frames");
    for (i = 0; i < 3; i++) {
        CHECK(out[i].info.sequence == i, "sequences must increment");
        CHECK(out[i].info.capture_time_ns == 5000000 + (int64_t)i * 10000000,
              "frame %zu time must step by exactly 10 ms", i);
    }
}

static void test_nonaligned_interpolation(void)
{
    FrameAssembler a;
    int16_t first[240];
    int16_t second[720];
    Frame out[OUT_CAP];

    frame_assembler_init(&a);
    fill_ramp(first, 240, 100);
    fill_ramp(second, 720, 340);

    CHECK(frame_assembler_feed(&a, first, 240, 2000000, 0, TIMESTAMP_DEVICE, out, OUT_CAP) == 0,
          "240 samples must not complete a frame");
    CHECK(frame_assembler_feed(&a, second, 720, 8000000, 0, TIMESTAMP_DEVICE, out, OUT_CAP) == 2,
          "720 samples after 240 must emit 2 frames");

    /* Frame 0: carry (first 240) + first 240 of second packet. Its first
     * sample is from the FIRST packet, so it keeps the first packet's time. */
    CHECK(out[0].info.capture_time_ns == 2000000,
          "carry-completed frame must keep the original time");
    CHECK(out[0].samples[0] == 100 && out[0].samples[240] == 340,
          "carry boundary samples broken");

    /* Frame 1: samples 240..719 of the second packet, starting at packet
     * offset 240: 8000000 + 240 * 1e9/48000 = 8000000 + 5000000 exactly. */
    CHECK(out[1].info.capture_time_ns == 13000000,
          "interpolated time wrong: expected 13000000 got %lld",
          (long long)out[1].info.capture_time_ns);
    CHECK(out[1].samples[0] == (int16_t)(340 + 240),
          "second frame must start at packet offset 240");
}

static void test_carry_time_across_packets(void)
{
    FrameAssembler a;
    int16_t samples[500];
    Frame out[OUT_CAP];

    frame_assembler_init(&a);
    fill_ramp(samples, 500, 0);

    /* 500 samples: one frame at T, carry of 20 starting at T+20 samples. */
    CHECK(frame_assembler_feed(&a, samples, 500, 0, 0, TIMESTAMP_DEVICE, out, OUT_CAP) == 1,
          "must emit 1");
    /* Complete with 460 new samples at a later packet time; the frame
     * belongs to the ORIGINAL 20 samples at offset 480+0... the carry
     * started at packet offset 480: 480/48000 s = 10 ms after 0. */
    CHECK(frame_assembler_feed(&a, samples, 460, 999999999, 0, TIMESTAMP_DEVICE, out, OUT_CAP) == 1,
          "must emit carry-completed frame");
    CHECK(out[0].info.capture_time_ns == 10000000,
          "carry frame must be timed 10 ms after the first packet start, got %lld",
          (long long)out[0].info.capture_time_ns);
}

static void test_capacity_drop_sequence_gap(void)
{
    FrameAssembler a;
    int16_t samples[480];
    Frame out[OUT_CAP];

    frame_assembler_init(&a);
    fill_ramp(samples, 480, 0);
    CHECK(frame_assembler_feed(&a, samples, 480, 0, 0, TIMESTAMP_DEVICE, out, 0) == 0,
          "zero capacity must drop");
    CHECK(frame_assembler_feed(&a, samples, 480, 10000000, 0, TIMESTAMP_DEVICE, out, OUT_CAP) == 1,
          "next feed must emit");
    CHECK(out[0].info.sequence == 1,
          "dropped frame must still consume sequence 0, got %llu",
          (unsigned long long)out[0].info.sequence);
}

static void test_zero_count(void)
{
    FrameAssembler a;
    Frame out[OUT_CAP];

    frame_assembler_init(&a);
    CHECK(frame_assembler_feed(&a, NULL, 0, 12345, 0, TIMESTAMP_DEVICE, out, OUT_CAP) == 0,
          "empty packet must emit nothing");
}

static void test_packet_flags_first_frame_only(void)
{
    FrameAssembler a;
    int16_t samples[960];
    Frame out[OUT_CAP];

    frame_assembler_init(&a);
    fill_ramp(samples, 960, 0);
    CHECK(frame_assembler_feed(&a, samples, 960, 0,
                               FRAME_CAPTURE_OVERFLOW_BEFORE | FRAME_DISCONTINUITY, TIMESTAMP_DEVICE, out, OUT_CAP) == 2,
          "must emit 2");
    CHECK(out[0].info.flags ==
              (FRAME_CAPTURE_OVERFLOW_BEFORE | FRAME_DISCONTINUITY),
          "first frame must carry the loss flags, got %#x", out[0].info.flags);
    CHECK(out[1].info.flags == 0, "second frame must be clean");
}

static void test_packet_flags_pending_across_calls(void)
{
    FrameAssembler a;
    int16_t small[240];
    Frame out[OUT_CAP];

    frame_assembler_init(&a);
    fill_ramp(small, 240, 0);
    /* Loss reported with a packet too small to complete a frame: the flags
     * must wait for the first frame that does complete. */
    CHECK(frame_assembler_feed(&a, small, 240, 0, FRAME_CAPTURE_OVERFLOW_BEFORE, TIMESTAMP_DEVICE, out, OUT_CAP) == 0,
          "no frame yet");
    CHECK(frame_assembler_feed(&a, small, 240, 5000000, 0, TIMESTAMP_DEVICE, out, OUT_CAP) == 1,
          "carry completes");
    CHECK(out[0].info.flags ==
              (FRAME_CAPTURE_OVERFLOW_BEFORE | FRAME_DISCONTINUITY),
          "pending flags must land on the first completed frame, summary bit "
          "included, got %#x",
          out[0].info.flags);
}

static void test_reset(void)
{
    FrameAssembler a;
    int16_t samples[240];
    int16_t full[480];
    Frame out[OUT_CAP];

    frame_assembler_init(&a);
    fill_ramp(samples, 240, 0);
    fill_ramp(full, 480, 0);
    frame_assembler_feed(&a, samples, 240, 0, 0, TIMESTAMP_DEVICE, out, OUT_CAP);
    frame_assembler_reset(&a);
    CHECK(a.carry_count == 0 && a.sequence == 0 && a.pending_flags == 0,
          "reset must clear carry, sequence and flags");
    /* After reset a full packet must produce sequence 0 again, proving the
     * stale 240-sample carry did not leak into the new epoch. */
    CHECK(frame_assembler_feed(&a, full, 480, 777, 0, TIMESTAMP_DEVICE, out, OUT_CAP) == 1,
          "must emit");
    CHECK(out[0].info.sequence == 0 && out[0].info.capture_time_ns == 777,
          "post-reset epoch broken");
}

/* ---------- serializer tests ---------- */

#include "core/denoise.h"

static void write_test_frame(FrameRing *ring, uint64_t sequence, int16_t fill)
{
    Frame frame;
    size_t i;

    memset(&frame, 0, sizeof(frame));
    for (i = 0; i < DENOISER_FRAME_SIZE; i++)
        frame.samples[i] = (int16_t)(fill + (int)i);
    frame.info.sequence = sequence;
    frame.info.capture_time_ns = (int64_t)sequence * 10000000;
    frame_ring_write(ring, &frame);
}

static void test_serializer_exact_frame(void)
{
    FrameRing ring;
    FrameSerializer s;
    Denoiser *d = denoiser_create();
    int16_t out[480];

    frame_ring_init(&ring, 8);
    frame_serializer_init(&s, d, 10);
    write_test_frame(&ring, 0, 0);
    frame_serializer_read(&s, &ring, out, 480);
    CHECK(denoiser_frames_processed(d) == 1,
          "denoiser must run exactly once per frame, ran %lu",
          denoiser_frames_processed(d));
    CHECK(s.underflow_samples == 0, "no underflow expected");
    CHECK(frame_serializer_current_info(&s) == NULL,
          "fully drained frame must clear current info");
    frame_ring_free(&ring);
    denoiser_destroy(d);
}

static void test_serializer_chunking_consistency(void)
{
    FrameRing ring_a, ring_b;
    FrameSerializer big, small;
    Denoiser *d_big = denoiser_create();
    Denoiser *d_small = denoiser_create();
    int16_t out_big[960];
    int16_t out_small[960];
    int identical = 1;
    size_t pos = 0;
    uint64_t f;
    size_t i;

    frame_ring_init(&ring_a, 8);
    frame_ring_init(&ring_b, 8);
    frame_serializer_init(&big, d_big, 10);
    frame_serializer_init(&small, d_small, 10);
    for (f = 0; f < 2; f++) {
        write_test_frame(&ring_a, f, (int16_t)(f * 100));
        write_test_frame(&ring_b, f, (int16_t)(f * 100));
    }

    frame_serializer_read(&big, &ring_a, out_big, 960);
    while (pos < 960) {
        size_t take = pos + 37 <= 960 ? 37 : 960 - pos;

        frame_serializer_read(&small, &ring_b, out_small + pos, take);
        pos += take;
    }
    for (i = 0; i < 960; i++)
        if (out_big[i] != out_small[i])
            identical = 0;
    CHECK(identical, "chunked reads must produce identical bytes to one read");
    CHECK(denoiser_frames_processed(d_small) == 2,
          "chunked reads must not multiply denoise runs: %lu",
          denoiser_frames_processed(d_small));
    frame_ring_free(&ring_a);
    frame_ring_free(&ring_b);
    denoiser_destroy(d_big);
    denoiser_destroy(d_small);
}

static void test_serializer_underflow(void)
{
    FrameRing ring;
    FrameSerializer s;
    Denoiser *d = denoiser_create();
    int16_t out[480];
    size_t i;
    int silent = 1;

    frame_ring_init(&ring, 8);
    frame_serializer_init(&s, d, 10);
    frame_serializer_read(&s, &ring, out, 480);
    for (i = 0; i < 480; i++)
        if (out[i] != 0)
            silent = 0;
    CHECK(silent, "underflow must output silence");
    CHECK(s.underflow_samples == 480, "underflow count wrong: %llu",
          (unsigned long long)s.underflow_samples);
    CHECK(frame_serializer_current_info(&s) == NULL,
          "no timestamps may be fabricated during underflow");
    CHECK(denoiser_frames_processed(d) == 0,
          "no denoising without frames");
    frame_ring_free(&ring);
    denoiser_destroy(d);
}

static void test_serializer_partial_underflow(void)
{
    FrameRing ring;
    FrameSerializer s;
    Denoiser *d = denoiser_create();
    int16_t out[720];
    size_t i;
    int tail_silent = 1;

    frame_ring_init(&ring, 8);
    frame_serializer_init(&s, d, 10);
    write_test_frame(&ring, 0, 0);
    frame_serializer_read(&s, &ring, out, 720);
    for (i = 480; i < 720; i++)
        if (out[i] != 0)
            tail_silent = 0;
    CHECK(tail_silent, "samples beyond the frame must be silence");
    CHECK(s.underflow_samples == 240, "partial underflow wrong: %llu",
          (unsigned long long)s.underflow_samples);
    frame_ring_free(&ring);
    denoiser_destroy(d);
}

static void test_serializer_latency_cap(void)
{
    FrameRing ring;
    FrameSerializer s;
    Denoiser *d = denoiser_create();
    int16_t out[480];
    const FrameInfo *info;
    uint64_t f;

    frame_ring_init(&ring, 8);
    frame_serializer_init(&s, d, 2);
    for (f = 0; f < 6; f++)
        write_test_frame(&ring, f, 0);
    frame_serializer_read(&s, &ring, out, 1);
    CHECK(s.latency_dropped_frames == 4,
          "backlog of 6 capped to 2 must drop 4: got %llu",
          (unsigned long long)s.latency_dropped_frames);
    info = frame_serializer_current_info(&s);
    CHECK(info != NULL, "a frame must be playing");
    if (info) {
        CHECK((info->flags & FRAME_LATENCY_DROP_BEFORE) != 0,
              "surviving frame must carry the latency-drop flag");
        CHECK((info->flags & FRAME_DISCONTINUITY) != 0,
              "surviving frame must carry the discontinuity summary");
        CHECK(info->sequence == 4,
              "the four oldest must be dropped, first survivor is 4, got %llu",
              (unsigned long long)info->sequence);
    }
    frame_ring_free(&ring);
    denoiser_destroy(d);
}

static void test_serializer_zero_count(void)
{
    FrameRing ring;
    FrameSerializer s;
    Denoiser *d = denoiser_create();

    frame_ring_init(&ring, 8);
    frame_serializer_init(&s, d, 10);
    frame_serializer_read(&s, &ring, NULL, 0);
    CHECK(s.underflow_samples == 0 && denoiser_frames_processed(d) == 0,
          "zero-length read must be a no-op");
    frame_ring_free(&ring);
    denoiser_destroy(d);
}

int main(void)
{
    test_exact_frame();
    test_small_packets_accumulate();
    test_large_packet_multi_frame();
    test_nonaligned_interpolation();
    test_carry_time_across_packets();
    test_capacity_drop_sequence_gap();
    test_zero_count();
    test_packet_flags_first_frame_only();
    test_packet_flags_pending_across_calls();
    test_reset();
    test_serializer_exact_frame();
    test_serializer_chunking_consistency();
    test_serializer_underflow();
    test_serializer_partial_underflow();
    test_serializer_latency_cap();
    test_serializer_zero_count();
    TEST_SUMMARY("framebuf");
    printf("framebuf tests passed\n");
    return 0;
}
