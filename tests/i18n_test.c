/*
 * i18n table checks, no audio devices needed:
 *  - every language fills every StrId with a non-empty string
 *  - printf placeholders match the English string in count and order
 *  - every non-ASCII codepoint used is inside i18n_glyph_ranges (font atlas)
 *  - language detection honours GAT_LANG
 */
#include "test_util.h"

#include "i18n/i18n.h"

#include <stdio.h>
#include <string.h>

/* Collects the conversion chars of each %-spec in order ("%%" skipped). */
static int collect_specs(const char *s, char *out, size_t cap)
{
    size_t n = 0;

    while (*s) {
        if (*s++ != '%')
            continue;
        if (*s == '%') {
            s++;
            continue;
        }
        while (*s && strchr("-+ #0", *s))
            s++;
        while (*s >= '0' && *s <= '9')
            s++;
        if (*s == '.') {
            s++;
            while (*s >= '0' && *s <= '9')
                s++;
        }
        while (*s && strchr("hljztL", *s))
            s++;
        if (!*s || n + 1 >= cap)
            return -1;
        out[n++] = *s++;
    }
    out[n] = '\0';
    return 0;
}

static unsigned decode_utf8(const char **p)
{
    const unsigned char *s = (const unsigned char *)*p;
    unsigned cp;
    int len;

    if (s[0] < 0x80) {
        cp = s[0];
        len = 1;
    } else if ((s[0] & 0xE0) == 0xC0) {
        cp = s[0] & 0x1F;
        len = 2;
    } else if ((s[0] & 0xF0) == 0xE0) {
        cp = s[0] & 0x0F;
        len = 3;
    } else {
        cp = s[0] & 0x07;
        len = 4;
    }
    while (--len > 0 && s[1])
        cp = (cp << 6) | (*++s & 0x3F);
    *p = (const char *)s + 1;
    return cp;
}

static int covered(unsigned cp)
{
    const unsigned int *r = i18n_glyph_ranges;

    while (r[0]) {
        if (cp >= r[0] && cp <= r[1])
            return 1;
        r += 2;
    }
    return 0;
}

int main(void)
{
    char en_specs[64], specs[64];
    I18nLang lang;
    StrId id;

    /* Detection: env must be set before the first i18n_* call. */
    set_env("GAT_LANG", "de");
    CHECK(i18n_lang() == I18N_DE, "GAT_LANG=de -> i18n_lang() %d", i18n_lang());
    i18n_set_lang(I18N_EN);
    CHECK(i18n_lang() == I18N_EN, "i18n_set_lang(I18N_EN) -> %d", i18n_lang());
    i18n_set_lang(I18N_LANG_COUNT);
    CHECK(i18n_lang() == I18N_EN, "i18n_set_lang(out of range) -> %d", i18n_lang());

    for (lang = I18N_EN; lang < I18N_LANG_COUNT; lang++) {
        const char *name = i18n_lang_name(lang);

        CHECK(name && name[0], "lang %d: empty native name", lang);
        for (id = 0; id < STR_COUNT; id++) {
            const char *en = i18n_raw(I18N_EN, id);
            const char *tr = i18n_raw(lang, id);

            CHECK(en && en[0], "English string %d missing", id);
            CHECK(tr && tr[0], "%s string %d missing", name, id);
            if (!en || !tr)
                continue;

            CHECK(collect_specs(en, en_specs, sizeof(en_specs)) == 0,
                  "English string %d: unparseable placeholders", id);
            CHECK(collect_specs(tr, specs, sizeof(specs)) == 0,
                  "%s string %d: unparseable placeholders", name, id);
            CHECK(strcmp(en_specs, specs) == 0,
                  "%s string %d: placeholders \"%s\" != English \"%s\"",
                  name, id, specs, en_specs);

            while (*tr) {
                unsigned cp = decode_utf8(&tr);

                if (cp >= 0x80 && !covered(cp))
                    CHECK(0, "%s string %d: U+%04X outside i18n_glyph_ranges",
                          name, id, cp);
            }
        }
    }

    /* i18n_str() follows i18n_set_lang() and never returns NULL/"". */
    for (lang = I18N_EN; lang < I18N_LANG_COUNT; lang++) {
        i18n_set_lang(lang);
        for (id = 0; id < STR_COUNT; id++) {
            const char *s = i18n_str(id);

            CHECK(s && s[0], "%s i18n_str(%d) empty", i18n_lang_name(lang), id);
        }
    }
    i18n_set_lang(I18N_EN);
    CHECK(strcmp(i18n_str(STR_START), "Start microphone") == 0,
          "i18n_str(STR_START) -> \"%s\"", i18n_str(STR_START));
    i18n_set_lang(I18N_DE);
    CHECK(strcmp(i18n_str(STR_START), i18n_raw(I18N_DE, STR_START)) == 0,
          "i18n_str(STR_START) de -> \"%s\"", i18n_str(STR_START));

    TEST_SUMMARY("i18n");
    printf("i18n: %d languages x %d strings OK\n", (int)I18N_LANG_COUNT, (int)STR_COUNT);
    return 0;
}
