// Host test for the Tama Habit rules (main/bd_core.c).
#include "bd_backup.h"
#include "bd_lang.h"
#include "bd_core.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static void test_calendar(void) {
    assert(bd_day_from_date(1970, 1, 1) == 0);
    assert(bd_day_from_date(2026, 1, 1) == BD_FIRST_DAY);
    // Compare every supported day with the C library.
    for (int32_t day = BD_FIRST_DAY; day <= BD_LAST_DAY; day++) {
        const time_t t = (time_t)day * 86400;
        const struct tm *tm = gmtime(&t);
        const bd_date_t d = bd_date_from_day(day);
        assert(d.year == tm->tm_year + 1900 && d.month == tm->tm_mon + 1 && d.day == tm->tm_mday);
        assert(bd_day_from_date(d.year, d.month, d.day) == day);
        assert(bd_weekday(day) == (tm->tm_wday + 6) % 7);
    }
    assert(bd_days_in_month(2028, 2) == 29 && bd_days_in_month(2027, 2) == 28);
    assert(bd_days_in_month(2026, 12) == 31);
    assert(bd_add_months(bd_day_from_date(2027, 1, 31), 1) == bd_day_from_date(2027, 2, 28));
    assert(bd_add_months(bd_day_from_date(2026, 12, 23), 1) == bd_day_from_date(2027, 1, 23));
    assert(bd_add_months(bd_day_from_date(2027, 1, 5), -1) == bd_day_from_date(2026, 12, 5));
    const int64_t t = (int64_t)bd_day_from_date(2026, 12, 23) * 86400 + 20 * 3600 + 59;
    assert(bd_day_of(t) == bd_day_from_date(2026, 12, 23) && bd_hour_of(t) == 20);
}

static void test_record(void) {
    bd_save_t s;
    bd_save_init(&s);
    assert(bd_save_valid(&s) && bd_total(&s) == 0);
    const int32_t today = bd_day_from_date(2027, 1, 2);   // streaks must cross a year end
    assert(bd_streak(&s, today) == 0 && bd_days_missed(&s, today) == 0);
    for (int i = 1; i <= 4; i++) assert(bd_set_read(&s, today - i, true));
    assert(bd_streak(&s, today) == 4);                    // today still open: not broken yet
    assert(bd_set_read(&s, today, true) && bd_streak(&s, today) == 5);
    assert(bd_set_read(&s, today, true) && bd_total(&s) == 5);          // idempotent
    assert(bd_month_total(&s, 2026, 12) == 3 && bd_month_total(&s, 2027, 1) == 2);
    assert(bd_streak(&s, today + 1) == 5 && bd_streak(&s, today + 2) == 0);
    assert(bd_days_missed(&s, today + 1) == 0 && bd_days_missed(&s, today + 3) == 2);
    assert(bd_set_read(&s, today - 2, false) && bd_streak(&s, today) == 2 && bd_total(&s) == 4);

    assert(!bd_set_read(&s, BD_FIRST_DAY - 1, true) && !bd_set_read(&s, BD_LAST_DAY + 1, true));
    assert(bd_set_read(&s, BD_FIRST_DAY, true) && bd_set_read(&s, BD_LAST_DAY, true));
    assert(!bd_is_read(&s, BD_FIRST_DAY - 1) && !bd_is_read(&s, BD_LAST_DAY + 1));
    assert(bd_streak(&s, BD_FIRST_DAY) == 1);

    assert(bd_can_edit(today, today) && bd_can_edit(today - 6, today));
    assert(!bd_can_edit(today - 7, today) && !bd_can_edit(today + 1, today));

    s.name[7] = BD_NAME_OWN + 1;
    assert(!bd_save_valid(&s));
    s.name[7] = 0;
    s.best_level = BD_LEVELS + 1;
    assert(!bd_save_valid(&s));
    s.best_level = 0;
    s.version = 1;
    assert(!bd_save_valid(&s));
}

static void test_levels(void) {
    int previous = 0;
    for (int total = 0; total <= 400; total++) {
        const int level = bd_level(total), left = bd_days_to_next(total);
        assert(level == previous || level == previous + 1);
        assert(total >= bd_level_need(level));
        if (level < BD_LEVELS) assert(left > 0 && left <= 7 && bd_level(total + left) == level + 1);
        else assert(left == 0 && total >= BD_CYCLE * BD_MONSTERS);
        previous = level;
    }
    assert(bd_level(2) == 0 && bd_level(3) == 1 && bd_level(7) == 2 && bd_level(14) == 3);
    assert(bd_level(16) == 3 && bd_level(17) == 4 && bd_level(112) == 24);
}

