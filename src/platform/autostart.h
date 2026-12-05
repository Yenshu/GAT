#ifndef GAT_AUTOSTART_H
#define GAT_AUTOSTART_H

/*
 * "Start on boot" for the GUI: registers the running executable to launch
 * at login. Per-OS backends: autostart_win32.c writes the HKCU Run value,
 * autostart_linux.c a ~/.config/autostart .desktop file (freedesktop) and
 * autostart_macos.c a ~/Library/LaunchAgents plist. Only called from the
 * UI thread, like the rest of the GUI.
 */

/* Non-zero when the app is currently registered to start at login. */
int autostart_enabled(void);

/*
 * Registers (on != 0) or removes (on == 0) the login entry. Registering
 * again refreshes the stored executable path. 0 on success, -1 on failure.
 */
int autostart_set(int on);

#endif
