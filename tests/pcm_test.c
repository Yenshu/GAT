/*
 * Deterministic PCM tests for the fixed-frame denoiser and the playback
 * callback body. Run with ctest; exits non-zero on the first failure.
 */
#include "pcm_test.h"

#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/playback.h"
#include "rnnoise.h"

int16_t g_in[TOTAL];
int16_t g_ref[TOTAL];
int16_t g_out[TOTAL];
int g_failures;

/* Noise plus voiced bursts with a varying pitch, so RNNoise sees speech-like input. */
static void make_input(void)
{
    unsigned long seed = 12345;
    size_t i;

    for (i = 0; i < TOTAL; i++) {
        double t = (double)i / DENOISER_SAMPLE_RATE;
        double env = fmod(t, 0.8) < 0.45 ? sin(3.14159265 * fmod(t, 0.8) / 0.45) : 0.0;
        double f0 = 140.0 + 40.0 * sin(2.0 * 3.14159265 * 1.3 * t);
        double v = 0.0;
        int h;

        for (h = 1; h <= 8; h++)
            v += sin(2.0 * 3.14159265 * f0 * h * t) / h;
        seed = seed * 1103515245UL + 12345UL;
        v = 4000.0 * env * v + 1500.0 * ((double)((seed >> 16) & 0x7fff) / 16384.0 - 1.0);
        g_in[i] = (int16_t)(v > 32767.0 ? 32767 : v < -32768.0 ? -32768 : v);
    }
}

static int16_t to_s16(float x)
{
    if (x > 32767.0f)
        return 32767;
    if (x < -32768.0f)
        return -32768;
    return (int16_t)lrintf(x);
}

/* RNNoise over the same input; each frame's output is emitted at once. */
static void make_reference(void)
{
    DenoiseState *st = rnnoise_create(NULL);
    float in[FRAME], out[FRAME];
    size_t n, i;

    for (n = 0; n < NFRAMES; n++) {
        for (i = 0; i < FRAME; i++)
            in[i] = (float)g_in[n * FRAME + i];
        rnnoise_process_frame(st, out, in);
        for (i = 0; i < FRAME; i++)
            g_ref[n * FRAME + i] = to_s16(out[i]);
    }
    rnnoise_destroy(st);
}

void run_frames(Denoiser *d, size_t start, size_t end)
{
    size_t i;

    for (i = start; i < end; i += FRAME) {
        memcpy(g_out + i, g_in + i, FRAME * sizeof(int16_t));
        denoiser_process(d, g_out + i, g_out + i);
    }
}

size_t first_diff(const int16_t *a, const int16_t *b, size_t n)
{
    size_t i;

    for (i = 0; i < n; i++)
        if (a[i] != b[i])
            return i;
    return n;
}

static void test_output_matches_reference(void)
{
    Denoiser *d = denoiser_create();
    size_t i;

    CHECK(d, "denoiser_create");
    run_frames(d, 0, TOTAL);
    i = first_diff(g_out, g_ref, TOTAL);
    CHECK(i == TOTAL, "sample %lu differs (%d vs %d)", (unsigned long)i, g_out[i], g_ref[i]);
    CHECK(denoiser_frames_processed(d) == NFRAMES, "%lu frames processed",
          denoiser_frames_processed(d));
    denoiser_destroy(d);
    printf("ok   denoiser output matches the immediate RNNoise reference frame for frame\n");
}

/*
 * Output frame n is the denoised input frame n itself, from the very first
 * call on: unlike the removed buffered mode there is no extra frame of
 * silence up front. RNNoise's own windowed memory makes its first output
 * frames silent, so the test finds the first nonzero reference frame and
 * checks it lands in the same position — a delayed denoiser would emit it
 * one frame later.
 */
static void test_first_frame_immediate(void)
{
    Denoiser *d = denoiser_create();
    size_t i, n, first_nz = NFRAMES;

    for (n = 0; n < NFRAMES && first_nz == NFRAMES; n++)
        for (i = 0; i < FRAME; i++)
            if (g_ref[n * FRAME + i] != 0) {
                first_nz = n;
                break;
            }
    CHECK(first_nz < 10, "no nonzero reference frame in the first 10; immediacy untestable");

    CHECK(d, "denoiser_create");
    run_frames(d, 0, (first_nz + 1) * FRAME);
    i = first_diff(g_out, g_ref, (first_nz + 1) * FRAME);
    CHECK(i == (first_nz + 1) * FRAME, "sample %lu differs (%d vs %d)", (unsigned long)i,
          g_out[i], g_ref[i]);
    denoiser_destroy(d);
    printf("ok   the output is immediate from the first frame on\n");
}

