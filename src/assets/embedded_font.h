#ifndef GAT_EMBEDDED_FONT_H
#define GAT_EMBEDDED_FONT_H

/*
 * The GUI fonts, compiled in from the TTFs in src/assets/fonts by mkfont
 * (generated .c files in the build dir). Loaded with
 * nk_font_atlas_add_from_memory(); stay valid for the process lifetime.
 * Regular is the body text weight, SemiBold the button/title/label weight.
 * DejaVuSans-Icons only carries the U+2699 gear and U+27F3 refresh glyphs
 * that Lexend doesn't have.
 */
extern const unsigned char embedded_lexend_regular_latin_ttf[];
extern const unsigned int embedded_lexend_regular_latin_ttf_len;
extern const unsigned char embedded_lexend_semibold_latin_ttf[];
extern const unsigned int embedded_lexend_semibold_latin_ttf_len;
extern const unsigned char embedded_dejavusans_icons_ttf[];
extern const unsigned int embedded_dejavusans_icons_ttf_len;

#endif
