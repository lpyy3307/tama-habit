// main/bd_lang.c - see bd_lang.h.
#include "bd_lang.h"

#include <string.h>

static bd_lang_t s_lang;

void bd_lang_set(bd_lang_t lang) { s_lang = lang < BD_LANGS ? lang : BD_LANG_EN; }
bd_lang_t bd_lang(void) { return s_lang; }

const char *bd_lang_code(void) {
    static const char *const CODE[BD_LANGS] = { "en", "zh-Hans", "zh-Hant-HK", "ja" };
    return CODE[s_lang];
}

const char *bd_tr_to(bd_lang_t lang, const char *english) {
    if (lang == BD_LANG_EN) return english;
    for (int lo = 0, hi = bd_word_count - 1; lo <= hi; ) {
        const int mid = (lo + hi) / 2, order = strcmp(english, bd_words[mid].en);
        if (order == 0) return bd_words[mid].in[lang - 1];
        if (order < 0) hi = mid - 1;
        else lo = mid + 1;
    }
    return english;
}

const char *bd_tr(const char *english) { return bd_tr_to(s_lang, english); }
