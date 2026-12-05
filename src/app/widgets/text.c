#include "widgets.h"

#include <string.h>

#include "app/ui.h"

void text_block(struct nk_context *ctx, const char *text, struct nk_color color)
{
    const struct nk_user_font *font = ctx->style.font;
    char line[512];
    const char *p = text, *nl;
    float width;
    int lines;
    size_t len;

    while (*p) {
        nl = strchr(p, '\n');
        len = nl ? (size_t)(nl - p) : strlen(p);
        if (len >= sizeof(line))
            len = sizeof(line) - 1;
        memcpy(line, p, len);
        line[len] = '\0';
        width = nk_window_get_content_region(ctx).w - SC(8.0f);
        lines = 1;
        if (width > 0.0f)
            lines += (int)(font->width(font->userdata, font->height, line, (int)len) / width);
        nk_layout_row_dynamic(ctx, (float)lines * (font->height + SC(3.0f)) + SC(2.0f), 1);
        nk_label_colored_wrap(ctx, line, color);
        p += nl ? (size_t)(nl - p) + 1 : strlen(p);
    }
}

float text_width(struct nk_context *ctx, const char *s)
{
    const struct nk_user_font *font = ctx->style.font;

    return font->width(font->userdata, font->height, s, (int)strlen(s));
}

float button_label_width(struct nk_context *ctx, const char *label)
{
    return text_width(ctx, label) + 2.0f * ctx->style.button.padding.x;
}
