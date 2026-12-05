#include "file.h"

#include <stdlib.h>
#include <string.h>

#include "file_internal.h"

int file_exists(const char *path)
{
    FILE *f = file_open(path, 0);

    if (!f)
        return 0;
    fclose(f);
    return 1;
}

char *file_read_all(const char *path, size_t max, size_t *len)
{
    FILE *f = file_open(path, 0);
    char *text;
    long size;

    if (!f)
        return NULL;
    if (fseek(f, 0, SEEK_END) != 0 || (size = ftell(f)) < 0 || (size_t)size > max ||
        fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        return NULL;
    }
    text = malloc((size_t)size + 1);
    if (text) {
        if (fread(text, 1, (size_t)size, f) == (size_t)size) {
            text[size] = '\0';
            if (len)
                *len = (size_t)size;
        } else {
            free(text);
            text = NULL;
        }
    }
    fclose(f);
    return text;
}

int file_exe_dir(char *buf, size_t size)
{
    char *sep = NULL;
    char *p;

    if (file_exe_path(buf, size) != 0)
        return -1;
    for (p = buf; *p; p++)
        if (file_is_sep(*p))
            sep = p;
    if (!sep)
        return -1;
    *sep = '\0';
    return 0;
}

int file_path_join(char *dst, size_t size, const char *dir, const char *name)
{
    int n = snprintf(dst, size, "%s/%s", dir, name);

    return (n > 0 && (size_t)n < size) ? 0 : -1;
}
