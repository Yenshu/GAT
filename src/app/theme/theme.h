#ifndef GAT_THEME_H
#define GAT_THEME_H

#include "nuklear/nk_config.h"
#include "nuklear.h"

/*
 * The "blue suede" theme application: the palette itself is in colors.h,
 * the shared text/popup/cursor helpers are in app/widgets/widgets.h and
 * app/popups/popup.h.
 */

/* Applies the suede palette plus rounded controls and side margins. */
void theme_suede(struct nk_context *ctx);

/* Tan-leather accent: makes the next button the primary action. Pop after it. */
void accent_push(struct nk_context *ctx);

/* Muted-red accent for the Stop button (same push/pop sequence as accent_push). */
void danger_push(struct nk_context *ctx);

void accent_pop(struct nk_context *ctx);

#endif
