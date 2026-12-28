// sim/sim_test.c - plays the whole app through its three keys and checks every screen change.
// Usage: sim_test story|home|collection|habits|keys [directory for PPM screenshots]
#include "sim.h"
#include "bd_backup.h"
#include "bd_habit.h"
#include "bd_pixels.h"
#include "bd_plat.h"
#include "bd_synth.h"
#include "lvgl.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *s_dir;
static int s_checks;

#define CHECK(cond) do { s_checks++; if (!(cond)) { \
    fprintf(stderr, "FAIL %s:%d: %s (screen %d, total %d)\n", __FILE__, __LINE__, #cond, \
            sim_screen(), sim_total()); exit(1); } } while (0)

// Every label must stay inside its parent and inside the panel's rounded corners, and the
// centred titles (112 dots wide, see title()) are judged by the text itself.
static void check_labels(lv_obj_t *obj) {
    for (uint32_t i = 0; i < lv_obj_get_child_count(obj); i++) check_labels(lv_obj_get_child(obj, (int32_t)i));
    if (!lv_obj_check_type(obj, &lv_label_class) || lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN)) return;
    const char *str = lv_label_get_text(obj);
    lv_area_t a, p;
    lv_obj_get_coords(obj, &a);
    lv_obj_get_coords(lv_obj_get_parent(obj), &p);
    const lv_font_t *font = lv_obj_get_style_text_font(obj, LV_PART_MAIN);
    lv_point_t size;
    const bool title = lv_area_get_width(&a) == 112;
    lv_text_get_size(&size, str, font, 0, 0, title ? 112 : LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    if (title) {                                        // judge the drawn text, not the wide box
        const int32_t mid = (a.x1 + a.x2) / 2;
        a.x1 = mid - size.x / 2;
        a.x2 = mid + size.x / 2;
    }
    // The small letters leave two rows empty, and two more without g, j, p, q, y or a comma.
    if (font->line_height == 11) a.y2 -= strpbrk(str, "gjpqy,;") ? 2 : 4;
    bool ok = a.x1 >= p.x1 && a.x2 <= p.x2 + 1 && a.y1 >= p.y1 && a.y2 <= p.y2;       // the last column is a gap
    for (int32_t y = a.y1; y <= a.y2; y++) {
        ok = ok && a.x1 >= bd_corner(y) && a.x2 <= BD_W - bd_corner(y);
    }
    if (!ok) fprintf(stderr, "label '%s' does not fit: x %d..%d y %d..%d\n", str, (int)a.x1,
                     (int)a.x2, (int)a.y1, (int)a.y2);
    CHECK(ok);
}

static void check_layout(void) {
    lv_obj_update_layout(lv_screen_active());
    check_labels(lv_screen_active());
}

static void shot(const char *name) {
    check_layout();
    if (!s_dir) return;
    char path[512];
    snprintf(path, sizeof(path), "%s/%s.ppm", s_dir, name);
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); exit(1); }
    fprintf(f, "P6\n240 320\n255\n");
    const uint32_t *px = sim_rgba();
    for (int i = 0; i < 240 * 320; i++) {
        const unsigned char c[3] = { px[i] & 255, (px[i] >> 8) & 255, (px[i] >> 16) & 255 };
        fwrite(c, 1, 3, f);
    }
    fclose(f);
}

// The BSP sends PRESS, then CLICK for a short press or LONG for a held key.
static void click(bd_key_t k) { sim_key(k, BD_EV_PRESS); sim_run(150); sim_key(k, BD_EV_CLICK); sim_run(150); check_layout(); }
static void hold(bd_key_t k)  { sim_key(k, BD_EV_PRESS); sim_run(500); sim_key(k, BD_EV_LONG); sim_run(150); check_layout(); }

static bool until(bd_screen_t id, int ms) {
    for (; ms > 0 && sim_screen() != (int)id; ms -= 50) sim_run(50);
    return sim_screen() == (int)id;
}

// From home into the calendar, where OK ticks today.
static void tick_today(void) {
    const int before = sim_total();
    CHECK(sim_screen() == BD_SCR_HOME);
    click(BD_KEY_DOWN);
    CHECK(sim_screen() == BD_SCR_CALENDAR && sim_total() == before);
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_STAMP && sim_total() == before + 1);
}

// Ticks today and walks through whatever follows, back to home.
static void read_today(void) {
    const int before = sim_total();
    tick_today();
    for (int guard = 0; sim_screen() != BD_SCR_HOME; guard++) {
        CHECK(guard < 40);
        sim_run(1000);
        check_layout();
        click(BD_KEY_OK);
    }
    CHECK(sim_total() == before + 1);
}

