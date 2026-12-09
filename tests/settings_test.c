/*
 * settings.ini round-trip via GAT_SETTINGS_DIR, no audio devices:
 *  - load with no file gives the defaults (and reports success)
 *  - save + load returns every field unchanged ('=' inside names survives)
 *  - a second save replaces the file and leaves no temporary file behind
 *  - a malformed file keeps the defaults instead of failing
 *  - save creates the (nested) settings directory
 */
#include "test_util.h"

#include "util/file.h"
#include "util/settings.h"
#include "util/str.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check_defaults(const Settings *s)
{
    CHECK(s->input_name[0] == '\0', "default input.name \"%s\"", s->input_name);
    CHECK(s->input_api[0] == '\0', "default input.api \"%s\"", s->input_api);
    CHECK(s->output_name[0] == '\0', "default output.name \"%s\"", s->output_name);
    CHECK(s->output_api[0] == '\0', "default output.api \"%s\"", s->output_api);
    CHECK(s->language[0] == '\0', "default language \"%s\"", s->language);
    CHECK(s->minimize_to_tray == 0, "default minimize_to_tray %d", s->minimize_to_tray);
    CHECK(s->start_on_boot == 0, "default start_on_boot %d", s->start_on_boot);
    CHECK(s->auto_start_filter == 0, "default auto_start_filter %d", s->auto_start_filter);
    CHECK(s->filter_off == 0, "default filter_off %d", s->filter_off);
    CHECK(s->have_window_pos == 0, "default have_window_pos %d", s->have_window_pos);
}

int main(void)
{
    char dir[256], sub[300], mid[300], path[340], tmp[360];
    char *contents;
    Settings s, w;
    FILE *f;

    /* A nested, not-yet-existing dir: save() must create every level. */
    snprintf(dir, sizeof(dir), "settings-test-tmp-%lu", process_id());
    file_path_join(sub, sizeof(sub), dir, "a/b");
    file_path_join(path, sizeof(path), sub, "settings.ini");
    set_env("GAT_SETTINGS_DIR", sub);

    memset(&s, 0xAA, sizeof(s));
    CHECK(settings_load(&s) == 0, "load without file -> %d", -1);
    check_defaults(&s);

    memset(&w, 0, sizeof(w));
    str_copy(w.input_name, sizeof(w.input_name), "Mic One =x=");
    str_copy(w.input_api, sizeof(w.input_api), "WASAPI");
    str_copy(w.output_name, sizeof(w.output_name), "CABLE Input");
    str_copy(w.output_api, sizeof(w.output_api), "MME");
    str_copy(w.language, sizeof(w.language), "de");
    w.minimize_to_tray = 1;
    w.start_on_boot = 1;
    w.auto_start_filter = 1;
    w.filter_off = 1;
    w.window_x = -320;
    w.window_y = 40;
    w.have_window_pos = 1;
    CHECK(settings_save(&w) == 0, "settings_save failed");

    memset(&s, 0, sizeof(s));
    CHECK(settings_load(&s) == 0, "load after save failed");
    CHECK(strcmp(s.input_name, "Mic One =x=") == 0, "input.name -> \"%s\"", s.input_name);
    CHECK(strcmp(s.input_api, "WASAPI") == 0, "input.api -> \"%s\"", s.input_api);
    CHECK(strcmp(s.output_name, "CABLE Input") == 0, "output.name -> \"%s\"", s.output_name);
    CHECK(strcmp(s.output_api, "MME") == 0, "output.api -> \"%s\"", s.output_api);
    CHECK(strcmp(s.language, "de") == 0, "language -> \"%s\"", s.language);
    CHECK(s.minimize_to_tray == 1, "minimize_to_tray -> %d", s.minimize_to_tray);
    CHECK(s.start_on_boot == 1, "start_on_boot -> %d", s.start_on_boot);
    CHECK(s.auto_start_filter == 1, "auto_start_filter -> %d", s.auto_start_filter);
    CHECK(s.filter_off == 1, "filter_off -> %d", s.filter_off);
    CHECK(s.have_window_pos == 1 && s.window_x == -320 && s.window_y == 40,
          "window pos -> %d,%d (have %d)", s.window_x, s.window_y, s.have_window_pos);

    contents = file_read_all(path, 2048, NULL);
    CHECK(contents != NULL, "settings.ini missing at %s", path);
    if (contents) {
        CHECK(strstr(contents, "input.name=Mic One =x=\n") != NULL, "file: %s", contents);
        CHECK(strstr(contents, "auto_start_filter=1\n") != NULL, "file: %s", contents);
        CHECK(strstr(contents, "filter_off=1\n") != NULL, "file: %s", contents);
        free(contents);
    }

    /* A second save atomically replaces the file; the .tmp must not survive. */
    file_path_join(tmp, sizeof(tmp), sub, "settings.ini.tmp");
    str_copy(w.input_name, sizeof(w.input_name), "Mic Two");
    CHECK(settings_save(&w) == 0, "second settings_save failed");
    memset(&s, 0, sizeof(s));
    CHECK(settings_load(&s) == 0, "load after second save failed");
    CHECK(strcmp(s.input_name, "Mic Two") == 0, "replaced input.name -> \"%s\"", s.input_name);
    CHECK(!file_exists(tmp), "temporary file left behind at %s", tmp);

    /* Garbage replaces the file: unparseable values fall back to defaults. */
    f = file_open(path, 1);
    CHECK(f != NULL, "cannot rewrite %s", path);
    if (f) {
        fputs("not a settings file\n===\nlatency=weird\nwindow.x=abc\n"
              "minimize_to_tray=yes\nstart_on_boot=yes\nauto_start_filter=yes\nwindow.y\n",
              f);
        fclose(f);
    }
    memset(&s, 0xAA, sizeof(s));
    CHECK(settings_load(&s) == 0, "load of garbage file -> error");
    check_defaults(&s);

    /* A window coordinate outside the int range is rejected, keeping the defaults. */
    f = file_open(path, 1);
    CHECK(f != NULL, "cannot rewrite %s", path);
    if (f) {
        fputs("window.x=2147483648\nwindow.y=5\n", f);
        fclose(f);
    }
    memset(&s, 0xAA, sizeof(s));
    CHECK(settings_load(&s) == 0, "load of out-of-range file -> error");
    CHECK(s.have_window_pos == 0, "out-of-range window.x accepted (have %d, x %d)",
          s.have_window_pos, s.window_x);

    /* In-range coordinates parse into have_window_pos. */
    f = file_open(path, 1);
    CHECK(f != NULL, "cannot rewrite %s", path);
    if (f) {
        fputs("window.x=7\nwindow.y=5\n", f);
        fclose(f);
    }
    memset(&s, 0xAA, sizeof(s));
    CHECK(settings_load(&s) == 0, "load of window pos file -> error");
    CHECK(s.have_window_pos == 1 && s.window_x == 7 && s.window_y == 5,
          "window pos -> %d,%d (have %d)", s.window_x, s.window_y, s.have_window_pos);

    remove(path);
    rm_dir(sub);
    file_path_join(mid, sizeof(mid), dir, "a");
    rm_dir(mid);
    rm_dir(dir);

    TEST_SUMMARY("settings");
    printf("settings: defaults, round-trip and garbage-file OK\n");
    return 0;
}
