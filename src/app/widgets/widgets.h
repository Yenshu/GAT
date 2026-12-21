#ifndef GAT_WIDGETS_H
#define GAT_WIDGETS_H

#include "nuklear/nk_config.h"
#include "nuklear.h"

/*
 * Generic controls and their shared helpers, no App dependency: the buttons
 * and the filter switch (buttons.c, filter_switch.c), the canvas-drawn
 * vector icons (icons.c), the text measuring helpers (text.c) and the
 * pointer-cursor hover tracking (cursor.c).
 * The suede palette they draw with is in app/theme/colors.h.
 */

/* Vector-drawn icon identifiers for ui_icon_button (icons.c). */
typedef enum {
    UI_ICON_GEAR,
    UI_ICON_REFRESH
} UiIcon;

/*
 * Pointer-cursor tracking for the frame: which shape the pointer needs.
 * ui_run shows the OS pointing hand when `hand` is set, the "not allowed"
 * circle when `no` is set.
 */
typedef struct {
    int hand; /* an enabled clickable control is hovered */
    int no;   /* a disabled control is hovered */
} UiCursor;

/*
 * Records hover of the next widget's cell into *cur — call it immediately
 * before a clickable widget, it peeks the cell Nuklear is about to hand
 * out and tells enabled from nk_widget_disable()-wrapped cells.
 */
void click_cursor(struct nk_context *ctx, UiCursor *cur);

/*
 * Same for a window's right titlebar button (a popup's X, the pinned
 * window's minus): nk_begin draws it without a widget cell, so the rect is
 * reproduced from the header metrics. `bounds` is the window rect, e.g.
 * nk_window_get_bounds(); titlebar buttons are never disabled.
 */
void title_button_cursor(struct nk_context *ctx, struct nk_rect bounds, UiCursor *cur);

/* Draws text, one wrapped label per line, in rows sized to fit. */
void text_block(struct nk_context *ctx, const char *text, struct nk_color color);

/* Vertical pitch of text_block at `row_width`, including the row spacing. */
float text_block_height(struct nk_context *ctx, const char *text, float row_width);

/* Rendered width of a label in the current font. */
float text_width(struct nk_context *ctx, const char *s);

/* Width of a label inside a button cell: text plus the button's side padding. */
float button_label_width(struct nk_context *ctx, const char *label);

/*
 * Push/pop a font weight around a widget call; no-ops when `font` is NULL.
 *   int fp = font_push(ctx, ui_font_label()); ...; font_pop(ctx, fp);
 */
int font_push(struct nk_context *ctx, const struct nk_user_font *font);
void font_pop(struct nk_context *ctx, int pushed);

/* On/off pill switch; the whole cell is the click target. Non-zero when toggled. */
int ui_filter_switch(struct nk_context *ctx, int *on);

void ui_tooltip(struct nk_context *ctx, const char *text, struct nk_rect bounds,
                float *timer, nk_bool *clicked, int above);

/* Vector microphone glyph centered in box, slashed when muted (icons.c). */
void ui_draw_mic(struct nk_command_buffer *canvas, struct nk_rect box,
                 struct nk_color color, int muted);

/* Vector gear / circular-arrow glyphs centered in box (icons.c). */
void ui_draw_gear(struct nk_command_buffer *canvas, struct nk_rect box,
                  struct nk_color color);
void ui_draw_refresh(struct nk_command_buffer *canvas, struct nk_rect box,
                     struct nk_color color);

/* Hover fill inset by `hot_pad`; greyed and unclickable when !enabled. */
int ui_icon_button(struct nk_context *ctx, struct nk_rect *cell, UiIcon icon,
                   int enabled, struct nk_vec2 hot_pad, UiCursor *cur);

/* Not for an already disabled section: its disable_end re-enables. */
int ui_button(struct nk_context *ctx, const char *label, int enabled, UiCursor *cur);

/* Primary action button plus the mic glyph, live or slashed (muted), left of
 * the label: the tan accent, or the muted-red one when `danger`. */
int ui_action_button_mic(struct nk_context *ctx, const char *label, int danger,
                         UiCursor *cur, int muted);

#endif
