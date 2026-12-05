#ifndef GAT_VMIC_H
#define GAT_VMIC_H

/* Name other applications show for the microphone created by vmic_create(). */
#define VMIC_DESCRIPTION "Gimmick Audio Tool Microphone"

enum {
    VMIC_OK = 0,
    VMIC_UNSUPPORTED = -1, /* not Linux, or no PulseAudio/PipeWire server */
    VMIC_FAILED = -2,      /* pactl could not load the modules */
    VMIC_NO_SOURCE = -3    /* the only microphone is the virtual one itself */
};

typedef struct {
    int sink_module;   /* PulseAudio module ids loaded by vmic_create(), -1 if none */
    int source_module;
    int env_set;       /* PULSE_SINK/PULSE_SOURCE set by vmic_create(); start at 0 */
    char *saved_sink;  /* PULSE_SINK before vmic_create() overrode it; start at NULL */
} VirtualMic;

/*
 * Linux (PulseAudio / PipeWire via pactl): makes sure a null sink and a
 * microphone remapped from its monitor exist, loading them if needed, and
 * points this process's PulseAudio playback (PULSE_SINK) at the sink. Capture
 * is pinned to the current default source (or another real source if the
 * default is this mic) so it never records the new mic.
 */
int vmic_create(VirtualMic *v);
/* Removes tagged modules left by an earlier run; untagged user modules stay loaded. */
int vmic_cleanup_stale(void);
/* Unloads the modules that vmic_create() loaded; safe to call more than once. Returns -1 on failure. */
int vmic_destroy(VirtualMic *v);
/* Undoes vmic_create()'s PULSE_SINK/PULSE_SOURCE changes (restoring an inherited PULSE_SINK). */
void vmic_reset_env(VirtualMic *v);

#endif
