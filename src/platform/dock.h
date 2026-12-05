#ifndef GAT_DOCK_H
#define GAT_DOCK_H

#include <GLFW/glfw3.h>

/*
 * Window docking for the GUI's "Minimize to tray" pinned mode (Mullvad-style):
 * the borderless window sits in the bottom-right corner of the screen and
 * leaves the taskbar entirely. Only called from the UI thread.
 */

/*
 * Moves the window into the bottom-right corner of the primary monitor's
 * work area (the area not covered by taskbars/panels). Safe to call every
 * frame; GLFW turns a no-op SetWindowPos into one. No-op without a monitor.
 */
void dock_to_corner(GLFWwindow *win);

/*
 * hidden=1 removes the window from the taskbar/alt-tab (a tray popup like
 * Mullvad's pinned app): WS_EX_TOOLWINDOW on Windows, _NET_WM_STATE
 * SKIP_TASKBAR on X11, a no-op on macOS (the Dock entry can't be removed
 * per-window). hidden=0 restores the normal entry. Must be called after any
 * glfwSetWindowAttrib(GLFW_DECORATED) change, which rewrites the styles.
 */
void dock_set_taskbar_hidden(GLFWwindow *win, int hidden);

#endif
