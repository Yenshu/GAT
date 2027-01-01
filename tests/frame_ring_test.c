#include "test_util.h"

#include <string.h>

#ifndef _WIN32
#include <pthread.h>
#include <sched.h>
#endif

#include "core/frame_ring.h"

static Frame make_frame(uint64_t sequence, int16_t fill)
{
    Frame frame;
    size_t i;

    memset(&frame, 0, sizeof(frame));
    for (i = 0; i < DENOISER_FRAME_SIZE; i++)
        frame.samples[i] = fill;
    frame.info.sequence = sequence;
    frame.info.capture_time_ns = (int64_t)sequence * 10000000;
    frame.info.flags = 0;
    frame.info.timestamp_source = TIMESTAMP_ESTIMATED;
    return frame;
}

static void test_init_capacity(void)
{
    FrameRing fr;

    CHECK(frame_ring_init(&fr, 100) == 0, "init failed");
    CHECK(fr.capacity == 128, "capacity must round up to 128, got %zu",
          fr.capacity);
    CHECK(frame_ring_available(&fr) == 0, "fresh ring must be empty");
    frame_ring_free(&fr);
}

static void test_write_read_ordering(void)
{
    FrameRing fr;
    Frame out;
    uint64_t i;

    frame_ring_init(&fr, 8);
    for (i = 0; i < 6; i++) {
        Frame in = make_frame(i, (int16_t)i);

        CHECK(frame_ring_write(&fr, &in) == 1, "write %llu failed",
              (unsigned long long)i);
    }
    CHECK(frame_ring_available(&fr) == 6, "available must be 6");
    for (i = 0; i < 6; i++) {
        CHECK(frame_ring_read(&fr, &out) == 1, "read %llu failed",
              (unsigned long long)i);
        CHECK(out.info.sequence == i, "order broken: expected %llu got %llu",
              (unsigned long long)i, (unsigned long long)out.info.sequence);
        CHECK(out.info.capture_time_ns == (int64_t)i * 10000000,
              "timestamp did not survive the ring");
        CHECK(out.samples[0] == (int16_t)i, "sample data corrupted");
    }
    CHECK(frame_ring_read(&fr, &out) == 0, "empty ring must not read");
    frame_ring_free(&fr);
}

static void test_full_drop_newest(void)
{
    FrameRing fr;
    Frame in;
    Frame out;
    size_t i;

    frame_ring_init(&fr, 4);
    for (i = 0; i < 4; i++) {
        in = make_frame(i, 0);
        CHECK(frame_ring_write(&fr, &in) == 1, "write %zu failed", i);
    }
    in = make_frame(99, 0);
    CHECK(frame_ring_write(&fr, &in) == 0, "full ring must drop incoming");
    CHECK(frame_ring_available(&fr) == 4, "dropped frame must not count");

    /* The dropped frame must never appear; the original four come out. */
    for (i = 0; i < 4; i++) {
        frame_ring_read(&fr, &out);
        CHECK(out.info.sequence == i, "wrong survivor after drop: %llu",
              (unsigned long long)out.info.sequence);
    }
    frame_ring_free(&fr);
}

static void test_wraparound(void)
{
    FrameRing fr;
    Frame out;
    uint64_t i;

    frame_ring_init(&fr, 4);
    /* Push several times the capacity through the ring. */
    for (i = 0; i < 50; i++) {
        Frame in = make_frame(i, 0);

        CHECK(frame_ring_write(&fr, &in) == 1, "write %llu failed",
              (unsigned long long)i);
        CHECK(frame_ring_read(&fr, &out) == 1, "read %llu failed",
              (unsigned long long)i);
        CHECK(out.info.sequence == i, "wraparound order broken at %llu",
              (unsigned long long)i);
    }
    frame_ring_free(&fr);
}

static void test_skip(void)
{
    FrameRing fr;
    Frame out;
    uint64_t i;

    frame_ring_init(&fr, 8);
    for (i = 0; i < 8; i++) {
        Frame in = make_frame(i, 0);

        frame_ring_write(&fr, &in);
    }
    CHECK(frame_ring_skip(&fr, 3) == 3, "skip must drop 3");
    CHECK(frame_ring_available(&fr) == 5, "available after skip must be 5");
    CHECK(frame_ring_skip(&fr, 100) == 5, "skip must cap at available");
    CHECK(frame_ring_skip(&fr, 1) == 0, "empty skip must return 0");

    /* After skipping 3, frame 3 must be the next survivor. */
    for (i = 0; i < 8; i++) {
        Frame in = make_frame(i, 0);

        frame_ring_write(&fr, &in);
    }
    frame_ring_skip(&fr, 3);
    frame_ring_read(&fr, &out);
    CHECK(out.info.sequence == 3, "skip must drop the OLDEST frames, got %llu",
          (unsigned long long)out.info.sequence);
    frame_ring_free(&fr);
}

