/*
 * Deterministic PCM tests for the fixed-frame denoiser and the playback
 * callback body. Run with ctest; exits non-zero on the first failure.
 */
#include "pcm_test.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/playback.h"
#include "core/ringbuf.h"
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

static void test_ringbuf(void)
{
    RingBuf ring;
    int16_t in[12], out[12];
    size_t i;

    for (i = 0; i < 12; i++)
        in[i] = (int16_t)(100 + i);
    memset(out, 0, sizeof(out));
    CHECK(ringbuf_init(&ring, 8) == 0, "ring setup");
    CHECK(ring.capacity == 8 && ringbuf_available(&ring) == 0, "initial ring state");
    CHECK(ringbuf_write(&ring, in, 6) == 6, "initial write");
    CHECK(ringbuf_available(&ring) == 6 && ringbuf_available(&ring) <= ring.capacity,
          "available after initial write");
    CHECK(ringbuf_read(&ring, out, 4) == 4, "initial read");
    CHECK(memcmp(out, in, 4 * sizeof(int16_t)) == 0, "initial read ordering");
    CHECK(ringbuf_available(&ring) == 2 && ringbuf_available(&ring) <= ring.capacity,
          "available after initial read");
    CHECK(ringbuf_write(&ring, in + 6, 6) == 6, "wrapping write");
    CHECK(ringbuf_available(&ring) == ring.capacity, "ring did not fill");
    CHECK(ringbuf_write(&ring, in, 1) == 0 && ringbuf_available(&ring) <= ring.capacity,
          "write into a full ring");
    CHECK(ringbuf_skip(&ring, 3) == 3, "skip wrapped samples");
    CHECK(ringbuf_available(&ring) == 5 && ringbuf_available(&ring) <= ring.capacity,
          "available after skip");
    CHECK(ringbuf_read(&ring, out, 8) == 5, "read remaining wrapped samples");
    CHECK(memcmp(out, in + 7, 5 * sizeof(int16_t)) == 0, "wrapped read ordering");
    CHECK(ringbuf_available(&ring) == 0 && ringbuf_read(&ring, out, 1) == 0,
          "read from an empty ring");
    CHECK(ringbuf_skip(&ring, 1) == 0, "skip an empty ring");
    CHECK(ringbuf_write(&ring, in, 12) == 8, "partial write when full");
    CHECK(ringbuf_available(&ring) == ring.capacity, "available after partial write");
    CHECK(ringbuf_read(&ring, out, 12) == 8, "read after partial write");
    CHECK(memcmp(out, in, 8 * sizeof(int16_t)) == 0, "partial write ordering");
    CHECK(ringbuf_available(&ring) == 0, "ring not drained");
    ringbuf_free(&ring);
    printf("ok   ring buffer preserves ordering and bounds across wraparound\n");
}

/* Drives playback_fill() through a ring holding `fill` samples every 5th callback. */
static void check_playback(size_t fill)
{
    RingBuf ring;
    Playback p;
    Denoiser *ref = denoiser_create();
    int16_t out[FRAME], expect[FRAME];
    size_t frame, pos = 0, expected_underflows = 0;
    unsigned long underflows;

    CHECK(ref && ringbuf_init(&ring, DENOISER_SAMPLE_RATE) == 0, "setup");
    memset(&p, 0, sizeof(p));
    p.ring = &ring;
    p.denoiser = denoiser_create();
    p.max_buffered = DENOISER_SAMPLE_RATE / 10;
    atomic_init(&p.underflows, 0UL);
    atomic_init(&p.dropped, 0UL);
    CHECK(p.denoiser, "denoiser_create");

    for (frame = 0; frame < 50; frame++) {
        /* Every 5th callback finds only `fill` samples (an underflow). */
        size_t n = frame % 5 == 4 ? fill : FRAME;

        ringbuf_write(&ring, g_in + pos, n);
        memset(expect, 0, sizeof(expect));
        memcpy(expect, g_in + pos, n * sizeof(int16_t));
        denoiser_process(ref, expect, expect);
        pos += n;
        expected_underflows += FRAME - n;

        playback_fill(&p, out, FRAME);
        CHECK(memcmp(out, expect, sizeof(out)) == 0, "callback %lu differs",
              (unsigned long)frame);
    }
    underflows = atomic_load_explicit(&p.underflows, memory_order_relaxed);
    CHECK(underflows == expected_underflows, "%lu underflows, expected %lu", underflows,
          (unsigned long)expected_underflows);
    CHECK(denoiser_frames_processed(p.denoiser) == 50, "%lu frames processed",
          denoiser_frames_processed(p.denoiser));
    denoiser_destroy(p.denoiser);
    denoiser_destroy(ref);
    ringbuf_free(&ring);
}

static void test_playback_underflow(void)
{
    check_playback(0);
    check_playback(200);
    printf("ok   playback zero-fills underflows and counts them\n");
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

int main(void)
{
    make_input();
    make_reference();

    test_output_matches_reference();
    test_first_frame_immediate();
    test_in_place();
    test_ringbuf();
    test_playback_underflow();
    test_bypass();

    if (g_failures) {
        printf("%d test(s) failed\n", g_failures);
        return 1;
    }
    printf("all PCM tests passed\n");
    return 0;
}
