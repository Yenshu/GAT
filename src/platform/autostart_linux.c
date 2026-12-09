#include "autostart.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util/file.h"

/*
 * Freedesktop autostart: a .desktop file in $XDG_CONFIG_HOME/autostart
 * (~/.config/autostart) is launched by the desktop at login. Works on
 * X11 and Wayland sessions alike; the exe path comes from /proc/self/exe.
 */
#define AUTOSTART_PATH_MAX 1024
#define DESKTOP_NAME "GimmickAudioTool.desktop"

/* The autostart directory itself (no trailing slash); -1 on failure. */
static int autostart_dir(char *buf, size_t size)
{
    const char *cfg = getenv("XDG_CONFIG_HOME");
    const char *home = getenv("HOME");
    int n;

    if (cfg && *cfg)
        n = snprintf(buf, size, "%s/autostart", cfg);
    else if (home && *home)
        n = snprintf(buf, size, "%s/.config/autostart", home);
    else
        return -1;
    return (n > 0 && (size_t)n < size) ? 0 : -1;
}

static int desktop_path(char *buf, size_t size)
{
    char dir[AUTOSTART_PATH_MAX];

    if (autostart_dir(dir, sizeof(dir)) != 0)
        return -1;
    return file_path_join(buf, size, dir, DESKTOP_NAME);
}

int autostart_enabled(void)
{
    char path[AUTOSTART_PATH_MAX + 64];

    if (desktop_path(path, sizeof(path)) != 0)
        return 0;
    return file_exists(path);
}

/*
 * The Exec line: path in double quotes, escaped twice over. The key-file
 * parser strips one backslash level, the quoting parser the second, so a
 * '"' '`' or '$' takes two backslashes and a '\' takes four; '%' doubles
 * because it is the key file's own escape char.
 */
static int write_desktop(FILE *f, const char *exe)
{
    const char *p;

    fputs("[Desktop Entry]\n", f);
    fputs("Type=Application\n", f);
    fputs("Name=Gimmick Audio Tool\n", f);
    fputs("Comment=Noise-filtered virtual microphone\n", f);
    fputs("Exec=\"", f);
    for (p = exe; *p; p++) {
        if (*p == '%') {
            fputs("%%", f);
        } else if (*p == '"' || *p == '`' || *p == '$') {
            fputs("\\\\", f);
            fputc(*p, f);
        } else if (*p == '\\') {
            fputs("\\\\\\\\", f);
        } else {
            fputc(*p, f);
        }
    }
    fputs("\"\n", f);
    fputs("Terminal=false\n", f);
    fputs("X-GNOME-Autostart-enabled=true\n", f);
    return ferror(f) ? -1 : 0;
}

int autostart_set(int on)
{
    char dir[AUTOSTART_PATH_MAX];
    char path[AUTOSTART_PATH_MAX + 64];
    char exe[AUTOSTART_PATH_MAX];
    FILE *f;
    int rc = 0;

    if (desktop_path(path, sizeof(path)) != 0)
        return -1;
    if (!on)
        return remove(path) == 0 || errno == ENOENT ? 0 : -1;
    if (file_exe_path(exe, sizeof(exe)) != 0)
        return -1;
    if (autostart_dir(dir, sizeof(dir)) != 0 || file_make_dirs(dir) != 0)
        return -1;
    f = file_open(path, 1);
    if (!f)
        return -1;
    if (write_desktop(f, exe) != 0)
        rc = -1;
    if (fclose(f) != 0)
        rc = -1;
    return rc;
}
