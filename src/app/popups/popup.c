#include "popup.h"

#include <stddef.h>

#include "app/ui.h"

int popup_begin(struct nk_context *ctx, Popup *p, const char *id, const char *title,
                float w, float h, float host_w, float host_h, nk_flags extra)
{
    struct nk_rect bounds;

    p->id = id;
    p->host_w = host_w;
    p->host_h = host_h;
    nk_window_show(ctx, id, NK_SHOWN); /* undo the hide left by a previous X click */
    p->was_open = nk_window_find(ctx, id) != NULL;
#ifdef NK_BUTTON_TRIGGER_ON_RELEASE
    p->pressed = nk_input_is_mouse_released(&ctx->input, NK_BUTTON_LEFT);
#else
    p->pressed = nk_input_is_mouse_pressed(&ctx->input, NK_BUTTON_LEFT);
#endif
    int fp, begun;

    bounds.w = NK_MIN(w, host_w - SC(8.0f));
    bounds.h = NK_MIN(h, host_h - SC(8.0f));
    bounds.x = ui_round((host_w - bounds.w) * 0.5f);
    bounds.y = ui_round((host_h - bounds.h) * 0.5f);
    fp = font_push(ctx, ui_font_semibold()); /* semibold titlebar text */
    begun = nk_begin_titled(ctx, id, title, bounds, NK_WINDOW_TITLE | NK_WINDOW_BORDER |
                                                    NK_WINDOW_MOVABLE |
                                                    NK_WINDOW_CLOSABLE | extra);
    font_pop(ctx, fp);
    return begun;
}

void popup_end(struct nk_context *ctx, const Popup *p, int *open, UiCursor *cur)
{
    struct nk_window *win, *it;

    nk_end(ctx);
    /* The X click hides the window, so the flag has to follow or the toggle
     * ends up one click behind. */
    if (nk_window_is_hidden(ctx, p->id) || nk_window_is_closed(ctx, p->id)) {
        *open = 0;
        return;
    }
    win = nk_window_find(ctx, p->id);
    if (cur && win)
        title_button_cursor(ctx, win->bounds, cur);
    /*
     * A press elsewhere raises the window under it and leaves the popup
     * buried instead of closing it. When everything stacked above is the
     * host window (it covers the whole client area) the press fell through
     * to it, so the popup reclaims the top; with a sibling popup above,
     * that one re-raises itself instead.
     */
    if (p->was_open && p->pressed && !nk_window_is_active(ctx, p->id) && win) {
        for (it = win->next; it; it = it->next) {
            if (!(it->flags & NK_WINDOW_HIDDEN) &&
                !(it->bounds.x <= 0.0f && it->bounds.y <= 0.0f &&
                  it->bounds.w >= p->host_w && it->bounds.h >= p->host_h))
                break;
        }
        if (!it)
            nk_window_set_focus(ctx, p->id);
    }
}
