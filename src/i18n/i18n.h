#ifndef GAT_I18N_H
#define GAT_I18N_H

/*
 * Compile-time string table for all user-visible text, shared by the
 * engine and GUI. No setlocale(): the language comes from
 * GAT_LANG, then the LC_ALL/LC_MESSAGES/LANG environment
 * variables, then the OS UI language (Windows), then English.
 *
 * Translations keep the same printf placeholders in the same order as the
 * English string; a NULL table cell falls back to English. Add new IDs at
 * the end of StrId and fill every src/i18n/i18n_<code>.c table.
 */

typedef enum {
    I18N_EN = 0,
    I18N_DE,
    I18N_FR,
    I18N_ES,
    I18N_PT,
    I18N_LANG_COUNT
} I18nLang;

typedef enum {
    STR_OUT_OF_MEMORY,
    STR_STREAM_STOPPED,

    /* main.c: --help */
    STR_USAGE,

    /* engine.c, devices.c and auto_output.c: errors and log lines */
    STR_ERR_INVALID_IN_IDX,
    STR_ERR_INVALID_OUT_IDX,
    STR_ERR_NO_IN_CH,
    STR_ERR_NO_OUT_CH,
    STR_ERR_NO_48K_IN,
    STR_ERR_NO_48K_OUT,
    STR_LOG_VMIC_REMOVE,
    STR_LOG_VMIC_CREATE,
    STR_LOG_VMIC_ONLY,
    STR_LOG_VMIC_NO_PULSE,
    STR_CABLE_INTRO,
    STR_CABLE_OS,
    STR_CABLE_ALT,
    STR_ERR_PA_INIT,
    STR_ERR_NO_INIT,
    STR_ERR_DENOISER,
    STR_ERR_OPEN_IN,
    STR_ERR_OPEN_OUT,
    STR_ERR_START_CAP,
    STR_ERR_START_PLAY,

    /* the GUI */
    STR_AUTO_OUTPUT,
    STR_NO_MICROPHONE,
    STR_MIC_LABEL,
    STR_OUTPUT_LABEL,
    STR_LANGUAGE,
    STR_START,
    STR_STOP,
    STR_PICK_MIC,
    STR_STOPPED,
    STR_VAD,
    STR_NO_DEVICES,
    STR_STREAMING_GUI,
    STR_NO_48K_TAG,
    STR_WINDOW_TITLE,
    STR_NO_DISPLAY,
    STR_NO_GL,
    STR_LICENSES,
    STR_LICENSE_MISSING,
    STR_MINIMIZE_TO_TRAY,
    STR_QUIT,
    STR_SETTINGS,
    STR_START_ON_BOOT,
    STR_ALREADY_RUNNING,
    STR_NOISE_FILTER,
    STR_AUTO_START_FILTER,
    STR_SELECT_MIC_GUI,
    STR_OUTPUT_UNAVAILABLE_TAG,
    STR_ERR_OUTPUT_UNAVAILABLE,
    STR_ERR_OPEN_BROWSER,
    STR_TIP_COPY_VERSION,
    STR_TIP_NOISE_FILTER,

    STR_COUNT
} StrId;

/* The translated string for id ("" for an out-of-range id). */
const char *i18n_str(StrId id);

/* The current language (detected lazily, or the last i18n_set_lang). */
I18nLang i18n_lang(void);
void i18n_set_lang(I18nLang lang);

/* Native display name, e.g. for a language picker ("Deutsch"). */
const char *i18n_lang_name(I18nLang lang);

/* Short code for a language ("en", "de", ...); "" for an out-of-range lang. */
const char *i18n_lang_code(I18nLang lang);

/* Language for a code or locale string ("de", "de_DE.UTF-8", ...), or -1. */
int i18n_lang_from_code(const char *s);

/* The raw table cell without the English fallback; NULL if untranslated. */
const char *i18n_raw(I18nLang lang, StrId id);

/*
 * NUL-terminated list of {lo, hi} codepoint pairs covering every character the
 * translations use (Latin-1 + Latin Extended + general punctuation).
 * src/app/app_nuklear.c passes it to nk_font_config.range; it lives here so
 * tests can check coverage without Nuklear. Compatible with const nk_rune * (nk_rune is unsigned int).
 */
extern const unsigned int i18n_glyph_ranges[];

#endif
