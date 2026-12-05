#ifndef GAT_SETTINGS_H
#define GAT_SETTINGS_H

/*
 * Persisted GUI options and window state, stored as key=value lines in
 * <Documents>/GimmickFiles/GimmickAudioTool/settings.ini. The
 * GAT_SETTINGS_DIR environment variable overrides the directory
 * (tests, debugging). Main/UI thread only: allocates nothing, but does file
 * and directory I/O, so it is never reachable from audio callbacks.
 */

#define SETTINGS_NAME_MAX 256
#define SETTINGS_API_MAX 64
#define SETTINGS_LANG_MAX 8

typedef struct {
    char input_name[SETTINGS_NAME_MAX];  /* "" = no stored input device */
    char input_api[SETTINGS_API_MAX];
    char output_name[SETTINGS_NAME_MAX]; /* "" = automatic (virtual mic) output */
    char output_api[SETTINGS_API_MAX];
    char language[SETTINGS_LANG_MAX];    /* "" = auto-detect; else a code like "de" */
    int minimize_to_tray;
    int start_on_boot;                   /* register the GUI to launch at login */
    int auto_start_filter;               /* start streaming as soon as the GUI opens */
    int filter_off;                      /* 1 = bypass RNNoise, play the raw mic */
    int window_x, window_y;              /* only valid when have_window_pos */
    int have_window_pos;
} Settings;

/* Fills s with the defaults (everything cleared/zero). */
void settings_defaults(Settings *s);

/*
 * Reads the settings file into s, keeping defaults for keys that are missing
 * or malformed. 0 on success (a missing file counts as success: s is all
 * defaults), -1 when an existing file could not be opened or read.
 */
int settings_load(Settings *s);

/*
 * Creates the settings directory if needed and writes the file; -1 on
 * failure. The write is atomic: it lands in a temporary file first, which
 * then replaces settings.ini in one rename, so a crash mid-save keeps the
 * previous settings intact.
 */
int settings_save(const Settings *s);

#endif