// Opens every present that is waiting; returns how many there were.
static int presents(void) {
    int n = 0;
    for (; sim_screen() == BD_SCR_GIFT; n++) {
        sim_run(500);
        click(BD_KEY_OK);
        sim_run(500);
        click(BD_KEY_OK);
    }
    return n;
}

// Rows of the menu, in the order of SET_* in bd_ui.c.
enum { MENU_BOOK, MENU_HABIT, MENU_SOUND, MENU_NAME, MENU_BACKUP, MENU_WIFI, MENU_CLOCK };

static void settings(int item) {
    CHECK(sim_screen() == BD_SCR_HOME);
    hold(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_SETTINGS);
    for (int i = 0; i < item; i++) click(BD_KEY_DOWN);
    click(BD_KEY_OK);
}

// Every state of the Wi-Fi screen, then a complete set-up by the simulator's pretend phone.
static void wifi_setup(void) {
    static const char *const NAMES[] = { "off", "starting", "ready", "joining", "refused", "notime", "done", "fault" };
    char name[40];
    settings(MENU_WIFI);
    for (int state = BD_WIFI_STARTING; state <= BD_WIFI_FAULT; state++) {
        sim_set_wifi(state, 0);
        sim_run(400);
        CHECK(sim_screen() == BD_SCR_WIFI);
        snprintf(name, sizeof(name), "31-wifi-%s", NAMES[state]);
        shot(name);
    }
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_HOME && !sim_wifi_known() && sim_confirmed() == 0);
    settings(MENU_WIFI);
    sim_run(12000);
    CHECK(sim_wifi_known() && sim_confirmed() > 0 && sim_screen() == BD_SCR_WIFI);
    check_layout();
    click(BD_KEY_OK);
}

