#include "theme.h"

#include "app/ui.h"
#include "colors.h"

/*
 * "Blue suede" theme: dusty navy leather as the window base, suede-blue
 * controls, a tan leather accent for the primary action and cream stitching
 * text.
 */
static const struct nk_color kTheme[NK_COLOR_COUNT] = {
    [NK_COLOR_TEXT] = SUEDE_CREAM,                     /* cream stitching */
    [NK_COLOR_WINDOW] = SUEDE_NAVY,                    /* deep suede navy */
    [NK_COLOR_HEADER] = SUEDE_PANEL,
    [NK_COLOR_BORDER] = {103, 125, 161, 255},          /* dusty seam */
    [NK_COLOR_BUTTON] = SUEDE_BUTTON,                  /* blue suede */
    [NK_COLOR_BUTTON_HOVER] = SUEDE_BUTTON_HOVER,
    [NK_COLOR_BUTTON_ACTIVE] = {63, 84, 124, 255},
    [NK_COLOR_TOGGLE] = SUEDE_PANEL,
    [NK_COLOR_TOGGLE_HOVER] = SUEDE_HOVER,
    [NK_COLOR_TOGGLE_CURSOR] = SUEDE_TAN,              /* tan leather */
    [NK_COLOR_SELECT] = SUEDE_HOVER,
    [NK_COLOR_SELECT_ACTIVE] = SUEDE_BUTTON,
    [NK_COLOR_SLIDER] = SUEDE_INSET,
    [NK_COLOR_SLIDER_CURSOR] = SUEDE_TAN,
    [NK_COLOR_SLIDER_CURSOR_HOVER] = SUEDE_TAN_HOVER,
    [NK_COLOR_SLIDER_CURSOR_ACTIVE] = SUEDE_TAN_ACTIVE,
    [NK_COLOR_PROPERTY] = SUEDE_INSET,
    [NK_COLOR_EDIT] = SUEDE_INSET,
    [NK_COLOR_EDIT_CURSOR] = SUEDE_CREAM,
    [NK_COLOR_COMBO] = {39, 53, 80, 255},
    [NK_COLOR_CHART] = SUEDE_INSET,
    [NK_COLOR_CHART_COLOR] = SUEDE_BUTTON,
    [NK_COLOR_CHART_COLOR_HIGHLIGHT] = SUEDE_TAN,
    [NK_COLOR_SCROLLBAR] = SUEDE_PANEL,
    [NK_COLOR_SCROLLBAR_CURSOR] = SUEDE_BUTTON,
    [NK_COLOR_SCROLLBAR_CURSOR_HOVER] = SUEDE_BUTTON_HOVER,
    [NK_COLOR_SCROLLBAR_CURSOR_ACTIVE] = SUEDE_TAN,
    [NK_COLOR_TAB_HEADER] = SUEDE_PANEL,
    [NK_COLOR_KNOB] = SUEDE_INSET,
    [NK_COLOR_KNOB_CURSOR] = SUEDE_TAN,
    [NK_COLOR_KNOB_CURSOR_HOVER] = SUEDE_TAN_HOVER,
    [NK_COLOR_KNOB_CURSOR_ACTIVE] = SUEDE_TAN_ACTIVE,
};

void theme_suede(struct nk_context *ctx)
{
    nk_style_from_table(ctx, kTheme);
    /* emmessen.net shape language: sharp square corners, thin 1px borders. */
    ctx->style.button.rounding = 0.0f;
    ctx->style.combo.rounding = 0.0f;
    ctx->style.progress.rounding = 0.0f;
    ctx->style.progress.cursor_rounding = 0.0f;
    ctx->style.window.padding = nk_vec2(SC(10.0f), SC(8.0f));
    ctx->style.window.spacing = nk_vec2(SC(4.0f), SC(4.0f));
    ctx->style.window.scrollbar_size = nk_vec2(SC(10.0f), SC(10.0f));
    ctx->style.window.min_row_height_padding = SC(8.0f);
    ctx->style.window.border = SC(1.0f);
    ctx->style.window.group_border_color = nk_rgba(0, 0, 0, 0);
}

void accent_push(struct nk_context *ctx)
{
    static const struct nk_color tan = SUEDE_TAN;
    static const struct nk_color tan_hover = {229, 182, 116, 255};
    static const struct nk_color tan_active = {189, 141, 74, 255};
    static const struct nk_color ink = {37, 50, 76, 255};

    nk_style_push_style_item(ctx, &ctx->style.button.normal, nk_style_item_color(tan));
    nk_style_push_style_item(ctx, &ctx->style.button.hover, nk_style_item_color(tan_hover));
    nk_style_push_style_item(ctx, &ctx->style.button.active, nk_style_item_color(tan_active));
    nk_style_push_color(ctx, &ctx->style.button.text_background, tan);
    nk_style_push_color(ctx, &ctx->style.button.text_normal, ink);
    nk_style_push_color(ctx, &ctx->style.button.text_hover, ink);
    nk_style_push_color(ctx, &ctx->style.button.text_active, ink);
}

void danger_push(struct nk_context *ctx)
{
    static const struct nk_color red = {176, 78, 62, 255};
    static const struct nk_color red_hover = {196, 95, 77, 255};
    static const struct nk_color red_active = {152, 66, 53, 255};
    static const struct nk_color cream = SUEDE_CREAM;

    nk_style_push_style_item(ctx, &ctx->style.button.normal, nk_style_item_color(red));
    nk_style_push_style_item(ctx, &ctx->style.button.hover, nk_style_item_color(red_hover));
    nk_style_push_style_item(ctx, &ctx->style.button.active, nk_style_item_color(red_active));
    nk_style_push_color(ctx, &ctx->style.button.text_background, red);
    nk_style_push_color(ctx, &ctx->style.button.text_normal, cream);
    nk_style_push_color(ctx, &ctx->style.button.text_hover, cream);
    nk_style_push_color(ctx, &ctx->style.button.text_active, cream);
}

void accent_pop(struct nk_context *ctx)
{
    nk_style_pop_color(ctx);      /* text_active */
    nk_style_pop_color(ctx);      /* text_hover */
    nk_style_pop_color(ctx);      /* text_normal */
    nk_style_pop_color(ctx);      /* text_background */
    nk_style_pop_style_item(ctx); /* active */
    nk_style_pop_style_item(ctx); /* hover */
    nk_style_pop_style_item(ctx); /* normal */
}
