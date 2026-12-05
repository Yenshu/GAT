#include "app/app_internal.h"

#include "app/ui.h"
#include "app/widgets/widgets.h"

void filter_row_draw(struct nk_context *ctx, App *app)
{
    static const float filter_cols[] = {0.78f, 0.22f};

    nk_layout_row(ctx, NK_DYNAMIC, SC(ROW), 2, filter_cols);
    nk_label(ctx, i18n_str(STR_NOISE_FILTER), NK_TEXT_LEFT);
    click_cursor(ctx, &app->cursor);
    if (ui_filter_switch(ctx, &app->filter_on)) {
        engine_set_enabled(app->engine, app->filter_on);
        app_save_settings(app);
    }
}