static void walkthrough(void) {
    // First start: no question about the date, straight to the eggs. Every riddle fits; the
    // fourth one is the dragon's.
    sim_boot(1);
    sim_run(100);
    CHECK(sim_screen() == BD_SCR_EGG && sim_confirmed() == 0);
    shot("02b-pick-egg");
    for (int i = 0; i < BD_MONSTERS + 3; i++) click(BD_KEY_DOWN);
    hold(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_EGG);                  // cannot be skipped
    shot("02c-pick-egg-dragon");
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_HOME);
    CHECK(bd_ui_save()->picked == 1 && bd_ui_save()->species[0] == 3);
    CHECK(bd_day_of((int64_t)sim_now()) == bd_day_from_date(2026, 12, 23));
    CHECK(bd_hour_of((int64_t)sim_now()) == 16);
    CHECK(sim_save_count() == 1);
    sim_run(300);
    shot("03-home-guess");                              // says that it needs Wi-Fi
    wifi_setup();
    CHECK(sim_screen() == BD_SCR_HOME);
    sim_run(300);
    shot("03-home-egg");
    const int saved = sim_save_count();

    // Day 1: OK at home only plays. The calendar takes the tick; then the reward with a question.
    for (int i = 0; i < 5; i++) {
        click(BD_KEY_OK);
        CHECK(sim_screen() == BD_SCR_HOME && bd_ui_playing() && sim_total() == 0);
        sim_run(700);
    }
    CHECK(sim_save_count() == saved);
    click(BD_KEY_DOWN);
    CHECK(sim_screen() == BD_SCR_CALENDAR);
    shot("03b-calendar-today");
    sim_take_sfx();
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_STAMP);
    CHECK(sim_save_count() == saved + 1);               // stored before the animation
    sim_run(380);
    shot("04-stamp-big");
    CHECK(sim_take_sfx() == BD_SFX_STAMP);
    sim_run(500);
    shot("05-stamp-done");
    // The tick becomes a marble; the jar can be hurried along once it has landed.
    CHECK(until(BD_SCR_JAR, 3000));
    sim_run(500);
    shot("05b-marble-falls");
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_JAR);
    sim_run(500);
    shot("05c-marble");
    CHECK(until(BD_SCR_REWARD, 3000));
    sim_run(900);
    shot("06-reward");
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_HOME);
    sim_run(300);
    shot("07-home-done");
    click(BD_KEY_DOWN); click(BD_KEY_OK);               // one press too many takes nothing away
    CHECK(sim_screen() == BD_SCR_CALENDAR && sim_total() == 1);
    shot("07b-sure");
    click(BD_KEY_UP); click(BD_KEY_DOWN); click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_CALENDAR && sim_total() == 1);   // moving away forgets the first
    hold(BD_KEY_OK);
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_HOME && sim_total() == 1 && bd_ui_playing());
    sim_run(200);
    shot("08-home-pet");

    sim_skip_days(1);
    CHECK(until(BD_SCR_HOME, 100));
    sim_run(1200);                                      // midnight rollover while awake
    read_today();
    shot("09-egg-eyes");

    // Day 3: the egg hatches and gets a name.
    sim_skip_days(1); sim_run(1200);
    tick_today();
    CHECK(until(BD_SCR_EVOLVE, 6000));
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_EVOLVE);               // cannot be skipped by accident
    sim_run(1200);
    shot("10-evolve");
    sim_run(2200);
    shot("11-hatched");
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_NAME);
    for (int i = 0; i <= BD_NAME_COUNT; i++) click(BD_KEY_DOWN);
    shot("12-name");
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_REWARD && bd_ui_save()->name[0] == 1);
    sim_run(600);
    shot("13-reward-named");
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_HOME);

    // Collection: every cell of every page, a look at monsters found and not found, wrap-around.
    hold(BD_KEY_UP);
    CHECK(sim_screen() == BD_SCR_BOOK);
    shot("14-collection");
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_ALBUM);
    shot("14b-monster");
    click(BD_KEY_DOWN);
    shot("15-monster-locked");
    for (int i = 0; i < BD_MONSTERS; i++) click(BD_KEY_DOWN);
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_BOOK);
    for (int i = 0; i < BD_MONSTERS + BD_ITEMS; i++) click(BD_KEY_DOWN);
    for (int i = 0; i < 4; i++) hold(BD_KEY_DOWN);
    hold(BD_KEY_UP);
    click(BD_KEY_OK);                                   // nothing found yet: nothing to wear
    CHECK(sim_screen() == BD_SCR_BOOK && bd_worn(bd_ui_save(), 2) == -1);
    shot("15b-nothing-found");
    hold(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_HOME);

    // Calendar: correct yesterday, refuse old and future days, change month.
    click(BD_KEY_DOWN);
    CHECK(sim_screen() == BD_SCR_CALENDAR);
    shot("16-calendar");
    click(BD_KEY_UP); click(BD_KEY_OK); click(BD_KEY_OK);
    CHECK(sim_total() == 2);
    shot("16c-add");
    click(BD_KEY_OK);
    CHECK(sim_total() == 3 && sim_screen() == BD_SCR_CALENDAR);   // growth is not celebrated twice
    click(BD_KEY_DOWN);
    CHECK(sim_screen() == BD_SCR_CALENDAR);             // back on today
    hold(BD_KEY_DOWN);                                  // the calendar ends today; then the jar
    CHECK(sim_screen() == BD_SCR_JAR && sim_total() == 3);
    shot("16b-jar");
    click(BD_KEY_DOWN);
    CHECK(sim_screen() == BD_SCR_JAR);
    click(BD_KEY_UP);
    CHECK(sim_screen() == BD_SCR_CALENDAR);
    click(BD_KEY_DOWN);
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_HOME);
    click(BD_KEY_DOWN);
    for (int i = 0; i < 9; i++) click(BD_KEY_UP);
    click(BD_KEY_OK);
    CHECK(sim_total() == 3);                            // more than six days ago stays locked
    shot("17-calendar-locked");
    hold(BD_KEY_UP);
    shot("18-calendar-november");
    hold(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_HOME);

    // Settings: sound, rename, date.
    hold(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_SETTINGS);
    shot("19-settings");
    click(BD_KEY_OK);                                   // the collection can be found here too
    CHECK(sim_screen() == BD_SCR_BOOK);
    hold(BD_KEY_OK);
    settings(MENU_SOUND);
    CHECK(!bd_ui_save()->sound);
    sim_take_sfx();
    click(BD_KEY_DOWN);
    CHECK(sim_take_sfx() == BD_SFX_NONE);               // off means silent
    click(BD_KEY_UP); click(BD_KEY_OK);
    CHECK(bd_ui_save()->sound);
    click(BD_KEY_DOWN); click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_NAME);
    click(BD_KEY_UP); click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_HOME && bd_ui_save()->name[0] == 0);
    // The clock can still be set by hand, but only from here.
    const int64_t was = (int64_t)sim_now();
    settings(MENU_CLOCK);
    CHECK(sim_screen() == BD_SCR_CLOCK);
    shot("01-date");
    click(BD_KEY_UP); click(BD_KEY_DOWN);
    hold(BD_KEY_UP); hold(BD_KEY_DOWN);                 // a month forward and back again
    for (int i = 0; i < 12; i++) hold(BD_KEY_UP);       // every month name fits
    for (int i = 0; i < 12; i++) hold(BD_KEY_DOWN);
    hold(BD_KEY_OK);                                    // leave without a change
    CHECK(sim_screen() == BD_SCR_HOME && (int64_t)sim_now() - was < 60);
    settings(MENU_CLOCK);
    click(BD_KEY_OK);
    shot("02-time");
    click(BD_KEY_UP); click(BD_KEY_DOWN);
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_HOME && (int64_t)sim_now() - was < 60);
}

