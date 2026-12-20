#include "app/app_internal.h"

#include <stdio.h>
#include <string.h>

#include "app/theme/colors.h"
#include "app/ui.h"

void feedback_draw(struct nk_context *ctx, App *app)
{
    static const struct nk_color cream = SUEDE_CREAM;
    static const struct nk_color grey = SUEDE_GREY;
    const struct nk_user_font *font;
    struct nk_command_buffer *canvas;
    struct nk_rect cell, text;
    const char *label;
    char pct[8];
    float lw, pw, y0;

    if (nk_widget(&cell, ctx) == NK_WIDGET_INVALID)
        return;
    canvas = nk_window_get_canvas(ctx);
    font = ctx->style.font;

    label = i18n_str(STR_VAD);
    lw = font->width(font->userdata, font->height, label, (int)strlen(label));
    snprintf(pct, sizeof(pct), "%d%%", (int)(app->vad_draw * 100.0f + 0.5f));
    pw = font->width(font->userdata, font->height, pct, (int)strlen(pct));
    y0 = cell.y + SC(12.0f);
    text = nk_rect(ui_round(cell.x), ui_round(y0), lw, font->height);
    nk_draw_text(canvas, text, label, (int)strlen(label), font,
                 nk_rgba(0, 0, 0, 0), grey);
    text = nk_rect(ui_round(cell.x + cell.w - pw), ui_round(y0), pw, font->height);
    nk_draw_text(canvas, text, pct, (int)strlen(pct), font,
                 nk_rgba(0, 0, 0, 0), app->running ? cream : grey);
}
