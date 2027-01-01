#include "engine.h"

#include <stdarg.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "engine_internal.h"
#include "i18n/i18n.h"

void engine_log(Engine *e, const char *fmt, ...)
{
    char msg[1024];
    va_list ap;

    if (!e->log)
        return;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);
    e->log(e->log_user, msg);
}

void engine_set_err(char *err, size_t err_size, const char *fmt, ...)
{
    va_list ap;

    if (!err || err_size == 0)
        return;
    va_start(ap, fmt);
    vsnprintf(err, err_size, fmt, ap);
    va_end(ap);
}

Engine *engine_create(void)
{
    Engine *e = (Engine *)calloc(1, sizeof(*e));

    if (e)
        e->enabled = 1;
    return e;
}

void engine_free(Engine *e)
{
    if (!e)
        return;
    engine_shutdown(e);
    free(e);
}

void engine_set_log(Engine *e, EngineLogFn fn, void *user)
{
    e->log = fn;
    e->log_user = user;
}

int engine_init(Engine *e, char *err, size_t err_size)
{
    PaError pa;

    if (e->initialized)
        return 0;
    if ((pa = Pa_Initialize()) != paNoError) {
        engine_set_err(err, err_size, i18n_str(STR_ERR_PA_INIT), Pa_GetErrorText(pa));
        return -1;
    }
    e->initialized = 1;
    return 0;
}

void engine_shutdown(Engine *e)
{
    engine_stop(e);
    free(e->devices);
    e->devices = NULL;
    if (e->initialized) {
        Pa_Terminate();
        e->initialized = 0;
    }
}

static void close_streams(Engine *e)
{
    capture_stop(&e->capture);
    playback_stop(&e->playback);
    capture_close(&e->capture);
    playback_close(&e->playback);
    denoiser_destroy(e->denoiser);
    e->denoiser = NULL;
    frame_ring_free(&e->ring);
    memset(&e->capture, 0, sizeof(e->capture));
    memset(&e->playback, 0, sizeof(e->playback));
}

int engine_start(Engine *e, PaDeviceIndex in_dev, PaDeviceIndex out_dev,
                 char *err, size_t err_size)
{
    PaError pa;

    close_streams(e);
    if (!e->initialized) {
        engine_set_err(err, err_size, "%s", i18n_str(STR_ERR_NO_INIT));
        return -1;
    }
    if (frame_ring_init(&e->ring, ENGINE_RING_CAPACITY) != 0) {
        engine_set_err(err, err_size, "%s", i18n_str(STR_OUT_OF_MEMORY));
        return -1;
    }
    e->denoiser = denoiser_create();
    if (!e->denoiser) {
        engine_set_err(err, err_size, "%s", i18n_str(STR_ERR_DENOISER));
        goto fail;
    }
    denoiser_set_enabled(e->denoiser, e->enabled);

    if ((pa = capture_open(&e->capture, in_dev, &e->ring)) != paNoError) {
        engine_set_err(err, err_size, i18n_str(STR_ERR_OPEN_IN), in_dev, Pa_GetErrorText(pa));
        goto fail;
    }
    if ((pa = playback_open(&e->playback, out_dev, &e->ring, e->denoiser,
                            ENGINE_MAX_BUFFERED)) != paNoError) {
        engine_set_err(err, err_size, i18n_str(STR_ERR_OPEN_OUT), out_dev, Pa_GetErrorText(pa));
        goto fail;
    }

    if ((pa = capture_start(&e->capture)) != paNoError) {
        engine_set_err(err, err_size, i18n_str(STR_ERR_START_CAP), Pa_GetErrorText(pa));
        goto fail;
    }
    /* No prefill wait: playback_fill() outputs silence until the first frame arrives. */
    if ((pa = playback_start(&e->playback)) != paNoError) {
        engine_set_err(err, err_size, i18n_str(STR_ERR_START_PLAY), Pa_GetErrorText(pa));
        goto fail;
    }
    return 0;

fail:
    close_streams(e);
    return -1;
}

void engine_set_enabled(Engine *e, int enabled)
{
    e->enabled = enabled != 0;
    if (e->denoiser)
        denoiser_set_enabled(e->denoiser, e->enabled);
}

void engine_stop(Engine *e)
{
    close_streams(e);
}

void engine_stats(Engine *e, EngineStats *s)
{
    memset(s, 0, sizeof(*s));
    if (!e->denoiser || !e->capture.stream || !e->playback.stream)
        return;
    s->running = Pa_IsStreamActive(e->capture.stream) == 1 &&
                 Pa_IsStreamActive(e->playback.stream) == 1;
    s->vad = denoiser_last_vad(e->denoiser);
    s->buffered = (unsigned long)frame_ring_available(&e->ring) * DENOISER_FRAME_SIZE;
    s->underflows = atomic_load_explicit(&e->playback.underflows, memory_order_relaxed);
    s->dropped = atomic_load_explicit(&e->playback.dropped, memory_order_relaxed);
    s->overflows = atomic_load_explicit(&e->capture.overflows, memory_order_relaxed);
    s->latency_last_ns = atomic_load_explicit(&e->playback.latency_last_ns, memory_order_relaxed);
    s->latency_count = atomic_load_explicit(&e->playback.latency_count, memory_order_relaxed);
    if (s->latency_count > 0) {
        s->latency_min_ns = atomic_load_explicit(&e->playback.latency_min_ns, memory_order_relaxed);
        s->latency_max_ns = atomic_load_explicit(&e->playback.latency_max_ns, memory_order_relaxed);
    }
}
