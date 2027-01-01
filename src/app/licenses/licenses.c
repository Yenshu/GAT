#include "licenses.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app/popups/popup.h"
#include "app/theme/colors.h"
#include "app/ui.h"
#include "i18n/i18n.h"
#include "licenses_internal.h"
#include "platform/os.h"

#ifndef GAT_VERSION
#define GAT_VERSION "dev"
#endif

#define GAT_RELEASES_URL "https://github.com/gimmick423/GAT/releases/latest"

#define LICENSES_W 312.0f
#define LICENSES_H 380.0f

/* Popup state; kept here so the sections stay expanded across close/open. */
static struct {
    int open;
    enum nk_collapse_states state[LICENSE_COUNT];
} g_popup;

/* A button drawn as bare text: hidden chrome, link-colored label. */
static int link_label(struct nk_context *ctx, const char *label, nk_flags align,
                      UiCursor *cur)
{
    static const struct nk_color link = SUEDE_LINK;
    static const struct nk_color hover = SUEDE_LINK_HOVER;
    int clicked;

    nk_style_push_style_item(ctx, &ctx->style.button.normal, nk_style_item_hide());
    nk_style_push_style_item(ctx, &ctx->style.button.hover, nk_style_item_hide());
    nk_style_push_style_item(ctx, &ctx->style.button.active, nk_style_item_hide());
    nk_style_push_color(ctx, &ctx->style.button.text_normal, link);
    nk_style_push_color(ctx, &ctx->style.button.text_hover, hover);
    nk_style_push_color(ctx, &ctx->style.button.text_active, hover);
    nk_style_push_flags(ctx, &ctx->style.button.text_alignment, align);
    nk_style_push_float(ctx, &ctx->style.button.border, 0.0f);
    nk_style_push_float(ctx, &ctx->style.button.rounding, 0.0f);
    click_cursor(ctx, cur);
    clicked = nk_button_label(ctx, label);
    nk_style_pop_float(ctx);
    nk_style_pop_float(ctx);
    nk_style_pop_flags(ctx);
    nk_style_pop_color(ctx);
    nk_style_pop_color(ctx);
    nk_style_pop_color(ctx);
    nk_style_pop_style_item(ctx);
    nk_style_pop_style_item(ctx);
    nk_style_pop_style_item(ctx);
    return clicked;
}

/* Copy glyph: a back sheet stroked, the front sheet filled over it. */
static void copy_icon(struct nk_command_buffer *canvas, struct nk_rect r,
                      struct nk_color fg)
{
    static const struct nk_color bar = CHROME_BAR;
    struct nk_rect back = nk_rect(r.x + r.w * 0.28f, r.y + r.h * 0.08f,
                                  r.w * 0.64f, r.h * 0.64f);
    struct nk_rect front = nk_rect(r.x + r.w * 0.08f, r.y + r.h * 0.28f,
                                   r.w * 0.64f, r.h * 0.64f);

    nk_stroke_rect(canvas, back, SC(1.0f), SC(1.0f), fg);
    nk_fill_rect(canvas, front, SC(1.0f), bar);
    nk_stroke_rect(canvas, front, SC(1.0f), SC(1.0f), fg);
}

/* Checkmark stroked into `r`, shown after a successful copy. */
static void check_icon(struct nk_command_buffer *canvas, struct nk_rect r,
                       struct nk_color fg)
{
    nk_stroke_line(canvas, r.x + r.w * 0.15f, r.y + r.h * 0.55f,
                   r.x + r.w * 0.42f, r.y + r.h * 0.82f, SC(1.5f), fg);
    nk_stroke_line(canvas, r.x + r.w * 0.42f, r.y + r.h * 0.82f,
                   r.x + r.w * 0.85f, r.y + r.h * 0.22f, SC(1.5f), fg);
}

/*
 * The footer's version text: a dim label that brightens on hover and gains
 * a text-height copy icon right of it. A left click copies the latest-
 * release URL through Nuklear's clipboard hook (glfwSetClipboardString in
 * the GLFW backend) and swaps the icon for a checkmark until the pointer
 * leaves the cell.
 */
