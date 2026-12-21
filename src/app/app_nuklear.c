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

/* DejaVuSans-Icons only carries the gear and refresh glyphs. */
static const nk_rune icon_glyph_ranges[] = {0x2699, 0x2699, 0x27F3, 0x27F3, 0};

/* One baked font: TTF from memory, the default font as the fallback. */
static struct nk_font *font_bake(struct nk_font_atlas *atlas, const unsigned char *ttf,
                                 unsigned int ttf_len, float raster, const nk_rune *range)
{
    struct nk_font_config cfg = nk_font_config(raster);
    struct nk_font *font;

    cfg.range = range;
    cfg.pixel_snap = nk_true;
    font = nk_font_atlas_add_from_memory(atlas, (void *)ttf, ttf_len, raster, &cfg);
    if (!font)
        font = nk_font_atlas_add_default(atlas, raster, &cfg);
    return font;
}

struct nk_context *app_init_nuklear(App *app, GLFWwindow *win)
{
    struct nk_context *ctx;
    struct nk_font_atlas *atlas;
    struct nk_font *font = NULL, *semibold = NULL, *icon = NULL;
    float icon_raster = font_raster_height(app, FONT_HEIGHT * 1.45f);

    ctx = nk_glfw3_init(win, NK_GLFW3_INSTALL_CALLBACKS);
    nk_glfw3_font_stash_begin(&atlas);
    {
        float body_raster = font_raster_height(app, FONT_HEIGHT);

        font = font_bake(atlas, embedded_lexend_regular_latin_ttf,
                         embedded_lexend_regular_latin_ttf_len, body_raster,
                         i18n_glyph_ranges);
        semibold = font_bake(atlas, embedded_lexend_semibold_latin_ttf,
                             embedded_lexend_semibold_latin_ttf_len, body_raster,
                             i18n_glyph_ranges);
        /* ~1.45x face so the icon glyphs read bigger than body text. */
        icon = font_bake(atlas, embedded_dejavusans_icons_ttf,
                         embedded_dejavusans_icons_ttf_len, icon_raster,
                         icon_glyph_ranges);
    }
    nk_glfw3_font_stash_end();
    /* Fonts are baked at raster resolution but laid out in window coordinates. */
    font_use_logical_height(font, font_logical_height(app, FONT_HEIGHT));
    font_use_logical_height(semibold, font_logical_height(app, FONT_HEIGHT));
    font_use_logical_height(icon, font_logical_height(app, FONT_HEIGHT * 1.45f));
    font_snap_glyph_baseline(font);
    font_snap_glyph_baseline(semibold);
    font_snap_glyph_baseline(icon);
    app->font_icon = icon ? &icon->handle : (font ? &font->handle : NULL);
    app->font_semibold = semibold ? &semibold->handle : (font ? &font->handle : NULL);
    /* Section labels share the semibold bake: weight alone marks them. */
    app->font_label = app->font_semibold;
    if (font)
        nk_style_set_font(ctx, &font->handle);
    theme_suede(ctx);
    return ctx;
}
