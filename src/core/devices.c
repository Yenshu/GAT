#include "engine_internal.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "i18n/i18n.h"

int device_supports_format(PaDeviceIndex dev, int is_input)
{
    PaStreamParameters params;
    const PaDeviceInfo *info = Pa_GetDeviceInfo(dev);

    if (!info)
        return 0;
    memset(&params, 0, sizeof(params));
    params.device = dev;
    params.channelCount = 1;
    params.sampleFormat = paInt16;
    params.suggestedLatency = is_input ? info->defaultLowInputLatency
                                       : info->defaultLowOutputLatency;
    return Pa_IsFormatSupported(is_input ? &params : NULL, is_input ? NULL : &params,
                                DENOISER_SAMPLE_RATE) == paFormatIsSupported;
}

int device_has_channels(PaDeviceIndex dev, int is_input)
{
    const PaDeviceInfo *info = Pa_GetDeviceInfo(dev);

    return info && (is_input ? info->maxInputChannels : info->maxOutputChannels) > 0;
}

int device_name_contains_nocase(const char *hay, const char *needle)
{
    size_t i, j;

    for (i = 0; hay[i]; i++) {
        for (j = 0; needle[j] && hay[i + j] &&
                    tolower((unsigned char)hay[i + j]) == tolower((unsigned char)needle[j]);
             j++)
            ;
        if (!needle[j])
            return 1;
    }
    return 0;
}

static int check_device(PaDeviceIndex dev, int is_input, char *err, size_t err_size)
{
    const PaDeviceInfo *info = Pa_GetDeviceInfo(dev);

    if (!info) {
        engine_set_err(err, err_size,
                       i18n_str(is_input ? STR_ERR_INVALID_IN_IDX : STR_ERR_INVALID_OUT_IDX),
                       dev);
        return -1;
    }
    if ((is_input ? info->maxInputChannels : info->maxOutputChannels) < 1) {
        engine_set_err(err, err_size,
                       i18n_str(is_input ? STR_ERR_NO_IN_CH : STR_ERR_NO_OUT_CH), dev,
                       info->name);
        return -1;
    }
    if (!device_supports_format(dev, is_input)) {
        engine_set_err(err, err_size,
                       i18n_str(is_input ? STR_ERR_NO_48K_IN : STR_ERR_NO_48K_OUT), dev,
                       info->name);
        return -1;
    }
    return 0;
}

int engine_devices(Engine *e, const EngineDevice **out)
{
    PaDeviceIndex def_in, def_out;
    int i, n = 0, count;
    EngineDevice *list;

    *out = NULL;
    if (!e->initialized || (count = Pa_GetDeviceCount()) < 0)
        return -1;
    list = (EngineDevice *)calloc(count > 0 ? (size_t)count : 1, sizeof(*list));
    if (!list)
        return -1;
    def_in = Pa_GetDefaultInputDevice();
    def_out = Pa_GetDefaultOutputDevice();
    for (i = 0; i < count; i++) {
        const PaDeviceInfo *info = Pa_GetDeviceInfo(i);
        const PaHostApiInfo *api = info ? Pa_GetHostApiInfo(info->hostApi) : NULL;
        EngineDevice *d = &list[n];

        if (!info)
            continue;
        d->index = (PaDeviceIndex)i;
        d->name = info->name;
        d->host_api = api ? api->name : "?";
        d->max_in = info->maxInputChannels;
        d->max_out = info->maxOutputChannels;
        d->supports_48k_in = d->max_in > 0 && device_supports_format(i, 1);
        d->supports_48k_out = d->max_out > 0 && device_supports_format(i, 0);
        d->is_default_in = i == def_in;
        d->is_default_out = i == def_out;
        n++;
    }
    free(e->devices);
    e->devices = list;
    *out = list;
    return n;
}

int engine_check(Engine *e, PaDeviceIndex dev, int is_input, char *err, size_t err_size)
{
    if (!e->initialized) {
        engine_set_err(err, err_size, "%s", i18n_str(STR_ERR_NO_INIT));
        return -1;
    }
    return check_device(dev, is_input, err, err_size);
}
