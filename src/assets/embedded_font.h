#ifndef GAT_EMBEDDED_FONT_H
#define GAT_EMBEDDED_FONT_H

/*
 * The GUI fonts, compiled in from src/assets/fonts/Lexend-*-Latin.ttf by mkfont
 * (generated .c files in the build dir). Loaded with
 * nk_font_atlas_add_from_memory(); stay valid for the process lifetime.
 * Regular is the body text weight, SemiBold the button/title/label weight.
 */
extern const unsigned char embedded_lexend_regular_ttf[];
extern const unsigned int embedded_lexend_regular_ttf_len;
extern const unsigned char embedded_lexend_semibold_ttf[];
extern const unsigned int embedded_lexend_semibold_ttf_len;

#endif
