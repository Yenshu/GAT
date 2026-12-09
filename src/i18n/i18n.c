#include "i18n.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

/* One string table per language, in src/i18n/i18n_<code>.c. */
extern const char *const i18n_strings_en[STR_COUNT];
extern const char *const i18n_strings_de[STR_COUNT];
extern const char *const i18n_strings_fr[STR_COUNT];
extern const char *const i18n_strings_es[STR_COUNT];
extern const char *const i18n_strings_pt[STR_COUNT];

static const char *const *const kStrings[I18N_LANG_COUNT] = {
    [I18N_EN] = i18n_strings_en,
    [I18N_DE] = i18n_strings_de,
    [I18N_FR] = i18n_strings_fr,
    [I18N_ES] = i18n_strings_es,
    [I18N_PT] = i18n_strings_pt,
};

static const char *const kLangNames[I18N_LANG_COUNT] = {
    [I18N_EN] = "English",
    [I18N_DE] = "Deutsch",
    [I18N_FR] = "Français",
    [I18N_ES] = "Español",
    [I18N_PT] = "Português",
};

const unsigned int i18n_glyph_ranges[] = {
    0x0020, 0x00FF,   /* Latin + Latin-1 supplement */
    0x0100, 0x024F,   /* Latin Extended-A/B */
    0x1E00, 0x1EFF,   /* Latin Extended Additional */
    0x2010, 0x2030,   /* general punctuation */
    0x20AC, 0x20AC,   /* euro */
    0x2122, 0x2122,   /* trademark */
    0x2699, 0x2699,   /* gear (settings icon) */
    0x27F3, 0x27F3,   /* clockwise circled arrow (refresh icon) */
    0
};

static const char *const kLangCodes[I18N_LANG_COUNT] = {
    [I18N_EN] = "en",
    [I18N_DE] = "de",
    [I18N_FR] = "fr",
    [I18N_ES] = "es",
    [I18N_PT] = "pt",
};

/* -1 until the first lookup; detection runs once. */
static int g_lang = -1;

/*
 * Points at the selected language's table only; tables of the other
 * languages stay dormant in rodata and are never touched.
 */
static const char *const *g_table;

/* Maps "de", "de_DE.UTF-8", "de-DE", "deutsch", ... to a language, or -1. */
static int parse_locale(const char *s)
{
    char code[16];
    size_t i, n = 0;

    if (!s)
        return -1;
    while (*s == ' ' || *s == '\t')
        s++;
    while (*s && *s != '_' && *s != '-' && *s != '.' && *s != '@' && n < sizeof(code) - 1)
        code[n++] = (char)tolower((unsigned char)*s++);
    code[n] = '\0';
    for (i = 0; i < (size_t)I18N_LANG_COUNT; i++) {
        if (strcmp(code, kLangCodes[i]) == 0)
            return (int)i;
    }
    /* Full native names for shells that set LANG to a word, not a code. */
    for (i = 0; i < (size_t)I18N_LANG_COUNT; i++) {
        char name[32];
        size_t j;

        for (j = 0; kLangNames[i][j] && j < sizeof(name) - 1; j++)
            name[j] = (char)tolower((unsigned char)kLangNames[i][j]);
        name[j] = '\0';
        if (strcmp(code, name) == 0)
            return (int)i;
    }
    return -1;
}

static I18nLang os_lang(void)
{
#if defined(_WIN32)
    switch (PRIMARYLANGID(GetUserDefaultUILanguage())) {
    case LANG_GERMAN:
        return I18N_DE;
    case LANG_FRENCH:
        return I18N_FR;
    case LANG_SPANISH:
        return I18N_ES;
    case LANG_PORTUGUESE:
        return I18N_PT;
    default:
        return I18N_EN;
    }
#else
    return I18N_EN;
#endif
}

static I18nLang detect(void)
{
    static const char *const vars[] = {
        "GAT_LANG", "LC_ALL", "LC_MESSAGES", "LANG"
    };
    size_t i;
    int lang;

    for (i = 0; i < sizeof(vars) / sizeof(vars[0]); i++) {
        const char *v = getenv(vars[i]);

        if (v && *v && (lang = parse_locale(v)) >= 0)
            return (I18nLang)lang;
    }
    return os_lang();
}

static void ensure_lang(void)
{
    if (g_lang >= 0)
        return;
    g_lang = (int)detect();
    g_table = kStrings[g_lang];
}

const char *i18n_str(StrId id)
{
    const char *s;

    if (id < 0 || id >= STR_COUNT)
        return "";
    ensure_lang();
    s = g_table ? g_table[id] : NULL;
    if (!s)
        s = i18n_strings_en[id];
    return s ? s : "";
}

I18nLang i18n_lang(void)
{
    ensure_lang();
    return (I18nLang)g_lang;
}

void i18n_set_lang(I18nLang lang)
{
    if (lang < 0 || lang >= I18N_LANG_COUNT)
        return;
    g_lang = (int)lang;
    g_table = kStrings[lang];
}

const char *i18n_lang_name(I18nLang lang)
{
    if (lang < 0 || lang >= I18N_LANG_COUNT)
        return "?";
    return kLangNames[lang];
}

const char *i18n_lang_code(I18nLang lang)
{
    if (lang < 0 || lang >= I18N_LANG_COUNT)
        return "";
    return kLangCodes[lang];
}

int i18n_lang_from_code(const char *s)
{
    return parse_locale(s);
}

const char *i18n_raw(I18nLang lang, StrId id)
{
    if (lang < 0 || lang >= I18N_LANG_COUNT || id < 0 || id >= STR_COUNT)
        return NULL;
    return kStrings[lang][id];
}
