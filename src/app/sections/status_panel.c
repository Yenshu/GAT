#include "app/app_internal.h"

#include "app/theme/colors.h"
#include "app/ui.h"
#include "app/widgets/widgets.h"

/*
 * The status console: a rounded panel filling whatever is left of the content
 * group below the filter row, down to the Start row. The status and the amber
 * notices draw inside it; a scrollbar appears when the wrapped text overflows.
 * The scroll offsets live in App because a nested group's own scroll state
 * would be recreated with its parent group's fake window every frame.
 */
void status_panel_draw(struct nk_context *ctx, App *app)
{
    static const struct nk_color panel = SUEDE_PANEL;
    static const struct nk_color amber = SUEDE_AMBER;
    const struct nk_panel *layout = ctx->current->layout;
    struct nk_vec2 padding;
    float rounding, h;

    /* at_y + row.height is the end of the filter row incl. its trailing
     * spacing; the panel stops SC(8) short of the content group's bottom so
     * its fill doesn't crowd the Start row below. */
    h = layout->clip.y + layout->clip.h - (layout->at_y + layout->row.height) - SC(8.0f);
    h = NK_MAX(0.0f, h);
    nk_layout_row_dynamic(ctx, h, 1);

    /* Consumed by the group's background fill and padding at begin/end time. */
    rounding = ctx->style.window.rounding;
    padding = ctx->style.window.group_padding;
    ctx->style.window.rounding = SC(6.0f);
    ctx->style.window.group_padding = nk_vec2(SC(8.0f), SC(6.0f));
    nk_style_push_style_item(ctx, &ctx->style.window.fixed_background,
                             nk_style_item_color(panel));
    if (nk_group_scrolled_begin(ctx, &app->status_scroll, "status", 0)) {
        text_block(ctx, app->status, ctx->style.text.color);
        text_block(ctx, app->notice, amber);
        nk_group_scrolled_end(ctx);
    }
    nk_style_pop_style_item(ctx);
    ctx->style.window.rounding = rounding;
    ctx->style.window.group_padding = padding;
}
