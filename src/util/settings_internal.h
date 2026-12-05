#ifndef GAT_SETTINGS_INTERNAL_H
#define GAT_SETTINGS_INTERNAL_H

/*
 * Internals shared by settings.c and settings_path.c; not part of the
 * public API (see settings.h for the contract).
 */

#include <stddef.h>

#define SETTINGS_PATH_MAX 1024
#define SETTINGS_FILE "settings.ini"
#define SETTINGS_DIR_SUFFIX "/GimmickFiles/GimmickAudioTool"

/* The OS Documents directory (no trailing slash); -1 on failure. */
int settings_documents_dir(char *buf, size_t size);

/* The directory holding settings.ini (no trailing slash); -1 on failure. */
int settings_dir(char *buf, size_t size);

/* The full path of the settings file; -1 on failure. */
int settings_file_path(char *buf, size_t size);

#endif
