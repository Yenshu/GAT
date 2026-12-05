#ifndef GAT_FILE_H
#define GAT_FILE_H

/*
 * Small file/path helpers shared by the GUI code (settings, autostart,
 * license texts). Paths are UTF-8 and use '/' separators everywhere,
 * including Windows. Main/UI thread only: these do file and directory I/O,
 * so they are never reachable from audio callbacks.
 */

#include <stddef.h>
#include <stdio.h>

/* Opens path in binary mode, UTF-8 aware on Windows; NULL on failure. */
FILE *file_open(const char *path, int write);

/* 1 when path exists and is readable, 0 otherwise. */
int file_exists(const char *path);

/*
 * Reads a whole file into a malloc'd, NUL-terminated buffer the caller
 * frees. *len (may be NULL) gets the byte count. NULL on failure, on a
 * read error, or when the file is larger than max bytes.
 */
char *file_read_all(const char *path, size_t max, size_t *len);

/* Creates every missing directory along path ('/' separators); -1 on failure. */
int file_make_dirs(const char *path);

/* Deletes path; -1 on failure (a missing path is a failure). */
int file_remove(const char *path);

/*
 * Atomically replaces path with temp (both in the same directory): either
 * the old contents or the new ones are visible, never a partial write.
 * -1 on failure (path is then untouched and temp still exists).
 */
int file_replace(const char *path, const char *temp);

/* The full UTF-8 path of the running executable; -1 on failure. */
int file_exe_path(char *buf, size_t size);

/* The directory containing the running executable (no trailing slash). */
int file_exe_dir(char *buf, size_t size);

/* dst = "dir/name" (dir without a trailing slash); -1 when it doesn't fit. */
int file_path_join(char *dst, size_t size, const char *dir, const char *name);

#endif
