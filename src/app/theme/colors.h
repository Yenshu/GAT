#ifndef GAT_COLORS_H
#define GAT_COLORS_H

/*
 * The "blue suede" palette as braced struct nk_color initializers, shared by
 * the theme table in theme.c and by direct canvas drawing in the widgets,
 * panels and sections: dusty navy leather window base, suede-blue controls,
 * a tan leather accent for the primary action and cream stitching text.
 */

/* Status-bar chrome shared by the window's header strip and the licenses
 * footer: the bar fill plus the 1px seam at its inner edge. */
#define CHROME_BAR {30, 41, 63, 255}
#define CHROME_SEP {72, 90, 126, 255}
#define CHROME_TEXT_DIM {148, 158, 178, 255} /* footer text at rest */
#define CHROME_TEXT_HOT {200, 208, 224, 255} /* footer text on hover */

/* The accent button shades in theme.c deliberately differ slightly from
 * these and stay local there. */
#define SUEDE_CREAM {235, 230, 218, 255}  /* stitching text, knobs, cursors */
#define SUEDE_NAVY {44, 59, 88, 255}      /* deep suede navy window base */
#define SUEDE_PANEL {35, 47, 71, 255}     /* inset panels, header, off track */
#define SUEDE_HOVER {56, 74, 108, 255}    /* hover fill, off-track hover */
#define SUEDE_BUTTON {74, 98, 144, 255}   /* blue suede controls */
#define SUEDE_BUTTON_HOVER {90, 117, 168, 255}
#define SUEDE_INSET {32, 44, 67, 255}     /* sliders, edits, charts */
#define SUEDE_TAN {214, 164, 94, 255}     /* tan leather accent, on track */
#define SUEDE_TAN_HOVER {228, 181, 114, 255}
#define SUEDE_TAN_ACTIVE {241, 199, 135, 255}
#define SUEDE_GREY {158, 168, 190, 255}   /* muted text, disabled icons */
#define SUEDE_AMBER {230, 180, 80, 255}   /* notices and warnings */
#define SUEDE_LINK {110, 165, 220, 255}   /* clickable text links */
#define SUEDE_LINK_HOVER {150, 200, 245, 255}
#define SUEDE_OK {130, 200, 140, 255}     /* success marks (copied checkmark) */

#endif