/* Aliased in/out (the playback callback's use) and separate buffers must agree. */
static void test_in_place(void)
{
    Denoiser *a = denoiser_create(), *b = denoiser_create();
    int16_t in[FRAME], aliased[FRAME], separate[FRAME];
    size_t n, i;

    CHECK(a && b, "denoiser_create");
    for (n = 0; n < 20; n++) {
        memcpy(in, g_in + n * FRAME, sizeof(in));
        memcpy(aliased, in, sizeof(aliased));
        denoiser_process(a, aliased, aliased);
        denoiser_process(b, in, separate);
        for (i = 0; i < FRAME; i++)
            CHECK(aliased[i] == separate[i],
                  "frame %lu sample %lu: in-place %d, separate buffers %d", (unsigned long)n,
                  (unsigned long)i, aliased[i], separate[i]);
    }
    denoiser_destroy(a);
    denoiser_destroy(b);
    printf("ok   in-place and separate-buffer processing agree\n");
}

/*
 * Feeds input through the assembler exactly like the capture callback does,
 * then drives playback_fill() once per chunk.
 */
static void feed_capture(FrameAssembler *a, FrameRing *ring, const int16_t *samples,
                         size_t count)
{
    Frame out_frames[8];
    size_t emitted;
    size_t i;

    emitted = frame_assembler_feed(a, samples, count, 0, 0, TIMESTAMP_ESTIMATED, out_frames, 8);
    for (i = 0; i < emitted; i++)
        frame_ring_write(ring, &out_frames[i]);
}

/*
 * The end-to-end regression oracle: continuous input must produce the same
 * denoised output as before the frame pipeline existed. Every callback
 * writes exactly one frame of input and plays one frame back, so output
 * frame n must equal reference frame n bit for bit.
 */
static void test_playback_continuous(void)
{
    FrameRing ring;
    FrameAssembler a;
    Playback p;
    size_t frame;

    CHECK(frame_ring_init(&ring, 100) == 0, "ring setup");
    frame_assembler_init(&a);
    memset(&p, 0, sizeof(p));
    p.ring = &ring;
    p.denoiser = denoiser_create();
    frame_serializer_init(&p.serializer, p.denoiser, 10);
    atomic_init(&p.underflows, 0UL);
    atomic_init(&p.dropped, 0UL);
    CHECK(p.denoiser, "denoiser_create");

    for (frame = 0; frame < 50; frame++) {
        int16_t out[FRAME];

        feed_capture(&a, &ring, g_in + frame * FRAME, FRAME);
        playback_fill(&p, out, FRAME, 0);
        CHECK(memcmp(out, g_ref + frame * FRAME, sizeof(out)) == 0,
              "continuous frame %lu differs from the RNNoise reference",
              (unsigned long)frame);
    }
    CHECK(atomic_load_explicit(&p.underflows, memory_order_relaxed) == 0,
          "continuous stream must not underflow");
    CHECK(denoiser_frames_processed(p.denoiser) == 50, "%lu frames processed",
          denoiser_frames_processed(p.denoiser));
    denoiser_destroy(p.denoiser);
    frame_ring_free(&ring);
    printf("ok   continuous playback matches the RNNoise reference through the frame pipeline\n");
}

/*
 * Underflow semantics of the new pipeline: incomplete input is carried, not
 * lost, and missing output is pure silence - never denoised partial frames.
 */
