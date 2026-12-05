#include "settings_internal.h"

#include "file.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if !defined(__APPLE__)
/*
 * Reads XDG_DOCUMENTS_DIR out of user-dirs.dirs ("$HOME/Documents" or an
 * absolute path, possibly quoted). Non-zero when not configured.
 */
static int xdg_documents(char *buf, size_t size)
{
    const char *home = getenv("HOME");
    const char *cfg = getenv("XDG_CONFIG_HOME");
    char path[SETTINGS_PATH_MAX], line[1024];
    FILE *f;

    if (!home || !*home)
        return -1;
    if (cfg && *cfg)
        snprintf(path, sizeof(path), "%s/user-dirs.dirs", cfg);
    else
        snprintf(path, sizeof(path), "%s/.config/user-dirs.dirs", home);
    f = file_open(path, 0);
    if (!f)
        return -1;
    while (fgets(line, sizeof(line), f)) {
        const char *v;
        size_t n;

        if (strncmp(line, "XDG_DOCUMENTS_DIR=", 18) != 0)
            continue;
        v = line + 18;
        while (*v == ' ' || *v == '\t' || *v == '"')
            v++;
        n = strlen(v);
        while (n > 0 && (v[n - 1] == '\n' || v[n - 1] == '\r' || v[n - 1] == '"' ||
                         v[n - 1] == ' ' || v[n - 1] == '\t'))
            n--;
        if (n >= 5 && strncmp(v, "$HOME", 5) == 0 && (v[5] == '/' || n == 5))
            snprintf(buf, size, "%s%.*s", home, (int)(n - 5), v + 5);
        else if (n > 0 && v[0] == '/')
            snprintf(buf, size, "%.*s", (int)n, v);
        else {
            fclose(f);
            return -1;
        }
        fclose(f);
        return buf[0] ? 0 : -1;
    }
    fclose(f);
    return -1;
}
#endif

int settings_documents_dir(char *buf, size_t size)
{
    const char *home = getenv("HOME");

#if !defined(__APPLE__)
    if (xdg_documents(buf, size) == 0)
        return 0;
#endif
    if (!home || !*home)
        return -1;
    snprintf(buf, size, "%s/Documents", home);
    return 0;
}
