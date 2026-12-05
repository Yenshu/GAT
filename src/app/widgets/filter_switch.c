#include "widgets.h"

#include "app/theme/colors.h"
#include "app/ui.h"

int ui_filter_switch(struct nk_context *ctx, int *on)
{
    static const struct nk_color track_off = SUEDE_PANEL;
    static const struct nk_color track_off_hover = SUEDE_HOVER;
    static const struct nk_color track_on = SUEDE_TAN;
    static const struct nk_color track_on_hover = SUEDE_TAN_HOVER;
    static const struct nk_color knob = SUEDE_CREAM;
    struct nk_rect cell, track;
    struct nk_command_buffer *canvas;
    struct nk_color bg;
    float h, w, d, kx;
    int changed = 0;

    if (nk_widget(&cell, ctx) == NK_WIDGET_INVALID)
        return 0;
    if (nk_input_is_mouse_click_in_rect(&ctx->input, NK_BUTTON_LEFT, cell)) {
        *on = !*on;
        changed = 1;
    }
    canvas = nk_window_get_canvas(ctx);
    h = SC(20.0f);
    w = SC(40.0f);
    track = nk_rect(cell.x + cell.w - w, cell.y + (cell.h - h) * 0.5f, w, h);
    bg = *on ? track_on : track_off;
    if (nk_input_is_mouse_hovering_rect(&ctx->input, cell))
        bg = *on ? track_on_hover : track_off_hover;
    nk_fill_rect(canvas, track, h * 0.5f, bg);
    d = h - SC(4.0f);
    kx = *on ? track.x + track.w - d - SC(2.0f) : track.x + SC(2.0f);
    nk_fill_circle(canvas, nk_rect(kx, track.y + SC(2.0f), d, d), knob);
    return changed;
}
