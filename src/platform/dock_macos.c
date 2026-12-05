#include "dock.h"

void dock_set_taskbar_hidden(GLFWwindow *win, int hidden)
{
    /* The Dock entry belongs to the process, not the window; it stays. */
    (void)win;
    (void)hidden;
}
