#include "tray.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include "assets/icon.h"

/*
 * Legacy freedesktop "XEmbed" system tray: a small window of ours is docked
 * into the tray owner's container via SYSTEM_TRAY_REQUEST_DOCK. KDE, XFCE,
 * Cinnamon and LXQt still host these; GNOME and Wayland don't (the
 * _NET_SYSTEM_TRAY_S* selection has no owner -> tray_available() is 0).
 *
 * Everything runs on a second X connection: the GUI's event loop is GLFW's,
 * and sharing its Display would let us consume each other's events.
 * tray_poll() drains our own queue once per UI-loop iteration.
 */
#define TRAY_SIZE 24
#define SYSTEM_TRAY_REQUEST_DOCK 0
#define XEMBED_MAPPED 1

struct Tray {
    Display *dpy;
    Window win;      /* None if the tray host destroyed it */
    XImage *img;
    int dead;
    TrayActivateFn on_activate;
    void *user;
};

static Display *g_tray_dpy;
static XErrorHandler g_prev_error;

/* X errors are async and the default handler exits(); swallow ours only. */
static int tray_error(Display *d, XErrorEvent *e)
{
    if (d == g_tray_dpy)
        return 0;
    if (g_prev_error)
        return g_prev_error(d, e);
    return 0;
}

static Window tray_host(Display *dpy)
{
    char name[32];
    Atom sel;

    snprintf(name, sizeof(name), "_NET_SYSTEM_TRAY_S%d", DefaultScreen(dpy));
    sel = XInternAtom(dpy, name, False);
    return XGetSelectionOwner(dpy, sel);
}

int tray_available(void)
{
    Display *dpy = XOpenDisplay(NULL);
    int ok;

    if (!dpy)
        return 0;
    ok = tray_host(dpy) != None;
    XCloseDisplay(dpy);
    return ok;
}

/* Draws the icon into an XImage sized to the (possibly resized) tray window. */
static void make_image(Tray *tray, int size)
{
    unsigned char *rgba, *data;
    int x, y;

    if (tray->img) {
        XDestroyImage(tray->img);
        tray->img = NULL;
    }
    if (size < 8)
        return;
    rgba = icon_rgba(size);
    data = malloc((size_t)size * (size_t)size * 4u);
    if (!rgba || !data) {
        free(rgba);
        free(data);
        return;
    }
    tray->img = XCreateImage(tray->dpy, XDefaultVisual(tray->dpy, DefaultScreen(tray->dpy)),
                             24, ZPixmap, 0, (char *)data, (unsigned)size, (unsigned)size,
                             32, 0);
    if (!tray->img) {
        free(rgba);
        free(data);
        return;
    }
    for (y = 0; y < size; y++) {
        for (x = 0; x < size; x++) {
            const unsigned char *p = rgba + ((size_t)y * (size_t)size + (size_t)x) * 4u;
            unsigned long v =
                p[3] ? (unsigned long)(p[0] << 16 | p[1] << 8 | p[2]) : 0x1A1A1Eul;

            XPutPixel(tray->img, x, y, v);
        }
    }
    free(rgba);
}

static void redraw(Tray *tray)
{
    if (tray->win != None && tray->img)
        XPutImage(tray->dpy, tray->win,
                  DefaultGC(tray->dpy, DefaultScreen(tray->dpy)), tray->img, 0, 0, 0, 0,
                  (unsigned)tray->img->width, (unsigned)tray->img->height);
}

Tray *tray_create(const TrayDesc *desc)
{
    Tray *tray;
    XClientMessageEvent ev;
    unsigned long info[2];
    Window owner;
    Atom a;

    tray = calloc(1, sizeof(*tray));
    if (!tray)
        return NULL;
    tray->dpy = XOpenDisplay(NULL);
    if (!tray->dpy)
        goto fail;
    owner = tray_host(tray->dpy);
    if (owner == None)
        goto fail;
    g_tray_dpy = tray->dpy;
    if (!g_prev_error)
        g_prev_error = XSetErrorHandler(tray_error);

    tray->win = XCreateSimpleWindow(tray->dpy, RootWindow(tray->dpy, DefaultScreen(tray->dpy)),
                                    0, 0, TRAY_SIZE, TRAY_SIZE, 0, 0, 0);
    if (tray->win == None)
        goto fail;
    tray->on_activate = desc->on_activate;
    tray->user = desc->user;
    /* No menus in the legacy tray protocol: quit_label/on_quit unused, any
     * button press activates. */

    info[0] = 0;
    info[1] = XEMBED_MAPPED;
    a = XInternAtom(tray->dpy, "_XEMBED_INFO", False);
    XChangeProperty(tray->dpy, tray->win, a, a, 32, PropModeReplace, (unsigned char *)info,
                    2);
    if (desc->tooltip)
        XStoreName(tray->dpy, tray->win, desc->tooltip);
    XSelectInput(tray->dpy, tray->win,
                 ExposureMask | ButtonPressMask | StructureNotifyMask);
    make_image(tray, TRAY_SIZE);
    XMapWindow(tray->dpy, tray->win);

    memset(&ev, 0, sizeof(ev));
    ev.type = ClientMessage;
    ev.window = owner;
    ev.message_type = XInternAtom(tray->dpy, "_NET_SYSTEM_TRAY_OPCODE", False);
    ev.format = 32;
    ev.data.l[0] = CurrentTime;
    ev.data.l[1] = SYSTEM_TRAY_REQUEST_DOCK;
    ev.data.l[2] = (long)tray->win;
    XSendEvent(tray->dpy, owner, False, NoEventMask, (XEvent *)&ev);
    XFlush(tray->dpy);
    return tray;

fail:
    if (tray->dpy) {
        Display *dpy = tray->dpy;

        XCloseDisplay(dpy);
        if (dpy == g_tray_dpy)
            g_tray_dpy = NULL;
    }
    free(tray);
    return NULL;
}

void tray_poll(Tray *tray)
{
    XEvent ev;

    if (!tray || !tray->dpy)
        return;
    while (XPending(tray->dpy)) {
        XNextEvent(tray->dpy, &ev);
        switch (ev.type) {
        case Expose:
            if (ev.xexpose.count == 0)
                redraw(tray);
            break;
        case ConfigureNotify:
            if (ev.xconfigure.width != (tray->img ? tray->img->width : 0) ||
                ev.xconfigure.height != (tray->img ? tray->img->height : 0)) {
                make_image(tray, ev.xconfigure.width < ev.xconfigure.height
                                     ? ev.xconfigure.width
                                     : ev.xconfigure.height);
                redraw(tray);
            }
            break;
        case ButtonPress:
            if (tray->on_activate)
                tray->on_activate(tray->user);
            break;
        case DestroyNotify:
            if (ev.xdestroywindow.window == tray->win) {
                tray->win = None;
                tray->dead = 1;
            }
            break;
        default:
            break;
        }
    }
}

int tray_dead(Tray *tray)
{
    return tray ? tray->dead : 0;
}

void tray_destroy(Tray *tray)
{
    Display *dpy;

    if (!tray)
        return;
    dpy = tray->dpy;
    if (dpy) {
        if (tray->win != None)
            XDestroyWindow(dpy, tray->win);
        if (tray->img)
            XDestroyImage(tray->img);
        XSync(dpy, False);
        XCloseDisplay(dpy);
        if (dpy == g_tray_dpy)
            g_tray_dpy = NULL;
    }
    free(tray);
}
