#ifndef GAT_WIN32_STR_H
#define GAT_WIN32_STR_H

#if defined(_WIN32)

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

/*
 * Converts a UTF-8 string ("" for NULL) into wbuf, NUL-terminated and "" on
 * failure; returns the MultiByteToWideChar result (0 on failure). Every
 * string handed to a wide Win32 API is UTF-8 (i18n_str(), TrayDesc, file
 * paths).
 */
static inline int utf8_to_wide(const char *s, WCHAR *wbuf, int wlen)
{
    int n;

    wbuf[0] = L'\0';
    n = MultiByteToWideChar(CP_UTF8, 0, s ? s : "", -1, wbuf, wlen);
    if (n == 0)
        wbuf[0] = L'\0';
    return n;
}

#endif

#endif