static void test_monsters(void) {
    bd_save_t s;
    bd_save_init(&s);
    int32_t day = bd_day_from_date(2026, 12, 23);
    assert(bd_needs_egg(&s, day) && bd_pal(&s, 0).form == BD_EGG);
    assert(!bd_pick_egg(&s, BD_MONSTERS) && !bd_pick_egg(&s, -1));
    assert(bd_pick_egg(&s, 5) && !bd_pick_egg(&s, 5) && bd_save_valid(&s));
    assert(!bd_needs_egg(&s, day));
    for (int i = 0; i < BD_CYCLE; i++) bd_set_read(&s, day++, true);
    bd_pal_t p = bd_pal(&s, bd_total(&s));
    assert(p.slot == 0 && p.form == BD_SUPER && p.day == BD_CYCLE);
    assert(!bd_needs_egg(&s, day - 1));                   // it stays for the evening
    assert(bd_needs_egg(&s, day));                        // next day: a new egg
    bd_set_read(&s, day, true);
    assert(bd_needs_egg(&s, day));                        // a tick is already waiting for it
    assert(bd_pal(&s, bd_total(&s)).form == BD_SUPER);    // never past the end of slot 0
    assert(bd_pick_egg(&s, 0));
    p = bd_pal(&s, bd_total(&s));
    assert(p.slot == 1 && p.form == BD_EGG && p.day == 1 && !bd_needs_egg(&s, day));
    // Taking ticks away steps back without losing the chosen egg.
    bd_set_read(&s, day, false);
    bd_set_read(&s, day - 1, false);
    p = bd_pal(&s, bd_total(&s));
    assert(p.slot == 0 && p.form == BD_BIG && s.picked == 2 && !bd_needs_egg(&s, day));
    for (int k = 1; k < BD_MONSTERS; k++) if (bd_species_free(&s, k)) assert(bd_pick_egg(&s, k));
    assert(s.picked == BD_MONSTERS && bd_save_valid(&s) && !bd_needs_egg(&s, day));
    p = bd_pal(&s, 300);
    assert(p.slot == BD_MONSTERS - 1 && p.form == BD_SUPER);
    s.species[1] = s.species[0];
    assert(!bd_save_valid(&s));
}

static void test_clock(void) {
    bd_save_t s;
    bd_save_init(&s);
    const int64_t t = (int64_t)bd_day_from_date(2026, 12, 23) * 86400 + 19 * 3600;
    assert(bd_clock_doubtful(-1, 0) && bd_clock_doubtful(5, 0));
    assert(!bd_clock_doubtful(t + 86400, t));
    assert(bd_clock_doubtful(t + 8 * 86400, t) && bd_clock_doubtful(t - 60, t));

    assert(bd_guess_clock(&s, -1, t) == t);             // first start: build date
    assert(bd_day_of(bd_guess_clock(&s, -1, 0)) == BD_FIRST_DAY);
    s.last_seen = t;
    assert(bd_guess_clock(&s, -1, 0) == t);             // not read yet: may be the same day
    bd_set_read(&s, bd_day_of(t), true);
    assert(bd_guess_clock(&s, -1, 0) == t + 86400);     // already read: next day, same hour
    assert(bd_guess_clock(&s, t + 99, 0) == t + 99);    // running clock wins
}

static bd_own_t typed;                                    // names that come with a backup code

static void type_name(bd_own_t *own, int species, const char *name) {
    own->of[species].len = (uint8_t)strlen(name);
    strcpy(own->of[species].text, name);
}

