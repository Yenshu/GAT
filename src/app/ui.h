#ifndef GAT_UI_H
#define GAT_UI_H

struct nk_user_font;

/* Layout scale set by ui_run: monitor content scale divided by the
 * framebuffer/window ratio (1.0 at 96 DPI on Windows/X11). */
float ui_scale(void);

/* Round a value already in scaled UI coordinates to a whole pixel. */
float ui_round(float v);

/* Larger variant of the UI font for the icon glyphs, set by app_init_nuklear;
 * NULL before. */
const struct nk_user_font *ui_font_icon(void);

/* Scale a fixed 96-DPI pixel metric and snap it to a whole UI pixel. */
float ui_px(float v);

#define SC(v) ui_px((float)(v))

#endif
