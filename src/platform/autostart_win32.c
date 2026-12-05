#include "autostart.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>

/*
 * The per-user "Run" registry key: Windows starts every value's command at
 * sign-in. The value is the exe path wrapped in quotes so a path with
 * spaces still parses. Advapi32 (registry) is linked on Windows.
 */
#define RUN_KEY L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
#define RUN_VALUE L"GimmickAudioTool"
#define EXE_PATH_MAX 2048

static int open_run_key(HKEY *key)
{
    return RegOpenKeyExW(HKEY_CURRENT_USER, RUN_KEY, 0,
                         KEY_QUERY_VALUE | KEY_SET_VALUE, key) == ERROR_SUCCESS
               ? 0
               : -1;
}

int autostart_enabled(void)
{
    HKEY key;
    DWORD type;
    LONG rc;

    if (open_run_key(&key) != 0)
        return 0;
    rc = RegQueryValueExW(key, RUN_VALUE, NULL, &type, NULL, NULL);
    RegCloseKey(key);
    return rc == ERROR_SUCCESS && type == REG_SZ;
}

int autostart_set(int on)
{
    WCHAR exe[EXE_PATH_MAX];
    WCHAR cmd[EXE_PATH_MAX + 2];
    DWORD n;
    HKEY key;
    LONG rc;
    size_t len = 0;

    if (open_run_key(&key) != 0)
        return -1;
    if (on) {
        n = GetModuleFileNameW(NULL, exe, EXE_PATH_MAX);
        if (n == 0 || n == EXE_PATH_MAX) {
            RegCloseKey(key);
            return -1;
        }
        cmd[len++] = L'"';
        memcpy(cmd + len, exe, (size_t)n * sizeof(WCHAR));
        len += n;
        cmd[len++] = L'"';
        cmd[len] = L'\0';
        rc = RegSetValueExW(key, RUN_VALUE, 0, REG_SZ, (const BYTE *)cmd,
                            (DWORD)((len + 1) * sizeof(WCHAR)));
    } else {
        rc = RegDeleteValueW(key, RUN_VALUE);
        if (rc == ERROR_FILE_NOT_FOUND)
            rc = ERROR_SUCCESS;
    }
    RegCloseKey(key);
    return rc == ERROR_SUCCESS ? 0 : -1;
}
