#include "app/app_internal.h"

#include <math.h>

#include "app/theme/colors.h"
#include "app/ui.h"

#define VOICE_ON 0.5f

/* icon.c's bar ratios scaled by `amp`; `flat` 1 = identical pills, 0 = stepped icon heights. */
static void draw_waveform(struct nk_command_buffer *canvas, struct nk_rect area,
                         float amp, float flat, struct nk_color color)
{
    static const float bar_off[5] = {-2.0f, -1.0f, 0.0f, 1.0f, 2.0f};
    static const float bar_h[5] = {0.34f, 0.62f, 1.0f, 0.55f, 0.38f};
    float cx = area.x + area.w * 0.5f, cy = area.y + area.h * 0.5f;
    float s = area.h, pitch = s * 0.19f, bw = s * 0.11f, maxh = s * 0.62f;
    int i;

    for (i = 0; i < 5; i++) {
        float rel = bar_h[i] + (1.0f - bar_h[i]) * flat;
        float bh = NK_MAX(SC(2.0f), rel * maxh * amp);
        float x = cx + bar_off[i] * pitch - bw * 0.5f;

        nk_fill_rect(canvas, nk_rect(x, cy - bh * 0.5f, bw, bh), 0.0f, color);
    }
}

void hero_draw(struct nk_context *ctx, App *app)
{
    static const struct nk_color panel = SUEDE_PANEL;
    static const struct nk_color seam = CHROME_SEP;
    static const struct nk_color tan = SUEDE_TAN;
    static const struct nk_color green = SUEDE_OK;
    static const struct nk_color tan_dim = {120, 92, 53, 255};
    static const struct nk_color green_dim = {73, 113, 79, 255};
    struct nk_command_buffer *canvas;
    struct nk_rect cell, mark;
    struct nk_color fill;
    float target, amp, flat, mh;
    int voice;

    if (nk_widget(&cell, ctx) == NK_WIDGET_INVALID)
        return;
    canvas = nk_window_get_canvas(ctx);
    /* The site's card look: sharp corners and a 1px seam around the flat fill. */
    nk_fill_rect(canvas, cell, 0.0f, panel);
    nk_stroke_rect(canvas, cell, 0.0f, SC(1.0f), seam);

    /* Eased so the bars don't snap between the 100 ms stats refreshes;
     * frame-rate independent (0.35 per 100 ms). */
    target = app->running ? app->stats.vad : 0.0f;
    app->vad_draw += (target - app->vad_draw) * (1.0f - powf(0.65f, app->frame_dt / 0.1f));
    amp = 0.2f + 0.8f * app->vad_draw;
    flat = 1.0f - NK_MIN(1.0f, app->vad_draw * 1.5f);
    mh = cell.h;
    mark = nk_rect(cell.x + (cell.w - mh) * 0.5f, cell.y, mh, mh);
    voice = app->vad_draw >= VOICE_ON;
    fill = !app->running ? (voice ? green_dim : tan_dim)
                         : (voice ? green : tan);
    draw_waveform(canvas, mark, amp, flat, fill);
}