static void version_link(struct nk_context *ctx, struct nk_color dim, UiCursor *cur)
{
    static const struct nk_color hot = CHROME_TEXT_HOT;
    static const struct nk_color ok = SUEDE_OK;
    static int copied;
    static float tooltip_timer;
    static nk_bool tooltip_clicked;
    struct nk_rect cell = nk_widget_bounds(ctx);
    struct nk_rect icon;
    int hover = nk_input_is_mouse_hovering_rect(&ctx->input, cell);

    if (hover)
        cur->hand = 1;
    if (!hover)
        copied = 0;
    nk_label_colored(ctx, GAT_VERSION, NK_TEXT_LEFT, hover ? hot : dim);
    if (nk_input_is_mouse_click_in_rect(&ctx->input, NK_BUTTON_LEFT, cell) &&
        ctx->clip.copy) {
        ctx->clip.copy(ctx->clip.userdata, GAT_RELEASES_URL,
                       (int)strlen(GAT_RELEASES_URL));
        copied = 1;
        tooltip_clicked = nk_true;
        hover = 1; /* the click landed inside the cell */
    }
    ui_tooltip(ctx, i18n_str(STR_TIP_COPY_RELEASE), cell, &tooltip_timer,
               &tooltip_clicked, 1);
    if (!hover)
        return;

    icon = nk_rect(cell.x + cell.w - ctx->style.font->height,
                   cell.y + (cell.h - ctx->style.font->height) * 0.5f,
                   ctx->style.font->height, ctx->style.font->height);
    if (copied)
        check_icon(nk_window_get_canvas(ctx), icon, ok);
    else
        copy_icon(nk_window_get_canvas(ctx), icon, hot);
}

void licenses_footer(struct nk_context *ctx, UiCursor *cur)
{
    static const struct nk_color bar = CHROME_BAR;
    static const struct nk_color sep = CHROME_SEP;
    static const struct nk_color dim = CHROME_TEXT_DIM;
    const char *label = i18n_str(STR_LICENSES);
    struct nk_command_buffer *canvas = nk_window_get_canvas(ctx);
    struct nk_rect win = nk_window_get_bounds(ctx);
    struct nk_rect clip = nk_window_get_content_region(ctx);
    float widths[3];
    float top;

    /*
     * Status-bar strip flush with the window's bottom edge. The row's widget
     * area starts one spacing.y into the LICENSES_FOOTER_H pixels draw()
     * reserved at the clip bottom; the strip extends over the window's bottom
     * padding, so the scissor has to be widened past the clip.
     */
    top = clip.y + clip.h - SC(LICENSES_FOOTER_H) + ctx->style.window.spacing.y;
    nk_push_scissor(canvas, win);
    nk_fill_rect(canvas, nk_rect(win.x, top, win.w, win.y + win.h - top), 0.0f, bar);
    nk_fill_rect(canvas, nk_rect(win.x, top, win.w, SC(1.0f)), 0.0f, sep);
    nk_push_scissor(canvas, clip);

    /* Version left (click copies the version), link right. */
    widths[0] = text_width(ctx, GAT_VERSION) + SC(6.0f) +
                ctx->style.font->height; /* + the hover copy icon square */
    widths[2] = button_label_width(ctx, label) + SC(2.0f);
    widths[1] = clip.w - 2.0f * ctx->style.window.spacing.x - widths[0] - widths[2];
    if (widths[1] < 0.0f)
        widths[1] = 0.0f;
    nk_layout_row(ctx, NK_STATIC, SC(LICENSES_FOOTER_H), 3, widths);
    version_link(ctx, dim, cur);
    nk_spacing(ctx, 1);
    if (link_label(ctx, label, NK_TEXT_RIGHT, cur))
        g_popup.open = !g_popup.open;
}

void licenses_open(void)
{
    g_popup.open = 1;
}

void licenses_draw(struct nk_context *ctx, float width, float height, UiCursor *cur)
{
    const char *title = i18n_str(STR_LICENSES);
    Popup p;
    char buf[640];
    int i;

    if (!g_popup.open)
        return;
    if (popup_begin(ctx, &p, "licenses", title, SC(LICENSES_W), SC(LICENSES_H), width,
                    height, 0)) {
        licenses_load();
        for (i = 0; i < LICENSE_COUNT; i++) {
            License *lic = &g_licenses[i];

            click_cursor(ctx, cur);
            if (!nk_tree_state_push(ctx, NK_TREE_NODE, lic->title, &g_popup.state[i]))
                continue;
            if (lic->text) {
                text_block(ctx, lic->text, ctx->style.text.color);
            } else {
                snprintf(buf, sizeof(buf), i18n_str(STR_LICENSE_MISSING), lic->file);
                text_block(ctx, buf, ctx->style.text.color);
                nk_layout_row_static(ctx, SC(24),
                                     (int)(button_label_width(ctx, lic->url) + SC(2.5f)), 1);
                if (link_label(ctx, lic->url, NK_TEXT_LEFT, cur))
                    os_open_url(lic->url);
            }
            nk_tree_pop(ctx);
        }
    }
    popup_end(ctx, &p, &g_popup.open, cur);
}

void licenses_free(void)
{
    int i;

    for (i = 0; i < LICENSE_COUNT; i++)
        free(g_licenses[i].text);
}
