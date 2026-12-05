#include "icon.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/*
 * Five centered bars of increasing/decreasing height on a rounded dark
 * square - a waveform, matching the app's dark background. Everything is
 * derived from `size`, so 16 px tray icons and 48 px taskbar icons come out
 * proportionally identical. The square edges are antialiased over ~1 px.
 */
unsigned char *icon_rgba(int size)
{
    static const float bar_off[5] = {-2.0f, -1.0f, 0.0f, 1.0f, 2.0f};
    static const float bar_h[5] = {0.34f, 0.62f, 1.0f, 0.55f, 0.38f};
    unsigned char *px;
    float s, r, bw, pitch, maxh, half;
    int i, x, y;

    if (size < 4)
        size = 4;
    s = (float)size;
    r = s * 0.22f;
    bw = s * 0.11f;
    pitch = s * 0.19f;
    maxh = s * 0.62f;
    half = s * 0.5f;

    px = malloc((size_t)size * (size_t)size * 4u);
    if (!px)
        return NULL;
    for (y = 0; y < size; y++) {
        for (x = 0; x < size; x++) {
            unsigned char *p = px + ((size_t)y * (size_t)size + (size_t)x) * 4u;
            float fx = (float)x + 0.5f, fy = (float)y + 0.5f;
            /* Signed distance to the rounded rectangle (negative = inside). */
            float qx = fabsf(fx - half) - (half - r);
            float qy = fabsf(fy - half) - (half - r);
            float ox = qx > 0.0f ? qx : 0.0f;
            float oy = qy > 0.0f ? qy : 0.0f;
            float d = sqrtf(ox * ox + oy * oy) - r;
            float a;

            if (d >= 0.0f) {
                memset(p, 0, 4);
                continue;
            }
            a = d > -1.0f ? -d : 1.0f;
            p[0] = 35;
            p[1] = 47;
            p[2] = 71;
            p[3] = (unsigned char)(a * 255.0f);
            for (i = 0; i < 5; i++) {
                float cx = half + bar_off[i] * pitch;
                float bh = bar_h[i] * maxh;

                if (fabsf(fx - cx) <= bw * 0.5f && fabsf(fy - half) <= bh * 0.5f) {
                    p[0] = 235;
                    p[1] = 230;
                    p[2] = 218;
                    p[3] = 255;
                }
            }
        }
    }
    return px;
}
