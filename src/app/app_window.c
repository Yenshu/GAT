#include "app_internal.h"

#include <stdio.h>
#include <stdlib.h>

#include "assets/icon.h"
#include "i18n/i18n.h"
#include "platform/os.h"
#include "ui.h"

static int pos_on_screen(int x, int y)
{
    GLFWmonitor **monitors;
    int i, count = 0;

    monitors = glfwGetMonitors(&count);
    for (i = 0; i < count; i++) {
        int wx, wy, ww, wh;

        glfwGetMonitorWorkarea(monitors[i], &wx, &wy, &ww, &wh);
        if (x >= wx && x < wx + ww && y >= wy && y < wy + wh)
            return 1;
    }
    return 0;
}

/* Until the real window can be measured, approximate the layout scale. macOS
 * uses logical window coordinates, so its framebuffer ratio cancels the content
 * scale there; Windows and X11 use pixel-sized window coordinates. */
static void guess_initial_scale(App *app)
{
    float sx = 1.0f, sy = 1.0f;
    GLFWmonitor *mon = glfwGetPrimaryMonitor();

    if (mon)
        glfwGetMonitorContentScale(mon, &sx, &sy);
    if (sx <= 0.0f)
        sx = 1.0f;
    app->raster_scale = sx;
    app->scale = os_initial_layout_scale(sx);
}

/* Nuklear works in window coordinates. The layout therefore scales by
 * content/framebuffer, while the font atlas rasterizes at the full content
 * scale. On Windows both scales are the same; on Retina macOS the layout scale
 * is 1 and the font is baked at 2x instead of being upscaled later. */
static void measure_window_scale(App *app, GLFWwindow *win)
{
    float cx = 1.0f, cy = 1.0f, fb_scale;
    int ww = 0, wh = 0, fbw = 0, fbh = 0;

    glfwGetWindowContentScale(win, &cx, &cy);
    glfwGetWindowSize(win, &ww, &wh);
    glfwGetFramebufferSize(win, &fbw, &fbh);
    if (cx <= 0.0f || cy <= 0.0f || ww <= 0 || wh <= 0 || fbw <= 0 || fbh <= 0)
        return;
    fb_scale = (float)fbw / (float)ww;
    if (fb_scale > 0.0f) {
        app->scale = cx / fb_scale;
        app->raster_scale = cx;
    }
}

static void resize_for_layout_scale(GLFWwindow *win)
{
    int cur_w = 0, cur_h = 0;
    int width = (int)SC(WINDOW_WIDTH);
    int height = (int)SC(WINDOW_HEIGHT);

    glfwGetWindowSize(win, &cur_w, &cur_h);
    if (cur_w != width || cur_h != height)
        glfwSetWindowSize(win, width, height);
}

GLFWwindow *app_init_window(App *app, const Settings *settings)
{
    GLFWwindow *win;

    os_glfw_init_hints();
    if (!glfwInit()) {
        fprintf(stderr, "%s\n", i18n_str(STR_NO_DISPLAY));
        return NULL;
    }
    guess_initial_scale(app);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    win = glfwCreateWindow((int)SC(WINDOW_WIDTH), (int)SC(WINDOW_HEIGHT),
                           i18n_str(STR_WINDOW_TITLE), NULL, NULL);
    if (!win) {
        fprintf(stderr, "%s\n", i18n_str(STR_NO_GL));
        glfwTerminate();
        return NULL;
    }
    /* Restore the position only when it still lands on a real monitor. */
    if (settings->have_window_pos && pos_on_screen(settings->window_x, settings->window_y))
        glfwSetWindowPos(win, settings->window_x, settings->window_y);
    glfwPollEvents(); /* apply a pending DPI change after restoring the position */
    measure_window_scale(app, win);
    resize_for_layout_scale(win);
    {
        GLFWimage icons[4];
        static const int icon_sizes[4] = {16, 24, 32, 48};
        int i, nicons = 0;

        for (i = 0; i < 4; i++) {
            icons[nicons].width = icons[nicons].height = icon_sizes[i];
            icons[nicons].pixels = icon_rgba(icon_sizes[i]);
            nicons += icons[nicons].pixels != NULL;
        }
        if (nicons)
            glfwSetWindowIcon(win, nicons, icons);
        for (i = 0; i < nicons; i++)
            free(icons[i].pixels);
    }
    glfwMakeContextCurrent(win);
    glfwSwapInterval(1);
    return win;
}
