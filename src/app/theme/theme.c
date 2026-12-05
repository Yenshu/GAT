#include "theme.h"

#include "app/ui.h"
#include "colors.h"

/*
 * "Blue suede" theme: dusty navy leather as the window base, suede-blue
 * controls, a tan leather accent for the primary action and cream stitching
 * text. Positional to match enum nk_colors; MSVC doesn't do designated
 * array initializers.
 */
static const struct nk_color THEME[NK_COLOR_COUNT] = {
    SUEDE_CREAM,          /* TEXT - cream stitching */
    SUEDE_NAVY,           /* WINDOW - deep suede navy */
    SUEDE_PANEL,          /* HEADER */
    {103, 125, 161, 255}, /* BORDER - dusty seam */
    SUEDE_BUTTON,         /* BUTTON - blue suede */
    SUEDE_BUTTON_HOVER,   /* BUTTON_HOVER */
    {63, 84, 124, 255},   /* BUTTON_ACTIVE */
    SUEDE_PANEL,          /* TOGGLE */
    SUEDE_HOVER,          /* TOGGLE_HOVER */
    SUEDE_TAN,            /* TOGGLE_CURSOR - tan leather */
    SUEDE_HOVER,          /* SELECT */
    SUEDE_BUTTON,         /* SELECT_ACTIVE */
    SUEDE_INSET,          /* SLIDER */
    SUEDE_TAN,            /* SLIDER_CURSOR */
    SUEDE_TAN_HOVER,      /* SLIDER_CURSOR_HOVER */
    SUEDE_TAN_ACTIVE,     /* SLIDER_CURSOR_ACTIVE */
    SUEDE_INSET,          /* PROPERTY */
    SUEDE_INSET,          /* EDIT */
    SUEDE_CREAM,          /* EDIT_CURSOR */
    {39, 53, 80, 255},    /* COMBO */
    SUEDE_INSET,          /* CHART */
    SUEDE_BUTTON,         /* CHART_COLOR */
    SUEDE_TAN,            /* CHART_COLOR_HIGHLIGHT */
    SUEDE_PANEL,          /* SCROLLBAR */
    SUEDE_BUTTON,         /* SCROLLBAR_CURSOR */
    SUEDE_BUTTON_HOVER,   /* SCROLLBAR_CURSOR_HOVER */
    SUEDE_TAN,            /* SCROLLBAR_CURSOR_ACTIVE */
    SUEDE_PANEL,          /* TAB_HEADER */
    SUEDE_INSET,          /* KNOB */
    SUEDE_TAN,            /* KNOB_CURSOR */
    SUEDE_TAN_HOVER,      /* KNOB_CURSOR_HOVER */
    SUEDE_TAN_ACTIVE,     /* KNOB_CURSOR_ACTIVE */
};

void theme_suede(struct nk_context *ctx)
{
    static const struct nk_color bar = CHROME_BAR;
    static const struct nk_color bar_hover = SUEDE_HOVER;
    static const struct nk_color bar_active = SUEDE_NAVY;

    nk_style_from_table(ctx, THEME);
    /* Win95-style menubar item: flat text on the header strip, a lighter
     * slab on hover and the window tone while its menu is open. */
    ctx->style.menu_button.normal = nk_style_item_color(bar);
    ctx->style.menu_button.hover = nk_style_item_color(bar_hover);
    ctx->style.menu_button.active = nk_style_item_color(bar_active);
    ctx->style.menu_button.text_background = bar;
    ctx->style.menu_button.border = 0.0f;
    ctx->style.menu_button.rounding = 0.0f;
    ctx->style.button.rounding = 6.0f;
    ctx->style.combo.rounding = 4.0f;
    ctx->style.progress.rounding = 4.0f;
    ctx->style.progress.cursor_rounding = 4.0f;
    ctx->style.window.padding = nk_vec2(SC(10.0f), SC(8.0f));
    ctx->style.window.spacing = nk_vec2(SC(4.0f), SC(4.0f));
    ctx->style.window.scrollbar_size = nk_vec2(SC(10.0f), SC(10.0f));
    ctx->style.window.min_row_height_padding = SC(8.0f);
    ctx->style.window.border = SC(2.0f);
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
