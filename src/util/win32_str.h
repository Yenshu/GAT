#ifndef GAT_WIN32_STR_H
#define GAT_WIN32_STR_H

#if defined(_WIN32)

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

/*
 * Converts a UTF-8 string ("" for NULL) into wbuf, NUL-terminated; returns
 * the MultiByteToWideChar result (0 on failure). Every string handed to a
 * wide Win32 API is UTF-8 (i18n_str(), TrayDesc, file paths).
 */
static int utf8_to_wide(const char *s, WCHAR *wbuf, int wlen)
{
    wbuf[0] = L'\0';
    return MultiByteToWideChar(CP_UTF8, 0, s ? s : "", -1, wbuf, wlen);
}

#endif

#endif
