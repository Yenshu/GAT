#include "os.h"

#include <stdio.h>
#include <stdlib.h>

#include <GLFW/glfw3.h>

#include "util/str.h"

void os_attach_parent_console(void)
{
}

void os_show_info(const char *title, const char *message)
{
    (void)title;
    (void)message;
}

void os_open_url(const char *url)
{
    char cmd[1024];
    size_t pos = 0;

    if (str_append(cmd, sizeof(cmd), &pos, "open \"") != 0)
        return;
    if (str_append(cmd, sizeof(cmd), &pos, url) != 0 ||
        str_append(cmd, sizeof(cmd), &pos, "\" >/dev/null 2>&1 &") != 0)
        return;
    if (system(cmd) == -1)
        fputs("could not start a browser\n", stderr);
}

void os_glfw_init_hints(void)
{
    glfwInitHint(GLFW_COCOA_MENUBAR, GLFW_FALSE);
}

float os_initial_layout_scale(float content_scale)
{
    (void)content_scale;
    return 1.0f;
}
