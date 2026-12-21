#include "widgets.h"

#include <string.h>

#include "app/theme/colors.h"
#include "app/theme/theme.h"
#include "app/ui.h"

static const struct nk_color cream = SUEDE_CREAM;
static const struct nk_color grey = SUEDE_GREY;

static void draw_icon(struct nk_command_buffer *canvas, struct nk_context *ctx,
                      struct nk_rect cell, const char *glyph, struct nk_color color)
{
    const struct nk_user_font *font = ui_font_icon();
    int len = (int)strlen(glyph);
    float tw;
    struct nk_rect text;

    if (!font)
        font = ctx->style.font;
    tw = font->width(font->userdata, font->height, glyph, len);
    text = nk_rect(ui_round(cell.x + (cell.w - tw) * 0.5f),
                   ui_round(cell.y + (cell.h - font->height) * 0.5f),
                   tw, font->height);

    nk_draw_text(canvas, text, glyph, len, font, nk_rgba(0, 0, 0, 0), color);
}

static int icon_button(struct nk_context *ctx, struct nk_rect *cell)
{
    if (nk_widget(cell, ctx) == NK_WIDGET_INVALID)
        return 0;
    return nk_input_is_mouse_click_in_rect(&ctx->input, NK_BUTTON_LEFT, *cell);
}

int ui_icon_button(struct nk_context *ctx, struct nk_rect *cell, const char *glyph,
                   int enabled, struct nk_vec2 hot_pad, UiCursor *cur)
{
    static const struct nk_color hot = SUEDE_HOVER;
    struct nk_command_buffer *canvas = nk_window_get_canvas(ctx);
    int clicked;

    if (!enabled)
        nk_widget_disable_begin(ctx);
    click_cursor(ctx, cur);
    clicked = icon_button(ctx, cell) && enabled;
    if (!enabled)
        nk_widget_disable_end(ctx);
    if (enabled && nk_input_is_mouse_hovering_rect(&ctx->input, *cell))
        nk_fill_rect(canvas,
                     nk_rect(cell->x + hot_pad.x, cell->y + hot_pad.y,
                             cell->w - 2.0f * hot_pad.x, cell->h - 2.0f * hot_pad.y),
                     0.0f, hot);
    draw_icon(canvas, ctx, *cell, glyph, enabled ? cream : grey);
    return clicked;
}

int ui_button(struct nk_context *ctx, const char *label, int enabled, UiCursor *cur)
{
    int clicked, fp;

    if (!enabled)
        nk_widget_disable_begin(ctx);
    fp = font_push(ctx, ui_font_semibold());
    click_cursor(ctx, cur);
    clicked = nk_button_label(ctx, label);
    font_pop(ctx, fp);
    if (!enabled)
        nk_widget_disable_end(ctx);
    return clicked;
}

/* Label is hand-drawn to center it with the icon, hence the empty title. */
int ui_action_button_mic(struct nk_context *ctx, const char *label, int danger,
                         UiCursor *cur, int muted)
{
    static const struct nk_color ink = {37, 50, 76, 255};
    struct nk_rect cell, icon_box, text;
    struct nk_command_buffer *canvas;
    const struct nk_user_font *font = ui_font_semibold();
    struct nk_color color = danger ? cream : ink;
    float side = SC(17.0f), gap = SC(6.0f);
    float tw, group_w, gx;
    int len, clicked;

    cell = nk_widget_bounds(ctx);
    if (danger)
        danger_push(ctx);
    else
        accent_push(ctx);
    click_cursor(ctx, cur);
    clicked = nk_button_label(ctx, "");
    accent_pop(ctx);

    if (!font)
        font = ctx->style.font;
    len = (int)strlen(label);
    tw = font->width(font->userdata, font->height, label, len);
    group_w = side + gap + tw;
    gx = cell.x + (cell.w - group_w) * 0.5f;
    icon_box = nk_rect(ui_round(gx), ui_round(cell.y + (cell.h - side) * 0.5f), side, side);
    text = nk_rect(ui_round(gx + side + gap), ui_round(cell.y + (cell.h - font->height) * 0.5f),
                   tw, font->height);
    canvas = nk_window_get_canvas(ctx);
    ui_draw_mic(canvas, icon_box, color, muted);
    nk_draw_text(canvas, text, label, len, font, nk_rgba(0, 0, 0, 0), color);
    return clicked;
}
