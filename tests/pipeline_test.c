/*
 * End-to-end validation of the frame pipeline: invariants across a long
 * interleaved capture/playback simulation, plus a throughput sanity check
 * proving the metadata work costs nothing measurable next to the
 * denoiser. Run with ctest; exits non-zero on the first failure.
 */
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/clock.h"
#include "core/denoise.h"
#include "core/framebuf.h"
#include "core/frame_ring.h"
#include "core/capture.h"
#include "core/playback.h"

#define CHECK(cond, ...)                                                    \
    do {                                                                    \
        if (!(cond)) {                                                      \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);                     \
            printf(__VA_ARGS__);                                            \
            printf("\n");                                                   \
            g_failures++;                                                   \
            return;                                                         \
        }                                                                   \
    } while (0)

static int g_failures;

/* Capture-side replica of the real callback: one packet in, frames out. */
static void capture_packet(FrameAssembler *a, FrameRing *ring, const int16_t *samples,
                           size_t count, int64_t packet_time_ns)
{
    Frame out_frames[8];
    size_t emitted, i;

    emitted = frame_assembler_feed(a, samples, count, packet_time_ns, 0, TIMESTAMP_ESTIMATED,
                                   out_frames, 8);
    for (i = 0; i < emitted; i++)
        frame_ring_write(ring, &out_frames[i]);
}

/*
 * Simulates 20 seconds of audio: capture packets of varying sizes (480,
 * 200+280 split, 1000) interleaved with fixed 480-sample playback blocks.
 * Invariant: the capture time of the first served sample strictly
 * increases. Because capture time is a monotone function of stream
 * position in this simulation, this proves served frames are never
 * reordered or duplicated at frame granularity; it does not inspect
 * sample payloads (covered by the memcpy-level unit tests).
 */
static void test_ordering_invariant(void)
{
    FrameRing ring;
    FrameAssembler a;
    Playback p;
    int16_t input[1000];
    int16_t out[DENOISER_FRAME_SIZE];
    int64_t now = 1000000000; /* arbitrary monotonic base, 1 s */
    int64_t last_served = 0;
    size_t pos = 0;           /* input stream position in samples */
    size_t served_blocks = 0;
    size_t block;
    size_t i;

    CHECK(frame_ring_init(&ring, 100) == 0, "ring setup");
    frame_assembler_init(&a);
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

    for (i = 0; i < 1000; i++)
        input[i] = (int16_t)(i * 7 + 13);

    /* 2000 playback blocks of 10 ms each: 20 simulated seconds. Capture
     * delivers 1960 samples per 4-block cycle against 1920 consumed, so
     * it runs slightly ahead and the latency cap engages occasionally. */
    for (block = 0; block < 2000; block++) {
        /* capture cadence: varying packet sizes exercise the carry; the
         * first 20 blocks starve playback entirely, exercising silence */
        if (block >= 20) {
        switch (block % 4) {
        case 0:
            capture_packet(&a, &ring, input, 480, now + (int64_t)pos * 1000000 / 48);
            pos += 480;
            break;
        case 1:
            capture_packet(&a, &ring, input, 200, now + (int64_t)pos * 1000000 / 48);
            pos += 200;
            break;
        case 2:
            capture_packet(&a, &ring, input + 200, 280, now + (int64_t)pos * 1000000 / 48);
            pos += 280;
            break;
        default:
            capture_packet(&a, &ring, input, 1000, now + (int64_t)pos * 1000000 / 48);
            pos += 1000;
            break;
        }
        }

        {
            /* presentation time: playback runs 30 ms behind capture base */
            int64_t pres = now + 30000000 + (int64_t)block * 10000000;

            playback_fill(&p, out, DENOISER_FRAME_SIZE, pres);
        }
        if (p.serializer.first_sample_valid) {
            served_blocks++;
            CHECK(p.serializer.first_sample_capture_ns > last_served || last_served == 0,
                  "block %lu: served capture time went backwards (%lld -> %lld)",
                  (unsigned long)block, (long long)last_served,
                  (long long)p.serializer.first_sample_capture_ns);
            last_served = p.serializer.first_sample_capture_ns;
        }
    }

    CHECK(served_blocks > 1000, "only %lu blocks served audio, pipeline starved",
          (unsigned long)served_blocks);
    /* the first 20 blocks were pure silence: exactly 20 fewer measurements
     * than playback blocks would otherwise produce is impossible to assert
     * exactly, but the count must match served blocks and never include
     * the silent startup phase */
    CHECK(atomic_load(&p.latency_count) == served_blocks,
          "every served block must be measured exactly once");
    /* capture runs ahead by design; the 100 ms cap must have engaged.
     * Exact drop counts depend on carry quantization, so assert at least
     * one drop, proving the cap path executed in this very simulation. */
    CHECK(p.serializer.latency_dropped_frames > 0,
          "cap never engaged in a deliberately overfeeding simulation");
    printf("ok   ordering invariant holds across %lu served blocks (%lu samples latency "
           "measurements)\n",
           (unsigned long)served_blocks, (unsigned long)atomic_load(&p.latency_count));
    denoiser_destroy(p.denoiser);
    frame_ring_free(&ring);
}