static void test_typed_names(void) {
    static bd_own_t mine, news, none;
    char text[BD_BACKUP_MAX_TEXT];
    bd_save_t s, back;
    bd_save_init(&s);
    assert(bd_pick_egg(&s, 5) && bd_pick_egg(&s, 2) && bd_pick_egg(&s, 7));
    s.name[0] = 3;
    s.name[1] = 4;                                        // the third is still an egg
    assert(!bd_own_merge(&mine, &none, &s) && !bd_own_valid(&none));     // an app file without names

    news.id = 77;
    type_name(&news, 5, "Star");
    type_name(&news, 7, "Zoé");
    type_name(&news, 0, "Later");
    bd_own_seal(&news);
    assert(bd_own_valid(&news) && bd_own_merge(&mine, &news, &s) && bd_own_valid(&mine));
    assert(s.name[0] == BD_NAME_OWN && s.name[1] == 4 && s.name[2] == BD_NAME_UNSET && bd_save_valid(&s));
    assert(!strcmp(bd_own_text(&mine, 5), "Star") && !strcmp(bd_own_text(&mine, 0), "Later") && !bd_own_text(&mine, 2));
    assert(!bd_own_text(&mine, 7) && !bd_own_text(NULL, 5));             // no dots for the last letter
    s.name[0] = 1;                                        // another name chosen on the device stays
    assert(!bd_own_merge(&mine, &news, &s) && s.name[0] == 1);
    news.id = 78;                                         // the next installation: only what was typed changes
    memset(news.of, 0, sizeof(news.of));
    type_name(&news, 7, "Zoé");
    news.of[7].glyph[0] = (bd_own_glyph_t){ .code = 0xE9, .advance = 6 };
    bd_own_seal(&news);
    assert(bd_own_merge(&mine, &news, &s) && !strcmp(bd_own_text(&mine, 7), "Zoé") && !strcmp(bd_own_text(&mine, 5), "Star"));

    s.name[0] = s.name[2] = BD_NAME_OWN;
    const int len = bd_backup_encode(&s, &mine, text);
    assert(!strncmp(text, "BOOKMONSTERS3.", 14) && bd_backup_decode(text, &back, &typed) && !memcmp(&s, &back, sizeof(s)));
    assert(!strcmp(typed.of[5].text, "Star") && !strcmp(typed.of[7].text, "Zoé") && !typed.of[0].len);
    memset(&back, 0x5A, sizeof(back));
    const bd_save_t before = back;
    for (int i = 0; i < len - 1; i++) {
        const char c = text[i];
        text[i] = c == 'A' ? 'B' : 'A';
        assert(!bd_backup_decode(text, &back, &typed));
        text[i] = c;
    }
    assert(!memcmp(&before, &back, sizeof(back)));

    // Damaged or impossible names are refused.
    static const char *const BAD[] = { "123456789", "a\nb", "\xC3", "\xF0\x9F\x90\xB1" };
    for (int i = 0; i < 4; i++) {
        type_name(&news, 1, BAD[i]);
        bd_own_seal(&news);
        assert(!bd_own_valid(&news));
    }
    type_name(&news, 1, "Fine");
    bd_own_seal(&news);
    assert(bd_own_valid(&news));
    ((uint8_t *)&news)[900] ^= 1;
    assert(!bd_own_valid(&news));

    // The longest code there can be fits its buffer.
    memset(s.read, 0xFF, sizeof(s.read));
    bd_save_init(&back);
    memcpy(back.read, s.read, sizeof(s.read));
    for (int i = 0; i < BD_MONSTERS; i++) {
        assert(bd_pick_egg(&back, i));
        back.name[i] = BD_NAME_OWN;
        type_name(&mine, i, "龍龍龍龍龍龍龍龍");
    }
    assert(bd_backup_encode(&back, &mine, text) < (int)sizeof(text));
    assert(bd_backup_decode(text, &s, &typed) && !memcmp(&s, &back, sizeof(s)) && typed.of[7].len == 24);
}

