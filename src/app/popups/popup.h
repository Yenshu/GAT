#ifndef GAT_POPUP_H
#define GAT_POPUP_H

#include "nuklear/nk_config.h"
#include "nuklear.h"

#include "app/widgets/widgets.h"

/*
 * Bookkeeping shared by the floating popups (settings, licenses). The id is
 * the stable nk window id; the title is only the translated label drawn in
 * the titlebar, so it can change with the language without moving the window.
 */
typedef struct {
    const char *id;
    int was_open, pressed;
    float host_w, host_h;
} Popup;

/*
 * Re-shows the popup (undoing the hide a previous X click left), centers
 * w/h inside the host window and runs nk_begin_titled for it; returns
 * non-zero when the contents should be drawn. Fills *p for popup_end.
 * `extra` is OR'd into the window flags (e.g. NK_WINDOW_NO_SCROLLBAR).
 */
int popup_begin(struct nk_context *ctx, Popup *p, const char *id, const char *title,
                float w, float h, float host_w, float host_h, nk_flags extra);

/*
 * nk_end + close detection: an X click hides the window, so *open must be
 * cleared or the caller's toggle ends up one click behind. A press that
 * raised the host window doesn't close the popup — it reclaims the top
 * unless a window stacked above caught the press. `cur` collects titlebar
 * X hover like click_cursor().
 */
void popup_end(struct nk_context *ctx, const Popup *p, int *open, UiCursor *cur);

#endif
