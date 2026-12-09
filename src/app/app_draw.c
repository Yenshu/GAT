#include "app_internal.h"

#include "app/theme/colors.h"
#include "app/licenses/licenses.h"
#include "ui.h"
#include "app/widgets/widgets.h"

static const struct nk_color amber = SUEDE_AMBER;

static void draw_feedback_row(struct nk_context *ctx, App *app)
{
    nk_layout_row_begin(ctx, NK_STATIC, SC(FEEDBACK_H), 2);
    nk_layout_row_push(ctx, SC(FEEDBACK_H));
    hero_draw(ctx, app);
    nk_layout_row_push(ctx, nk_window_get_content_region(ctx).w - SC(FEEDBACK_H) -
                            ctx->style.window.spacing.x);
    feedback_draw(ctx, app);
    nk_layout_row_end(ctx);
}

static void draw_status(struct nk_context *ctx, App *app)
{
    text_block(ctx, app->status, ctx->style.text.color);
    text_block(ctx, app->notice, amber);
}

void app_draw(struct nk_context *ctx, App *app, int width, int height)
{
    struct nk_rect clip;
    const char *title;
    nk_flags flags = NK_WINDOW_NO_SCROLLBAR;
    float content_h;

    title = i18n_str(STR_WINDOW_TITLE);
    app->cursor.hand = app->cursor.no = 0;
    if (app->pinned) {
        flags |= NK_WINDOW_TITLE | NK_WINDOW_MINIMIZABLE;
        if (app->uncollapse) {
            nk_window_collapse(ctx, "main", NK_MAXIMIZED);
            app->uncollapse = 0;
        }
    }
    if (!nk_begin_titled(ctx, "main", title, nk_rect(0, 0, (float)width, (float)height),
                         flags)) {
        nk_end(ctx);
        /* The header's minus button collapsed the window: hide it to tray. */
        if (app->pinned && nk_window_is_collapsed(ctx, "main")) {
            glfwHideWindow(app->win);
            app->uncollapse = 1;
        }
        return;
    }

    clip = nk_window_get_content_region(ctx);
    header_draw(ctx, app, title, clip);

    /* Start row is reserved below the group: long status text clips instead of pushing it off. */
    {
        const struct nk_panel *layout = ctx->current->layout;

        content_h = clip.y + clip.h - SC(LICENSES_FOOTER_H)
                    - SC(ROW + 4) - ctx->style.window.spacing.y
                    - (layout->at_y + layout->row.height);
        content_h = NK_MAX(0.0f, content_h);
    }
    nk_layout_row_dynamic(ctx, content_h, 1);
    if (!nk_group_begin(ctx, "content", NK_WINDOW_NO_SCROLLBAR)) {
        nk_end(ctx);
        return;
    }
    draw_feedback_row(ctx, app);
    device_rows_draw(ctx, app);
    filter_row_draw(ctx, app);
    draw_status(ctx, app);
    nk_group_end(ctx);

    start_button_draw(ctx, app);

    licenses_footer(ctx, &app->cursor);
    nk_end(ctx);
    licenses_draw(ctx, (float)width, (float)height, &app->cursor);
    settings_popup_draw(ctx, app, (float)width, (float)height);
}
