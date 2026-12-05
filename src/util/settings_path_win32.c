#include "settings_internal.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objbase.h> /* CoTaskMemFree */
#include <knownfolders.h>
#include <shlobj.h>

int settings_documents_dir(char *buf, size_t size)
{
    PWSTR w = NULL;
    int n;

    if (SHGetKnownFolderPath(&FOLDERID_Documents, KF_FLAG_DEFAULT, NULL, &w) != S_OK ||
        !w)
        return -1;
    n = WideCharToMultiByte(CP_UTF8, 0, w, -1, buf, (int)size, NULL, NULL);
    CoTaskMemFree(w);
    return n > 0 ? 0 : -1;
}
