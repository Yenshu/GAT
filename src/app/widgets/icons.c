#include "widgets.h"

#include "app/ui.h"

/*
 * Icons as canvas vector shapes, proportional to the box side: there is no
 * muted-microphone glyph in Unicode (and the embedded font is a Latin
 * subset), so the mic is drawn like the hero waveform instead of baked as a
 * font glyph. Strokes scale with the box, so the icons stay crisp at any
 * content scale.
 */

/* Classic mic: pill capsule, open cradle arc under it, stem and base line. */
void ui_draw_mic(struct nk_command_buffer *canvas, struct nk_rect box,
                 struct nk_color color, int muted)
{
    float s = NK_MIN(box.w, box.h);
    float x0 = box.x + (box.w - s) * 0.5f, y0 = box.y + (box.h - s) * 0.5f;
    float cx = x0 + s * 0.5f;
    float cap_w = s * 0.36f, cap_h = s * 0.54f, cap_t = y0 + s * 0.04f;
    float arc_cy = y0 + s * 0.48f, arc_r = s * 0.33f;
    float thick = NK_MAX(SC(1.0f), s * 0.10f);
    float stem_t = arc_cy + arc_r, stem_b = y0 + s * 0.92f;

    nk_fill_rect(canvas, nk_rect(cx - cap_w * 0.5f, cap_t, cap_w, cap_h),
                 cap_w * 0.5f, color);
    /* y points down: angles 0..pi sweep through the bottom semicircle. */
    nk_stroke_arc(canvas, cx, arc_cy, arc_r, 0.2f, 3.14159265f - 0.2f, thick, color);
    nk_stroke_line(canvas, cx, stem_t, cx, stem_b, thick, color);
    nk_stroke_line(canvas, cx - s * 0.18f, stem_b, cx + s * 0.18f, stem_b, thick, color);
    if (muted)
        nk_stroke_line(canvas, x0 + s * 0.10f, y0 + s * 0.06f,
                       x0 + s * 0.90f, y0 + s * 0.94f, thick * 1.2f, color);
}
