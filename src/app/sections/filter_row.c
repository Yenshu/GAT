#include "app/app_internal.h"

#include "app/ui.h"
#include "app/widgets/widgets.h"

void filter_row_draw(struct nk_context *ctx, App *app)
{
    static const float filter_cols[] = {0.78f, 0.22f};
    static float tooltip_timer;
    static nk_bool tooltip_clicked;
    struct nk_rect label_cell, switch_cell, tip_cell;

    int fp;

    nk_layout_row(ctx, NK_DYNAMIC, SC(ROW), 2, filter_cols);
    label_cell = nk_widget_bounds(ctx);
    fp = font_push(ctx, ui_font_label());
    nk_label(ctx, i18n_str(STR_NOISE_FILTER), NK_TEXT_LEFT);
    font_pop(ctx, fp);
    switch_cell = nk_widget_bounds(ctx);
    click_cursor(ctx, &app->cursor);
    if (ui_filter_switch(ctx, &app->filter_on)) {
        engine_set_enabled(app->engine, app->filter_on);
        app_save_settings(app);
        tooltip_clicked = nk_true;
    }
    tip_cell = nk_rect(label_cell.x, label_cell.y,
                       switch_cell.x + switch_cell.w - label_cell.x, label_cell.h);
    ui_tooltip(ctx, i18n_str(STR_TIP_NOISE_FILTER), tip_cell, &tooltip_timer,
               &tooltip_clicked, 0);
}
