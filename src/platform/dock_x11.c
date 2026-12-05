#include "dock.h"

#include <string.h>

#define GLFW_EXPOSE_NATIVE_X11
#include <GLFW/glfw3native.h>

void dock_set_taskbar_hidden(GLFWwindow *win, int hidden)
{
    Display *dpy = glfwGetX11Display();
    Window w = glfwGetX11Window(win);
    XClientMessageEvent ev;
    Atom state;

    if (!dpy || w == None)
        return;
    state = XInternAtom(dpy, "_NET_WM_STATE_SKIP_TASKBAR", False);
    memset(&ev, 0, sizeof(ev));
    ev.type = ClientMessage;
    ev.window = w;
    ev.message_type = XInternAtom(dpy, "_NET_WM_STATE", False);
    ev.format = 32;
    ev.data.l[0] = hidden ? 1 /* _NET_WM_STATE_ADD */ : 0 /* _NET_WM_STATE_REMOVE */;
    ev.data.l[1] = (long)state;
    XSendEvent(dpy, RootWindow(dpy, DefaultScreen(dpy)), False,
               SubstructureNotifyMask | SubstructureRedirectMask, (XEvent *)&ev);
    XFlush(dpy);
}