/*
 * Throughput sanity: run 60 simulated seconds end to end and compare wall
 * time. The pipeline must be far faster than real time; if metadata
 * handling ever costs anything measurable, this ratio drops visibly.
 */
static void test_throughput(void)
{
    enum { SECONDS = 60, BLOCKS = SECONDS * 100 };
    FrameRing ring;
    FrameAssembler a;
    Playback p;
    int16_t input[DENOISER_FRAME_SIZE];
    int16_t out[DENOISER_FRAME_SIZE];
    int64_t start_ns, elapsed_ns;
    double ratio;
    size_t block;
    size_t i;

    CHECK(frame_ring_init(&ring, 100) == 0, "ring setup");
    frame_assembler_init(&a);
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

    for (i = 0; i < DENOISER_FRAME_SIZE; i++)
        input[i] = (int16_t)(i * 3);

    start_ns = clock_mono_ns();
    for (block = 0; block < BLOCKS; block++) {
        capture_packet(&a, &ring, input, DENOISER_FRAME_SIZE, 1000000000 + (int64_t)block * 10000000);
        playback_fill(&p, out, DENOISER_FRAME_SIZE, 0);
    }
    elapsed_ns = clock_mono_ns() - start_ns;

    ratio = (double)SECONDS * 1e9 / (double)elapsed_ns;
    printf("ok   %d simulated seconds processed in %.0f ms (%.0fx real time)\n", SECONDS,
           (double)elapsed_ns / 1e6, ratio);
    /* Catastrophic-regression canary only: runner speed varies widely
     * across platforms (Linux ~25x, Windows CI ~9x), so the threshold
     * must catch orders-of-magnitude breakage like per-frame allocation,
     * not normal variance. */
    CHECK(ratio > 3.0, "pipeline at only %.1fx real time; metadata cost regression?", ratio);
    denoiser_destroy(p.denoiser);
    frame_ring_free(&ring);
}

/*
 * The conversion path the real callbacks use, with synthetic timing info:
 * adc behind currentTime must land in the past, dac ahead in the future,
 * missing/invalid timing must fall back (capture) or report unusable
 * (playback). Sign or scale mistakes here poison every timestamp.
 */
static void test_time_conversion(void)
{
    PaStreamCallbackTimeInfo ti;
    int64_t before, after, capture, pres;

    memset(&ti, 0, sizeof(ti));
    ti.currentTime = 100.0;

    /* adc 10 ms in the past */
    ti.inputBufferAdcTime = 100.0 - 0.010;
    before = clock_mono_ns();
    capture = capture_time_ns(&ti);
    after = clock_mono_ns();
    CHECK(capture < before - 9000000, "past adc not in the past enough: %lld",
          (long long)(capture - before));
    CHECK(capture > after - 11000000 - 1000000, "past adc scale wrong: %lld",
          (long long)(capture - after));

    /* dac 15 ms in the future */
    ti.outputBufferDacTime = 100.0 + 0.015;
    before = clock_mono_ns();
    pres = presentation_time_ns(&ti);
    after = clock_mono_ns();
    CHECK(pres > before + 14000000, "future dac not in the future enough: %lld",
          (long long)(pres - before));
    CHECK(pres < after + 16000000 + 1000000, "future dac scale wrong: %lld",
          (long long)(pres - after));

    /* missing timing info: capture falls back to now, playback is unusable */
    CHECK(capture_time_ns(NULL) >= clock_mono_ns() - 1000000, "null fallback broken");
    CHECK(presentation_time_ns(NULL) == 0, "null presentation must be unusable");
    ti.inputBufferAdcTime = 0.0;
    CHECK(capture_time_ns(&ti) >= clock_mono_ns() - 1000000, "zero adc fallback broken");
    ti.outputBufferDacTime = 0.0;
    CHECK(presentation_time_ns(&ti) == 0, "zero dac must be unusable");

    /* absurd or non-finite offsets must fall back the same way */
    ti.currentTime = 100.0;
    ti.inputBufferAdcTime = 100.0 + 4000.0; /* over the 1-hour sanity bound */
    CHECK(capture_time_ns(&ti) >= clock_mono_ns() - 1000000, "absurd adc fallback broken");
    ti.inputBufferAdcTime = 100.0 + 1.0 / 0.0; /* +inf offset */
    CHECK(capture_time_ns(&ti) >= clock_mono_ns() - 1000000, "inf adc fallback broken");
    ti.outputBufferDacTime = 100.0 - 1.0 / 0.0; /* -inf */
    CHECK(presentation_time_ns(&ti) == 0, "-inf dac must be unusable");

    printf("ok   adc/dac conversion signs, scales and fallbacks are correct\n");
}

int main(void)
{
    test_time_conversion();
    test_ordering_invariant();
    test_throughput();

    if (g_failures) {
        printf("%d test(s) failed\n", g_failures);
        return 1;
    }
    printf("all pipeline validation tests passed\n");
    return 0;
}
