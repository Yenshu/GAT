#include "widgets.h"

void click_cursor(struct nk_context *ctx, UiCursor *cur)
{
    if (!ctx->current || !nk_widget_is_hovered(ctx))
        return;
    if (ctx->current->widgets_disabled)
        cur->no = 1;
    else
        cur->hand = 1;
}

void title_button_cursor(struct nk_context *ctx, struct nk_rect bounds, UiCursor *cur)
{
    const struct nk_style_window_header *hdr = &ctx->style.window.header;
    struct nk_rect btn;
    float side;

    /* The right-aligned titlebar button as nk_begin computes it: a square
     * of header.h - 2*padding.y tucked into the header's top-right. */
    side = ctx->style.font->height + 2.0f * hdr->label_padding.y + 1.0f;
    btn = nk_rect(bounds.x + bounds.w - side - hdr->padding.x,
                  bounds.y + hdr->padding.y, side, side);
    if (nk_input_is_mouse_hovering_rect(&ctx->input, btn))
        cur->hand = 1;
}
