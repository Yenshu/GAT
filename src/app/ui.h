#ifndef GAT_UI_H
#define GAT_UI_H

struct nk_user_font;

/* Layout scale set by ui_run: monitor content scale divided by the
 * framebuffer/window ratio (1.0 at 96 DPI on Windows/X11). */
float ui_scale(void);

/* Round a value already in scaled UI coordinates to a whole pixel. */
float ui_round(float v);

/* Lexend SemiBold at the body height, set by app_init_nuklear; NULL before.
 * ui_font_label is the section-label font (currently shares the semibold bake),
 * ui_font_icon the DejaVu gear/refresh font baked at a larger face. */
const struct nk_user_font *ui_font_semibold(void);
const struct nk_user_font *ui_font_label(void);
const struct nk_user_font *ui_font_icon(void);

/* Scale a fixed 96-DPI pixel metric and snap it to a whole UI pixel. */
float ui_px(float v);

#define SC(v) ui_px((float)(v))

#endif
