/* readlink()/mkdir()/realpath() are POSIX.1; -std=c11 hides them without a
 * feature level. */
#define _POSIX_C_SOURCE 200809L

#include "file.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#if defined(__APPLE__)
#include <limits.h> /* PATH_MAX */
#include <mach-o/dyld.h> /* _NSGetExecutablePath */
#include <stdint.h>
#endif

#include "file_internal.h"

int file_is_sep(char c)
{
    return c == '/';
}

/* Binary mode: the file's bytes are the same on every OS (LF endings). */
FILE *file_open(const char *path, int write)
{
    return fopen(path, write ? "wb" : "rb");
}

int file_make_dirs(const char *path)
{
    char tmp[1024];
    size_t i, n = strlen(path);

    if (n >= sizeof(tmp))
        return -1;
    memcpy(tmp, path, n + 1);
    for (i = 1; i <= n; i++) {
        char sep;

        if (i != n && tmp[i] != '/')
            continue;
        sep = tmp[i];
        tmp[i] = '\0';
        if (mkdir(tmp, 0755) != 0 && errno != EEXIST)
            return -1;
        tmp[i] = sep;
    }
    return 0;
}

int file_remove(const char *path)
{
    return remove(path) == 0 ? 0 : -1;
}

int file_replace(const char *path, const char *temp)
{
    return rename(temp, path) == 0 ? 0 : -1;
}

#if defined(__APPLE__)
int file_exe_path(char *buf, size_t size)
{
    char tmp[PATH_MAX], resolved[PATH_MAX];
    uint32_t need = sizeof(tmp);
    int n;

    if (_NSGetExecutablePath(tmp, &need) != 0 || !realpath(tmp, resolved))
        return -1;
    n = snprintf(buf, size, "%s", resolved);
    return (n > 0 && (size_t)n < size) ? 0 : -1;
}
#else
int file_exe_path(char *buf, size_t size)
{
    ssize_t n = readlink("/proc/self/exe", buf, size - 1);

    if (n <= 0 || (size_t)n >= size)
        return -1;
    buf[n] = '\0';
    return 0;
}
#endif
