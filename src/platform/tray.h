#ifndef GAT_TRAY_H
#define GAT_TRAY_H

/*
 * System-tray icon for the GUI's "Minimize to tray" option. Per-OS
 * implementations live in tray_win32.c (Shell_NotifyIcon), tray_x11.c
 * (legacy XEmbed tray) and tray_macos.m (NSStatusItem). Only called from the
 * UI thread, like the rest of the GUI.
 */

typedef struct Tray Tray;
typedef void (*TrayActivateFn)(void *user);

typedef struct {
    const char *tooltip;    /* UTF-8 hover text; may be NULL */
    const char *quit_label; /* UTF-8 "Quit" menu item; NULL/"" -> no right-click menu */
    TrayActivateFn on_activate; /* left click (any button on X11, which has no menu) */
    TrayActivateFn on_quit;     /* quit_label item picked; may be NULL */
    void *user;
} TrayDesc;

/*
 * 1 when a tray icon can be shown: always on Windows/macOS; on X11 only when
 * a system tray owns the _NET_SYSTEM_TRAY_S* selection (GNOME/Wayland usually
 * don't, KDE/XFCE/Cinnamon do).
 */
int tray_available(void);

/*
 * Shows the icon; desc->on_activate(user) fires on a left click. A right
 * click opens a menu with the desc->quit_label item on Windows/macOS (where
 * desc->on_quit(user) fires); on X11 there is no menu and any button
 * activates. NULL on failure.
 */
Tray *tray_create(const TrayDesc *desc);

/* Pumps pending tray events; needed on X11, a no-op on Windows/macOS. */
void tray_poll(Tray *tray);

/* Nonzero if the tray host destroyed the icon (X11); the window should be
 * shown again so it isn't stranded invisible. */
int tray_dead(Tray *tray);

/* Removes the icon and frees the tray (NULL-safe). */
void tray_destroy(Tray *tray);

#endif
