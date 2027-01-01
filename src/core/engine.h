#ifndef GAT_ENGINE_H
#define GAT_ENGINE_H

#include <stddef.h>

#include <portaudio.h>

#include "denoise.h"
#include "vmic.h"

/*
 * Device selection and stream setup for the GUI. All functions are for
 * the main/UI thread; none is called from audio callbacks.
 * Fatal errors are written to `err` (no trailing newline); warnings go to the
 * log function as complete lines.
 */

#define ENGINE_RING_CAPACITY 100 /* frames; ~1 s of headroom */
#define ENGINE_MAX_BUFFERED 10   /* frames; 100 ms latency cap */

typedef struct Engine Engine;

/* Receives a warning, one or more lines each ending in '\n'. */
typedef void (*EngineLogFn)(void *user, const char *msg);

typedef struct {
    PaDeviceIndex index;
    const char *name;     /* owned by PortAudio, valid until engine_shutdown() */
    const char *host_api;
    int max_in, max_out;  /* channels */
    int supports_48k_in;  /* accepts 48 kHz mono 16-bit capture */
    int supports_48k_out; /* accepts 48 kHz mono 16-bit playback */
    int is_default_in, is_default_out;
} EngineDevice;

typedef struct {
    int running;              /* both streams active */
    float vad;                /* voice probability of the latest frame */
    unsigned long buffered;   /* samples waiting in the ring buffer */
    unsigned long underflows; /* playback samples replaced with silence */
    unsigned long dropped;    /* samples skipped to bound latency */
    unsigned long overflows;  /* capture samples lost to a full ring */
    long long latency_last_ns; /* last end-to-end latency estimate */
    long long latency_min_ns;  /* smallest estimate; 0 when never measured */
    long long latency_max_ns;  /* largest estimate; 0 when never measured */
    unsigned long latency_count; /* output blocks measured so far */
} EngineStats;

Engine *engine_create(void);
/* Stops, terminates PortAudio and frees. NULL is fine. */
void engine_free(Engine *e);
void engine_set_log(Engine *e, EngineLogFn fn, void *user);

/* Initializes PortAudio. 0 on success. */
int engine_init(Engine *e, char *err, size_t err_size);
/* engine_stop() and Pa_Terminate(); engine_init() may be called again. */
void engine_shutdown(Engine *e);

/*
 * Enumerates the devices (probing 48 kHz support); *out points to an array
 * owned by the engine, valid until the next call or engine_shutdown().
 * Returns the count, or -1 if out of memory or not initialized.
 */
int engine_devices(Engine *e, const EngineDevice **out);

/* 0 if `dev` has channels in that direction and accepts 48 kHz mono 16-bit. */
int engine_check(Engine *e, PaDeviceIndex dev, int is_input, char *err, size_t err_size);

/*
 * Picks the output feeding a virtual microphone (creating it in *vmic on
 * Linux; the caller removes it with vmic_destroy() and vmic_reset_env())
 * and writes the name apps show for that mic. On failure, logs and writes
 * to `err` the advice to install a virtual cable.
 */
int engine_auto_output(Engine *e, VirtualMic *vmic, PaDeviceIndex in_dev, PaDeviceIndex *out,
                       char *mic, size_t mic_size, char *err, size_t err_size);

/*
 * Opens and starts in_dev -> RNNoise -> out_dev without waiting for capture
 * data: playback outputs silence (counted as underflow) until it arrives. The
 * backlog is capped at ENGINE_MAX_BUFFERED. On failure the streams are closed
 * again.
 */
int engine_start(Engine *e, PaDeviceIndex in_dev, PaDeviceIndex out_dev,
                 char *err, size_t err_size);

/*
 * Main thread: turns the filter on/off live while streaming (see
 * denoiser_set_enabled()). The engine remembers the choice and applies it to
 * later engine_start() calls too, so it can be set before starting.
 */
void engine_set_enabled(Engine *e, int enabled);

/* Closes the streams; safe to call any time. The virtual mic is the caller's. */
void engine_stop(Engine *e);

void engine_stats(Engine *e, EngineStats *s);

#endif
