// main/bd_lang.h - the languages of the app. The code is written in English; bd_tr() finds the
// same text in the chosen language. Pure C. The words live in tools/lang/words.txt.
#pragma once

#include <stdbool.h>

typedef enum { BD_LANG_EN = 0, BD_LANG_HANS, BD_LANG_HANT, BD_LANG_JA, BD_LANGS } bd_lang_t;

typedef struct { const char *en, *in[BD_LANGS - 1]; } bd_word_t;
extern const bd_word_t bd_words[];         // sorted by the English text
extern const int       bd_word_count;

void      bd_lang_set(bd_lang_t lang);
bd_lang_t bd_lang(void);
// For the lang attribute of the phone page.
const char *bd_lang_code(void);
// The text itself when the language is English or the text is not a known one.
const char *bd_tr(const char *english) __attribute__((format_arg(1)));
const char *bd_tr_to(bd_lang_t lang, const char *english) __attribute__((format_arg(2)));
