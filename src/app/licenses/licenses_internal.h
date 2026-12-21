#ifndef GAT_LICENSES_INTERNAL_H
#define GAT_LICENSES_INTERNAL_H

/*
 * Internals shared by licenses.c (drawing) and licenses_files.c (file
 * loading); the public functions are in licenses.h.
 */

#define LICENSE_COUNT 7

typedef struct {
    const char *title; /* project name, stays English */
    const char *file;  /* LICENSE-<name>.txt next to the executable */
    const char *url;   /* fallback license page */
    int reflow;        /* join hard-wrapped lines inside paragraphs */
    char *text;        /* file contents; NULL while the file can't be found */
} License;

extern License g_licenses[LICENSE_COUNT];

/*
 * Entries still missing are retried on every call, so files dropped next to
 * the program while it runs are picked up.
 */
void licenses_load(void);

#endif
