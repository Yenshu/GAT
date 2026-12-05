#include "instance.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

/*
 * Named mutex in the Local\ namespace: one per logon session, like the
 * per-user lock file on POSIX. Creating it again returns the existing
 * mutex with ERROR_ALREADY_EXISTS, which is how a second instance finds
 * out it isn't the first. Kernel32: always linked on Windows.
 */
#define INSTANCE_MUTEX L"Local\\GimmickAudioTool.Instance"

static HANDLE g_mutex;

int instance_acquire(void)
{
    if (g_mutex)
        return 0;
    g_mutex = CreateMutexW(NULL, TRUE, INSTANCE_MUTEX);
    if (!g_mutex)
        return 1;
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        CloseHandle(g_mutex);
        g_mutex = NULL;
        return 0;
    }
    return 1;
}

void instance_release(void)
{
    if (g_mutex) {
        CloseHandle(g_mutex);
        g_mutex = NULL;
    }
}
