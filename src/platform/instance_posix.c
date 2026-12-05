/* open()/flock()/getuid() need a feature level with -std=c11: flock() is BSD. */
#if defined(__APPLE__)
#define _DARWIN_C_SOURCE
#else
#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE
#endif

#include "instance.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

/*
 * flock() on a per-user lock file in the runtime dir: the lock lives on
 * the open file, so the OS drops it when the process dies - no stale
 * file to clean up, and the file is never unlinked (a new process could
 * lock a fresh inode while the old owner is still around). The getuid()
 * suffix keeps the /tmp fallback per-user, like the mutex's Local\ scope.
 */
#define INSTANCE_LOCK_NAME "gimmick-audio-tool"

static int g_fd = -1;

/* <dir>/gimmick-audio-tool.<uid>.lock; -1 on failure. */
static int lock_path(char *buf, size_t size)
{
    const char *dir = getenv("XDG_RUNTIME_DIR");
    const char *tmp = getenv("TMPDIR");
    size_t len;
    int n;

    if (!dir || !*dir)
        dir = (tmp && *tmp) ? tmp : "/tmp";
    len = strlen(dir);
    while (len > 1 && dir[len - 1] == '/')
        len--;
    n = snprintf(buf, size, "%.*s/%s.%lu.lock", (int)len, dir, INSTANCE_LOCK_NAME,
                 (unsigned long)getuid());
    return (n > 0 && (size_t)n < size) ? 0 : -1;
}

int instance_acquire(void)
{
    char path[1024];
    int fd;

    if (g_fd >= 0)
        return 0;
    if (lock_path(path, sizeof(path)) != 0)
        return 1;
    fd = open(path, O_WRONLY | O_CREAT | O_CLOEXEC, 0600);
    if (fd < 0)
        return 1;
    if (flock(fd, LOCK_EX | LOCK_NB) != 0) {
        int held = errno == EWOULDBLOCK;

        close(fd);
        return held ? 0 : 1;
    }
    g_fd = fd;
    return 1;
}

void instance_release(void)
{
    if (g_fd >= 0) {
        close(g_fd);
        g_fd = -1;
    }
}