static void test_interleaved_available(void)
{
    FrameRing fr;
    Frame out;
    Frame in;
    uint64_t seq = 0;
    uint64_t expect = 0;
    int iter;

    frame_ring_init(&fr, 8);
    /* Writes outpace reads, so the ring fills and drops; only sequences
     * actually written may ever be read back, contiguously and in order. */
    for (iter = 0; iter < 200; iter++) {
        in = make_frame(seq, 0);
        if (frame_ring_write(&fr, &in) == 1)
            seq++;
        in = make_frame(seq, 0);
        if (frame_ring_write(&fr, &in) == 1)
            seq++;
        if (frame_ring_read(&fr, &out) == 1) {
            CHECK(out.info.sequence == expect,
                  "interleaved order broken: expected %llu got %llu",
                  (unsigned long long)expect,
                  (unsigned long long)out.info.sequence);
            expect++;
        }
    }
    while (frame_ring_read(&fr, &out) == 1) {
        CHECK(out.info.sequence == expect,
              "drain order broken: expected %llu got %llu",
              (unsigned long long)expect,
              (unsigned long long)out.info.sequence);
        expect++;
    }
    CHECK(expect == seq, "some written frames never came out: %llu of %llu",
          (unsigned long long)expect, (unsigned long long)seq);
    frame_ring_free(&fr);
}

static void test_copy_isolation(void)
{
    FrameRing fr;
    Frame in;
    Frame out;

    frame_ring_init(&fr, 4);
    in = make_frame(1, 42);
    frame_ring_write(&fr, &in);
    /* Mutating the source after the write must not affect the stored copy. */
    memset(&in, 0, sizeof(in));
    frame_ring_read(&fr, &out);
    CHECK(out.samples[0] == 42 && out.info.sequence == 1,
          "ring must store a copy, not alias the caller's frame");
    frame_ring_free(&fr);
}

#ifndef _WIN32
static FrameRing g_stress_ring;
static uint64_t g_stress_count;

/*
 * MSVC has no <threads.h>, so the stress test is POSIX-only; the ring logic
 * itself is platform-independent and covered by the other tests everywhere.
 */
static void *stress_producer(void *arg)
{
    uint64_t i;

    (void)arg;
    for (i = 0; i < g_stress_count; i++) {
        Frame in = make_frame(i, (int16_t)(i & 0x7fff));

        while (frame_ring_write(&g_stress_ring, &in) == 0)
            sched_yield();
    }
    return NULL;
}
#endif

/*
 * Single-producer/single-consumer stress: sequences must come out contiguous
 * and in order, and every frame's timestamp/payload must match its sequence
 * (no tearing across the non-atomic 1 KB slot).
 */
static void test_threaded_stress(void)
{
#ifdef _WIN32
    /* Covered by the single-threaded tests; see the note above. */
#else
    pthread_t producer;
    Frame out;
    uint64_t expect = 0;
    int rc = 0;

    g_stress_count = 20000;
    frame_ring_init(&g_stress_ring, 8);
    if (pthread_create(&producer, NULL, stress_producer, NULL) != 0) {
        CHECK(0, "pthread_create failed");
        frame_ring_free(&g_stress_ring);
        return;
    }
    while (expect < g_stress_count) {
        if (frame_ring_read(&g_stress_ring, &out) == 0) {
            sched_yield();
            continue;
        }
        if (out.info.sequence != expect ||
            out.info.capture_time_ns != (int64_t)expect * 10000000 ||
            out.samples[0] != (int16_t)(expect & 0x7fff) ||
            out.samples[DENOISER_FRAME_SIZE - 1] != (int16_t)(expect & 0x7fff)) {
            CHECK(0, "torn or reordered frame at %llu",
                  (unsigned long long)expect);
            rc = 1;
            break;
        }
        expect++;
    }
    pthread_join(producer, NULL);
    if (!rc)
        CHECK(expect == g_stress_count, "stress incomplete");
    frame_ring_free(&g_stress_ring);
#endif
}

int main(void)
{
    test_init_capacity();
    test_write_read_ordering();
    test_full_drop_newest();
    test_wraparound();
    test_skip();
    test_interleaved_available();
    test_copy_isolation();
    test_threaded_stress();
    TEST_SUMMARY("frame_ring");
    printf("frame_ring tests passed\n");
    return 0;
}
