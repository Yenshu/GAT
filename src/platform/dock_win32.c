#include "dock.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dwmapi.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>

void dock_set_taskbar_hidden(GLFWwindow *win, int hidden)
{
    HWND hwnd = glfwGetWin32Window(win);
    LONG style;

    if (!hwnd)
        return;
    style = GetWindowLongW(hwnd, GWL_EXSTYLE);
    if (hidden)
        style = (style & ~WS_EX_APPWINDOW) | WS_EX_TOOLWINDOW;
    else
        style = (style & ~WS_EX_TOOLWINDOW) | WS_EX_APPWINDOW;
    SetWindowLongW(hwnd, GWL_EXSTYLE, style);
    /* Extending the frame 1 px into the client area gives the borderless
     * window a DWM drop shadow (invisible glass, no resizable border). */
    if (hidden) {
        MARGINS m = {0, 0, 0, 1};

        DwmExtendFrameIntoClientArea(hwnd, &m);
    }
    SetWindowPos(hwnd, NULL, 0, 0, 0, 0,
                 SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER |
                     SWP_NOACTIVATE);
}
