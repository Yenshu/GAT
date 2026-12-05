#include "app_internal.h"

#include <math.h>

#include "nuklear_glfw_gl2.h"

#include "assets/embedded_font.h"
#include "app/theme/theme.h"
#include "i18n/i18n.h"

static float font_raster_height(const App *app, float base)
{
    float height = roundf(base * app->raster_scale);

    return height >= 1.0f ? height : 1.0f;
}

static float font_logical_height(const App *app, float base)
{
    float fb_scale = app->scale > 0.0f ? app->raster_scale / app->scale : 1.0f;

    return font_raster_height(app, base) / fb_scale;
}

/* Fonts are baked at raster resolution but laid out in window coordinates. */
static void font_use_logical_height(struct nk_font *font, float height)
{
    if (font && font->info.height > 0.0f) {
        font->scale = height / font->info.height;
        font->handle.height = height;
    }
}

/* stb_truetype glyph boxes are integral, but Nuklear adds the fractional font
 * ascent to them. Snap that baseline so integer text origins stay integral. */
static void font_snap_glyph_baseline(struct nk_font *font)
{
    float origin, delta;
    nk_rune i;

    if (!font)
        return;
    origin = font->info.ascent + 0.5f;
    delta = roundf(origin) - origin;
    font->info.ascent += delta;
    for (i = 0; i < font->info.glyph_count; i++) {
        font->glyphs[i].y0 += delta;
        font->glyphs[i].y1 += delta;
    }
}

struct nk_context *app_init_nuklear(App *app, GLFWwindow *win)
{
    struct nk_context *ctx;
    struct nk_font_atlas *atlas;
    struct nk_font *font = NULL;
    struct nk_font *icon = NULL;
    float body_logical = font_logical_height(app, FONT_HEIGHT);
    float icon_logical = font_logical_height(app, FONT_HEIGHT * 1.45f);
    float body_raster = font_raster_height(app, FONT_HEIGHT);
    float icon_raster = font_raster_height(app, FONT_HEIGHT * 1.45f);

    ctx = nk_glfw3_init(win, NK_GLFW3_INSTALL_CALLBACKS);
    nk_glfw3_font_stash_begin(&atlas);
    {
        struct nk_font_config cfg = nk_font_config(body_raster);

        cfg.range = i18n_glyph_ranges;
        cfg.pixel_snap = nk_true;
        font = nk_font_atlas_add_from_memory(atlas, (void *)embedded_font_ttf,
                                             embedded_font_ttf_len, body_raster, &cfg);
        if (!font)
            font = nk_font_atlas_add_default(atlas, body_raster, &cfg);
        /* ~1.45x face so the icon glyphs read bigger than body text. */
        cfg = nk_font_config(icon_raster);
        cfg.range = i18n_glyph_ranges;
        cfg.pixel_snap = nk_true;
        icon = nk_font_atlas_add_from_memory(atlas, (void *)embedded_font_ttf,
                                             embedded_font_ttf_len, icon_raster, &cfg);
    }
    nk_glfw3_font_stash_end();
    font_use_logical_height(font, body_logical);
    font_use_logical_height(icon, icon_logical);
    font_snap_glyph_baseline(font);
    font_snap_glyph_baseline(icon);
    app->font_icon = icon ? &icon->handle : (font ? &font->handle : NULL);
    if (font)
        nk_style_set_font(ctx, &font->handle);
    theme_suede(ctx);
    return ctx;
}
