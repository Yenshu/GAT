#include "app_internal.h"

#include <string.h>

#include "platform/autostart.h"
#include "platform/dock.h"

void app_set_pinned(App *app, int on)
{
    if (on == app->pinned)
        return;
    app->pinned = on;
    app->was_focused = 0;
    if (on) {
        glfwGetWindowPos(app->win, &app->saved_x, &app->saved_y);
        app->have_pos = 1;
        glfwSetWindowAttrib(app->win, GLFW_DECORATED, GLFW_FALSE);
        dock_set_taskbar_hidden(app->win, 1);
        dock_to_corner(app->win);
    } else {
        glfwSetWindowAttrib(app->win, GLFW_DECORATED, GLFW_TRUE);
        dock_set_taskbar_hidden(app->win, 0);
        if (app->have_pos)
            glfwSetWindowPos(app->win, app->saved_x, app->saved_y);
    }
}

/* hidden -> show + focus; unfocused -> focus; focused -> hide. */
static void on_tray_activate(void *user)
{
    App *app = (App *)user;

    if (!glfwGetWindowAttrib(app->win, GLFW_VISIBLE) ||
        glfwGetWindowAttrib(app->win, GLFW_ICONIFIED)) {
        dock_to_corner(app->win);
        glfwRestoreWindow(app->win); /* also deminiaturizes on macOS */
        glfwShowWindow(app->win);
        glfwFocusWindow(app->win);
        app->uncollapse = 1;
    } else if (glfwGetWindowAttrib(app->win, GLFW_FOCUSED)) {
        glfwHideWindow(app->win);
    } else {
        glfwFocusWindow(app->win);
    }
}

static void on_tray_quit(void *user)
{
    App *app = (App *)user;

    glfwSetWindowShouldClose(app->win, GLFW_TRUE);
}

void app_apply_to_tray(App *app)
{
    if (app->to_tray) {
        TrayDesc desc;

        memset(&desc, 0, sizeof(desc));
        desc.tooltip = i18n_str(STR_WINDOW_TITLE);
        desc.quit_label = i18n_str(STR_QUIT);
        desc.on_activate = on_tray_activate;
        desc.on_quit = on_tray_quit;
        desc.user = app;
        app->tray = tray_create(&desc);
        if (!app->tray) {
            app->to_tray = 0;
            app_save_settings(app);
            return;
        }
        app_set_pinned(app, 1);
    } else {
        app_set_pinned(app, 0);
        tray_destroy(app->tray);
        app->tray = NULL;
    }
    app_save_settings(app);
}

void app_apply_autostart(App *app)
{
    if (autostart_set(app->boot) != 0)
        app->boot = autostart_enabled();
    app_save_settings(app);
}

void app_frame_housekeeping(App *app)
{
    /* Tray host died: show the window instead of stranding it invisible. */
    if (app->tray && tray_dead(app->tray)) {
        tray_destroy(app->tray);
        app->tray = NULL;
        app->to_tray = 0;
        app_set_pinned(app, 0);
        glfwShowWindow(app->win);
        app_save_settings(app);
    }
    if (app->to_tray && app->tray && glfwGetWindowAttrib(app->win, GLFW_VISIBLE) &&
        glfwGetWindowAttrib(app->win, GLFW_ICONIFIED))
        glfwHideWindow(app->win);
    /* The work area can change; hide on the focused -> unfocused edge. */
    if (app->pinned && glfwGetWindowAttrib(app->win, GLFW_VISIBLE) &&
        !glfwGetWindowAttrib(app->win, GLFW_ICONIFIED)) {
        int focused = glfwGetWindowAttrib(app->win, GLFW_FOCUSED);

        dock_to_corner(app->win);
        if (app->was_focused && !focused)
            glfwHideWindow(app->win);
        app->was_focused = focused;
    } else {
        app->was_focused = 0;
    }
}
