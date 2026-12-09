#include "settings.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "file.h"
#include "str.h"
#include "settings_internal.h"

/* Copies src minus CR/LF, so a value can never break the line-based format. */
static void sanitize(char *dst, size_t size, const char *src)
{
    size_t n = 0;

    if (!src)
        src = "";
    while (*src && n + 1 < size) {
        if (*src != '\r' && *src != '\n')
            dst[n++] = *src;
        src++;
    }
    dst[n] = '\0';
}

/* 0 when the whole value is a valid long inside the int range, stored into *out. */
static int parse_long(const char *s, long *out)
{
    char *end;
    long v;

    if (!*s)
        return -1;
    errno = 0;
    v = strtol(s, &end, 10);
    if (errno == ERANGE || *end != '\0' || v < INT_MIN || v > INT_MAX)
        return -1;
    *out = v;
    return 0;
}

/* "0"/"1" -> *out; anything else leaves it at the default. */
static void parse_bool(const char *s, int *out)
{
    if ((s[0] == '0' || s[0] == '1') && s[1] == '\0')
        *out = s[0] - '0';
}

void settings_defaults(Settings *s)
{
    memset(s, 0, sizeof(*s));
}

int settings_load(Settings *s)
{
    char path[SETTINGS_PATH_MAX + 64];
    char line[SETTINGS_PATH_MAX];
    FILE *f;
    int got_x = 0, got_y = 0;

    settings_defaults(s);
    if (settings_file_path(path, sizeof(path)) != 0)
        return -1;
    f = file_open(path, 0);
    if (!f)
        return errno == ENOENT ? 0 : -1;
    while (fgets(line, sizeof(line), f)) {
        char *eq, *val;
        size_t len = strlen(line);
        long v;

        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
            line[--len] = '\0';
        if (!line[0] || line[0] == '#')
            continue;
        eq = strchr(line, '=');
        if (!eq)
            continue;
        *eq = '\0';
        val = eq + 1;
        if (strcmp(line, "input.name") == 0)
            str_copy(s->input_name, sizeof(s->input_name), val);
        else if (strcmp(line, "input.api") == 0)
            str_copy(s->input_api, sizeof(s->input_api), val);
        else if (strcmp(line, "output.name") == 0)
            str_copy(s->output_name, sizeof(s->output_name), val);
        else if (strcmp(line, "output.api") == 0)
            str_copy(s->output_api, sizeof(s->output_api), val);
        else if (strcmp(line, "language") == 0) {
            if (strlen(val) < sizeof(s->language))
                str_copy(s->language, sizeof(s->language), val);
        } else if (strcmp(line, "minimize_to_tray") == 0) {
            parse_bool(val, &s->minimize_to_tray);
        } else if (strcmp(line, "start_on_boot") == 0) {
            parse_bool(val, &s->start_on_boot);
        } else if (strcmp(line, "auto_start_filter") == 0) {
            parse_bool(val, &s->auto_start_filter);
        } else if (strcmp(line, "filter_off") == 0) {
            parse_bool(val, &s->filter_off);
        } else if (strcmp(line, "window.x") == 0) {
            if (parse_long(val, &v) == 0) {
                s->window_x = (int)v;
                got_x = 1;
            }
        } else if (strcmp(line, "window.y") == 0) {
            if (parse_long(val, &v) == 0) {
                s->window_y = (int)v;
                got_y = 1;
            }
        }
    }
    s->have_window_pos = got_x && got_y;
    if (ferror(f)) {
        fclose(f);
        return -1;
    }
    fclose(f);
    return 0;
}

/*
 * Writes to settings.ini.tmp next to the real file and atomically replaces
 * it, so a crash mid-save can never truncate the settings. The temporary
 * file is removed again when the write or the replace fails.
 */
int settings_save(const Settings *s)
{
    char dir[SETTINGS_PATH_MAX];
    char path[SETTINGS_PATH_MAX + 64];
    char tmp[SETTINGS_PATH_MAX + 64];
    char in_name[SETTINGS_NAME_MAX], in_api[SETTINGS_API_MAX];
    char out_name[SETTINGS_NAME_MAX], out_api[SETTINGS_API_MAX];
    char lang[SETTINGS_LANG_MAX];
    FILE *f;
    int rc = 0;

    if (settings_dir(dir, sizeof(dir)) != 0)
        return -1;
    if (file_make_dirs(dir) != 0)
        return -1;
    if (file_path_join(path, sizeof(path), dir, SETTINGS_FILE) != 0 ||
        file_path_join(tmp, sizeof(tmp), dir, SETTINGS_FILE ".tmp") != 0)
        return -1;
    f = file_open(tmp, 1);
    if (!f)
        return -1;
    sanitize(in_name, sizeof(in_name), s->input_name);
    sanitize(in_api, sizeof(in_api), s->input_api);
    sanitize(out_name, sizeof(out_name), s->output_name);
    sanitize(out_api, sizeof(out_api), s->output_api);
    sanitize(lang, sizeof(lang), s->language);
    fprintf(f, "# Gimmick Audio Tool settings\n");
    fprintf(f, "version=1\n");
    fprintf(f, "input.name=%s\n", in_name);
    fprintf(f, "input.api=%s\n", in_api);
    fprintf(f, "output.name=%s\n", out_name);
    fprintf(f, "output.api=%s\n", out_api);
    fprintf(f, "language=%s\n", lang);
    fprintf(f, "minimize_to_tray=%d\n", s->minimize_to_tray ? 1 : 0);
    fprintf(f, "start_on_boot=%d\n", s->start_on_boot ? 1 : 0);
    fprintf(f, "auto_start_filter=%d\n", s->auto_start_filter ? 1 : 0);
    fprintf(f, "filter_off=%d\n", s->filter_off ? 1 : 0);
    if (s->have_window_pos)
        fprintf(f, "window.x=%d\nwindow.y=%d\n", s->window_x, s->window_y);
    if (ferror(f))
        rc = -1;
    if (fclose(f) != 0)
        rc = -1;
    if (rc == 0)
        rc = file_replace(path, tmp);
    if (rc != 0)
        file_remove(tmp);
    return rc;
}