// The backup screen shows a readable code; the decoder brings the same record back.
static void backup(void) {
    char code[BD_BACKUP_MAX_TEXT];
    hold(BD_KEY_OK);
    for (int i = 0; i < MENU_BACKUP; i++) click(BD_KEY_DOWN);
    shot("28-settings-backup");
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_BACKUP);
    shot("29-backup");
    bd_backup_encode(bd_ui_save(), code);
    const bd_save_t was = *bd_ui_save();
    click(BD_KEY_UP);
    CHECK(sim_screen() == BD_SCR_BACKUP);                 // a stray key does not hide the code
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_HOME);

    memset(sim_nvs(), 0xFF, (size_t)sim_nvs_size());      // a lost or replaced device
    CHECK(sim_read_backup(code) && !sim_read_backup("not a code"));
    CHECK(sim_backup_total() == bd_total(&was));
    sim_open_backup();
    sim_boot(1);
    CHECK(!memcmp(&was, bd_ui_save(), sizeof(was)));
    CHECK(sim_screen() == BD_SCR_HOME);
}

// The longest code the app can ever show.
static void backup_eleven_years(void) {
    bd_save_t *nvs = (bd_save_t *)sim_nvs();
    memset(nvs->read, 0xFF, sizeof(nvs->read));
    sim_boot(0);
    CHECK(sim_screen() == BD_SCR_HOME);
    settings(MENU_BACKUP);
    CHECK(sim_screen() == BD_SCR_BACKUP);
    shot("30-backup-eleven-years");
    click(BD_KEY_OK);
}

// The power switch cuts the supply at any moment. Nothing earned may be lost or skipped.
static void interrupted(void) {
    bd_save_t keep;
    memcpy(&keep, sim_nvs(), sizeof(keep));
    const double now = sim_now(), confirmed = sim_confirmed();
    bd_save_t *nvs = (bd_save_t *)sim_nvs();
    const int32_t today = bd_day_of((int64_t)now);

    bd_save_init(nvs);
    nvs->last_seen = (int64_t)now;
    CHECK(bd_pick_egg(nvs, 1));
    for (int i = 1; i <= 2; i++) bd_set_read(nvs, today - i, true);
    sim_boot(0);
    tick_today();                                       // third day: tick stored, power cut
    CHECK(sim_screen() == BD_SCR_STAMP && bd_total(nvs) == 3 && nvs->best_level == 0);
    sim_boot(0);
    CHECK(sim_screen() == BD_SCR_EVOLVE);               // the hatching still happens
    sim_run(100);
    CHECK(nvs->best_level == 1);
    sim_boot(0);                                        // cut again before naming
    CHECK(sim_screen() == BD_SCR_NAME);
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_HOME && nvs->name[0] == 0 && bd_total(nvs) == 3);

    // Catch-up ticks beyond the first monster: the egg question comes first, nothing is lost.
    for (int i = 1; i <= 16; i++) bd_set_read(nvs, today - i, true);
    nvs->best_level = 2;
    sim_boot(0);
    CHECK(sim_screen() == BD_SCR_EVOLVE && nvs->best_level == 3);     // 17 ticks: super first
    sim_run(3300);
    shot("25-super-cat");
    click(BD_KEY_OK);
    CHECK(presents() == 3);                             // the first cycle's three, one by one
    CHECK(sim_screen() == BD_SCR_EGG);
    sim_boot(0);
    CHECK(sim_screen() == BD_SCR_EGG);                  // power cut while choosing
    click(BD_KEY_DOWN);
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_EVOLVE && nvs->picked == 2 && nvs->best_level == 4);
    sim_run(3300);
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_NAME);
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_HOME && nvs->name[1] != nvs->name[0]);

    // Ticks taken away: the second monster waits in its egg while the first comes back.
    for (int i = 5; i <= 16; i++) bd_set_read(nvs, today - i, false);
    sim_boot(0);
    CHECK(sim_screen() == BD_SCR_HOME && bd_pal(bd_ui_save(), sim_total()).slot == 0);
    hold(BD_KEY_UP); click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_ALBUM);
    for (int i = 0; i < BD_MONSTERS; i++) click(BD_KEY_DOWN);
    click(BD_KEY_OK); hold(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_HOME);

    // Unknown battery shows no gauge; a storage fault is announced, not hidden.
    sim_set_battery(-1);
    sim_run(1100);
    sim_set_storage_ok(0);
    sim_run(1100);
    shot("24-storage-warning");
    sim_set_battery(85);
    sim_set_storage_ok(1);

    memcpy(nvs, &keep, sizeof(keep));
    sim_restore_clock(now, confirmed);
    sim_boot(0);
    CHECK(sim_screen() == BD_SCR_HOME);
}