static void test_backup(void) {
    char text[BD_BACKUP_MAX_TEXT], longer[BD_BACKUP_MAX_TEXT * 2 + 64];
    bd_save_t s, back;
    bd_save_init(&s);
    int len = bd_backup_encode(&s, NULL, text);                 // an empty record is a valid backup
    assert(len == (int)strlen(text) && bd_backup_decode(text, &back, &typed) && !memcmp(&s, &back, sizeof(s)));

    // Every first year stays small enough for 4 px dots on the screen (180 bytes, version 9).
    const int32_t day = bd_day_from_date(2026, 12, 23);
    s.last_seen = (int64_t)day * 86400 + 66000;
    for (int i = 0; i < 366; i++) if (i % 5) assert(bd_set_read(&s, day + i, true));
    for (int i = 0; i < 5; i++) { assert(bd_pick_egg(&s, 7 - i)); s.name[i] = (uint8_t)(3 * i); }
    s.best_level = 13;
    s.sound = 0;
    s.habit = 11;
    bd_set_seed(&s, 4711);
    for (int i = 0; i < 9; i++) bd_open_gift(&s);
    bd_undress(&s, 1);
    len = bd_backup_encode(&s, NULL, text);
    assert(len <= 180 && bd_backup_decode(text, &back, &typed) && !memcmp(&s, &back, sizeof(s)));

    // Copied out of a message: text around it and a line break in every place.
    for (int i = 12; i < len; i++) {
        snprintf(longer, sizeof(longer), "Backup: %.*s\r\n %s thanks", i, text, text + i);
        memset(&back, 0, sizeof(back));
        assert(bd_backup_decode(longer, &back, &typed) && !memcmp(&s, &back, sizeof(s)));
    }
    // Any wrong or missing character is refused and the target stays untouched.
    memset(&back, 0x5A, sizeof(back));
    const bd_save_t before = back;
    for (int i = 0; i < len; i++) {
        const char c = text[i];
        text[i] = c == 'A' ? 'B' : 'A';
        const bool padding = i == len - 1;                // its last bits carry nothing
        assert(padding || !bd_backup_decode(text, &back, &typed));
        text[i] = 0;
        assert(!bd_backup_decode(text, &back, &typed));
        text[i] = c;
    }
    assert(!memcmp(&before, &back, sizeof(back)) && !bd_backup_decode("", &back, &typed));

    memset(s.read, 0xFF, sizeof(s.read));                 // eleven years without a gap
    len = bd_backup_encode(&s, NULL, text);
    assert(len < (int)sizeof(text) && len <= 779);        // version 22: still 2 px dots
    assert(bd_backup_decode(text, &back, &typed) && !memcmp(&s, &back, sizeof(s)));
}

static void test_garden(void) {
    bd_save_t s;
    bd_save_init(&s);
    assert(bd_week_of(BD_FIRST_DAY) == 0 && bd_week_total(&s, 0) == 0);
    for (int32_t day = BD_FIRST_DAY; day <= BD_LAST_DAY; day++) {
        const int week = bd_week_of(day);
        assert(bd_week_monday(week) == day - bd_weekday(day));
    }
    const int week = bd_week_of(bd_day_from_date(2026, 12, 31));   // Monday 28 December to Sunday 3 January
    assert(bd_week_monday(week) == bd_day_from_date(2026, 12, 28));
    bd_set_read(&s, bd_day_from_date(2026, 12, 27), true);
    bd_set_read(&s, bd_day_from_date(2027, 1, 4), true);
    assert(bd_week_total(&s, week) == 0);
    for (int i = 0; i < 7; i++) {
        bd_set_read(&s, bd_week_monday(week) + i, true);
        assert(bd_week_total(&s, week) == i + 1);
    }
    for (int32_t day = BD_FIRST_DAY; day <= BD_LAST_DAY; day++) bd_set_read(&s, day, true);
    assert(bd_week_total(&s, 0) == 4);                             // the days before the first one do not count
    for (int i = 0; i <= 7; i++) assert(bd_week_stage(i) == (i == 7 ? 6 : i == 6 ? 5 : i));
}

