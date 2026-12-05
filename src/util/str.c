#include "str.h"

#include <stdio.h>
#include <string.h>

void str_copy(char *dst, size_t size, const char *src)
{
    snprintf(dst, size, "%s", src ? src : "");
}

int str_append(char *dst, size_t size, size_t *pos, const char *part)
{
    size_t n = strlen(part);

    if (*pos + n + 1 > size)
        return -1;
    memcpy(dst + *pos, part, n + 1);
    *pos += n;
    return 0;
}