static void test_playback_underflow(void)
{
    FrameRing ring;
    FrameAssembler a;
    Playback p;
    int16_t out[FRAME];
    size_t i;
    int silent;

    CHECK(frame_ring_init(&ring, 100) == 0, "ring setup");
    frame_assembler_init(&a);
    memset(&p, 0, sizeof(p));
    p.ring = &ring;
    p.denoiser = denoiser_create();
    frame_serializer_init(&p.serializer, p.denoiser, 10);
    atomic_init(&p.underflows, 0UL);
    atomic_init(&p.dropped, 0UL);
    CHECK(p.denoiser, "denoiser_create");

    /* 200 samples complete no frame: the output is pure silence. */
    feed_capture(&a, &ring, g_in, 200);
    playback_fill(&p, out, FRAME, 0);
    silent = 1;
    for (i = 0; i < FRAME; i++)
        if (out[i] != 0)
            silent = 0;
    CHECK(silent, "incomplete input must produce pure silence");
    CHECK(atomic_load_explicit(&p.underflows, memory_order_relaxed) == FRAME,
          "underflow count wrong");
    CHECK(denoiser_frames_processed(p.denoiser) == 0,
          "silence must not consume denoiser frames");

    /* 280 more samples complete the frame: the carried 200 are not lost,
     * and the output is exactly the reference frame over the continuous
     * stream. */
    feed_capture(&a, &ring, g_in + 200, 280);
    playback_fill(&p, out, FRAME, 0);
    CHECK(memcmp(out, g_ref, sizeof(out)) == 0,
          "carry-completed frame differs from the reference");
    CHECK(denoiser_frames_processed(p.denoiser) == 1, "frame not processed once");

    denoiser_destroy(p.denoiser);
    frame_ring_free(&ring);
    printf("ok   playback zero-fills underflows and carries partial input without loss\n");
}

/*
 * A frame that fades from the old selection `from` into the new one `to`:
 * the first DENOISER_CROSSFADE samples sit between both sources, the rest of
 * the frame is exactly `to`.
 */
static void check_fade(const int16_t *out, const int16_t *from, const int16_t *to,
                       unsigned long base)
{
    size_t i;

    for (i = 0; i < DENOISER_CROSSFADE; i++) {
        int v = out[i];
        int lo = from[i] < to[i] ? from[i] : to[i];
        int hi = from[i] < to[i] ? to[i] : from[i];

        CHECK(v >= lo - 1 && v <= hi + 1,
              "call %lu: fade sample %lu = %d outside [%d, %d]", base, (unsigned long)i, v,
              lo, hi);
    }
    for (i = DENOISER_CROSSFADE; i < FRAME; i++)
        CHECK(out[i] == to[i], "call %lu: post-fade sample %lu = %d, expected %d", base,
              (unsigned long)i, out[i], to[i]);
}

/*
 * Toggled off at frame 60 and back on at frame 100. While bypassed the
 * output is the raw input frame itself; RNNoise keeps running, so
 * re-enabling resumes the reference output exactly.
 */
static void test_bypass(void)
{
    const size_t split = 60 * FRAME, off = 100 * FRAME, end = 140 * FRAME;
    Denoiser *d = denoiser_create();
    size_t i;

    CHECK(d, "denoiser_create");
    CHECK(denoiser_enabled(d), "filter does not start enabled");

    run_frames(d, 0, split);
    i = first_diff(g_out, g_ref, split);
    CHECK(i == split, "enabled sample %lu differs", (unsigned long)i);

    denoiser_set_enabled(d, 0);
    run_frames(d, split, off);
    /* First bypassed frame: fade denoised frame 60 -> raw frame 60. */
    check_fade(g_out + split, g_ref + split, g_in + split, 60);
    /* Afterwards the output is the raw input itself. */
    i = first_diff(g_out + split + FRAME, g_in + split + FRAME, off - split - FRAME);
    CHECK(i == off - split - FRAME, "bypassed sample %lu differs",
          (unsigned long)(split + FRAME + i));
    CHECK(!denoiser_enabled(d), "filter stayed enabled");

    denoiser_set_enabled(d, 1);
    run_frames(d, off, end);
    /* Re-enabled frame: fade raw frame 100 -> denoised frame 100. */
    check_fade(g_out + off, g_in + off, g_ref + off, 100);
    i = first_diff(g_out + off + FRAME, g_ref + off + FRAME, end - off - FRAME);
    CHECK(i == end - off - FRAME, "re-enabled sample %lu differs",
          (unsigned long)(off + FRAME + i));
    CHECK(denoiser_enabled(d), "filter did not turn back on");
    CHECK(denoiser_frames_processed(d) == end / FRAME, "bypassed frames skipped RNNoise");
    denoiser_destroy(d);
    printf("ok   bypass passes the raw input through, crossfades and keeps RNNoise warm\n");
}

/*
 * Synthetic latency recording: measurement happens exactly where the
 * serializer serves the first sample, so it must be correct across frame
 * boundaries, mid-frame positions, silence - and crucially across
 * latency-cap drops, where the measured frame must be the surviving one,
 * not the dropped head.
 */
