#include "tray.h"

#import <AppKit/AppKit.h>

#include <stdlib.h>
#include <string.h>

#include "assets/icon.h"

/*
 * Menu-bar status item (the macOS "tray"). Clicks are regular Cocoa events,
 * delivered while glfwWaitEventsTimeout() pumps the event loop, so
 * tray_poll() is a no-op. The delegate is kept alive with CFBridgingRetain
 * (an object pointer can't live in a C struct under ARC).
 */
@interface GatTrayDelegate : NSObject {
    NSStatusItem *_item;
    NSMenu *_menu;
    TrayActivateFn _cb;
    TrayActivateFn _quit;
    void *_user;
}
- (instancetype)initWithDesc:(const TrayDesc *)desc;
- (void)activate:(id)sender;
- (void)quit:(id)sender;
- (void)teardown;
@end

struct Tray {
    void *delegate;
};

@implementation GatTrayDelegate

- (instancetype)initWithDesc:(const TrayDesc *)desc
{
    self = [super init];
    if (!self)
        return nil;
    _cb = desc->on_activate;
    _quit = desc->on_quit;
    _user = desc->user;
    _item = [[NSStatusBar systemStatusBar] statusItemWithLength:NSSquareStatusItemLength];
    _item.button.image = [self makeIcon];
    _item.button.target = self;
    _item.button.action = @selector(activate:);
    [_item.button sendActionOn:NSEventMaskLeftMouseUp | NSEventMaskRightMouseUp];
    if (desc->tooltip)
        _item.button.toolTip = [NSString stringWithUTF8String:desc->tooltip];
    if (desc->quit_label && desc->quit_label[0] && _quit) {
        NSMenuItem *item;

        _menu = [[NSMenu alloc] init];
        item = [[NSMenuItem alloc] initWithTitle:[NSString stringWithUTF8String:desc->quit_label]
                                        action:@selector(quit:)
                                 keyEquivalent:@""];
        item.target = self;
        [_menu addItem:item];
    }
    return self;
}

/* Menu-bar icons are ~18 pt; render at 2x for Retina. */
- (NSImage *)makeIcon
{
    int size = 36;
    unsigned char *px = icon_rgba(size);
    NSBitmapImageRep *rep;
    NSImage *img;

    if (!px)
        return nil;
    rep = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL
                                                pixelsWide:size
                                                pixelsHigh:size
                                             bitsPerSample:8
                                           samplesPerPixel:4
                                                  hasAlpha:YES
                                                  isPlanar:NO
                                            colorSpaceName:NSDeviceRGBColorSpace
                                              bitmapFormat:NSBitmapFormatAlphaNonpremultiplied
                                               bytesPerRow:size * 4
                                              bitsPerPixel:32];
    memcpy([rep bitmapData], px, (size_t)size * (size_t)size * 4u);
    free(px);
    img = [[NSImage alloc] initWithSize:NSMakeSize(18, 18)];
    [img addRepresentation:rep];
    return img;
}

- (void)activate:(id)sender
{
    NSEventType type = [[NSApp currentEvent] type];

    (void)sender;
    /* Right click pops the Quit menu; a left click activates. */
    if (_menu && type == NSEventTypeRightMouseUp) {
        _item.menu = _menu;
        [_item.button performClick:nil];
        _item.menu = nil;
    } else if (_cb) {
        _cb(_user);
    }
}

- (void)quit:(id)sender
{
    (void)sender;
    if (_quit)
        _quit(_user);
}

- (void)teardown
{
    [[NSStatusBar systemStatusBar] removeStatusItem:_item];
    _item = nil;
}

@end

int tray_available(void)
{
    return 1;
}

Tray *tray_create(const TrayDesc *desc)
{
    Tray *tray = calloc(1, sizeof(*tray));
    GatTrayDelegate *d;

    if (!tray)
        return NULL;
    d = [[GatTrayDelegate alloc] initWithDesc:desc];
    if (!d) {
        free(tray);
        return NULL;
    }
    tray->delegate = (void *)CFBridgingRetain(d);
    return tray;
}

void tray_poll(Tray *tray)
{
    (void)tray;
}

int tray_dead(Tray *tray)
{
    (void)tray;
    return 0;
}

void tray_destroy(Tray *tray)
{
    if (!tray)
        return;
    if (tray->delegate) {
        [(__bridge GatTrayDelegate *)tray->delegate teardown];
        CFRelease(tray->delegate);
    }
    free(tray);
}
