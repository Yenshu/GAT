#include "app/app_internal.h"

#include "app/ui.h"
#include "app/widgets/widgets.h"
#include "app/licenses/licenses.h"
#include "popup.h"

void settings_popup_draw(struct nk_context *ctx, App *app, float width, float height)
{
    static const float half_cols[] = {0.5f, 0.5f};
    const char *title = i18n_str(STR_SETTINGS);
    Popup p;

    if (!app->settings_open)
        return;
    if (popup_begin(ctx, &p, "settings", title, SC(SETTINGS_W), SC(SETTINGS_H), width,
                    height, NK_WINDOW_NO_SCROLLBAR)) {
        /* Language switching only relabels the UI, so it stays enabled while streaming. */
        int fp;

        nk_layout_row_dynamic(ctx, SC(LABEL_ROW), 1);
        fp = font_push(ctx, ui_font_label());
        nk_label(ctx, i18n_str(STR_LANGUAGE), NK_TEXT_LEFT);
        font_pop(ctx, fp);
        nk_layout_row_dynamic(ctx, SC(ROW), 1);
        click_cursor(ctx, &app->cursor);
        if (nk_combo_begin_label(ctx, i18n_lang_name(i18n_lang()),
                                 nk_vec2(nk_widget_width(ctx), SC(140)))) {
            int i;

            nk_layout_row_dynamic(ctx, SC(COMBO_ROW), 1);
            for (i = 0; i < (int)I18N_LANG_COUNT; i++) {
                click_cursor(ctx, &app->cursor);
                if (nk_combo_item_label(ctx, i18n_lang_name((I18nLang)i), NK_TEXT_LEFT)) {
                    i18n_set_lang((I18nLang)i);
                    app_save_settings(app);
                }
            }
            nk_combo_end(ctx);
        }

        nk_layout_row_dynamic(ctx, SC(6), 1);
        nk_layout_row_dynamic(ctx, SC(ROW), 1);
        if (!app->tray_avail)
            nk_widget_disable_begin(ctx);
        click_cursor(ctx, &app->cursor);
        if (nk_checkbox_label(ctx, i18n_str(STR_MINIMIZE_TO_TRAY), &app->to_tray))
            app_apply_to_tray(app);
        if (!app->tray_avail)
            nk_widget_disable_end(ctx);

        nk_layout_row_dynamic(ctx, SC(ROW), 1);
        click_cursor(ctx, &app->cursor);
        if (nk_checkbox_label(ctx, i18n_str(STR_START_ON_BOOT), &app->boot))
            app_apply_autostart(app);

        nk_layout_row_dynamic(ctx, SC(ROW), 1);
        click_cursor(ctx, &app->cursor);
        if (nk_checkbox_label(ctx, i18n_str(STR_AUTO_START_FILTER), &app->auto_start))
            app_save_settings(app);

        nk_layout_row_dynamic(ctx, SC(10), 1);
        nk_layout_row(ctx, NK_DYNAMIC, SC(ROW), 2, half_cols);
        if (ui_button(ctx, i18n_str(STR_LICENSES), 1, &app->cursor))
            licenses_open();
        if (ui_button(ctx, i18n_str(STR_QUIT), 1, &app->cursor))
            glfwSetWindowShouldClose(app->win, GLFW_TRUE);
    }
    popup_end(ctx, &p, &app->settings_open, &app->cursor);
}
