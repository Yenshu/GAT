#include "widgets.h"

#include <math.h>
#include <string.h>

#include "app/ui.h"

#define TOOLTIP_MAX_TEXT_W 220.0f
#define TOOLTIP_MARGIN 4.0f
#define TOOLTIP_GAP 6.0f

static float text_width_len(struct nk_context *ctx, const char *s, int len)
{
    const struct nk_user_font *font = ctx->style.font;

    return font->width(font->userdata, font->height, s, len);
}

static float tooltip_width(struct nk_context *ctx, const char *text)
{
    const char *p = text, *nl;
    struct nk_rect win = nk_window_get_bounds(ctx);
    float width, max_width = 0.0f, outer, max_outer;
    size_t len;

    while (*p) {
        nl = strchr(p, '\n');
        len = nl ? (size_t)(nl - p) : strlen(p);
        width = text_width_len(ctx, p, (int)len);
        if (width > max_width)
            max_width = width;
        if (!nl)
            break;
        p = nl + 1;
    }
    max_width = NK_MIN(max_width, SC(TOOLTIP_MAX_TEXT_W));
    outer = max_width + SC(1.0f) +
            2.0f * (ctx->style.window.popup_padding.x + ctx->style.window.popup_border);
    max_outer = win.w - 2.0f * SC(TOOLTIP_MARGIN);
    return NK_MIN(outer, max_outer);
}

static float tooltip_text_width(struct nk_context *ctx, float outer)
{
    return ceilf(outer) -
           2.0f * (ctx->style.window.popup_padding.x + ctx->style.window.popup_border);
}

static float tooltip_height(struct nk_context *ctx, const char *text, float outer)
{
    return ctx->style.window.popup_border + ctx->style.window.popup_padding.y +
           text_block_height(ctx, text, tooltip_text_width(ctx, outer));
}

static struct nk_vec2 tooltip_target(struct nk_context *ctx, struct nk_rect bounds,
                                     float width, float height, int above)
{
    struct nk_rect win = nk_window_get_bounds(ctx);
    float margin = SC(TOOLTIP_MARGIN);
    float mouse_x = ctx->input.mouse.pos.x;
    float min_x = win.x + margin;
    float max_x = win.x + win.w - margin - width;
    float min_y = win.y + margin;
    float max_y = win.y + win.h - margin - height;
    float x, y, alt;

    if (max_x < min_x)
        max_x = min_x;
    if (max_y < min_y)
        max_y = min_y;

    /* Anchor on the cursor's near side, then clamp inside the narrow window. */
    x = mouse_x;
    if (x + width + margin > win.x + win.w)
        x -= width;
    x = NK_CLAMP(min_x, x, max_x);

    if (above) {
        y = bounds.y - SC(TOOLTIP_GAP) - height;
        if (y < min_y) {
            alt = bounds.y + bounds.h + SC(TOOLTIP_GAP);
            y = alt <= max_y ? alt : min_y;
        }
    } else {
        y = bounds.y + bounds.h + SC(TOOLTIP_GAP);
        if (y > max_y) {
            alt = bounds.y - SC(TOOLTIP_GAP) - height;
            y = alt >= min_y ? alt : max_y;
        }
    }
    y = NK_CLAMP(min_y, y, max_y);
    return nk_vec2(x, y);
}

static struct nk_vec2 tooltip_offset(struct nk_context *ctx, struct nk_vec2 target)
{
    float mouse_x = ctx->input.mouse.pos.x;
    float mouse_y = ctx->input.mouse.pos.y;

    /* nk_tooltip_begin_offset floors the mouse position and truncates the offset. */
    return nk_vec2(floorf(target.x) - floorf(mouse_x + 1.0f),
                   floorf(target.y) - floorf(mouse_y + 1.0f));
}

void ui_tooltip(struct nk_context *ctx, const char *text, struct nk_rect bounds,
                float *timer, nk_bool *clicked, int above)
{
    struct nk_vec2 target, offset;
    float width, height;

    if (ctx->current->layout->flags &
        ((nk_flags)NK_WINDOW_ROM | (nk_flags)NK_WINDOW_NO_INPUT))
        return;
    if (!nk_input_is_mouse_hovering_still_delay_clicked_rect(
            ctx, bounds, timer, ctx->style.window.tooltip_delay, clicked))
        return;
    width = tooltip_width(ctx, text);
    height = tooltip_height(ctx, text, width);
    target = tooltip_target(ctx, bounds, width, height, above);
    offset = tooltip_offset(ctx, target);
    if (nk_tooltip_begin_offset(ctx, width, NK_TOP_LEFT, offset)) {
        text_block(ctx, text, ctx->style.text.color);
        nk_tooltip_end(ctx);
    }
}
