#ifndef GAT_LICENSES_H
#define GAT_LICENSES_H

#include "nuklear/nk_config.h"
#include "nuklear.h"
#include "app/widgets/widgets.h"

/*
 * Licenses footer and popup. The footer row shows a clickable "Licenses"
 * link that opens a floating window listing this project's license and the
 * bundled third-party licenses. Texts are read from the LICENSE-<name>.txt
 * files packaged in the release archives; a missing file is replaced by a
 * link to the project's known license page.
 */

/* Row height the footer occupies; draw() reserves this much at the bottom. */
#define LICENSES_FOOTER_H 30

/* Draws the footer's clickable "Licenses" text and toggles the popup.
 * `cur` collects hover like click_cursor() for the pointer cursor. */
void licenses_footer(struct nk_context *ctx, UiCursor *cur);

/* Opens the licenses popup (e.g. from the settings popup). */
void licenses_open(void);

/* Draws the licenses popup window when open; call after the main nk_end. */
void licenses_draw(struct nk_context *ctx, float width, float height, UiCursor *cur);

/* Frees the loaded license texts. */
void licenses_free(void);

#endif
