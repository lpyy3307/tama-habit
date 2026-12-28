// main/bd_own.h - names typed on the website. Pure C.
//
// The website writes a sealed bd_own_t into its copy of the app (see the inbox in main.c). At the
// next start the device merges it once into the table it keeps in NVS. A name belongs to a kind of
// monster, so it can wait for an egg that has not hatched. Characters outside ASCII bring their own
// dots, because the fonts of the app hold only the characters that the app itself needs.
// site/names.js writes this layout byte for byte.
#pragma once

#include "bd_core.h"

#define BD_OWN_BYTES  24                   // of UTF-8
#define BD_OWN_CHARS  8
#define BD_OWN_ROWS   13                   // a line of the 12-dot fonts; the baseline is below row 10

typedef struct {
    uint16_t code;                         // 0 = none
    uint8_t  advance;
    uint8_t  zero;
    uint16_t row[BD_OWN_ROWS];             // bit 15 = leftmost dot, 12 are used
} bd_own_glyph_t;

typedef struct {
    uint8_t        len;                    // 0 = no name typed for this monster
    char           text[BD_OWN_BYTES + 1];
    bd_own_glyph_t glyph[BD_OWN_CHARS];
} bd_own_name_t;

typedef struct {
    uint32_t      crc;                     // of everything after it
    uint32_t      id;                      // another one for every installation, never 0
    bd_own_name_t of[BD_MONSTERS];         // by species
} bd_own_t;

void bd_own_seal(bd_own_t *own);
bool bd_own_valid(const bd_own_t *own);
// Takes the names that arrived over into mine and gives them to the monsters that already have a
// name. False when there is nothing new.
bool bd_own_merge(bd_own_t *mine, const bd_own_t *news, bd_save_t *save);
// The typed name, or NULL when there is none or its dots are missing.
const char *bd_own_text(const bd_own_t *own, int species);
const bd_own_glyph_t *bd_own_glyph(const bd_own_t *own, uint32_t code);
