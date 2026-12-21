#include "app/app_internal.h"

#include "app/theme/colors.h"
#include "app/ui.h"
#include "app/widgets/widgets.h"

/* The strip spans the side padding, so the scissor is widened to the window like the footer's. */
void header_draw(struct nk_context *ctx, App *app, const char *title,
                 struct nk_rect clip)
{
    static const struct nk_color bar = CHROME_BAR;
    static const struct nk_color sep = CHROME_SEP;
    struct nk_command_buffer *canvas;
    struct nk_rect win, gear_cell;
    float bottom, gear_w;
    int fp;

    canvas = nk_window_get_canvas(ctx);
    win = nk_window_get_bounds(ctx);
    /* The pinned titlebar's minus button has no widget cell: hit-test its rect. */
    if (app->pinned)
        title_button_cursor(ctx, win, &app->cursor);
    bottom = clip.y + ctx->style.window.padding.y + SC(HEADER_H) +
             ctx->style.window.spacing.y;
    nk_push_scissor(canvas, win);
    nk_fill_rect(canvas, nk_rect(win.x, clip.y, win.w, bottom - clip.y), 0.0f, bar);
    nk_fill_rect(canvas, nk_rect(win.x, bottom - SC(1.0f), win.w, SC(1.0f)), 0.0f, sep);
    nk_push_scissor(canvas, clip);

    gear_w = SC(30.0f);
    nk_layout_row_begin(ctx, NK_STATIC, SC(HEADER_H), 2);
    nk_layout_row_push(ctx, clip.w - gear_w - ctx->style.window.spacing.x);
    fp = font_push(ctx, ui_font_semibold());
    nk_label(ctx, title, NK_TEXT_LEFT);
    font_pop(ctx, fp);
    nk_layout_row_push(ctx, gear_w);
    if (ui_icon_button(ctx, &gear_cell, UI_ICON_GEAR, 1, nk_vec2(SC(3.0f), SC(2.0f)),
                       &app->cursor))
        app->settings_open = !app->settings_open;
    nk_layout_row_end(ctx);
}