static void test_latency_recording(void)
{
    FrameRing ring;
    Playback p;
    Frame f;
    int64_t pres = 1000000000; /* arbitrary presentation time, 1 s */
    int16_t out[FRAME];
    int i;

    CHECK(frame_ring_init(&ring, 16) == 0, "ring setup");
    memset(&p, 0, sizeof(p));
    p.ring = &ring;
    p.denoiser = denoiser_create();
    frame_serializer_init(&p.serializer, p.denoiser, 10);
    atomic_init(&p.underflows, 0UL);
    atomic_init(&p.dropped, 0UL);
    atomic_init(&p.latency_last_ns, 0);
    atomic_init(&p.latency_min_ns, LLONG_MAX);
    atomic_init(&p.latency_max_ns, LLONG_MIN);
    atomic_init(&p.latency_count, 0UL);
    CHECK(p.denoiser, "denoiser_create");

    memset(&f, 0, sizeof(f));
    f.info.capture_time_ns = 900000000; /* captured 100 ms before presentation */
    f.info.timestamp_source = TIMESTAMP_ESTIMATED;

    /* Silence: nothing to measure even with a presentation time. */
    playback_fill(&p, out, FRAME, pres);
    CHECK(atomic_load(&p.latency_count) == 0, "silence must not be measured");

    /* Frame boundary, the exact-480 case: must be measured. */
    CHECK(frame_ring_write(&ring, &f) == 1, "write");
    playback_fill(&p, out, FRAME, pres);
    CHECK(atomic_load(&p.latency_count) == 1,
          "frame boundary must be measured (exact-480 case)");
    CHECK(atomic_load(&p.latency_last_ns) == 100000000,
          "boundary latency %lld, expected 100 ms", (long long)atomic_load(&p.latency_last_ns));

    /* Mid-frame: drain 240 samples first, then measure the rest. */
    CHECK(frame_ring_write(&ring, &f) == 1, "write 2");
    playback_fill(&p, out, 240, 0);
    playback_fill(&p, out, 240, pres);
    CHECK(atomic_load(&p.latency_count) == 2, "mid-frame must be measured");
    CHECK(atomic_load(&p.latency_last_ns) == 100000000 - 5000000,
          "mid-frame latency %lld, expected 95 ms", (long long)atomic_load(&p.latency_last_ns));

    /* TIMESTAMP_NONE frames produce no measurement. */
    f.info.timestamp_source = TIMESTAMP_NONE;
    CHECK(frame_ring_write(&ring, &f) == 1, "write 3");
    playback_fill(&p, out, FRAME, pres);
    CHECK(atomic_load(&p.latency_count) == 2, "TIMESTAMP_NONE must not be measured");
    f.info.timestamp_source = TIMESTAMP_ESTIMATED;

    /* Latency-cap drop: 12 frames queued with a cap of 10. The two
     * oldest are dropped before serving, so the measurement must use the
     * surviving third frame - never audio that never played. */
    frame_ring_free(&ring);
    CHECK(frame_ring_init(&ring, 16) == 0, "ring reset");
    frame_serializer_init(&p.serializer, p.denoiser, 10);
    for (i = 0; i < 12; i++) {
        f.info.capture_time_ns = 900000000 + (int64_t)i * 10000000; /* 10 ms apart */
        f.info.sequence = (uint64_t)i;
        CHECK(frame_ring_write(&ring, &f) == 1, "fill %d", i);
    }
    playback_fill(&p, out, FRAME, pres);
    CHECK(atomic_load(&p.latency_count) == 3, "cap-drop block must be measured");
    /* survivor is frame 2: captured at 900ms+20ms -> latency 80 ms */
    CHECK(atomic_load(&p.latency_last_ns) == 80000000,
          "cap-drop latency %lld, expected 80 ms from the surviving frame",
          (long long)atomic_load(&p.latency_last_ns));

    denoiser_destroy(p.denoiser);
    frame_ring_free(&ring);
    printf("ok   latency recording measures exactly the audio that plays\n");
}

int main(void)
{
    make_input();
    make_reference();

    test_output_matches_reference();
    test_first_frame_immediate();
    test_in_place();
    test_playback_continuous();
    test_playback_underflow();
    test_latency_recording();
    test_bypass();

    if (g_failures) {
        printf("%d test(s) failed\n", g_failures);
        return 1;
    }
    printf("all PCM tests passed\n");
    return 0;
}
