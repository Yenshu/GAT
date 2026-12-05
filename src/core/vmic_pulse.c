#define _POSIX_C_SOURCE 200112L

#include "vmic_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util/str.h"

int vmic_run(const char *cmd, char *buf, size_t size)
{
    char line[512];
    FILE *f = popen(cmd, "r");
    int got = 0;

    if (!f)
        return -1;
    if (buf && size)
        buf[0] = '\0';
    while (fgets(line, sizeof(line), f)) {
        if (!got && buf && size) {
            line[strcspn(line, "\r\n")] = '\0';
            str_copy(buf, size, line);
        }
        got = 1;
    }
    return pclose(f);
}

int vmic_pa_has(const char *kind, const char *name)
{
    char cmd[128], line[512];
    FILE *f;
    int found = 0;
    size_t len = strlen(name);

    snprintf(cmd, sizeof(cmd), "pactl list short %s 2>/dev/null", kind);
    f = popen(cmd, "r");
    if (!f)
        return 0;
    while (fgets(line, sizeof(line), f)) {
        char *tab = strchr(line, '\t');

        if (tab && strncmp(tab + 1, name, len) == 0 && tab[1 + len] == '\t')
            found = 1;
    }
    pclose(f);
    return found;
}

int vmic_load_module(const char *args)
{
    char cmd[512], out[64];
    char *end;
    long id;

    snprintf(cmd, sizeof(cmd), "pactl load-module %s 2>/dev/null", args);
    if (vmic_run(cmd, out, sizeof(out)) != 0)
        return -1;
    id = strtol(out, &end, 10);
    return (end == out || id < 0) ? -1 : (int)id;
}

int vmic_unload_module(int *id)
{
    char cmd[64];
    int rc;

    if (*id < 0)
        return 0;
    snprintf(cmd, sizeof(cmd), "pactl unload-module %d >/dev/null 2>&1", *id);
    rc = vmic_run(cmd, NULL, 0) == 0 ? 0 : -1;
    *id = -1;
    return rc;
}

static int module_arg_has(const char *args, const char *key, const char *name)
{
    char token[128];
    const char *p = args;
    size_t len;

    if (snprintf(token, sizeof(token), "%s=%s", key, name) >= (int)sizeof(token))
        return 0;
    len = strlen(token);
    while ((p = strstr(p, token))) {
        char end = p[len];

        if ((p == args || p[-1] == ' ' || p[-1] == '\t') &&
            (end == '\0' || end == ' ' || end == '\t' || end == '\r' || end == '\n'))
            return 1;
        p += len;
    }
    return 0;
}

/* First module whose arguments name the device and carry VMIC_OWNER_PROP, or -1. */
static int owned_module_id(const char *module_name, const char *name_key,
                           const char *device_name)
{
    char line[2048];
    FILE *f = popen("LC_ALL=C pactl list modules 2>/dev/null", "r");
    size_t module_len = strlen(module_name);
    int id = -1, current = -1, matches = 0, owned = 0;

    if (!f)
        return -1;
    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, "Module #", 8) == 0) {
            if (current >= 0 && matches && owned) {
                id = current;
                break;
            }
            current = (int)strtol(line + 8, NULL, 10);
            matches = owned = 0;
        } else if (strncmp(line, "\tName: ", 7) == 0) {
            matches = strncmp(line + 7, module_name, module_len) == 0 &&
                      line[7 + module_len] == '\n';
        } else if (strncmp(line, "\tArgument: ", 11) == 0) {
            owned = strstr(line, VMIC_OWNER_PROP "=") != NULL &&
                    module_arg_has(line, name_key, device_name);
        }
    }
    if (id < 0 && current >= 0 && matches && owned)
        id = current;
    pclose(f);
    return id;
}

int vmic_unload_owned(const char *module_name, const char *name_key, const char *device_name)
{
    int failed = 0, count = 0, id;

    while (count < 32 && (id = owned_module_id(module_name, name_key, device_name)) >= 0) {
        count++;
        if (vmic_unload_module(&id) != 0)
            failed = 1;
    }
    return failed || count == 32 ? -1 : 0;
}

int vmic_other_source(char *buf, size_t size)
{
    char line[512];
    FILE *f = popen("pactl list short sources 2>/dev/null", "r");
    int rc = -1;

    if (!f)
        return -1;
    while (fgets(line, sizeof(line), f)) {
        char *name = strchr(line, '\t'), *end;
        size_t len;

        if (rc == 0 || !name || !(end = strchr(++name, '\t')))
            continue;
        *end = '\0';
        len = strlen(name);
        if (strcmp(name, VMIC_SOURCE) == 0 ||
            (len >= 8 && strcmp(name + len - 8, ".monitor") == 0))
            continue;
        str_copy(buf, size, name);
        rc = 0;
    }
    pclose(f);
    return rc;
}

int vmic_default_source(char *buf, size_t size)
{
    static const char key[] = "Default Source: ";
    char line[512];
    FILE *f = popen("LC_ALL=C pactl info 2>/dev/null", "r");
    int rc = -1;

    if (!f)
        return -1;
    while (fgets(line, sizeof(line), f)) {
        if (rc != 0 && strncmp(line, key, sizeof(key) - 1) == 0) {
            line[strcspn(line, "\r\n")] = '\0';
            str_copy(buf, size, line + sizeof(key) - 1);
            rc = buf[0] ? 0 : -1;
        }
    }
    pclose(f);
    return rc;
}
