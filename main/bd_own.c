// main/bd_own.c - see bd_own.h.
#include "bd_own.h"

#include <stddef.h>
#include <string.h>

_Static_assert(sizeof(bd_own_glyph_t) == 30 && sizeof(bd_own_name_t) == 266 && sizeof(bd_own_t) == 2136 &&
               offsetof(bd_own_name_t, glyph) == 26, "bd_own_t layout changed");

static uint32_t check(const bd_own_t *own) { return bd_crc32(&own->id, sizeof(*own) - sizeof(own->crc)); }

void bd_own_seal(bd_own_t *own) { own->crc = check(own); }

// UTF-8 of one to three bytes; 0 at the end and for anything else.
static uint32_t next(const char **p) {
    const uint8_t *b = (const uint8_t *)*p;
    const int n = b[0] < 0x80 ? 1 : b[0] >> 5 == 6 ? 2 : b[0] >> 4 == 14 ? 3 : 0;
    if (!n || !b[0] || (n > 1 && b[1] >> 6 != 2) || (n > 2 && b[2] >> 6 != 2)) return 0;
    *p += n;
    return n == 1 ? b[0] : n == 2 ? (b[0] & 31u) << 6 | (b[1] & 63u) : (b[0] & 15u) << 12 | (b[1] & 63u) << 6 | (b[2] & 63u);
}

bool bd_own_valid(const bd_own_t *own) {
    if (!own->id || own->crc != check(own)) return false;
    for (int i = 0; i < BD_MONSTERS; i++) {
        const bd_own_name_t *n = &own->of[i];
        if (n->len > BD_OWN_BYTES || n->text[n->len] || memchr(n->text, 0, n->len)) return false;
        const char *p = n->text;
        int count = 0;
        for (uint32_t c; (c = next(&p)); count++) if (c < 32 || c == 127) return false;
        if (p != n->text + n->len || count > BD_OWN_CHARS) return false;
        for (int g = 0; g < BD_OWN_CHARS; g++) if (n->glyph[g].advance > 12) return false;
    }
    return true;
}

bool bd_own_merge(bd_own_t *mine, const bd_own_t *news, bd_save_t *save) {
    if (!bd_own_valid(news) || mine->id == news->id) return false;
    for (int i = 0; i < BD_MONSTERS; i++) if (news->of[i].len) mine->of[i] = news->of[i];
    for (int i = 0; i < save->picked; i++) {
        if (news->of[save->species[i]].len && save->name[i] != BD_NAME_UNSET) save->name[i] = BD_NAME_OWN;
    }
    mine->id = news->id;
    bd_own_seal(mine);
    return true;
}

const bd_own_glyph_t *bd_own_glyph(const bd_own_t *own, uint32_t code) {
    for (int i = 0; own && code && i < BD_MONSTERS; i++) {
        for (int g = 0; g < BD_OWN_CHARS; g++) if (own->of[i].glyph[g].code == code) return &own->of[i].glyph[g];
    }
    return NULL;
}

const char *bd_own_text(const bd_own_t *own, int species) {
    if (!own || !own->of[species].len) return NULL;
    const char *p = own->of[species].text;
    for (uint32_t c; (c = next(&p)); ) if (c > 126 && !bd_own_glyph(own, c)) return NULL;
    return own->of[species].text;
}
