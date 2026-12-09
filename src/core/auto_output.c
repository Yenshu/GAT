#include "engine_internal.h"

#include <stdio.h>
#include <string.h>

#include "i18n/i18n.h"

/* Virtual cables apps can record from: name part of the playback end, and of the mic end. */
static const struct {
    const char *output;
    const char *mic; /* NULL: same device name */
} known_cables[] = {
    {"CABLE Input", "CABLE Output (VB-Audio Virtual Cable)"},
    {"VB-Cable", NULL},
    {"BlackHole", NULL},
};

static int find_exact(const char *name, PaDeviceIndex *out)
{
    int i, count = Pa_GetDeviceCount();

    for (i = 0; i < count; i++) {
        const PaDeviceInfo *info = Pa_GetDeviceInfo(i);

        if (info && device_has_channels(i, 0) && strcmp(info->name, name) == 0) {
            *out = (PaDeviceIndex)i;
            return 0;
        }
    }
    return -1;
}

/*
 * Picks the output device feeding a virtual microphone and the name apps show
 * for that microphone (mic, at least mic_size bytes).
 */
static int auto_output(Engine *e, VirtualMic *vmic, PaDeviceIndex in_dev, PaDeviceIndex *out,
                       char *mic, size_t mic_size)
{
    const PaDeviceInfo *in_info = Pa_GetDeviceInfo(in_dev);
    int rc, dev, count = Pa_GetDeviceCount();
    size_t i;

    rc = vmic_create(vmic);
    if (rc == VMIC_FAILED)
        engine_log(e, "%s", i18n_str(STR_LOG_VMIC_CREATE));
    else if (rc == VMIC_NO_SOURCE)
        engine_log(e, i18n_str(STR_LOG_VMIC_ONLY), VMIC_DESCRIPTION);
    if (rc == VMIC_OK) {
        if (find_exact("pulse", out) == 0 && device_supports_format(*out, 0)) {
            snprintf(mic, mic_size, "%s", VMIC_DESCRIPTION);
            return 0;
        }
        engine_log(e, i18n_str(STR_LOG_VMIC_NO_PULSE), VMIC_DESCRIPTION);
        if (vmic_destroy(vmic) != 0)
            engine_log(e, "%s", i18n_str(STR_LOG_VMIC_REMOVE));
    }
    for (i = 0; i < sizeof(known_cables) / sizeof(known_cables[0]); i++) {
        for (dev = 0; dev < count; dev++) {
            const PaDeviceInfo *info = Pa_GetDeviceInfo(dev);
            const char *name;

            if (!info)
                continue;
            name = info->name;

            /* Skip the mic itself, e.g. a BlackHole device used as the input. */
            if (!device_has_channels(dev, 0) ||
                !device_name_contains_nocase(name, known_cables[i].output) ||
                (in_info && strcmp(name, in_info->name) == 0) ||
                !device_supports_format(dev, 0))
                continue;
            *out = (PaDeviceIndex)dev;
            snprintf(mic, mic_size, "%s", known_cables[i].mic ? known_cables[i].mic : name);
            return 0;
        }
    }
    return -1;
}

int engine_auto_output(Engine *e, VirtualMic *vmic, PaDeviceIndex in_dev, PaDeviceIndex *out,
                       char *mic, size_t mic_size, char *err, size_t err_size)
{
    if (e->initialized && auto_output(e, vmic, in_dev, out, mic, mic_size) == 0)
        return 0;
    /* The install help is the fatal error shown in the window, not a log line. */
    engine_set_err(err, err_size, "%s\n%s\n%s", i18n_str(STR_CABLE_INTRO),
                   i18n_str(STR_CABLE_OS), i18n_str(STR_CABLE_ALT));
    return -1;
}
