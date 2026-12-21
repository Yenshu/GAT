#include "widgets.h"

#include <string.h>

#include "app/ui.h"

/* Bytes fitting one wrapped line, using the same space-only breaking as Nuklear. */
static int wrap_clamp_len(const struct nk_user_font *font, const char *text, int len,
                          float width)
{
    int fit = 0, sep_len = 0, glyph_len;
    float used = 0.0f;
    nk_rune unicode = 0;

    glyph_len = nk_utf_decode(text, &unicode, len);
    while (glyph_len && used < width && fit < len) {
        fit += glyph_len;
        if (unicode == ' ')
            sep_len = fit;
        used = font->width(font->userdata, font->height, text, fit);
        glyph_len = nk_utf_decode(text + fit, &unicode, len - fit);
    }
    if (fit >= len)
        return len;
    return sep_len ? sep_len : fit;
}

static int wrapped_line_count(const struct nk_user_font *font, const char *text, int len,
                              float width)
{
    int lines = 0, fitting;

    while (len > 0) {
        fitting = wrap_clamp_len(font, text, len, width);
        if (fitting <= 0)
            break;
        lines++;
        text += fitting;
        len -= fitting;
    }
    return NK_MAX(lines, 1);
}

#define TEXT_BLOCK_LINE_CAP 512

static size_t block_segment_len(const char *p, const char *nl)
{
    size_t len = nl ? (size_t)(nl - p) : strlen(p);

    return NK_MIN(len, (size_t)TEXT_BLOCK_LINE_CAP - 1);
}

static float segment_row_height(struct nk_context *ctx, const char *text, int len,
                                float row_width)
{
    const struct nk_user_font *font = ctx->style.font;
    float width = row_width - 2.0f * ctx->style.text.padding.x;
    int lines = width > 0.0f ? wrapped_line_count(font, text, len, width) : 1;

    /* nk_widget_text_wrap stops when a line ends exactly at the row bottom. */
    return (float)lines * (font->height + 2.0f * ctx->style.text.padding.y) +
           SC(1.0f);
}

float text_block_height(struct nk_context *ctx, const char *text, float row_width)
{
    const char *p = text, *nl;
    float height = 0.0f;
    size_t len;

    while (*p) {
        nl = strchr(p, '\n');
        len = block_segment_len(p, nl);
        height += segment_row_height(ctx, p, (int)len, row_width) +
                  ctx->style.window.spacing.y;
        p += nl ? (size_t)(nl - p) + 1 : strlen(p);
    }
    return height;
}

void text_block(struct nk_context *ctx, const char *text, struct nk_color color)
{
    char line[TEXT_BLOCK_LINE_CAP];
    const char *p = text, *nl;
    float row_width = ctx->current->layout->bounds.w;
    size_t len;

    while (*p) {
        nl = strchr(p, '\n');
        len = block_segment_len(p, nl);
        memcpy(line, p, len);
        line[len] = '\0';
        nk_layout_row_dynamic(ctx, segment_row_height(ctx, line, (int)len, row_width), 1);
        nk_label_colored_wrap(ctx, line, color);
        p += nl ? (size_t)(nl - p) + 1 : strlen(p);
    }
}

float text_width(struct nk_context *ctx, const char *s)
{
    const struct nk_user_font *font = ctx->style.font;

    return font->width(font->userdata, font->height, s, (int)strlen(s));
}

int font_push(struct nk_context *ctx, const struct nk_user_font *font)
{
    if (!font)
        return 0;
    nk_style_push_font(ctx, font);
    return 1;
}

void font_pop(struct nk_context *ctx, int pushed)
{
    if (pushed)
        nk_style_pop_font(ctx);
}

float button_label_width(struct nk_context *ctx, const char *label)
{
    return text_width(ctx, label) + 2.0f * ctx->style.button.padding.x;
}
