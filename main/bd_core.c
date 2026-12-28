// main/bd_core.c - see bd_core.h.
#include "bd_core.h"

#include <stddef.h>
#include <string.h>

const char *const BD_NAMES[BD_NAME_COUNT] = {
    "Mochi", "Pip", "Luna", "Biscuit", "Ziggy", "Coco", "Nova", "Peanut",
    "Momo", "Ember", "Sunny", "Bubbles", "Pepper", "Kiki", "Waffle", "Star",
};
// Same order everywhere: see ART[] in bd_ui.c.
const char *const BD_SPECIES[BD_MONSTERS] = {
    "Puff Hamster", "Moon Cat", "Antler Bunny", "Mint Dragon",
    "Wave Otter", "Flame Fox", "Leaf Panda", "Fairy Axolotl",
};
// Same order as wear in tools/art/things.mjs.
const char *const BD_THINGS[BD_ITEMS] = {
    "Party hat", "Wizard hat", "Top hat", "Straw hat",
    "Woolly hat", "Pirate hat", "Chef's hat", "Graduation cap",
    "Round glasses", "Sunglasses", "Star glasses", "Heart glasses",
    "Hero mask", "Flying goggles", "Clown nose", "Moustache",
    "Stripy scarf", "Bow tie", "Gold medal", "Flower chain",
    "Bandana", "Pearl necklace", "Big bell", "Rainbow tie",
};
const char *const BD_CLUES[BD_MONSTERS] = {
    "It hides snacks in its cheeks. Who is it?",
    "It purrs when it is happy. Who is it?",
    "It hops on big back feet. Who is it?",
    "Its breath is very warm. Who is it?",
    "It floats on its back to eat. Who is it?",
    "It has a big bushy tail. Who is it?",
    "It munches bamboo all day. Who is it?",
    "It can grow back its legs! Who is it?",
};
const char *const BD_MONTHS[12] = {
    "January", "February", "March", "April", "May", "June",
    "July", "August", "September", "October", "November", "December",
};
const char *const BD_WEEKDAYS[7] = {
    "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday",
};

// The first growth comes quickly so the habit is rewarded inside the first week.
const uint8_t BD_FORM_NEED[4] = { 0, 3, 7, BD_CYCLE };

