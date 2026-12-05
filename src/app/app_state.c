#include "app_internal.h"

#include <stdio.h>
#include <string.h>

#include "util/settings.h"
#include "util/str.h"

static void trim_newlines(char *s)
{
    size_t len, skip = strspn(s, "\n");

    memmove(s, s + skip, strlen(s + skip) + 1);
    len = strlen(s);
    while (len > 0 && s[len - 1] == '\n')
        s[--len] = '\0';
}

void app_on_log(void *user, const char *msg)
{
    App *app = (App *)user;
    char line[1024];
    size_t len = strlen(app->notice);

    fputs(msg, stderr);
    str_copy(line, sizeof(line), msg);
    trim_newlines(line);
    if (!line[0])
        return;
    snprintf(app->notice + len, sizeof(app->notice) - len, "%s%s", len ? "\n" : "", line);
}

void app_save_settings(App *app)
{
    Settings s;

    memset(&s, 0, sizeof(s));
    str_copy(s.input_name, sizeof(s.input_name), app->in_name);
    str_copy(s.input_api, sizeof(s.input_api), app->in_api);
    str_copy(s.output_name, sizeof(s.output_name), app->out_name);
    str_copy(s.output_api, sizeof(s.output_api), app->out_api);
    str_copy(s.language, sizeof(s.language), i18n_lang_code(i18n_lang()));
    s.minimize_to_tray = app->to_tray;
    s.start_on_boot = app->boot;
    s.auto_start_filter = app->auto_start;
    s.filter_off = !app->filter_on;
    if (app->pinned && app->have_pos) {
        s.window_x = app->saved_x;
        s.window_y = app->saved_y;
        s.have_window_pos = 1;
    } else if (app->win) {
        glfwGetWindowPos(app->win, &s.window_x, &s.window_y);
        s.have_window_pos = 1;
    }
    settings_save(&s);
}

void app_refresh(App *app)
{
    app->notice[0] = '\0';
    engine_shutdown(app->engine);
    app_release_vmic(app);
    app_enumerate(app);
    if (app->ndev > 0)
        snprintf(app->status, sizeof(app->status), i18n_str(STR_DEV_COUNT), app->ndev);
    else if (!app->status[0])
        str_copy(app->status, sizeof(app->status), i18n_str(STR_NO_DEVICES));
}

void app_start(App *app)
{
    PaDeviceIndex in_dev, out_dev;
    char err[1024];

    in_dev = app->devs[app->in_sel].index;
    app->mic[0] = '\0';
    if (engine_check(app->engine, in_dev, 1, err, sizeof(err)) != 0)
        goto fail;
    if (app->out_missing) {
        snprintf(err, sizeof(err), i18n_str(STR_ERR_OUTPUT_UNAVAILABLE), app->out_name);
        goto fail;
    }
    if (app->out_sel < 0) {
        if (engine_auto_output(app->engine, &app->vmic, in_dev, &out_dev, app->mic,
                               sizeof(app->mic), err, sizeof(err)) != 0)
            goto fail;
    } else {
        out_dev = app->devs[app->out_sel].index;
        if (engine_check(app->engine, out_dev, 0, err, sizeof(err)) != 0)
            goto fail;
    }
    if (engine_start(app->engine, in_dev, out_dev, err, sizeof(err)) != 0)
        goto fail;
    app->running = 1;
    snprintf(app->status, sizeof(app->status), i18n_str(STR_STREAMING_GUI),
             Pa_GetDeviceInfo(in_dev)->name, Pa_GetDeviceInfo(out_dev)->name);
    if (app->mic[0]) {
        /* The virtual mic is only useful once selected in the other app: say so. */
        char hint[640];
        size_t pos = strlen(app->status);

        snprintf(hint, sizeof(hint), i18n_str(STR_SELECT_MIC_GUI), app->mic);
        str_append(app->status, sizeof(app->status), &pos, " ");
        str_append(app->status, sizeof(app->status), &pos, hint);
    }
    return;

fail:
    engine_stop(app->engine);
    app_release_vmic(app);
    app->mic[0] = '\0';
    str_copy(app->status, sizeof(app->status), err);
}

void app_release_vmic(App *app)
{
    if (vmic_destroy(&app->vmic) != 0)
        app_on_log(app, i18n_str(STR_LOG_VMIC_REMOVE));
    vmic_reset_env(&app->vmic);
}

void app_stop(App *app, const char *status)
{
    engine_stop(app->engine);
    app_release_vmic(app);
    app->running = 0;
    app->mic[0] = '\0';
    memset(&app->stats, 0, sizeof(app->stats));
    str_copy(app->status, sizeof(app->status), status);
}
