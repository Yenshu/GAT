#include "app/app_internal.h"

#include "app/ui.h"
#include "app/widgets/widgets.h"
#include "util/str.h"

static void on_start_stop(App *app)
{
    app->notice[0] = '\0';
    if (app->running) {
        app_stop(app, i18n_str(STR_STOPPED));
    } else if (app->in_sel < 0) {
        str_copy(app->status, sizeof(app->status), i18n_str(STR_PICK_MIC));
    } else {
        app_start(app);
    }
}

void start_button_draw(struct nk_context *ctx, App *app)
{
    nk_layout_row_dynamic(ctx, SC(ROW + 4), 1);
    if (ui_action_button_mic(ctx, app->running ? i18n_str(STR_STOP) : i18n_str(STR_START),
                             app->running, &app->cursor, !app->running))
        on_start_stop(app);
}
