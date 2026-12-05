#ifndef GAT_STR_H
#define GAT_STR_H

/* Small bounded-string helpers shared by src/util/ and the GUI. */

#include <stddef.h>

/* Copies src ("" for NULL) into dst, NUL-terminated and truncated to size - 1. */
void str_copy(char *dst, size_t size, const char *src);

/* Appends part at *pos in NUL-terminated dst; non-zero when it won't fit. */
int str_append(char *dst, size_t size, size_t *pos, const char *part);

#endif
