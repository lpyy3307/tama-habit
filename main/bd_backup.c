// main/bd_backup.c - see bd_backup.h
#include "bd_backup.h"

#include <string.h>

static const char DIGITS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

static void put(uint8_t *p, uint32_t v, int bytes) {
    for (int i = 0; i < bytes; i++) p[i] = (uint8_t)(v >> 8 * i);
}
static uint32_t get(const uint8_t *p, int bytes) {
    uint32_t v = 0;
    for (int i = 0; i < bytes; i++) v |= (uint32_t)p[i] << 8 * i;
    return v;
}

int bd_backup_encode(const bd_save_t *s, const bd_own_t *own, char out[BD_BACKUP_MAX_TEXT]) {
    uint8_t raw[BD_BACKUP_MAX_BYTES];
    int first = 0, end = (int)sizeof(s->read);
    while (end > 0 && !s->read[end - 1]) end--;
    while (first < end && !s->read[first]) first++;
    raw[0] = (uint8_t)s->version;
    raw[1] = (uint8_t)(s->sound | s->habit << 1 | s->lang << 5);
    raw[2] = s->best_level;
    raw[3] = s->picked;
    memcpy(raw + 4, s->species, BD_MONSTERS);
    memcpy(raw + 12, s->name, BD_MONSTERS);
    put(raw + 20, (uint32_t)s->last_seen, 4);              // enough until the year 2106
    put(raw + 24, (uint32_t)first, 2);
    put(raw + 26, (uint32_t)(end - first), 2);
    memcpy(raw + 28, s->outfit, sizeof(s->outfit));
    int typed = 0;
    for (int i = 0; own && i < s->picked; i++) if (s->name[i] == BD_NAME_OWN) typed += own->of[s->species[i]].len ? 1 + own->of[s->species[i]].len : 0;
    raw[BD_BACKUP_HEAD] = (uint8_t)typed;
    int n = typed ? BD_BACKUP_HEAD + 1 : BD_BACKUP_HEAD;       // version 2 as long as no name was typed
    memcpy(raw + n, s->read + first, (size_t)(end - first));
    n += end - first;
    for (int i = 0; typed && i < s->picked; i++) {
        const bd_own_name_t *name = &own->of[s->species[i]];
        if (s->name[i] != BD_NAME_OWN || !name->len) continue;
        raw[n++] = (uint8_t)(s->species[i] << 5 | name->len);
        memcpy(raw + n, name->text, name->len);
        n += name->len;
    }
    put(raw + n, bd_crc32(raw, n), 4);
    n += 4;

    int len = (int)sizeof(BD_BACKUP_PREFIX "2.") - 1;
    memcpy(out, typed ? BD_BACKUP_PREFIX "3." : BD_BACKUP_PREFIX "2.", (size_t)len);
    uint32_t bits = 0;
    int count = 0;
    for (int i = 0; i < n; i++) {
        bits = bits << 8 | raw[i];
        for (count += 8; count >= 6; count -= 6) out[len++] = DIGITS[bits >> (count - 6) & 63];
    }
    if (count) out[len++] = DIGITS[bits << (6 - count) & 63];
    out[len] = 0;
    return len;
}

bool bd_backup_decode(const char *text, bd_save_t *save, bd_own_t *own) {
    uint8_t raw[BD_BACKUP_MAX_BYTES];
    const char *p = strstr(text, BD_BACKUP_PREFIX);
    if (!p) return false;
    uint32_t bits = 0;
    bool dot = false;
    int count = 0, n = 0, head = 0, typed = 0, want = 1;              // the header says how much follows
    for (p += sizeof(BD_BACKUP_PREFIX) - 1; n < want; p++) {
        if (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t') continue;
        if (!head) {
            if (*p < '1' || *p > '3') return false;
            want = head = *p == '1' ? 28 : *p == '2' ? BD_BACKUP_HEAD : BD_BACKUP_HEAD + 1;
            continue;
        }
        if (!dot) {
            if (*p != '.') return false;
            dot = true;
            continue;
        }
        const char *digit = *p ? strchr(DIGITS, *p) : NULL;
        if (!digit) return false;
        bits = bits << 6 | (uint32_t)(digit - DIGITS);
        count += 6;
        if (count < 8) continue;
        count -= 8;
        raw[n++] = (uint8_t)(bits >> count);
        if (n == head) {
            const uint32_t bytes = get(raw + 26, 2);
            if (get(raw + 24, 2) + bytes > sizeof(save->read)) return false;
            typed = head > BD_BACKUP_HEAD ? raw[BD_BACKUP_HEAD] : 0;
            if (typed > BD_BACKUP_NAMES) return false;
            want = head + (int)bytes + typed + 4;
        }
    }
    if (get(raw + n - 4, 4) != bd_crc32(raw, n - 4)) return false;

    bd_save_t s;
    bd_save_init(&s);
    s.version = raw[0];
    s.sound = raw[1] & 1;
    s.habit = (raw[1] >> 1) & 15;
    s.lang = raw[1] >> 5;
    s.best_level = raw[2];
    s.picked = raw[3];
    memcpy(s.species, raw + 4, BD_MONSTERS);
    memcpy(s.name, raw + 12, BD_MONSTERS);
    s.last_seen = get(raw + 20, 4);
    memcpy(s.read + get(raw + 24, 2), raw + head, get(raw + 26, 2));
    if (head > 28) memcpy(s.outfit, raw + 28, sizeof(s.outfit));
    if (!bd_save_valid(&s)) return false;
    memset(own, 0, sizeof(*own));
    for (const uint8_t *p = raw + n - 4 - typed, *end = raw + n - 4; p < end; ) {
        const int len = *p & 31;
        bd_own_name_t *name = &own->of[*p++ >> 5];
        if (len > BD_OWN_BYTES || len > end - p) return false;
        name->len = (uint8_t)len;
        memcpy(name->text, p, (size_t)len);
        name->text[len] = 0;
        p += len;
    }
    own->id = 1;
    bd_own_seal(own);
    if (!bd_own_valid(own)) return false;
    *save = s;
    return true;
}