static void test_presents(void) {
    bd_save_t s;
    int first_day[7] = { 0 }, orders = 0;
    for (int seed = 1; seed <= 127; seed++) {
        unsigned found = 0;
        for (int n = 0; n < BD_ITEMS; n++) {
            const int need = bd_gift_need(seed, n), day = need % BD_CYCLE, item = bd_gift_item(seed, n);
            assert(need / BD_CYCLE == n / BD_SLOTS && day != 0 && day != 3 && day != 7);
            assert(n == 0 || need > bd_gift_need(seed, n - 1));
            assert(item >= 0 && item < BD_ITEMS && !(found >> item & 1));  // nothing comes twice
            found |= 1u << item;
            if (n % BD_SLOTS == 2) {                      // one of each sort in every cycle
                int sorts = 0;
                for (int k = 0; k < BD_SLOTS; k++) sorts |= 1 << bd_gift_item(seed, n - k) / BD_KINDS;
                assert(sorts == 7);
            }
        }
        first_day[bd_gift_need(seed, 0)]++;
        orders += bd_gift_item(seed, 0) != bd_gift_item(seed % 127 + 1, 0);
    }
    assert(first_day[4] > 20 && first_day[5] > 20 && first_day[6] > 20 && orders > 90);

    // A record of the first version: zeros, no presents, no crash.
    bd_save_init(&s);
    const int32_t day = bd_day_from_date(2026, 3, 1);
    for (int i = 0; i < 40; i++) bd_set_read(&s, day + i, true);
    assert(bd_seed(&s) == 0 && bd_gifts(&s) == 0 && !bd_gift_due(&s) && bd_worn(&s, 0) == -1);
    for (uint32_t r = 0; r < 300; r++) { bd_set_seed(&s, r * 7919); assert(bd_seed(&s) >= 1 && bd_seed(&s) <= 127); }
    int opened = 0;
    while (bd_gift_due(&s)) {
        const int item = bd_open_gift(&s);
        assert(bd_gifts(&s) == ++opened && bd_has_item(&s, item) && bd_worn(&s, item / BD_KINDS) == item);
    }
    assert(opened >= 8 && opened <= 9);                   // 40 days: two cycles and most of a third
    const int hat = bd_worn(&s, 0), neck = bd_worn(&s, 2), seed = bd_seed(&s);
    assert(hat >= 0 && hat < 8 && neck >= 16);
    bd_undress(&s, 0);
    assert(bd_worn(&s, 0) == -1 && bd_worn(&s, 2) == neck && bd_has_item(&s, hat));
    for (int item = 0; item < BD_ITEMS; item++) {         // only what was found can be worn
        bd_undress(&s, item / BD_KINDS);
        bd_wear(&s, item);
        assert(bd_worn(&s, item / BD_KINDS) == (bd_has_item(&s, item) ? item : -1));
    }
    for (int i = 0; i < 40; i++) bd_set_read(&s, day + i, false);
    assert(bd_gifts(&s) == opened && !bd_gift_due(&s) && bd_seed(&s) == seed);   // presents stay

    // Any bytes at all are harmless.
    for (uint32_t v = 0; v < 1u << 24; v += 4093) {
        for (int i = 0; i < 3; i++) s.outfit[i] = (uint8_t)(v >> 8 * i);
        assert(bd_save_valid(&s) && bd_gifts(&s) <= BD_ITEMS);
        for (int slot = 0; slot < BD_SLOTS; slot++) {
            const int item = bd_worn(&s, slot);
            assert(item == -1 || (item / BD_KINDS == slot && bd_has_item(&s, item)));
        }
    }
}

// A photo taken with the first version of the app still brings everything back.
// The language travels with the record; the first versions knew only English and left it at 0.
static void test_language(void) {
    char text[BD_BACKUP_MAX_TEXT];
    bd_save_t s, back;
    bd_save_init(&s);
    assert(s.lang == 0 && BD_LANG_MAX == BD_LANGS);
    for (unsigned lang = 0; lang < 8; lang++) {
        s.lang = lang & 7;
        assert(bd_save_valid(&s) == (lang <= BD_LANG_MAX));
        bd_backup_encode(&s, NULL, text);
        assert(bd_backup_decode(text, &back, &typed) == (lang <= BD_LANG_MAX));
        assert(lang > BD_LANG_MAX || !memcmp(&s, &back, sizeof(s)));
    }
    for (int i = 1; i < bd_word_count; i++) assert(strcmp(bd_words[i - 1].en, bd_words[i].en) < 0);
    for (int i = 0; i < bd_word_count; i++) for (int lang = 0; lang < BD_LANGS; lang++) {
        bd_lang_set((bd_lang_t)lang);
        assert(!strcmp(bd_tr(bd_words[i].en), lang ? bd_words[i].in[lang - 1] : bd_words[i].en));
    }
    assert(!strcmp(bd_tr("12/23"), "12/23") && !strcmp(bd_tr(""), "") && !strcmp(bd_tr("~"), "~"));
    bd_lang_set(BD_LANG_EN);
}

static void test_old_backup(void) {
    static const char OLD[] = "BOOKMONSTERS1.AgEBAQQAAAAAAAAAAv________8wGixrLAABAB9viECV";
    bd_save_t s;
    assert(bd_backup_decode(OLD, &s, &typed) && bd_total(&s) == 5 && s.picked == 1 && s.species[0] == 4);
    assert(s.name[0] == 2 && s.best_level == 1 && bd_gifts(&s) == 0 && s.last_seen == 1798052400);
    assert(bd_is_read(&s, bd_day_from_date(2026, 12, 19)) && bd_is_read(&s, bd_day_from_date(2026, 12, 23)));
}

int main(void) {
    test_presents();
    test_garden();
    test_old_backup();
    test_language();
    test_calendar();
    test_record();
    test_levels();
    test_monsters();
    test_clock();
    test_backup();
    test_typed_names();
    puts("bd_core: PASS");
    return 0;
}
