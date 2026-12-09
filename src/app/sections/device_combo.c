#include "app/app_internal.h"

#include <stdio.h>

#include "app/ui.h"
#include "app/widgets/widgets.h"
#include "util/str.h"

static void device_label(const EngineDevice *d, int ok, char *buf, size_t size)
{
    snprintf(buf, size, "%d: %s (%s)%s", d->index, d->name, d->host_api,
             ok ? "" : i18n_str(STR_NO_48K_TAG));
}

void app_device_combo(struct nk_context *ctx, App *app, int is_input)
{
    int *sel = is_input ? &app->in_sel : &app->out_sel;
    char label[512];
    int i, ok;

    if (*sel >= 0) {
        const EngineDevice *d = &app->devs[*sel];

        device_label(d, app_dev_48k(d, is_input), label, sizeof(label));
    } else if (!is_input && app->out_missing) {
        snprintf(label, sizeof(label), i18n_str(STR_OUTPUT_UNAVAILABLE_TAG), app->out_name);
    } else {
        str_copy(label, sizeof(label),
                 is_input ? i18n_str(STR_NO_MICROPHONE) : i18n_str(STR_AUTO_OUTPUT));
    }
    click_cursor(ctx, &app->cursor);
    if (!nk_combo_begin_label(ctx, label, nk_vec2(nk_widget_width(ctx), SC(240))))
        return;
    nk_layout_row_dynamic(ctx, SC(COMBO_ROW), 1);
    if (!is_input)
        click_cursor(ctx, &app->cursor);
    if (!is_input && nk_combo_item_label(ctx, i18n_str(STR_AUTO_OUTPUT), NK_TEXT_LEFT)) {
        *sel = -1;
        app->out_missing = 0;
        app->out_name[0] = '\0';
        app->out_api[0] = '\0';
        app_save_settings(app);
    }
    for (i = 0; i < app->ndev; i++) {
        const EngineDevice *d = &app->devs[i];

        if (app_dev_chans(d, is_input) < 1)
            continue;
        ok = app_dev_48k(d, is_input);
        device_label(d, ok, label, sizeof(label));
        if (!ok)
            nk_widget_disable_begin(ctx);
        click_cursor(ctx, &app->cursor);
        if (nk_combo_item_label(ctx, label, NK_TEXT_LEFT)) {
            *sel = i;
            app_device_remember(app, is_input);
            app_save_settings(app);
        }
        if (!ok)
            nk_widget_disable_end(ctx);
    }
    nk_combo_end(ctx);
}
