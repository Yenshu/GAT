#include "tray.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <stdlib.h>
#include <string.h>

#include "assets/icon.h"
#include "util/win32_str.h"

/*
 * NOTIFYICON needs a window to receive its callback message. A message-only
 * window (HWND_MESSAGE parent) with its own class keeps this fully
 * independent of the GLFW window; the clicks are dispatched by the
 * PeekMessage/DispatchMessage loop inside glfwWaitEventsTimeout(), so
 * tray_poll() is a no-op on Windows.
 */
#define TRAY_WM (WM_APP + 1)
#define TRAY_UID 1
#define TRAY_CLASS L"GatTray"

struct Tray {
    HWND msgwin;
    HICON icon;
    int owns_icon;
    NOTIFYICONDATAW nid;
    TrayActivateFn on_activate;
    TrayActivateFn on_quit;
    void *user;
    WCHAR quit_label[64];
};

static UINT g_taskbar_created;

/* Right-click menu with a single "Quit" item, at the cursor. */
static void show_quit_menu(Tray *tray)
{
    HMENU menu;
    POINT pos;
    UINT cmd;

    menu = CreatePopupMenu();
    if (!menu)
        return;
    AppendMenuW(menu, MF_STRING, 1, tray->quit_label);
    GetCursorPos(&pos);
    /* Our window must be foreground for the menu to dismiss on click-away. */
    SetForegroundWindow(tray->msgwin);
    cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON, pos.x,
                         pos.y, 0, tray->msgwin, NULL);
    /* Required by the TrackPopupMenu docs so the menu really goes away. */
    PostMessageW(tray->msgwin, WM_NULL, 0, 0);
    DestroyMenu(menu);
    if (cmd == 1 && tray->on_quit)
        tray->on_quit(tray->user);
}

static LRESULT CALLBACK tray_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    Tray *tray = (Tray *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    if (msg == TRAY_WM && tray) {
        /* No NIM_SETVERSION -> legacy mouse messages (WM_LBUTTONUP, ...). */
        if (LOWORD(lp) == WM_LBUTTONUP && tray->on_activate)
            tray->on_activate(tray->user);
        else if (LOWORD(lp) == WM_RBUTTONUP && tray->on_quit && tray->quit_label[0])
            show_quit_menu(tray);
        return 0;
    }
    /* Broadcast after an Explorer restart: our icon was wiped, re-add it. */
    if (g_taskbar_created && msg == g_taskbar_created && tray)
        Shell_NotifyIconW(NIM_ADD, &tray->nid);
    if (msg == WM_DESTROY && tray)
        Shell_NotifyIconW(NIM_DELETE, &tray->nid);
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static int register_class(void)
{
    WNDCLASSEXW wc;

    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.hInstance = GetModuleHandleW(NULL);
    wc.lpfnWndProc = tray_wndproc;
    wc.lpszClassName = TRAY_CLASS;
    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return 0;
    g_taskbar_created = RegisterWindowMessageW(L"TaskbarCreated");
    return 1;
}

/* RGBA straight-alpha pixels -> HICON via a 32 bpp top-down DIB. */
static HICON icon_from_rgba(const unsigned char *rgba, int size)
{
    BITMAPV5HEADER bi;
    ICONINFO ii;
    HBITMAP color = NULL, mask = NULL;
    HICON icon = NULL;
    void *bits = NULL;
    unsigned char *bgra;
    HDC dc;
    int i, n = size * size;

    memset(&bi, 0, sizeof(bi));
    bi.bV5Size = sizeof(bi);
    bi.bV5Width = size;
    bi.bV5Height = -size;
    bi.bV5Planes = 1;
    bi.bV5BitCount = 32;
    bi.bV5Compression = BI_BITFIELDS;
    bi.bV5RedMask = 0x00FF0000;
    bi.bV5GreenMask = 0x0000FF00;
    bi.bV5BlueMask = 0x000000FF;
    bi.bV5AlphaMask = 0xFF000000;

    dc = GetDC(NULL);
    color = CreateDIBSection(dc, (const BITMAPINFO *)&bi, DIB_RGB_COLORS, &bits, NULL, 0);
    ReleaseDC(NULL, dc);
    mask = CreateBitmap(size, size, 1, 1, NULL);
    if (!color || !mask || !bits)
        goto out;
    bgra = bits;
    for (i = 0; i < n; i++) {
        bgra[i * 4 + 0] = rgba[i * 4 + 2];
        bgra[i * 4 + 1] = rgba[i * 4 + 1];
        bgra[i * 4 + 2] = rgba[i * 4 + 0];
        bgra[i * 4 + 3] = rgba[i * 4 + 3];
    }
    memset(&ii, 0, sizeof(ii));
    ii.fIcon = TRUE;
    ii.hbmColor = color;
    ii.hbmMask = mask;
    icon = CreateIconIndirect(&ii);

out:
    if (color)
        DeleteObject(color);
    if (mask)
        DeleteObject(mask);
    return icon;
}

int tray_available(void)
{
    return 1;
}

Tray *tray_create(const TrayDesc *desc)
{
    Tray *tray;
    unsigned char *rgba;
    int size;

    if (!register_class())
        return NULL;
    tray = calloc(1, sizeof(*tray));
    if (!tray)
        return NULL;
    tray->msgwin = CreateWindowExW(0, TRAY_CLASS, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, NULL,
                                 GetModuleHandleW(NULL), NULL);
    if (!tray->msgwin) {
        free(tray);
        return NULL;
    }
    tray->on_activate = desc->on_activate;
    tray->on_quit = desc->on_quit;
    tray->user = desc->user;
    utf8_to_wide(desc->quit_label, tray->quit_label,
                 (int)(sizeof(tray->quit_label) / sizeof(tray->quit_label[0])));
    SetWindowLongPtrW(tray->msgwin, GWLP_USERDATA, (LONG_PTR)tray);

    size = GetSystemMetrics(SM_CXSMICON);
    if (size < 16)
        size = 16;
    rgba = icon_rgba(size);
    if (rgba) {
        tray->icon = icon_from_rgba(rgba, size);
        tray->owns_icon = tray->icon != NULL;
        free(rgba);
    }
    if (!tray->icon)
        tray->icon = LoadIconW(NULL, MAKEINTRESOURCEW(32512)); /* IDI_APPLICATION, shared */

    memset(&tray->nid, 0, sizeof(tray->nid));
    tray->nid.cbSize = sizeof(tray->nid);
    tray->nid.hWnd = tray->msgwin;
    tray->nid.uID = TRAY_UID;
    tray->nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP | NIF_SHOWTIP;
    tray->nid.uCallbackMessage = TRAY_WM;
    tray->nid.hIcon = tray->icon;
    utf8_to_wide(desc->tooltip, tray->nid.szTip,
                 (int)(sizeof(tray->nid.szTip) / sizeof(tray->nid.szTip[0])));
    if (!Shell_NotifyIconW(NIM_ADD, &tray->nid)) {
        if (tray->owns_icon)
            DestroyIcon(tray->icon);
        DestroyWindow(tray->msgwin);
        free(tray);
        return NULL;
    }
    return tray;
}

void tray_poll(Tray *tray)
{
    (void)tray;
}

int tray_dead(Tray *tray)
{
    (void)tray;
    return 0;
}

void tray_destroy(Tray *tray)
{
    if (!tray)
        return;
    Shell_NotifyIconW(NIM_DELETE, &tray->nid);
    if (tray->icon && tray->owns_icon)
        DestroyIcon(tray->icon);
    DestroyWindow(tray->msgwin);
    free(tray);
}
