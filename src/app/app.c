#include "app.h"

#include <math.h>
#include <signal.h>
#include <stdio.h>

#include "nuklear/nk_config.h"
#include "nuklear.h"
#include "nuklear_glfw_gl2.h"

#include "app_internal.h"
#include "platform/autostart.h"
#include "i18n/i18n.h"
#include "app/licenses/licenses.h"
#include "platform/instance.h"
#include "platform/tray.h"
#include "platform/os.h"
#include "ui.h"
#include "util/str.h"

/* The one App instance, run by ui_run(); the UI-wide getters below read it. */
static App g_app = {.scale = 1.0f, .raster_scale = 1.0f};

float ui_scale(void)
{
    return g_app.scale;
}

float ui_round(float v)
{
    return roundf(v);
}

float ui_px(float v)
{
    return ui_round(v * g_app.scale);
}

const struct nk_user_font *ui_font_semibold(void)
{
    return g_app.font_semibold;
}

const struct nk_user_font *ui_font_label(void)
{
    return g_app.font_label;
}

const struct nk_user_font *ui_font_icon(void)
{
    return g_app.font_icon;
}

static volatile sig_atomic_t g_quit = 0;

static void on_signal(int sig)
{
    (void)sig;
    g_quit = 1;
}

static void on_glfw_error(int code, const char *desc)
{
    fprintf(stderr, "GLFW error %d: %s\n", code, desc);
}

void app_apply_saved_language(void)
{
    Settings settings;
    int lang;

    settings_load(&settings);
    lang = i18n_lang_from_code(settings.language);
    if (lang >= 0)
        i18n_set_lang((I18nLang)lang);
}

void app_render(GLFWwindow *win)
{
    int fb_w, fb_h;

    glfwGetFramebufferSize(win, &fb_w, &fb_h);
    glViewport(0, 0, fb_w, fb_h);
    glClearColor(0.173f, 0.231f, 0.345f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    nk_glfw3_render(NK_ANTI_ALIASING_ON);
    glfwSwapBuffers(win);
}

int ui_run(void)
{
    Settings settings;
    GLFWwindow *win;
    struct nk_context *ctx;
    int width, height;
    int rc = 0;

    /* Saved language applies before the window is created, so the title matches. */
    app_apply_saved_language();
    settings_load(&settings);
    /* One copy of the app at a time. */
    if (!instance_acquire()) {
        fprintf(stderr, "%s\n", i18n_str(STR_ALREADY_RUNNING));
        os_show_info(i18n_str(STR_WINDOW_TITLE), i18n_str(STR_ALREADY_RUNNING));
        return 1;
    }
    glfwSetErrorCallback(on_glfw_error);
    win = app_init_window(&g_app, &settings);
    if (!win) {
        instance_release();
        return 1;
    }
    ctx = app_init_nuklear(&g_app, win);

    g_app.out_sel = -1;
    g_app.lang = i18n_lang();
    str_copy(g_app.in_name, sizeof(g_app.in_name), settings.input_name);
    str_copy(g_app.in_api, sizeof(g_app.in_api), settings.input_api);
    str_copy(g_app.out_name, sizeof(g_app.out_name), settings.output_name);
    str_copy(g_app.out_api, sizeof(g_app.out_api), settings.output_api);
    g_app.filter_on = !settings.filter_off;
    g_app.auto_start = settings.auto_start_filter;
    g_app.vmic.sink_module = g_app.vmic.source_module = -1;
    g_app.engine = engine_create();
    if (!g_app.engine) {
        fprintf(stderr, "%s\n", i18n_str(STR_OUT_OF_MEMORY));
        rc = 1;
        goto out;
    }
    engine_set_log(g_app.engine, app_on_log, &g_app);
    engine_set_enabled(g_app.engine, g_app.filter_on);
    g_app.win = win;
    /* Both fall back to the arrow when the platform lacks the shape. */
    g_app.hand_cursor = glfwCreateStandardCursor(GLFW_HAND_CURSOR);
    g_app.no_cursor = glfwCreateStandardCursor(GLFW_NOT_ALLOWED_CURSOR);
    g_app.tray_avail = tray_available();
    g_app.to_tray = settings.minimize_to_tray && g_app.tray_avail;
    /* Off unless opted in: a stale login entry is removed, not adopted. */
    g_app.boot = settings.start_on_boot;
    if (autostart_set(g_app.boot) != 0)
        g_app.boot = autostart_enabled();
    /* Before auto-start, so a signal during it still runs the vmic cleanup below. */
    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);
#ifdef SIGHUP
    signal(SIGHUP, on_signal);
#endif
    if (vmic_cleanup_stale() == VMIC_FAILED)
        app_on_log(&g_app, i18n_str(STR_LOG_VMIC_REMOVE));
    app_enumerate(&g_app);
    if (g_app.auto_start && g_app.in_sel >= 0 && !g_app.out_missing)
        app_start(&g_app);
    if (g_app.to_tray)
        app_apply_to_tray(&g_app);

    g_app.last_frame = glfwGetTime();
    while (!glfwWindowShouldClose(win) && !g_quit) {
        double now;

        glfwWaitEventsTimeout(0.1);
        now = glfwGetTime();
        g_app.frame_dt = (float)(now - g_app.last_frame);
        if (g_app.frame_dt < 0.0f)
            g_app.frame_dt = 0.0f;
        else if (g_app.frame_dt > 1.0f)
            g_app.frame_dt = 1.0f;
        g_app.last_frame = now;
        tray_poll(g_app.tray);
        app_frame_housekeeping(&g_app);
        if (g_app.running) {
            engine_stats(g_app.engine, &g_app.stats);
            if (!g_app.stats.running)
                app_stop(&g_app, i18n_str(STR_STREAM_STOPPED));
        }
        if (glfwGetWindowAttrib(win, GLFW_VISIBLE)) {
            nk_glfw3_new_frame();
            glfwGetWindowSize(win, &width, &height);
            app_draw(ctx, &g_app, width, height);
            glfwSetCursor(win, g_app.cursor.no ? g_app.no_cursor :
                          g_app.cursor.hand ? g_app.hand_cursor : NULL);
            app_render(win);
        }
        if (g_app.lang != i18n_lang()) {
            g_app.lang = i18n_lang();
            glfwSetWindowTitle(win, i18n_str(STR_WINDOW_TITLE));
        }
        if (g_app.refresh_pending) {
            g_app.refresh_pending = 0;
            app_refresh(&g_app);
        }
    }

    app_save_settings(&g_app);
out:
    tray_destroy(g_app.tray);
    if (g_app.engine)
        engine_stop(g_app.engine);
    app_release_vmic(&g_app);
    engine_free(g_app.engine);
    licenses_free();
    nk_glfw3_shutdown();
    glfwDestroyCursor(g_app.hand_cursor);
    glfwDestroyCursor(g_app.no_cursor);
    glfwDestroyWindow(win);
    glfwTerminate();
    instance_release();
    return rc;
}