// Days-from-civil algorithm (proleptic Gregorian), valid for every date used here.
int32_t bd_day_from_date(int year, int month, int day) {
    year -= month <= 2;
    const int era = (year >= 0 ? year : year - 399) / 400;
    const int yoe = year - era * 400;
    const int doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
    const int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

bd_date_t bd_date_from_day(int32_t z) {
    z += 719468;
    const int era = (z >= 0 ? z : z - 146096) / 146097;
    const int doe = z - era * 146097;
    const int yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const int doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const int mp = (5 * doy + 2) / 153;
    const int month = mp + (mp < 10 ? 3 : -9);
    return (bd_date_t){ .year = yoe + era * 400 + (month <= 2), .month = month,
                        .day = doy - (153 * mp + 2) / 5 + 1 };
}

int bd_weekday(int32_t day) {              // 1970-01-01 was a Thursday
    return (int)(((day + 3) % 7 + 7) % 7);
}

int bd_days_in_month(int year, int month) {
    const int32_t first = bd_day_from_date(year, month, 1);
    return (int)(bd_day_from_date(month == 12 ? year + 1 : year,
                                  month == 12 ? 1 : month + 1, 1) - first);
}

int32_t bd_day_of(int64_t secs) {
    return (int32_t)(secs >= 0 ? secs / 86400 : (secs - 86399) / 86400);
}

int bd_hour_of(int64_t secs) {
    return (int)((secs - (int64_t)bd_day_of(secs) * 86400) / 3600);
}

int32_t bd_add_months(int32_t day, int months) {
    bd_date_t d = bd_date_from_day(day);
    int index = d.year * 12 + d.month - 1 + months;
    d.year = index / 12;
    d.month = index % 12 + 1;
    const int last = bd_days_in_month(d.year, d.month);
    return bd_day_from_date(d.year, d.month, d.day > last ? last : d.day);
}

// The simulator page copies this layout byte for byte into a restored install file.
_Static_assert(sizeof(bd_save_t) == 544 && offsetof(bd_save_t, last_seen) == 24 &&
               offsetof(bd_save_t, read) == 32, "bd_save_t layout changed");

uint32_t bd_crc32(const void *data, int n) {
    const uint8_t *p = data;
    uint32_t crc = 0xFFFFFFFFu;
    while (n--) {
        crc ^= *p++;
        for (int i = 0; i < 8; i++) crc = crc >> 1 ^ (crc & 1 ? 0xEDB88320u : 0);
    }
    return ~crc;
}

void bd_save_init(bd_save_t *s) {
    memset(s, 0, sizeof(*s));
    s->version = BD_SAVE_VERSION;
    s->sound = 1;
    memset(s->name, BD_NAME_UNSET, sizeof(s->name));
}

bool bd_save_valid(const bd_save_t *s) {
    if (s->version != BD_SAVE_VERSION || s->lang > BD_LANG_MAX || s->best_level > BD_LEVELS ||
        s->picked > BD_MONSTERS || s->last_seen < 0) return false;
    unsigned seen = 0;
    for (int i = 0; i < BD_MONSTERS; i++) {
        if (s->name[i] != BD_NAME_UNSET && s->name[i] > BD_NAME_OWN) return false;
        if (i >= s->picked) continue;
        if (s->species[i] >= BD_MONSTERS || (seen >> s->species[i] & 1)) return false;
        seen |= 1u << s->species[i];
    }
    return true;
}

static bool in_range(int32_t day) {
    return day >= BD_FIRST_DAY && day <= BD_LAST_DAY;
}

bool bd_is_read(const bd_save_t *s, int32_t day) {
    if (!in_range(day)) return false;
    const int32_t i = day - BD_FIRST_DAY;
    return (s->read[i >> 3] >> (i & 7)) & 1;
}

bool bd_set_read(bd_save_t *s, int32_t day, bool read) {
    if (!in_range(day)) return false;
    const int32_t i = day - BD_FIRST_DAY;
    const uint8_t bit = (uint8_t)(1u << (i & 7));
    if (read) s->read[i >> 3] |= bit;
    else s->read[i >> 3] &= (uint8_t)~bit;
    return true;
}

int bd_total(const bd_save_t *s) {
    int n = 0;
    for (unsigned i = 0; i < sizeof(s->read); i++) {
        for (uint8_t b = s->read[i]; b; b &= (uint8_t)(b - 1)) n++;
    }
    return n;
}

int bd_month_total(const bd_save_t *s, int year, int month) {
    const int32_t first = bd_day_from_date(year, month, 1);
    int n = 0;
    for (int i = 0; i < bd_days_in_month(year, month); i++) n += bd_is_read(s, first + i);
    return n;
}

int bd_month_best(const bd_save_t *s, int year, int month) {
    const int32_t first = bd_day_from_date(year, month, 1);
    int best = 0;
    for (int i = 0, run = 0; i < bd_days_in_month(year, month); i++) {
        run = bd_is_read(s, first + i) ? run + 1 : 0;
        if (run > best) best = run;
    }
    return best;
}

int bd_month_stage(int ticks, int days) {
    static const uint8_t NEED[] = { 1, 4, 8, 13, 20 };        // the first step on the first day
    int stage = 0;
    while (stage < 5 && ticks >= NEED[stage]) stage++;
    return ticks >= days ? 6 : stage;
}

int bd_streak(const bd_save_t *s, int32_t today) {
    int32_t day = bd_is_read(s, today) ? today : today - 1;
    int n = 0;
    while (bd_is_read(s, day)) {
        n++;
        day--;
    }
    return n;
}

int bd_days_missed(const bd_save_t *s, int32_t today) {
    for (int32_t day = today - 1; day >= BD_FIRST_DAY; day--) {
        if (bd_is_read(s, day)) return (int)(today - 1 - day);
    }
    return 0;
}

bool bd_can_edit(int32_t day, int32_t today) {
    return in_range(day) && day <= today && day > today - BD_EDIT_DAYS;
}

int bd_level(int total) {
    if (total >= BD_CYCLE * BD_MONSTERS) return BD_LEVELS;
    int level = total / BD_CYCLE * 3;
    for (int form = BD_BABY; form < BD_SUPER; form++) level += total % BD_CYCLE >= BD_FORM_NEED[form];
    return level;
}

int bd_level_need(int level) {
    return level <= 0 ? 0 : (level - 1) / 3 * BD_CYCLE + BD_FORM_NEED[(level - 1) % 3 + 1];
}

int bd_days_to_next(int total) {
    const int level = bd_level(total);
    return level < BD_LEVELS ? bd_level_need(level + 1) - total : 0;
}

bd_pal_t bd_pal(const bd_save_t *s, int total) {
    bd_pal_t p = { 0 };
    if (s->picked == 0) return p;
    p.slot = total / BD_CYCLE;
    if (p.slot >= s->picked) p.slot = s->picked - 1;       // the next egg is not chosen yet
    p.day = total - p.slot * BD_CYCLE;
    if (p.day > BD_CYCLE) p.day = BD_CYCLE;
    while (p.form < BD_SUPER && p.day >= BD_FORM_NEED[p.form + 1]) p.form++;
    return p;
}

bool bd_needs_egg(const bd_save_t *s, int32_t today) {
    if (s->picked >= BD_MONSTERS) return false;
    const int fed = s->picked * BD_CYCLE, total = bd_total(s);
    return s->picked == 0 || total > fed || (total == fed && !bd_is_read(s, today));
}

bool bd_species_free(const bd_save_t *s, int species) {
    for (int i = 0; i < s->picked; i++) if (s->species[i] == species) return false;
    return species >= 0 && species < BD_MONSTERS;
}

bool bd_pick_egg(bd_save_t *s, int species) {
    if (s->picked >= BD_MONSTERS || !bd_species_free(s, species)) return false;
    s->species[s->picked] = (uint8_t)species;
    s->picked++;
    return true;
}

// outfit[] is one 24-bit number: worn kind + 1 for each slot (4 bits each), presents opened
// (5 bits), seed (7 bits). Records of the first version hold zeros there: nothing found yet.
// A senseless value is read as "nothing"; clothes are never a reason to refuse the ticks.
enum { GIFTS_AT = 12, SEED_AT = 17 };

static uint32_t outfit(const bd_save_t *s) {
    return s->outfit[0] | (uint32_t)s->outfit[1] << 8 | (uint32_t)s->outfit[2] << 16;
}

static void set_outfit(bd_save_t *s, int at, uint32_t mask, uint32_t value) {
    const uint32_t v = (outfit(s) & ~(mask << at)) | value << at;
    for (int i = 0; i < 3; i++) s->outfit[i] = (uint8_t)(v >> 8 * i);
}

static uint32_t mix(int seed, int what) {
    uint32_t h = (uint32_t)seed * 0x9E3779B1u + (uint32_t)what * 0x85EBCA77u;
    h = (h ^ h >> 15) * 0x2C1B3C6Du;
    h = (h ^ h >> 12) * 0x297A2D39u;
    return h ^ h >> 15;
}

// Position n of a shuffled 0..count-1.
static int shuffled(int seed, int what, int count, int n) {
    uint8_t p[BD_KINDS];
    for (int i = 0; i < count; i++) p[i] = (uint8_t)i;
    for (int i = count - 1; i > 0; i--) {
        const int k = (int)(mix(seed, what + i) % (uint32_t)(i + 1));
        const uint8_t t = p[i];
        p[i] = p[k];
        p[k] = t;
    }
    return p[n];
}

int bd_seed(const bd_save_t *s) { return (int)(outfit(s) >> SEED_AT & 127); }

void bd_set_seed(bd_save_t *s, uint32_t random) {
    set_outfit(s, SEED_AT, 127, 1 + mix((int)(random & 0xFFFF), (int)(random >> 16)) % 127);
}

int bd_gift_need(int seed, int n) {
    static const uint8_t FIRST[BD_SLOTS] = { 4, 8, 11 };   // growth is on 3, 7 and 14
    return n / BD_SLOTS * BD_CYCLE + FIRST[n % BD_SLOTS] + (int)(mix(seed, 1000 + n) % 3);
}

// Every cycle brings one hat, one thing for the face and one for the neck, in any order.
int bd_gift_item(int seed, int n) {
    const int round = n / BD_SLOTS, slot = shuffled(seed, 100 + 10 * round, BD_SLOTS, n % BD_SLOTS);
    return slot * BD_KINDS + shuffled(seed, 10 * slot, BD_KINDS, round);
}

int bd_gifts(const bd_save_t *s) {
    const int n = (int)(outfit(s) >> GIFTS_AT & 31);
    return bd_seed(s) == 0 ? 0 : n > BD_ITEMS ? BD_ITEMS : n;
}

bool bd_gift_due(const bd_save_t *s) {
    const int n = bd_gifts(s);
    return bd_seed(s) && n < BD_ITEMS && bd_total(s) >= bd_gift_need(bd_seed(s), n);
}

int bd_open_gift(bd_save_t *s) {
    const int n = bd_gifts(s), item = bd_gift_item(bd_seed(s), n);
    set_outfit(s, GIFTS_AT, 31, (uint32_t)n + 1);
    bd_wear(s, item);
    return item;
}

bool bd_has_item(const bd_save_t *s, int item) {
    for (int n = bd_gifts(s) - 1; n >= 0; n--) if (bd_gift_item(bd_seed(s), n) == item) return true;
    return false;
}

int bd_worn(const bd_save_t *s, int slot) {
    const int kind = (int)(outfit(s) >> 4 * slot & 15), item = slot * BD_KINDS + kind - 1;
    return kind >= 1 && kind <= BD_KINDS && bd_has_item(s, item) ? item : -1;
}

void bd_wear(bd_save_t *s, int item) {
    if (bd_has_item(s, item)) set_outfit(s, 4 * (item / BD_KINDS), 15, (uint32_t)(item % BD_KINDS) + 1);
}

void bd_undress(bd_save_t *s, int slot) { set_outfit(s, 4 * slot, 15, 0); }

bool bd_clock_doubtful(int64_t now, int64_t confirmed_at) {
    if (now < 0 || !in_range(bd_day_of(now))) return true;
    return now < confirmed_at || now - confirmed_at > BD_TRUST_SECS;
}

int64_t bd_guess_clock(const bd_save_t *s, int64_t now, int64_t fallback) {
    // A running clock is better than any guess.
    if (now >= 0 && in_range(bd_day_of(now))) return now;
    if (s->last_seen > 0 && in_range(bd_day_of(s->last_seen))) {
        // Power was off. If the last known day is already ticked, today is most likely the
        // day after it; children read at a similar hour, so keep the hour.
        const bool done = bd_is_read(s, bd_day_of(s->last_seen));
        const int64_t guess = s->last_seen + (done ? 86400 : 0);
        return in_range(bd_day_of(guess)) ? guess : s->last_seen;
    }
    if (in_range(bd_day_of(fallback))) return fallback;
    return (int64_t)BD_FIRST_DAY * 86400 + 18 * 3600;
}
