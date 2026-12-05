#define _POSIX_C_SOURCE 200112L

#include "vmic.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "vmic_internal.h"

int vmic_cleanup_stale(void)
{
    if (vmic_run("pactl info >/dev/null 2>&1", NULL, 0) != 0)
        return VMIC_UNSUPPORTED;
    if (vmic_unload_owned("module-remap-source", "source_name", VMIC_SOURCE) != 0 ||
        vmic_unload_owned("module-null-sink", "sink_name", VMIC_SINK) != 0)
        return VMIC_FAILED;
    return VMIC_OK;
}

int vmic_create(VirtualMic *v)
{
    char src[256], sink_args[512], source_args[512];
    int rc;

    v->sink_module = v->source_module = -1;
    /* A previous copy cannot still own these: replace its leftovers, never adopt them. */
    rc = vmic_cleanup_stale();
    if (rc != VMIC_OK)
        return rc;

    /*
     * Pin capture before the new source appears, in case it becomes the
     * default; if our mic already is the default, record a real source.
     */
    if (!getenv("PULSE_SOURCE") && vmic_default_source(src, sizeof(src)) == 0) {
        if ((strcmp(src, VMIC_SOURCE) == 0 || strcmp(src, VMIC_SINK ".monitor") == 0) &&
            vmic_other_source(src, sizeof(src)) != 0)
            return VMIC_NO_SOURCE;
        setenv("PULSE_SOURCE", src, 1);
        v->env_set |= VMIC_ENV_SOURCE;
    }

    /* pactl joins its arguments, so values with spaces need PulseAudio's own quotes. */
    snprintf(sink_args, sizeof(sink_args),
             "module-null-sink sink_name=" VMIC_SINK " rate=48000 channels=1 "
             "\"sink_properties='device.description=\\\"Gimmick Audio Tool Output (feeds "
             VMIC_DESCRIPTION ")\\\" " VMIC_OWNER_PROP "=%ld'\"",
             (long)getpid());
    snprintf(source_args, sizeof(source_args),
             "module-remap-source master=" VMIC_SINK ".monitor source_name=" VMIC_SOURCE " "
             "\"source_properties='device.description=\\\"" VMIC_DESCRIPTION "\\\" "
             VMIC_OWNER_PROP "=%ld'\"",
             (long)getpid());
    if (!vmic_pa_has("sinks", VMIC_SINK)) {
        v->sink_module = vmic_load_module(sink_args);
        if (v->sink_module < 0)
            goto fail;
    }
    if (!vmic_pa_has("sources", VMIC_SOURCE)) {
        v->source_module = vmic_load_module(source_args);
        if (v->source_module < 0)
            goto fail;
    }
    if (!(v->env_set & VMIC_ENV_SINK) && getenv("PULSE_SINK")) {
        const char *old = getenv("PULSE_SINK");
        size_t len = strlen(old) + 1;

        v->saved_sink = (char *)malloc(len);
        if (!v->saved_sink)
            goto fail;
        memcpy(v->saved_sink, old, len);
    }
    setenv("PULSE_SINK", VMIC_SINK, 1);
    v->env_set |= VMIC_ENV_SINK;
    return VMIC_OK;

fail:
    vmic_destroy(v);
    return VMIC_FAILED;
}

int vmic_destroy(VirtualMic *v)
{
    int failed = vmic_unload_module(&v->source_module);

    return vmic_unload_module(&v->sink_module) | failed;
}

void vmic_reset_env(VirtualMic *v)
{
    if (v->env_set & VMIC_ENV_SINK) {
        if (v->saved_sink)
            setenv("PULSE_SINK", v->saved_sink, 1);
        else
            unsetenv("PULSE_SINK");
    }
    free(v->saved_sink);
    v->saved_sink = NULL;
    if (v->env_set & VMIC_ENV_SOURCE)
        unsetenv("PULSE_SOURCE");
    v->env_set = 0;
}
