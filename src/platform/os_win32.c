#include "os.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>

#include <stdio.h>

#include "util/win32_str.h"

static int std_handle_ok(DWORD id)
{
    HANDLE h = GetStdHandle(id);

    return h != NULL && h != INVALID_HANDLE_VALUE && GetFileType(h) != FILE_TYPE_UNKNOWN;
}

/*
 * A WIN32-subsystem exe has no console. For --help/--version, print into the
 * console of the shell that started it; redirected handles (pipes, files) are kept.
 */
void os_attach_parent_console(void)
{
    int out_ok = std_handle_ok(STD_OUTPUT_HANDLE);

    if (!AttachConsole(ATTACH_PARENT_PROCESS))
        return;
    SetConsoleOutputCP(CP_UTF8);
    if (!out_ok)
        freopen("CONOUT$", "w", stdout);
}

/* No console in the WIN32-subsystem GUI, so a second launch also shows a dialog. */
void os_show_info(const char *title, const char *message)
{
    WCHAR wmsg[256], wtitle[128];

    utf8_to_wide(message, wmsg, (int)(sizeof(wmsg) / sizeof(wmsg[0])));
    utf8_to_wide(title, wtitle, (int)(sizeof(wtitle) / sizeof(wtitle[0])));
    MessageBoxW(NULL, wmsg, wtitle, MB_OK | MB_ICONINFORMATION);
}

void os_open_url(const char *url)
{
    ShellExecuteA(NULL, "open", url, NULL, NULL, SW_SHOWNORMAL);
}

void os_glfw_init_hints(void)
{
}

float os_initial_layout_scale(float content_scale)
{
    return content_scale;
}
