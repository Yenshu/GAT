#ifndef GAT_ENGINE_INTERNAL_H
#define GAT_ENGINE_INTERNAL_H

/*
 * Internals shared by engine.c, devices.c and auto_output.c; not part of the
 * public API (see engine.h for the contract).
 */

#include "engine.h"

#include "capture.h"
#include "playback.h"
#include "frame_ring.h"

struct Engine {
    FrameRing ring;
    Denoiser *denoiser;
    Capture capture;
    Playback playback;
    int initialized;
    int enabled;          /* filter on/off, applied to each new denoiser */
    EngineLogFn log;
    void *log_user;
    EngineDevice *devices;
};

/* Formats a warning line and passes it to the log function, if any. */
void engine_log(Engine *e, const char *fmt, ...);

/* Formats a fatal error into the caller's buffer (no trailing newline). */
void engine_set_err(char *err, size_t err_size, const char *fmt, ...);

/* Device query helpers shared by devices.c and auto_output.c. */
int device_supports_format(PaDeviceIndex dev, int is_input);
int device_has_channels(PaDeviceIndex dev, int is_input);
int device_name_contains_nocase(const char *hay, const char *needle);

#endif
