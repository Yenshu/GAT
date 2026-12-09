#include "app/app_internal.h"

#include <stdio.h>
#include <string.h>

#include "app/theme/colors.h"
#include "app/ui.h"

void feedback_draw(struct nk_context *ctx, App *app)
{
    static const struct nk_color panel = SUEDE_PANEL;
    static const struct nk_color cream = SUEDE_CREAM;
    static const struct nk_color grey = SUEDE_GREY;
    const struct nk_user_font *font;
    struct nk_command_buffer *canvas;
    struct nk_rect cell, box;
    char buf[512], line[128];
    const char *p, *nl = NULL;
    size_t len = 0;
    float tw, y;
    int n;

    if (nk_widget(&cell, ctx) == NK_WIDGET_INVALID)
        return;
    canvas = nk_window_get_canvas(ctx);
    font = ctx->style.font;

    box = nk_rect(cell.x, cell.y, cell.w, SC(20.0f));
    nk_fill_rect(canvas, box, SC(4.0f), panel);
    snprintf(buf, sizeof(buf), i18n_str(STR_VAD), app->stats.vad);
    n = (int)strlen(buf);
    tw = font->width(font->userdata, font->height, buf, n);
    nk_draw_text(canvas,
                 nk_rect(box.x + (box.w - tw) * 0.5f,
                         box.y + (box.h - font->height) * 0.5f, tw, font->height),
                 buf, n, font, nk_rgba(0, 0, 0, 0), cream);

    snprintf(buf, sizeof(buf), i18n_str(STR_STATS_GUI), app->stats.buffered,
             app->stats.underflows, app->stats.dropped, app->stats.overflows);
    y = box.y + box.h + SC(6.0f);
    for (p = buf; *p; p += nl ? (size_t)(nl - p) + 1 : strlen(p)) {
        nl = strchr(p, '\n');
        len = nl ? (size_t)(nl - p) : strlen(p);
        if (len >= sizeof(line))
            len = sizeof(line) - 1;
        memcpy(line, p, len);
        line[len] = '\0';
        nk_draw_text(canvas, nk_rect(cell.x, y, cell.w, font->height),
                     line, (int)len, font, nk_rgba(0, 0, 0, 0), grey);
        y += font->height + SC(4.0f);
    }
}
