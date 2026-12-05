#ifndef GAT_VMIC_INTERNAL_H
#define GAT_VMIC_INTERNAL_H

/*
 * Internals shared by vmic_linux.c and vmic_pulse.c (Linux only; see vmic.h
 * for the public contract).
 */

#include <stddef.h>

#define VMIC_SINK "gat_sink"
#define VMIC_SOURCE "gat_mic"
#define VMIC_OWNER_PROP "device.owner_pid"
#define VMIC_ENV_SINK 1
#define VMIC_ENV_SOURCE 2

/* Runs cmd; copies the first output line into buf (may be NULL). Returns the exit status. */
int vmic_run(const char *cmd, char *buf, size_t size);

/* Returns 1 if `pactl list short <kind>` has an entry named `name`. */
int vmic_pa_has(const char *kind, const char *name);

/* `pactl load-module <args>`; returns the module id, or -1. */
int vmic_load_module(const char *args);

/* `pactl unload-module <*id>` and resets *id to -1; -1 when pactl failed. */
int vmic_unload_module(int *id);

/* Unloads stale modules previously loaded by this app; user modules without its owner tag stay loaded. */
int vmic_unload_owned(const char *module_name, const char *name_key, const char *device_name);

/* Copies the first source that is neither a monitor nor our mic into buf; 0 if found. */
int vmic_other_source(char *buf, size_t size);

/* Copies the "Default Source:" of `pactl info` into buf; 0 if found. */
int vmic_default_source(char *buf, size_t size);

#endif
