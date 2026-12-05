#include "dock.h"

void dock_to_corner(GLFWwindow *win)
{
    GLFWmonitor *monitor;
    int wx, wy, ww, wh, width, height, x, y;

    monitor = glfwGetPrimaryMonitor();
    if (!monitor)
        return;
    glfwGetMonitorWorkarea(monitor, &wx, &wy, &ww, &wh);
    glfwGetWindowSize(win, &width, &height);
    x = wx + ww - width;
    y = wy + wh - height;
    if (x < wx)
        x = wx;
    if (y < wy)
        y = wy;
    glfwSetWindowPos(win, x, y);
}
