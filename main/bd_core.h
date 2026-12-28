// main/bd_core.h - Tama Habit rules: calendar maths, record, growth.
// Pure C with no ESP-IDF or LVGL dependency; shared by firmware, simulator and host tests.
//
// Time convention: "local seconds" = seconds since 1970-01-01 00:00 on the child's wall clock,
// which is always GMT+8. Only bd_portal.c, which reads the internet time, deals with UTC.
// "Day" = local seconds / 86400.
#pragma once

#include <stdbool.h>
#include <stdint.h>

#define BD_SAVE_VERSION   2
#define BD_FIRST_DAY      20454            // 2026-01-01
#define BD_DAY_COUNT      4096             // about 11 years, one bit per day
#define BD_LAST_DAY       (BD_FIRST_DAY + BD_DAY_COUNT - 1)
#define BD_MONSTERS       8
#define BD_CYCLE          14               // days with a tick from an egg to its super form
#define BD_LEVELS         (3 * BD_MONSTERS)
#define BD_NAME_COUNT     16
#define BD_NAME_OWN       BD_NAME_COUNT    // typed on the website, see bd_own.h
#define BD_NAME_UNSET     0xFF
#define BD_EDIT_DAYS      7                // today and the six days before it may be changed
#define BD_LANG_MAX       4                // highest value of lang
#define BD_HABITS         16               // see bd_habit.h
#define BD_SLOTS          3                // hat, face, neck
#define BD_KINDS          8                // things to wear for each
#define BD_ITEMS          (BD_SLOTS * BD_KINDS)    // item = slot * BD_KINDS + kind
#define BD_JAR            50               // marbles in a full jar, one per tick
#define BD_UTC_OFFSET     (8 * 3600)       // GMT+8, no daylight saving
#define BD_TRUST_SECS     (7LL * 86400)    // the sleep clock drifts: after a week the date is a guess

typedef struct {
    uint16_t version;
    uint8_t  sound : 1;                    // 1 = on
    uint8_t  habit : 4;                    // what a tick stands for; 0 = reading, as in the first versions
    uint8_t  lang : 3;                     // 0 = never asked (English), then 1 + bd_lang_t
    uint8_t  best_level;                   // highest level already celebrated
    uint8_t  picked;                       // number of eggs chosen so far
    uint8_t  outfit[3];                    // presents opened and worn, see bd_worn(); all 0 at first
    uint8_t  species[BD_MONSTERS];         // in the order the eggs were chosen
    uint8_t  name[BD_MONSTERS];            // index into BD_NAMES, BD_NAME_OWN or BD_NAME_UNSET, same order
    int64_t  last_seen;                    // local seconds, 0 = never set
    uint8_t  read[BD_DAY_COUNT / 8];       // bit n = day BD_FIRST_DAY + n was ticked
} bd_save_t;

typedef enum { BD_EGG = 0, BD_BABY, BD_BIG, BD_SUPER } bd_form_t;

// The monster in the child's care. Slot n is the n-th egg that was chosen.
typedef struct {
    int       slot;
    bd_form_t form;
    int       day;                         // days with a tick it has been fed, 0..BD_CYCLE
} bd_pal_t;

typedef struct {
    int year;
    int month;                             // 1..12
    int day;                               // 1..31
} bd_date_t;

extern const char *const BD_NAMES[BD_NAME_COUNT];
extern const char *const BD_SPECIES[BD_MONSTERS];
extern const char *const BD_THINGS[BD_ITEMS];
extern const char *const BD_CLUES[BD_MONSTERS];    // riddle on the egg
extern const uint8_t     BD_FORM_NEED[4];          // days with a tick within a cycle
extern const char *const BD_MONTHS[12];
extern const char *const BD_WEEKDAYS[7];   // Monday first

// Calendar
int32_t   bd_day_from_date(int year, int month, int day);
bd_date_t bd_date_from_day(int32_t day);
int       bd_weekday(int32_t day);         // 0 = Monday
int       bd_days_in_month(int year, int month);
int32_t   bd_day_of(int64_t local_secs);
int       bd_hour_of(int64_t local_secs);
int32_t   bd_add_months(int32_t day, int months);  // clamps the day of the month

// Record
uint32_t bd_crc32(const void *data, int n);
void bd_save_init(bd_save_t *s);
bool bd_save_valid(const bd_save_t *s);
bool bd_is_read(const bd_save_t *s, int32_t day);
bool bd_set_read(bd_save_t *s, int32_t day, bool read);  // false when out of range
int  bd_total(const bd_save_t *s);
int  bd_month_total(const bd_save_t *s, int year, int month);
int     bd_week_of(int32_t day);           // weeks since the one of BD_FIRST_DAY
int32_t bd_week_monday(int week);
int     bd_week_total(const bd_save_t *s, int week);             // 0 .. 7
int     bd_week_stage(int ticks);          // plant of the garden: 0 = empty pot .. 6 = all seven days
// Days in a row ending today, or yesterday while today is still open.
int  bd_streak(const bd_save_t *s, int32_t today);
// Whole days without reading before today; 0 when yesterday was read or nothing was ever read.
int  bd_days_missed(const bd_save_t *s, int32_t today);
bool bd_can_edit(int32_t day, int32_t today);

// Growth. A level is one growth step of one monster: 1..3 for the first, 4..6 for the second...
// It depends only on the number of ticks, so a missed day never takes anything away.
int  bd_level(int total);
int  bd_level_need(int level);             // days with a tick at which the level is reached
int  bd_days_to_next(int total);           // 0 once every monster is super
// Before the first egg is chosen the result is slot 0, BD_EGG.
bd_pal_t bd_pal(const bd_save_t *s, int total);
// A super monster stays for the evening; the next egg is offered from the following day, or
// at once when ticks have already been collected for it.
bool bd_needs_egg(const bd_save_t *s, int32_t today);
bool bd_species_free(const bd_save_t *s, int species);
bool bd_pick_egg(bd_save_t *s, int species);

// Presents. Three surprises wait in every cycle, on days that differ from child to child and
// never on a growth day; each holds one thing to wear, and nothing comes twice. A present that
// was opened stays, even when ticks are taken away. The seed (1..127) decides days and order.
int  bd_seed(const bd_save_t *s);          // 0 = not chosen yet
void bd_set_seed(bd_save_t *s, uint32_t random);
int  bd_gift_need(int seed, int n);        // days with a tick at which present n (from 0) arrives
int  bd_gift_item(int seed, int n);
int  bd_gifts(const bd_save_t *s);         // presents opened
bool bd_gift_due(const bd_save_t *s);
int  bd_open_gift(bd_save_t *s);           // opens the next one, puts it on, returns the item
bool bd_has_item(const bd_save_t *s, int item);
int  bd_worn(const bd_save_t *s, int slot);        // item, or -1
void bd_wear(bd_save_t *s, int item);
void bd_undress(bd_save_t *s, int slot);

// Clock. now < 0 means the clock is unknown (the power was switched off). The app never asks:
// it carries on from the best guess, marks the date as doubtful and waits for the internet.
bool    bd_clock_doubtful(int64_t now, int64_t confirmed_at);
int64_t bd_guess_clock(const bd_save_t *s, int64_t now, int64_t fallback);
