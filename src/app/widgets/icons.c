#include "widgets.h"

#include <math.h>

#include "app/ui.h"

/* No muted-microphone glyph exists in Unicode and the embedded Lexend subset
 * has no gear/refresh glyphs either, so icons are canvas vector shapes. */

/* nk_stroke_arc strokes the pie slice (center vertex included), so arcs are
 * tessellated into plain line segments here instead. */
static void stroke_arc_lines(struct nk_command_buffer *canvas, float cx, float cy,
                             float r, float a0, float a1, float thick,
                             struct nk_color color)
{
    int segs = (int)((a1 - a0) / 0.2f) + 1;
    int i;

    for (i = 0; i < segs; i++) {
        float aa = a0 + (a1 - a0) * (float)i / (float)segs;
        float ab = a0 + (a1 - a0) * (float)(i + 1) / (float)segs;

        nk_stroke_line(canvas, cx + r * cosf(aa), cy + r * sinf(aa),
                       cx + r * cosf(ab), cy + r * sinf(ab), thick, color);
    }
}

/* Settings gear: a stroked ring with eight teeth crossing it. */
void ui_draw_gear(struct nk_command_buffer *canvas, struct nk_rect box,
                  struct nk_color color)
{
    float s = NK_MIN(box.w, box.h);
    float cx = box.x + box.w * 0.5f, cy = box.y + box.h * 0.5f;
    float ring_r = s * 0.21f;
    float thick = NK_MAX(SC(1.0f), s * 0.11f);
    int i;

    for (i = 0; i < 8; i++) {
        float a = (float)i * 0.7853982f; /* pi/4 steps */
        float ca = cosf(a), sa = sinf(a);

        nk_stroke_line(canvas, cx + ca * s * 0.13f, cy + sa * s * 0.13f,
                       cx + ca * s * 0.45f, cy + sa * s * 0.45f, thick, color);
    }
    nk_stroke_circle(canvas, nk_rect(cx - ring_r, cy - ring_r,
                                     ring_r * 2.0f, ring_r * 2.0f), thick, color);
}

/* Clockwise circular arrow (refresh): a near-full arc gapped at the top, the
 * head at the clockwise end pointing into the gap. */
void ui_draw_refresh(struct nk_command_buffer *canvas, struct nk_rect box,
                     struct nk_color color)
{
    float s = NK_MIN(box.w, box.h);
    float cx = box.x + box.w * 0.5f, cy = box.y + box.h * 0.5f;
    float r = s * 0.32f;
    float thick = NK_MAX(SC(1.0f), s * 0.10f);
    float top = 4.71238898f; /* 3*pi/2: 12 o'clock in y-down angle space */
    float gap = 0.5f;        /* radians of missing arc either side of the top */
    float a0 = top + gap, a1 = a0 + (6.2831853f - 2.0f * gap);
    float ex, ey, tx, ty, bl = s * 0.22f;
    float hx, hy;

    stroke_arc_lines(canvas, cx, cy, r, a0, a1, thick, color);
    /* Head at the clockwise end: two barbs leaning back off the tangent. */
    ex = cx + r * cosf(a1);
    ey = cy + r * sinf(a1);
    tx = -sinf(a1); /* clockwise tangent */
    ty = cosf(a1);
    hx = ex + tx * bl * 0.6f; /* barbs meet a bit ahead of the arc end */
    hy = ey + ty * bl * 0.6f;
    nk_stroke_line(canvas, hx, hy, ex - tx * bl - ty * bl * 0.7f,
                   ey - ty * bl + tx * bl * 0.7f, thick, color);
    nk_stroke_line(canvas, hx, hy, ex - tx * bl + ty * bl * 0.7f,
                   ey - ty * bl - tx * bl * 0.7f, thick, color);
}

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
