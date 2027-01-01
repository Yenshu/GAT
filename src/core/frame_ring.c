#include "frame_ring.h"

#include <stdlib.h>
#include <string.h>

static size_t load_acquire(const atomic_size_t *p)
{
    return atomic_load_explicit((atomic_size_t *)p, memory_order_acquire);
}

static void store_release(atomic_size_t *p, size_t v)
{
    atomic_store_explicit(p, v, memory_order_release);
}

int frame_ring_init(FrameRing *fr, size_t min_capacity)
{
    size_t cap = 1;

    while (cap < min_capacity)
        cap <<= 1;
    fr->slots = (Frame *)calloc(cap, sizeof(Frame));
    if (!fr->slots)
        return -1;
    fr->capacity = cap;
    fr->mask = cap - 1;
    atomic_init(&fr->head, 0);
    atomic_init(&fr->tail, 0);
    return 0;
}

void frame_ring_free(FrameRing *fr)
{
    free(fr->slots);
    fr->slots = NULL;
    fr->capacity = fr->mask = 0;
}

size_t frame_ring_available(const FrameRing *fr)
{
    size_t head, tail;

    /* A stable tail makes head - tail a bounded snapshot for an outside
     * observer. The consumer owns tail, so its own calls need no retries. */
    do {
        tail = load_acquire(&fr->tail);
        head = load_acquire(&fr->head);
    } while (tail != load_acquire(&fr->tail));
    return head - tail;
}

int frame_ring_write(FrameRing *fr, const Frame *frame)
{
    size_t head = atomic_load_explicit(&fr->head, memory_order_relaxed);
    size_t tail = load_acquire(&fr->tail);

    if (head - tail >= fr->capacity)
        return 0;
    memcpy(fr->slots + (head & fr->mask), frame, sizeof(Frame));
    store_release(&fr->head, head + 1);
    return 1;
}

int frame_ring_read(FrameRing *fr, Frame *out)
{
    size_t tail = atomic_load_explicit(&fr->tail, memory_order_relaxed);
    size_t head = load_acquire(&fr->head);

    if (head == tail)
        return 0;
    memcpy(out, fr->slots + (tail & fr->mask), sizeof(Frame));
    store_release(&fr->tail, tail + 1);
    return 1;
}

size_t frame_ring_skip(FrameRing *fr, size_t count)
{
    size_t tail = atomic_load_explicit(&fr->tail, memory_order_relaxed);
    size_t avail = load_acquire(&fr->head) - tail;

    if (count > avail)
        count = avail;
    store_release(&fr->tail, tail + count);
    return count;
}
