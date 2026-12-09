#include "autostart.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util/file.h"

/*
 * LaunchAgents: launchd loads every plist in ~/Library/LaunchAgents at
 * login and runs its ProgramArguments (RunAtLoad). The label follows the
 * settings dir's "Gimmick" naming.
 */
#define PLIST_DIR "/Library/LaunchAgents"
#define PLIST_LABEL "com.gimmick.audio.tool"
#define PLIST_NAME PLIST_LABEL ".plist"
#define PLIST_PATH_MAX 1024

/* ~/Library/LaunchAgents (no trailing slash); -1 on failure. */
static int plist_dir(char *buf, size_t size)
{
    const char *home = getenv("HOME");
    int n;

    if (!home || !*home)
        return -1;
    n = snprintf(buf, size, "%s%s", home, PLIST_DIR);
    return (n > 0 && (size_t)n < size) ? 0 : -1;
}

/* ~/Library/LaunchAgents/<name>; -1 on failure. */
static int plist_path(char *buf, size_t size)
{
    char dir[PLIST_PATH_MAX];

    if (plist_dir(dir, sizeof(dir)) != 0)
        return -1;
    return file_path_join(buf, size, dir, PLIST_NAME);
}

int autostart_enabled(void)
{
    char path[PLIST_PATH_MAX + 64];

    if (plist_path(path, sizeof(path)) != 0)
        return 0;
    return file_exists(path);
}

static void fputs_xml(const char *s, FILE *f)
{
    for (; *s; s++) {
        switch (*s) {
        case '&':
            fputs("&amp;", f);
            break;
        case '<':
            fputs("&lt;", f);
            break;
        case '>':
            fputs("&gt;", f);
            break;
        default:
            fputc(*s, f);
        }
    }
}

static int write_plist(FILE *f, const char *exe)
{
    fputs("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n", f);
    fputs("<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" "
          "\"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n", f);
    fputs("<plist version=\"1.0\">\n<dict>\n", f);
    fputs("\t<key>Label</key>\n\t<string>" PLIST_LABEL "</string>\n", f);
    fputs("\t<key>ProgramArguments</key>\n\t<array>\n\t\t<string>", f);
    fputs_xml(exe, f);
    fputs("</string>\n\t</array>\n", f);
    fputs("\t<key>RunAtLoad</key>\n\t<true/>\n", f);
    fputs("</dict>\n</plist>\n", f);
    return ferror(f) ? -1 : 0;
}

int autostart_set(int on)
{
    char path[PLIST_PATH_MAX + 64], dir[PLIST_PATH_MAX], exe[PLIST_PATH_MAX];
    FILE *f;
    int rc = 0;

    if (plist_path(path, sizeof(path)) != 0)
        return -1;
    if (!on)
        return remove(path) == 0 || errno == ENOENT ? 0 : -1;
    if (file_exe_path(exe, sizeof(exe)) != 0)
        return -1;
    if (plist_dir(dir, sizeof(dir)) != 0 || file_make_dirs(dir) != 0)
        return -1;
    f = file_open(path, 1);
    if (!f)
        return -1;
    if (write_plist(f, exe) != 0)
        rc = -1;
    if (fclose(f) != 0)
        rc = -1;
    return rc;
}
