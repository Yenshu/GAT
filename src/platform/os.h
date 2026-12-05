#ifndef GAT_OS_H
#define GAT_OS_H

/*
 * Small desktop-OS integrations shared by the GUI. The implementations live
 * in os_win32.c, os_macos.c and os_linux.c; functions are no-ops where the
 * platform has no equivalent. UI thread only.
 */

/* Attach to the parent console for --help/--version output (Windows only). */
void os_attach_parent_console(void);

/* Shows an informational desktop popup where the platform has one. */
void os_show_info(const char *title, const char *message);

/* Opens url in the system browser; urls are compile-time constants. */
void os_open_url(const char *url);

/* Applies platform-specific GLFW init hints before glfwInit(). */
void os_glfw_init_hints(void);

/* Initial layout scale for a monitor content scale (macOS uses logical coordinates). */
float os_initial_layout_scale(float content_scale);

#endif
