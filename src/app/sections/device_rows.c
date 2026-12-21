#include "app/app_internal.h"

#include "app/ui.h"
#include "app/widgets/widgets.h"

void device_rows_draw(struct nk_context *ctx, App *app)
{
    struct nk_rect refresh_cell;

    int fp;

    if (app->running)
        nk_widget_disable_begin(ctx);
    nk_layout_row_dynamic(ctx, SC(LABEL_ROW), 1);
    fp = font_push(ctx, ui_font_label());
    nk_label(ctx, i18n_str(STR_MIC_LABEL), NK_TEXT_LEFT);
    font_pop(ctx, fp);
    nk_layout_row_dynamic(ctx, SC(ROW), 1);
    app_device_combo(ctx, app, 1);
    nk_layout_row_dynamic(ctx, SC(LABEL_ROW), 1);
    fp = font_push(ctx, ui_font_label());
    nk_label(ctx, i18n_str(STR_OUTPUT_LABEL), NK_TEXT_LEFT);
    font_pop(ctx, fp);
    nk_layout_row_begin(ctx, NK_STATIC, SC(ROW), 2);
    nk_layout_row_push(ctx, nk_window_get_content_region(ctx).w - SC(ICON_BTN) -
                            ctx->style.window.spacing.x);
    app_device_combo(ctx, app, 0);
    if (app->running)
        nk_widget_disable_end(ctx);
    nk_layout_row_push(ctx, SC(ICON_BTN));
    if (ui_icon_button(ctx, &refresh_cell, UI_ICON_REFRESH, !app->running, nk_vec2(0.0f, 0.0f),
                       &app->cursor))
        app->refresh_pending = 1;
    nk_layout_row_end(ctx);
}