// The third part of the story: presents, clothes and jars from a stored record.
static void collection(void) {
    bd_save_t *nvs = (bd_save_t *)sim_nvs();
    const int32_t today = bd_day_of((int64_t)sim_now());
    char name[40];

    // The device in the child's hands: ticks made by the first version of the app. Its
    // first present can only come on day 4, 5 or 6; from day 6 it must be there after the update.
    bd_save_init(nvs);
    CHECK(bd_pick_egg(nvs, 1));
    nvs->name[0] = 2;
    nvs->best_level = 1;
    for (int i = 1; i <= 6; i++) bd_set_read(nvs, today - i, true);
    nvs->last_seen = (int64_t)sim_now();
    sim_boot(0);
    CHECK(sim_screen() == BD_SCR_GIFT && bd_seed(nvs) > 0 && bd_gifts(nvs) == 0);
    sim_run(500);
    shot("50-present");
    sim_boot(0);
    CHECK(sim_screen() == BD_SCR_GIFT);                 // power cut in front of it: still there
    sim_run(500);
    sim_take_sfx();
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_GIFT && bd_gifts(nvs) == 1 && sim_take_sfx() == BD_SFX_FANFARE);
    const int first = bd_gift_item(bd_seed(nvs), 0);
    CHECK(bd_worn(nvs, first / BD_KINDS) == first);     // stored before the show
    sim_run(700);
    shot("51-opened");
    sim_boot(0);                                        // power cut while cheering: not given twice
    CHECK(sim_screen() == BD_SCR_HOME && bd_gifts(nvs) == 1);
    sim_run(300);
    shot("52-home-dressed");

    // Take it off and put it on again.
    hold(BD_KEY_UP);
    for (int i = 0; i < BD_MONSTERS + first; i++) click(BD_KEY_DOWN);
    shot("53-thing-found");
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_BOOK && bd_worn(nvs, first / BD_KINDS) == -1);
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_THING && bd_worn(nvs, first / BD_KINDS) == first);
    sim_run(300);
    shot("54-try-on");
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_BOOK);
    hold(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_HOME);

    // A tick taken away and set again does not bring a second present.
    click(BD_KEY_DOWN); click(BD_KEY_UP);
    click(BD_KEY_OK); click(BD_KEY_OK);
    CHECK(sim_total() == 5);
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_CALENDAR && bd_gifts(nvs) == 1 && sim_total() == 6);
    hold(BD_KEY_OK);

    // Everything found: every present fits its screen, every page is full, every jar looks right.
    const int all = BD_CYCLE * BD_MONSTERS;
    for (int i = 1; i <= 6; i++) bd_set_read(nvs, today - i, false);
    for (int i = 1; i <= all; i++) bd_set_read(nvs, BD_FIRST_DAY + i, true);
    for (int k = 0; k < BD_MONSTERS; k++) { bd_pick_egg(nvs, k); nvs->name[k] = (uint8_t)k; }
    nvs->best_level = BD_LEVELS;
    sim_boot(0);
    for (int n = 1; n < BD_ITEMS; n++) {
        CHECK(sim_screen() == BD_SCR_GIFT && bd_gifts(nvs) == n);
        sim_run(500);
        click(BD_KEY_OK);
        CHECK(sim_screen() == BD_SCR_GIFT && bd_gifts(nvs) == n + 1);
        sim_run(600);
        snprintf(name, sizeof(name), "55-thing-%02d", bd_gift_item(bd_seed(nvs), n));
        shot(name);
        click(BD_KEY_OK);
    }
    CHECK(sim_screen() == BD_SCR_HOME);
    hold(BD_KEY_UP);
    for (int page = 0; page < 4; page++) {
        snprintf(name, sizeof(name), "56-page-%d", page);
        shot(name);
        hold(BD_KEY_DOWN);
    }
    for (int i = 0; i < BD_MONSTERS + BD_ITEMS; i++) {
        click(BD_KEY_OK);
        if (sim_screen() != BD_SCR_BOOK) click(BD_KEY_OK);
        CHECK(sim_screen() == BD_SCR_BOOK);
        click(BD_KEY_DOWN);
    }
    hold(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_HOME);

    static const int MARBLES[] = { 1, 8, 49, 50, 51, 99, 100, 101, 112, 400 };
    for (int i = 0; i < (int)(sizeof(MARBLES) / sizeof(MARBLES[0])); i++) {
        memset(nvs->read, 0, sizeof(nvs->read));
        for (int k = 1; k < MARBLES[i]; k++) bd_set_read(nvs, BD_FIRST_DAY + k, true);
        bd_set_read(nvs, today, MARBLES[i] > today - BD_FIRST_DAY);
        while (bd_total(nvs) < MARBLES[i]) for (int k = 1; bd_total(nvs) < MARBLES[i]; k++) bd_set_read(nvs, today - k, true);
        sim_boot(0);
        CHECK(sim_total() == MARBLES[i] && sim_screen() == BD_SCR_HOME);
        click(BD_KEY_DOWN);
        for (int k = 0; k < 60 && sim_screen() != BD_SCR_JAR; k++) click(BD_KEY_DOWN);
        CHECK(sim_screen() == BD_SCR_JAR);
        snprintf(name, sizeof(name), "57-jar-%03d", MARBLES[i]);
        shot(name);
        click(BD_KEY_OK);
    }
    memset(nvs->read, 0, sizeof(nvs->read));            // the fiftieth marble, live
    for (int k = 1; k < BD_JAR; k++) bd_set_read(nvs, today - k, true);
    sim_boot(0);
    tick_today();
    CHECK(until(BD_SCR_JAR, 3000));
    sim_run(2000);
    CHECK(sim_screen() == BD_SCR_JAR);
    shot("58-jar-full");
    CHECK(until(BD_SCR_REWARD, 4000));
}

