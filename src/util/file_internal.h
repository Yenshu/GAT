#ifndef GAT_FILE_INTERNAL_H
#define GAT_FILE_INTERNAL_H

/* Internals shared by file.c and its platform implementations. */

/* Non-zero when c is a path separator on the host platform. */
int file_is_sep(char c);

#endif
