#include "file.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>

#include "file_internal.h"
#include "util/win32_str.h"

int file_is_sep(char c)
{
    return c == '/' || c == '\\';
}

/* Binary mode: the file's bytes are the same on every OS (LF endings). */
FILE *file_open(const char *path, int write)
{
    wchar_t wpath[2048];
    int len = (int)(sizeof(wpath) / sizeof(wpath[0]));

    if (utf8_to_wide(path, wpath, len) == 0)
        return NULL;
    return _wfopen(wpath, write ? L"wb" : L"rb");
}

int file_make_dirs(const char *path)
{
    wchar_t w[2048];
    int len = (int)(sizeof(w) / sizeof(w[0]));
    size_t i, n;

    if (utf8_to_wide(path, w, len) == 0)
        return -1;
    n = wcslen(w);
    for (i = 1; i <= n; i++) {
        wchar_t sep;

        if (i != n && w[i] != L'/')
            continue;
        sep = w[i];
        w[i] = L'\0';
        /* "C:" alone is the drive, not a directory to create. */
        if (!(i > 1 && w[i - 1] == L':') &&
            !CreateDirectoryW(w, NULL) && GetLastError() != ERROR_ALREADY_EXISTS)
            return -1;
        w[i] = sep;
    }
    return 0;
}

int file_exe_path(char *buf, size_t size)
{
    wchar_t wpath[2048];
    DWORD n = GetModuleFileNameW(NULL, wpath, (DWORD)(sizeof(wpath) / sizeof(wpath[0])));

    if (n == 0 || n >= (DWORD)(sizeof(wpath) / sizeof(wpath[0])))
        return -1;
    return WideCharToMultiByte(CP_UTF8, 0, wpath, -1, buf, (int)size, NULL, NULL) > 0
               ? 0
               : -1;
}

int file_remove(const char *path)
{
    wchar_t wpath[2048];
    int len = (int)(sizeof(wpath) / sizeof(wpath[0]));

    if (utf8_to_wide(path, wpath, len) == 0)
        return -1;
    return DeleteFileW(wpath) ? 0 : -1;
}

/* rename() won't overwrite on Windows; MoveFileExW with REPLACE_EXISTING does. */
int file_replace(const char *path, const char *temp)
{
    wchar_t wpath[2048], wtemp[2048];
    int len = (int)(sizeof(wpath) / sizeof(wpath[0]));

    if (utf8_to_wide(path, wpath, len) == 0 || utf8_to_wide(temp, wtemp, len) == 0)
        return -1;
    return MoveFileExW(wtemp, wpath, MOVEFILE_REPLACE_EXISTING) ? 0 : -1;
}