static void long_run(void) {
    // Power-off after reading, without Wi-Fi: carries on with the next day at a similar hour.
    const int64_t before = (int64_t)sim_now();
    sim_set_wifi(BD_WIFI_OFF, 0);
    sim_checkpoint();
    sim_boot(1);
    CHECK(sim_screen() == BD_SCR_HOME && sim_total() == 3 && sim_confirmed() == 0);
    CHECK(bd_day_of((int64_t)sim_now()) == bd_day_of(before) + 1);
    // With Wi-Fi the guess is corrected in seconds, and until then no tick can go to a wrong day.
    bd_plat_set_now(before, true);
    sim_set_wifi(BD_WIFI_OFF, 1);
    sim_boot(1);
    CHECK(bd_day_of((int64_t)sim_now()) == bd_day_of(before) + 1);
    click(BD_KEY_DOWN);
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_CALENDAR && sim_total() == 3);
    shot("32-checking-date");
    sim_run(4500);                                      // the calendar moves to the right day itself
    CHECK(bd_day_of((int64_t)sim_now()) == bd_day_of(before) && sim_confirmed() > 0);
    check_layout();
    shot("32b-date-found");
    click(BD_KEY_OK);                                   // that day has its tick already
    CHECK(sim_screen() == BD_SCR_CALENDAR && sim_total() == 3);
    sim_skip_days(1);                                   // midnight with the calendar open
    sim_run(1200);
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_STAMP && sim_total() == 4);
    sim_boot(0);
    click(BD_KEY_DOWN); click(BD_KEY_OK); click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_CALENDAR && sim_total() == 3);
    bd_plat_set_now(before, true);
    sim_run(1200);
    hold(BD_KEY_OK);
    click(BD_KEY_OK);                                   // OK at home is for playing
    CHECK(sim_screen() == BD_SCR_HOME && sim_total() == 3 && bd_ui_playing());
    sim_skip_days(1);
    // Deep sleep keeps the clock: straight to home.
    sim_checkpoint();
    sim_boot(0);
    CHECK(sim_screen() == BD_SCR_HOME);

    char name[40];
    const int all = BD_CYCLE * BD_MONSTERS;
    for (int day = 4; day <= all + 9; day++) {
        if (day == 8) {                                 // one missed day: friendly welcome back
            sim_skip_days(1);
            sim_boot(0);
            sim_run(200);
            CHECK(bd_streak(bd_ui_save(), bd_day_of((int64_t)sim_now())) == 0);
            shot("20-welcome-back");
        }
        read_today();
        if (day % BD_CYCLE == 0 || day % BD_CYCLE == 7 || day > all) {
            sim_run(200);
            snprintf(name, sizeof(name), "21-home-day%03d", day);
            shot(name);
            if (day == 28) {
                hold(BD_KEY_UP); click(BD_KEY_DOWN);
                shot("26-collection-tomorrow");
                click(BD_KEY_OK);
                shot("26b-monster-tomorrow");
                click(BD_KEY_OK); hold(BD_KEY_OK);
            }
        }
        sim_skip_days(1);
        if (day % 3 == 0) sim_skip_hours(day % 2 ? 7 : -7);
        sim_checkpoint();
        sim_boot(0);                                    // every evening starts from sleep
        const bool new_egg = day % BD_CYCLE == 0 && day < all;
        CHECK(sim_screen() == (new_egg ? BD_SCR_EGG : BD_SCR_HOME));
        if (new_egg) {
            if (day == 28) shot("27-new-egg");
            click(BD_KEY_UP);
            click(BD_KEY_OK);
            CHECK(sim_screen() == BD_SCR_HOME && bd_ui_save()->picked == day / BD_CYCLE + 1);
        }
    }
    CHECK(sim_total() == all + 9 && bd_ui_save()->best_level == BD_LEVELS);
    CHECK(bd_gifts(bd_ui_save()) == BD_ITEMS && !bd_gift_due(bd_ui_save()));
    for (int i = 0; i < BD_MONSTERS; i++) for (int k = 0; k < i; k++) {
        CHECK(bd_ui_save()->name[i] != bd_ui_save()->name[k]);        // suggested names differ
    }
    sim_run(300);
    shot("22-home-all");
    click(BD_KEY_DOWN);
    shot("23-calendar-full");
    hold(BD_KEY_OK);
}

