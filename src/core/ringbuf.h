#ifndef GAT_RINGBUF_H
#define GAT_RINGBUF_H

#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>

/*
 * Lock-free single-producer/single-consumer ring buffer of int16 samples.
 * Exactly one thread may call the write functions and exactly one (other)
 * thread may call the read functions; both may call ringbuf_available().
 */
typedef struct {
    int16_t *data;
    size_t capacity; /* power of two */
    size_t mask;
    atomic_size_t head; /* total samples written; producer-owned */
    atomic_size_t tail; /* total samples read; consumer-owned */
} RingBuf;

/* Allocates room for at least min_capacity samples. Returns 0 on success. */
int ringbuf_init(RingBuf *rb, size_t min_capacity);
void ringbuf_free(RingBuf *rb);

size_t ringbuf_available(const RingBuf *rb);

/* Producer side. Returns the number of samples written (may be < count). */
size_t ringbuf_write(RingBuf *rb, const int16_t *src, size_t count);

/* Consumer side. Return the number of samples read/skipped (may be < count). */
size_t ringbuf_read(RingBuf *rb, int16_t *dst, size_t count);
size_t ringbuf_skip(RingBuf *rb, size_t count);

#endif
