#include "ringbuf.h"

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

int ringbuf_init(RingBuf *rb, size_t min_capacity)
{
    size_t cap = 1;
    while (cap < min_capacity)
        cap <<= 1;
    rb->data = (int16_t *)calloc(cap, sizeof(int16_t));
    if (!rb->data)
        return -1;
    rb->capacity = cap;
    rb->mask = cap - 1;
    atomic_init(&rb->head, 0);
    atomic_init(&rb->tail, 0);
    return 0;
}

void ringbuf_free(RingBuf *rb)
{
    free(rb->data);
    rb->data = NULL;
    rb->capacity = rb->mask = 0;
}

size_t ringbuf_available(const RingBuf *rb)
{
    size_t head, tail;

    /* A stable tail makes head - tail a bounded snapshot for an outside
     * observer. The consumer owns tail, so its own calls need no retries. */
    do {
        tail = load_acquire(&rb->tail);
        head = load_acquire(&rb->head);
    } while (tail != load_acquire(&rb->tail));
    return head - tail;
}

/* Samples until pos wraps, capped at count. */
static size_t first_chunk(const RingBuf *rb, size_t pos, size_t count)
{
    size_t first = rb->capacity - (pos & rb->mask);
    return first < count ? first : count;
}

size_t ringbuf_write(RingBuf *rb, const int16_t *src, size_t count)
{
    size_t head = atomic_load_explicit(&rb->head, memory_order_relaxed);
    size_t tail = load_acquire(&rb->tail);
    size_t space = rb->capacity - (head - tail);
    size_t first;

    if (count > space)
        count = space;
    first = first_chunk(rb, head, count);
    memcpy(rb->data + (head & rb->mask), src, first * sizeof(int16_t));
    memcpy(rb->data, src + first, (count - first) * sizeof(int16_t));
    store_release(&rb->head, head + count);
    return count;
}

size_t ringbuf_read(RingBuf *rb, int16_t *dst, size_t count)
{
    size_t tail = atomic_load_explicit(&rb->tail, memory_order_relaxed);
    size_t head = load_acquire(&rb->head);
    size_t avail = head - tail;
    size_t first;

    if (count > avail)
        count = avail;
    first = first_chunk(rb, tail, count);
    memcpy(dst, rb->data + (tail & rb->mask), first * sizeof(int16_t));
    memcpy(dst + first, rb->data, (count - first) * sizeof(int16_t));
    store_release(&rb->tail, tail + count);
    return count;
}

size_t ringbuf_skip(RingBuf *rb, size_t count)
{
    size_t tail = atomic_load_explicit(&rb->tail, memory_order_relaxed);
    size_t avail = load_acquire(&rb->head) - tail;

    if (count > avail)
        count = avail;
    store_release(&rb->tail, tail + count);
    return count;
}