// Watches every monster in every form at home: alone for a while, then through many games.
// Nothing may stick out of the screen, and it has to be seen in many places and poses.
static void at_home(void) {
    const int32_t today = bd_day_of((int64_t)sim_now());
    bd_save_t *nvs = (bd_save_t *)sim_nvs();
    const bd_save_t keep = *nvs;
    char name[40];
    for (int k = 0; k < BD_MONSTERS * 4; k++) {
        static const int DAYS[] = { 2, 3, 7, 14 };
        const int species = k / 4, form = k % 4;
        bd_save_init(nvs);
        CHECK(bd_pick_egg(nvs, species));
        nvs->name[0] = (uint8_t)species;
        nvs->best_level = (uint8_t)form;
        for (int i = 0; i < DAYS[form]; i++) bd_set_read(nvs, today - i, true);
        bd_set_seed(nvs, (uint32_t)k + 1);              // every one in another outfit
        for (int i = 0; i < BD_ITEMS; i++) bd_open_gift(nvs);
        for (int slot = 0; slot < BD_SLOTS; slot++) bd_wear(nvs, slot * BD_KINDS + (k + slot * 3) % BD_KINDS);
        sim_boot(0);
        CHECK(sim_screen() == BD_SCR_HOME);
        if (species % 2 && form < 3) {                  // today still open: OK plays all the same
            bd_set_read(nvs, today, false);
            bd_set_read(nvs, today - DAYS[form], true);
            sim_boot(0);
            CHECK(sim_screen() == BD_SCR_HOME);
        }
        for (int i = 0; i < BD_ROOM_COUNT; i++) {
            const bd_room_t room = bd_ui_room();
            for (int n = 0; n < 24; n++) { sim_run(250); check_layout(); }
            for (int game = 0; game < 5; game++) {
                click(BD_KEY_OK);
                CHECK(bd_ui_playing() && sim_total() == DAYS[form]);
                sim_run(1300);
                if (game < 3 && k % 4 == k / 4 % 4) {
                    snprintf(name, sizeof(name), "40-play-%d%d-%d%d", species, form, room, game);
                    shot(name);
                }
                for (int n = 0; n < 4; n++) { sim_run(200); check_layout(); }
            }
            // UP walks into the next room; nothing else reacts until it is there.
            sim_key(BD_KEY_UP, BD_EV_PRESS);
            CHECK(bd_ui_room() == room);
            sim_key(BD_KEY_UP, BD_EV_CLICK);
            CHECK(bd_ui_room() == (room + 1) % BD_ROOM_COUNT);
            sim_run(200);
            if (k == 5) {
                snprintf(name, sizeof(name), "41-walk-%d", room);
                shot(name);
            }
            click(BD_KEY_OK);
            CHECK(!bd_ui_playing() || sim_screen() == BD_SCR_HOME);
            sim_run(700);
            CHECK(sim_screen() == BD_SCR_HOME);
            check_layout();
        }
    }
    *nvs = keep;
    sim_boot(0);
}

static void random_keys(void) {
    // Fuzz: any key sequence must keep the app alive and the record valid.
    uint32_t seed = 12345;
    for (int i = 0; i < 20000; i++) {
        seed = seed * 1103515245u + 12345u;
        const uint32_t r = seed >> 16;
        sim_key((bd_key_t)(r % 3), (bd_key_ev_t)(r / 3 % 3));
        if (r % 5 == 0) sim_run((int)(r % 700));
        if (r % 97 == 0) sim_skip_days(1);
        if (r % 5 == 0) check_layout();
        CHECK(sim_screen() != BD_SCR_NONE && bd_save_valid(bd_ui_save()));
    }
}

