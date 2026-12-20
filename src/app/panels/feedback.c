#include "app/app_internal.h"

#include <stdio.h>
#include <string.h>

#include "app/theme/colors.h"
#include "app/ui.h"

void feedback_draw(struct nk_context *ctx, App *app)
{
    static const struct nk_color panel = SUEDE_PANEL;
    static const struct nk_color cream = SUEDE_CREAM;
    const struct nk_user_font *font;
    struct nk_command_buffer *canvas;
    struct nk_rect cell, box;
    char buf[64];
    float tw;
    int n;

    if (nk_widget(&cell, ctx) == NK_WIDGET_INVALID)
        return;
    canvas = nk_window_get_canvas(ctx);
    font = ctx->style.font;

    box = nk_rect(cell.x, cell.y + (cell.h - SC(20.0f)) * 0.5f, cell.w, SC(20.0f));
    nk_fill_rect(canvas, box, SC(4.0f), panel);
    snprintf(buf, sizeof(buf), i18n_str(STR_VAD), app->stats.vad);
    n = (int)strlen(buf);
    tw = font->width(font->userdata, font->height, buf, n);
    nk_draw_text(canvas,
                 nk_rect(box.x + (box.w - tw) * 0.5f,
                         box.y + (box.h - font->height) * 0.5f, tw, font->height),
                 buf, n, font, nk_rgba(0, 0, 0, 0), cream);
}