static void tunes(void) {
    for (int i = 0; i < BD_SFX_COUNT; i++) {
        const int n = sim_render_sfx(i);
        int peak = 0;
        for (int k = 0; k < n; k++) if (abs(sim_pcm()[k]) > peak) peak = abs(sim_pcm()[k]);
        CHECK(i == 0 ? n == 0 : n > 300 && n < BD_SYNTH_HZ * 4 && peak > 4000 && peak < 32000);
    }
}

// The four parts are independent, so that make can run them side by side.
// Every habit is chosen in the menu, then lived with for eight days: all its words must fit.
static void habits(void) {
    char name[40], code[BD_BACKUP_MAX_TEXT];
    CHECK(sim_screen() == BD_SCR_EGG);
    click(BD_KEY_OK);
    CHECK(sim_screen() == BD_SCR_HOME && bd_ui_save()->habit == 0);   // reading, as before
    for (int h = 0; h < BD_HABITS; h++) {
        const int total = sim_total();
        settings(MENU_HABIT);
        CHECK(sim_screen() == BD_SCR_HABIT);
        if (h) click(BD_KEY_DOWN);
        snprintf(name, sizeof(name), "60-habit-%02d", h);
        shot(name);
        if (h == 3) {                                       // looking around changes nothing
            hold(BD_KEY_OK);
            CHECK(sim_screen() == BD_SCR_SETTINGS && bd_ui_save()->habit == h - 1);
            click(BD_KEY_OK);
            click(BD_KEY_DOWN);
        }
        click(BD_KEY_OK);
        CHECK(sim_screen() == BD_SCR_HOME && bd_ui_save()->habit == h && sim_total() == total);
        CHECK(((const bd_save_t *)sim_nvs())->habit == h);
        bd_save_t back;
        bd_backup_encode(bd_ui_save(), code);
        CHECK(bd_backup_decode(code, &back) && !memcmp(&back, bd_ui_save(), sizeof(back)));
        for (int day = 0; day < 8; day++) {
            snprintf(name, sizeof(name), "61-habit-%02d-%d", h, day);
            check_layout();
            if (day == 1) shot(name);
            tick_today();
            for (int guard = 0; sim_screen() != BD_SCR_HOME; guard++) {
                CHECK(guard < 40);
                sim_run(1000);
                check_layout();
                if (sim_screen() == BD_SCR_REWARD && day < 3) {
                    snprintf(name, sizeof(name), "62-habit-%02d-%d", h, day);
                    shot(name);
                }
                click(BD_KEY_OK);
            }
            sim_run(200);
            check_layout();
            sim_skip_days(1);
            sim_boot(0);
            if (sim_screen() == BD_SCR_EGG) click(BD_KEY_OK);
            CHECK(sim_screen() == BD_SCR_HOME && bd_ui_save()->habit == h);
        }
        CHECK(sim_total() == total + 8);
    }
    settings(MENU_HABIT);
    click(BD_KEY_DOWN);                                     // from the last around to the first
    click(BD_KEY_OK);
    CHECK(bd_ui_save()->habit == 0);
}

int main(int argc, char **argv) {
    const char *part = argc > 1 ? argv[1] : "";
    s_dir = argc > 2 ? argv[2] : NULL;
    const int64_t start = (int64_t)bd_day_from_date(2026, 12, 23) * 86400 + 16 * 3600;
    sim_init((double)start);
    if (!strcmp(part, "story")) {
        walkthrough();
        interrupted();
        long_run();
        backup();
        tunes();
        backup_eleven_years();
    } else if (!strcmp(part, "home")) {
        bd_plat_set_now(start, true);
        sim_nvs_set_valid(1);
        at_home();
    } else if (!strcmp(part, "collection")) {
        bd_plat_set_now(start, true);
        sim_nvs_set_valid(1);
        collection();
    } else if (!strcmp(part, "habits")) {
        bd_plat_set_now(start, true);
        sim_boot(0);
        habits();
    } else if (!strcmp(part, "keys")) {
        sim_boot(1);
        click(BD_KEY_OK);
        random_keys();
    } else {
        fprintf(stderr, "usage: sim_test story|home|collection|habits|keys [screenshot directory]\n");
        return 2;
    }
    printf("sim_test %s: PASS (%d checks)\n", part, s_checks);
    return 0;
}
