// main/bd_ui.c - Tama Habit screens, built with plain LVGL widgets on 120 x 160 dots.
//
// Pixel art: one LVGL pixel is one dot, which bd_pixels.c enlarges on its way to the panel. So
// there are no anti-aliased corners, no scaling and no transparency here; see box() and frame().
//
// One screen exists at a time. A single 50 ms LVGL timer (on_tick) drives every animation from
// the counter s_tick, so deleting a screen never leaves an animation or timer pointing at it.
//
// Keys: UP/DOWN act on PRESS for an immediate response, with LONG as a bigger jump. OK acts on
// CLICK so that LONG (back / settings) never also triggers the short action.
#include "bd_games.h"
#include "bd_ui.h"
#include "bd_backup.h"
#include "bd_habit.h"
#include "bd_lang.h"
#include "bd_pet.h"
#include "bd_pixels.h"
#include "bd_plat.h"

#include "assets/bd_images.h"
#include "lvgl.h"
#include <stdio.h>
#include <string.h>

LV_FONT_DECLARE(bd_font_small);
LV_FONT_DECLARE(bd_font_bold);
LV_FONT_DECLARE(bd_font_big);
LV_FONT_DECLARE(bd_font_huge);         // digits only
LV_FONT_DECLARE(bd_font_hans);
LV_FONT_DECLARE(bd_font_hant);
LV_FONT_DECLARE(bd_font_ja);

// Chinese and Japanese need 12 dots for a character to be readable, so these languages use one
// font of that size for everything and several screens have other rows: AT(English, the others).
// Text on LATIN is digits or a name in Latin letters on every screen.
static const lv_font_t *const FONT[BD_LANGS] = { NULL, &bd_font_hans, &bd_font_hant, &bd_font_ja };
#define LATIN        (&bd_font_small)
#define SMALL        font_of(&bd_font_small)
#define BOLD         font_of(&bd_font_bold)
#define BIG          font_of(&bd_font_big)
#define AT(en, wide) (bd_lang() == BD_LANG_EN ? (en) : (wide))
static const lv_font_t *font_of(const lv_font_t *english) { return AT(english, FONT[bd_lang()]); }

// Names typed on the website: a font made of the dots that came with them. The three fonts above
// fall back to it.
static const bd_own_t *s_own;

static bool own_dsc(const lv_font_t *font, lv_font_glyph_dsc_t *out, uint32_t code, uint32_t next) {
    (void)font, (void)next;
    const bd_own_glyph_t *g = bd_own_glyph(s_own, code);
    if (!g) return false;
    *out = (lv_font_glyph_dsc_t){ .adv_w = g->advance, .box_w = 12, .box_h = BD_OWN_ROWS, .ofs_y = -2,
                                  .format = LV_FONT_GLYPH_FORMAT_A1, .gid.index = code };
    return true;
}

static const void *own_bitmap(lv_font_glyph_dsc_t *dsc, lv_draw_buf_t *buf) {
    const bd_own_glyph_t *g = bd_own_glyph(s_own, dsc->gid.index);
    if (!g || !buf) return NULL;
    const uint32_t stride = lv_draw_buf_width_to_stride(12, LV_COLOR_FORMAT_A8);
    for (int y = 0; y < BD_OWN_ROWS; y++) {
        for (int x = 0; x < 12; x++) buf->data[(uint32_t)y * stride + (uint32_t)x] = g->row[y] >> (15 - x) & 1 ? 0xFF : 0;
    }
    return buf;
}

extern const lv_font_t bd_font_own;
const lv_font_t bd_font_own = { .get_glyph_dsc = own_dsc, .get_glyph_bitmap = own_bitmap, .line_height = 13, .base_line = 2 };

// The English fonts have only Latin letters: a line with other characters takes the wider font.
static const lv_font_t *font_for(const char *str, const lv_font_t *font) {
    for (; *str; str++) if (*str & 0x80) return font->line_height == 13 ? font : &bd_font_ja;
    return font;
}

#define INK     0x22384F
#define PAPER   0xFFF8E7
#define CARD    0xFFFFFF
#define CORAL   0xD9502F   // text-safe coral: 4.1:1 on paper
#define GOLD    0xFFC93C
#define GREEN   0x2E9C8B
#define MUTED   0x66788A
#define FAINT   0xB9C2CA
#define NIGHT   0x1B2A55
#define SAND    0xF3E6C8

#define TICK_MS       BD_PET_TICK_MS
#define ROOM_Y        14               // the room starts below the bar with date, rooms and battery
#define PANEL_Y       104              // ... and ends here
#define STAGE_FLOOR   101              // the row below the feet when it stands in front
#define TITLE_W       112
#define CONFETTI      12
#define CELL_W        16
#define CELL_H        17
#define GRID_X        4
#define GRID_Y        AT(35, 30)

typedef struct { int species; bd_form_t form; int day; } look_t;

static bd_save_t   s_save;
static bd_screen_t s_id;
static lv_obj_t   *s_scr;
static lv_timer_t *s_timer;
static uint32_t    s_tick;             // ticks since the current screen appeared

// Widgets of the current screen; all are cleared by screen_begin().
static struct {
    lv_obj_t *pal;
    lv_obj_t *front;                   // its arms with something in their hands, over the clothes
    lv_obj_t *wear[BD_SLOTS];          // what it has on
    lv_obj_t *prop[BD_PROPS];          // what the monster plays with
    int pal_bottom;                    // screen row under its feet
    lv_obj_t *bubble;
    lv_obj_t *a, *b, *c;               // screen-specific labels or boxes
    lv_obj_t *cursor;
    lv_obj_t *hint;
    lv_obj_t *falling;                   // the tick, marble or present on the move
    lv_obj_t *battery;
    lv_obj_t *confetti[CONFETTI];
    lv_obj_t *room, *next_room;        // the wall behind the monster; the second while they move
    lv_obj_t *door[BD_ROOM_COUNT];     // the little signs in the top bar
    lv_obj_t *field, *it[BD_ITS];      // a game: its place, and the things in it
} w;

static bd_arcade_t s_arcade;           // coins and best scores
static int      s_new_coins;           // earned, not yet handed over
static int      s_game;                // chosen in the arcade
static bd_round_t s_round[BD_ROUNDS_MAX];   // one that was left waits here
static bd_it_t  s_shown[BD_ITS];       // what the widgets of the field show
static int      s_score;
static enum { ST_READY, ST_PLAY, ST_OVER } s_stage;

static look_t   s_look;                // what the monster sprite shows
static bd_pet_t s_pet;                 // what it is doing at home
static bd_room_t s_room;                // stays the same until the next start
static int      s_slide;               // ticks until the next room has arrived
static int      s_slide_from;          // where the monster was when it set out
static bool     s_tip;                 // the footer shows the second hint
static uint32_t s_bubble_until;
static bool     s_doubtful;            // the screen was drawn with a guessed date
static bd_wifi_t s_wifi;               // state shown on the Wi-Fi screen
static uint32_t s_happy_until;
static int32_t  s_today;               // the day that home or the calendar was drawn for
static int      s_chat;                // rotates the monster's lines
static int      s_soc;
static uint32_t s_battery_color;
static bool     s_warned;              // the storage warning is on the home screen
static int32_t  s_cursor_day;          // calendar selection
static bool     s_checking;            // the calendar waits for the internet to say which day it is
static bool     s_asking;              // OK was pressed on a tick: holding UP takes it away, OK keeps it
static int64_t  s_clock;               // value being edited on the date screen
static bool     s_clock_hour;          // editing the hour instead of the day
static int      s_pick;                // name, cell of the collection, egg or settings row
static int      s_name_slot;
static bool     s_name_from_settings;
static bool     s_quiet_growth;        // growth came from a catch-up tick: no question after
static bool     s_wrapped;             // the present on screen is still closed
static bool     s_jar_drop;            // a new marble falls into the jar
static uint32_t s_landed;              // tick at which it touched the others
static bd_screen_t s_pressed_on;       // screen that saw the key go down

static void show_home(void);
static void show_arcade(void);
static void coins_earn(int32_t day);
static void show_clock(void);
static void show_calendar(int32_t day);
static void show_stamp(void);
static void show_evolve(void);
static void show_name(int slot, bool from_settings);
static void show_egg(void);
static void resume(void);
static void show_reward(void);
static void show_album(void);
static void show_book(void);
static void show_gift(void);
static void show_jar(bool drop);
static void show_settings(void);
static void show_backup(void);
static void show_wifi(void);
static void lang_pick(int lang);

// ---------------------------------------------------------------------------------- content

// What it says about the habit itself is in bd_habit.c.
#define HABIT (&BD_HABIT[s_save.habit])
static const char *const FULL[] = {
    "Yum! See you tomorrow!", "Again tomorrow?", "Hee hee, that tickles!", "You are my hero!",
    "Best part of my day!",               // with three of the habit eight, so weekdays do not repeat
};
static const char *const HELLO[BD_MONSTERS] = {
    "Squeak! Snack for two?", "Purr... one more cuddle?", "Hop hop! You found me!",
    "Rawr! That means hello!", "Splash! Hold my paw?", "Yip yip! Let's be heroes!",
    "Munch munch... hello you!", "Blub! Bubble hug!",
};
static const char *const ATE[] = {
    "Yum yum yum!", "Crunch! Thank you!", "My favourite snack!", "More, please!",
};
static const char *const POKED[] = {
    "Hey! Hee hee!", "Boop! Got me!", "That tickles!", "Eek! Do it again!",
};
static const char *const PATTED[] = {
    "Mmm, so nice...", "I love head pats!", "Best friend ever!", "A little to the left...",
};
static const char *const PLAYED[] = {
    "Heads up!", "Look, I can do it!", "Throw it again!",
};
static const char *const DANCED[] = {
    "Dance with me!", "La la la!", "This is my song!",
};
static const char *const READS[] = {
    "Shh... good part!", "Once upon a time...", "One more page...", "What a story!",
};
static const char *const CHASES[] = {
    "Wait for me!", "Hello, butterfly!", "So pretty!",
};
static const char *const COOKED[] = {
    "Stir, stir, stir!", "Tasty soup!", "Mmm, smells good!",
};
static const char *const BATHED[] = {
    "Splish splash!", "So many bubbles!", "Rub-a-dub-dub!", "Warm and cozy!",
};
static const char *const BRUSHED[] = {
    "Up and down!", "Round and round!", "Shiny teeth!",
};
static const char *const POPPED[] = {
    "Pop! Pop! Pop!", "I'll get that one!", "Bubbles!",
};
static const char *const TUCKED[] = {
    "Good night...", "So sleepy...", "Sweet dreams!",
};
// Said on the way in, one line for each room.
static const char *const ROOMS[BD_ROOM_COUNT][3] = {
    { "Our living room!", "So many books!", "Let's play here!" },
    { "What's cooking?", "Something smells good!", "My tummy rumbles!" },
    { "Bubble time!", "Squeaky clean!", "Hello, ducky!" },
    { "My cozy bed!", "One bedtime story?", "Yawn..." },
};
// What OK does there.
static const char *const PLAY[BD_ROOM_COUNT] = { "Play with me!", "Yummy time!", "Splash time!", "Cuddle time!" };
static const char *const YUM[] = { "You did it!", "Munch! Thank you!", "Chomp! Great job!" };
#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))
#define PICK(a, n) ((a)[(unsigned)(n) % (sizeof(a) / sizeof((a)[0]))])

// Same order as BD_SPECIES.
static const bd_art_t *const ART[BD_MONSTERS] = {
    &bd_art_hamster, &bd_art_cat, &bd_art_bunny, &bd_art_dragon,
    &bd_art_otter, &bd_art_fox, &bd_art_panda, &bd_art_axolotl,
};

// ---------------------------------------------------------------------------------- helpers

static int64_t now_or_guess(void) {
    const int64_t now = bd_plat_now();
    return now >= 0 ? now : bd_guess_clock(&s_save, now, bd_plat_build_time());
}

static bool doubtful(void) { return bd_clock_doubtful(bd_plat_now(), bd_plat_confirmed()); }

static int32_t today(void) { return bd_day_of(now_or_guess()); }

// The monster on screen. Once all of them are super they take turns, one each day.
static bd_pal_t current(void) {
    const int total = bd_total(&s_save);
    bd_pal_t p = bd_pal(&s_save, total);
    if (total > BD_CYCLE * BD_MONSTERS) p.slot = today() % BD_MONSTERS;
    return p;
}

static look_t look_of(bd_pal_t p) {
    return (look_t){ .species = s_save.species[p.slot], .form = p.form, .day = p.day };
}

static const char *pal_name(int slot) {
    const int name = s_save.name[slot];
    const char *typed = name == BD_NAME_OWN ? bd_own_text(s_own, s_save.species[slot]) : NULL;
    return typed ? typed : bd_tr(name == BD_NAME_UNSET ? "Your egg" : BD_NAMES[name == BD_NAME_OWN ? slot : name]);
}

// A sentence with a monster's name in it, or only the name when the sentence is wider than its place:
// a name typed on the website can be long. `species` fills a second %s, if there is one.
static const char *named(const char *format, int slot, const char *species, const lv_font_t *font, int width) {
    static char out[96];
    lv_point_t size;
    lv_snprintf(out, sizeof(out), bd_tr(format), pal_name(slot), species);
    lv_text_get_size(&size, out, font_for(out, font), 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    if (size.x > width) snprintf(out, sizeof(out), "%s", pal_name(slot));
    return out;
}

// Highest level that can be celebrated now: not beyond the monsters whose egg was chosen.
static int level_now(void) {
    const int level = bd_level(bd_total(&s_save));
    return level > 3 * s_save.picked ? 3 * s_save.picked : level;
}

static void store(void) {
    s_save.last_seen = now_or_guess();
    bd_plat_save(&s_save);
}

static void sfx(bd_sfx_t id) {
    if (s_save.sound) bd_plat_sfx(id);
}

// One solid shape with stepped corners: `notch` rows get shorter by one dot each.
static void steps(lv_layer_t *layer, lv_area_t a, int notch, lv_color_t color) {
    lv_draw_rect_dsc_t dsc;
    lv_draw_rect_dsc_init(&dsc);
    dsc.bg_color = color;
    for (int i = 0; i <= notch; i++) {
        const lv_area_t part = { a.x1 + notch - i, a.y1 + i, a.x2 - notch + i, a.y2 - i };
        if (part.x1 <= part.x2 && part.y1 <= part.y2) lv_draw_rect(layer, &dsc, &part);
    }
}

// LVGL rounds corners with soft edges, so boxes draw themselves. The colours and sizes live in
// style properties that LVGL ignores without an outline or a shadow.
static void box_draw(lv_event_t *e) {
    lv_obj_t *o = lv_event_get_target_obj(e);
    const int border = lv_obj_get_style_shadow_spread(o, 0), notch = lv_obj_get_style_line_width(o, 0);
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    if (border) {
        steps(lv_event_get_layer(e), a, notch, lv_obj_get_style_shadow_color(o, 0));
        lv_area_increase(&a, -border, -border);
    }
    steps(lv_event_get_layer(e), a, notch > border ? notch - border : border ? notch > 1 : notch,
          lv_obj_get_style_outline_color(o, 0));
}

static lv_obj_t *box(lv_obj_t *parent, int x, int y, int width, int height, uint32_t color, int notch) {
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, width, height);
    lv_obj_set_style_outline_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_line_width(o, notch, 0);
    lv_obj_add_event_cb(o, box_draw, LV_EVENT_DRAW_MAIN, NULL);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    return o;
}

static lv_obj_t *frame(lv_obj_t *o, int width, uint32_t color) {
    lv_obj_set_style_shadow_spread(o, width, 0);
    lv_obj_set_style_shadow_color(o, lv_color_hex(color), 0);
    return o;
}

static lv_obj_t *text(lv_obj_t *parent, const char *str, const lv_font_t *font, uint32_t color) {
    lv_obj_t *o = lv_label_create(parent);
    const bool typed = s_own && str >= (const char *)s_own && str < (const char *)(s_own + 1);
    str = typed ? str : bd_tr(str);                           // a typed "Star" stays as it is
    lv_label_set_text(o, str);
    lv_obj_set_style_text_font(o, font_for(str, font), 0);
    lv_obj_set_style_text_color(o, lv_color_hex(color), 0);
    return o;
}

// Chinese and Japanese have no spaces, so lines may end between any two characters, but not
// before a full stop or a closing bracket. LVGL does not know that; this puts the breaks in.
static const char *wrap(const char *str, int width) {
    static char out[320];
    str = bd_tr(str);
    if (bd_lang() == BD_LANG_EN) return str;
    static const char *const CLOSE = "，。、！？：；）」”…ーっゃゅょッャュョ?!.,";
    const char *last = NULL;                                  // where the line could end, in str
    size_t n = 0, cut = 0;                                    // ... and in out
    int wide = 0, since = 0;
    for (const char *p = str; *p && n + 6 < sizeof(out); ) {
        const unsigned char *b = (const unsigned char *)p;     // UTF-8: one byte, or three for these scripts
        const size_t i = b[0] >= 0xE0 && b[1] && b[2] ? 3 : 1;
        const uint32_t code = i == 1 ? b[0] : (b[0] & 15u) << 12 | (b[1] & 63u) << 6 | (b[2] & 63u);
        char one[5] = { 0 };
        memcpy(one, p, i);
        const int w = lv_font_get_glyph_width(FONT[bd_lang()], code, 0);
        if (*p == '\n') wide = 0, last = NULL;
        else if (p > str && p[-1] != '\n' && !strstr(CLOSE, one) && !(code < 128 && (unsigned char)p[-1] < 128)) {
            last = p;
            cut = n;
            since = 0;
        }
        if (wide + w > width && last) {
            memmove(out + cut + 1, out + cut, n - cut);
            out[cut] = '\n';
            n++;
            wide = since;
            last = NULL;
        }
        memcpy(out + n, p, i);
        n += i;
        p += i;
        if (code != '\n') wide += w, since += w;
    }
    out[n] = 0;
    return out;
}

// Centred label spanning the screen at height y.
static lv_obj_t *title(const char *str, int y, const lv_font_t *font, uint32_t color) {
    lv_obj_t *o = text(s_scr, str, font, color);
    font = lv_obj_get_style_text_font(o, 0);
    lv_obj_set_width(o, TITLE_W);
    lv_obj_set_style_text_align(o, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(o, (BD_W - TITLE_W) / 2, font->line_height == 13 ? y - 2 : y);   // same middle for both
    return o;
}

static lv_obj_t *image(lv_obj_t *parent, const lv_image_dsc_t *src, int x, int y) {
    lv_obj_t *o = lv_image_create(parent);
    lv_image_set_src(o, src);
    lv_obj_set_pos(o, x, y);
    return o;
}

static lv_obj_t *row(lv_obj_t *parent, int gap) {
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_size(o, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(o, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(o, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(o, gap, 0);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    return o;
}

// Big button-like strip: [OK] label. It names the physical key that performs the action.
static lv_obj_t *ok_pill(int y, const char *label, uint32_t color, uint32_t text_color) {
    lv_obj_t *pill = frame(box(s_scr, AT(12, 9), y, AT(96, 102), AT(14, 15), color, 2), 1, INK);
    lv_obj_t *r = row(pill, 4);
    lv_obj_center(r);
    lv_obj_t *key = box(r, 0, 0, 15, 9, INK, 1);
    lv_obj_align(text(key, "OK", LATIN, 0xFFFFFF), LV_ALIGN_TOP_LEFT, 3, 1);
    lv_obj_set_style_pad_top(text(r, label, SMALL, text_color), AT(1, 0), 0);
    return pill;
}

// Footer such as "^ Album   v Calendar". A NULL text leaves that half out.
static void key_hint(int y, const char *up, const char *down, const char *both, uint32_t color) {
    if (w.hint) lv_obj_delete(w.hint);
    lv_obj_t *r = row(s_scr, 3);
    if (up || both) image(r, &bd_img_up, 0, 0);
    if (up) text(r, up, SMALL, color);
    if (up && down) {
        lv_obj_t *gap = lv_obj_create(r);
        lv_obj_remove_style_all(gap);
        lv_obj_set_size(gap, 5, 1);
    }
    if (down || both) image(r, &bd_img_down, 0, 0);
    if (down) text(r, down, SMALL, color);
    if (both) text(r, both, SMALL, color);
    lv_obj_align(r, LV_ALIGN_TOP_MID, 0, AT(y, y - 1));
    w.hint = r;
}

// Redrawn when the reading changes; the first one arrives a moment after start-up.
static void battery(uint32_t color) {
    const int soc = bd_plat_battery();
    if (w.battery && soc == s_soc) return;
    if (w.battery) lv_obj_delete(w.battery);
    s_soc = soc;
    s_battery_color = color;
    w.battery = row(s_scr, 0);
    lv_obj_set_layout(w.battery, LV_LAYOUT_NONE);
    lv_obj_set_pos(w.battery, 94, 4);
    lv_obj_set_size(w.battery, 15, 7);
    if (soc < 0) return;               // no reading: show nothing rather than a wrong number
    frame(box(w.battery, 0, 0, 13, 7, PAPER, 0), 1, color);
    box(w.battery, 13, 2, 1, 3, color, 0);
    box(w.battery, 2, 2, 1 + 8 * soc / 100, 3, soc <= 15 ? 0xE8483F : GREEN, 0);
}

static lv_obj_t *screen_begin(bd_screen_t id, uint32_t color) {
    lv_obj_t *old = s_scr;
    memset(&w, 0, sizeof(w));
    s_id = id;
    s_tick = 0;
    s_happy_until = 0;
    s_scr = lv_obj_create(NULL);
    lv_obj_remove_style_all(s_scr);
    lv_obj_set_style_bg_color(s_scr, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(s_scr, LV_OPA_COVER, 0);
    lv_obj_remove_flag(s_scr, LV_OBJ_FLAG_SCROLLABLE);
    lv_screen_load(s_scr);
    if (old) lv_obj_delete(old);
    return s_scr;
}

// ---------------------------------------------------------------------------------- monster

// Only one monster is on screen, so its picture is unpacked into one buffer, and a second one takes
// the arms with what they hold, which go over the clothes.
typedef struct { lv_image_dsc_t img; const bd_pic_t *pic; bool left; _Alignas(4) uint8_t dots[BD_ART_BYTES]; } shown_t;
static shown_t s_body, s_front;

static void show_pic(lv_obj_t *obj, shown_t *s, const bd_pack_t *pack, const bd_pic_t *pic, bool left, int x, int bottom) {
    if (s->pic != pic || s->left != left || lv_image_get_src(obj) != &s->img) {
        bd_art_unpack(pack, pic, left, s->dots);
        s->pic = pic;
        s->left = left;
        s->img = (lv_image_dsc_t){
            .header = { .magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565A8, .w = pic->w, .h = pic->h, .stride = pic->w * 2u },
            .data_size = pic->w * pic->h * 3u, .data = s->dots,
        };
        lv_image_set_src(obj, &s->img);
        lv_obj_invalidate(obj);
    }
    const int side = left ? BD_ART_CENTRE - pic->x - pic->w : pic->x - BD_ART_CENTRE;
    lv_obj_set_pos(obj, x + side, bottom - pic->y - pic->h);
}

// The first picture of a movement, or the one it shows after `t` ticks.
static const bd_step_t *step_of(look_t k, bd_clip_id_t clip, int t) {
    static const bd_step_t EGG[] = { { .pic = BD_EGG_OPEN }, { .pic = BD_EGG_BLINK }, { .pic = BD_EGG_HAPPY } };
    if (k.form == BD_EGG) return &EGG[clip == BD_CLIP_JOY ? 2 : t % 68 < 4 && t ? 1 : 0];
    return bd_clip_at(k.form - 1, clip, t);
}

// Pictures are cropped, so all are lined up by the middle of their canvas and the floor. The clothes
// follow the head, the eyes and the throat, wherever this picture has them.
static void pal_at(look_t k, int pic, bool left, int x, int bottom) {
    const bd_art_t *a = ART[k.species];
    const bd_drawing_t *key = k.form == BD_EGG ? NULL : &a->form[k.form - 1][pic];
    show_pic(w.pal, &s_body, &a->pack, key ? &key->body : &a->egg[k.day < 2 ? k.day : 2 + pic], left, x, bottom);
    for (int slot = 0; slot < BD_SLOTS; slot++) {
        if (!w.wear[slot]) continue;
        const bd_wear_t *t = &bd_wear_art[bd_worn(&s_save, slot)];
        const bd_pin_t pin = key ? bd_pins[k.form - 1][pic][slot] : BD_EGG_PIN;
        int y = pin.y + t->y;
        if (key && key->front.w && y > -(int)t->img->header.h) y = -(int)t->img->header.h;                  // a long tie ends behind the book, not in the floor
        lv_obj_set_pos(w.wear[slot], x + (left ? -pin.x : pin.x) + t->x, bottom + y);
    }
    if (!w.front) return;
    if (key && key->front.w) {
        show_pic(w.front, &s_front, &a->pack, &key->front, left, x, bottom);
        lv_obj_remove_flag(w.front, LV_OBJ_FLAG_HIDDEN);
    } else lv_obj_add_flag(w.front, LV_OBJ_FLAG_HIDDEN);
}

static void pal_place(look_t k, const bd_step_t *step, int dx, int dy) {
    pal_at(k, step->pic, false, BD_W / 2 + dx, w.pal_bottom + dy - step->hop);
}

static void pal_add(int bottom, look_t k) {
    s_look = k;
    w.pal_bottom = bottom;
    w.pal = lv_image_create(s_scr);
    pal_place(k, step_of(k, BD_CLIP_IDLE, 0), 0, 0);
}

// Puts on what was chosen in the collection. An egg has no face or neck, only room for a hat.
static void pal_dress(void) {
    for (int slot = s_look.form == BD_EGG ? 0 : BD_SLOTS - 1; slot >= 0; slot--) {   // hat on top
        const int item = bd_worn(&s_save, slot);
        if (item >= 0) w.wear[slot] = image(s_scr, bd_wear_art[item].img, 0, 0);
    }
    pal_place(s_look, step_of(s_look, BD_CLIP_IDLE, 0), 0, 0);
}

static void pal_happy(int ticks) { s_happy_until = s_tick + (uint32_t)ticks; }

static void pal_tick(void) {
    if (!w.pal || s_id == BD_SCR_HOME) return;
    const bool happy = s_tick < s_happy_until, egg = s_look.form == BD_EGG;
    int dx = 0;
    if (egg && (happy || s_tick % 80 < 12)) dx = (s_tick / 2 % 2 ? 1 : -1) * (happy ? 2 : 1);           // an egg only rocks
    pal_place(s_look, step_of(s_look, happy ? BD_CLIP_JOY : BD_CLIP_IDLE, (int)s_tick), dx, 0);
}

static void confetti_add(void) {
    static const uint8_t X[CONFETTI] = { 7, 59, 103, 31, 84, 17, 71, 46, 108, 24, 93, 52 };
    for (int i = 0; i < CONFETTI; i++) {
        w.confetti[i] = image(s_scr, i % 4 == 3 ? &bd_img_heart : &bd_img_star, X[i],
                              -10 - i * 23 % 85);
    }
}

static void confetti_tick(void) {
    if (!w.confetti[0]) return;
    for (int i = 0; i < CONFETTI; i++) {
        if (!w.confetti[i]) continue;
        const int y = lv_obj_get_y(w.confetti[i]) + 2 + i % 3 / 2 + (s_tick + (uint32_t)i) % 2;
        if (y > BD_H) {                                        // one fall each, then it is calm
            if (i == 0) continue;                             // slot 0 marks "confetti exists"
            lv_obj_delete(w.confetti[i]);
            w.confetti[i] = NULL;
        } else {
            lv_obj_set_y(w.confetti[i], y);
        }
    }
}

// ------------------------------------------------------------------------------------- home

#define BUBBLE_TICKS 84

// One letter or character for a day of the week; `buf` has room for 8 bytes.
static const char *weekday(int i, char *buf) {
    const char *name = bd_tr(BD_WEEKDAYS[i]);
    // English M, Japanese 月 from 月曜日, Chinese 一 from 星期一
    if (bd_lang() == BD_LANG_EN) snprintf(buf, 8, "%c", name[0]);
    else snprintf(buf, 8, "%.3s", bd_lang() == BD_LANG_JA ? name : name + 6);
    return buf;
}

// "December 2026"
static void month_name(char *buf, size_t size, bd_date_t d) {
    if (bd_lang() == BD_LANG_EN) snprintf(buf, size, "%s %d", BD_MONTHS[d.month - 1], d.year);
    else snprintf(buf, size, "%d年%d月", d.year, d.month);
}

// The bubble floats over the monster and follows it, but never leaves the screen.
static void bubble_follow(void) {
    lv_obj_update_layout(w.bubble);
    const int half = lv_obj_get_width(w.bubble) / 2 + 3, at = s_pet.draw_x;
    lv_obj_set_pos(w.bubble, (at < half ? half : at > BD_W - half ? BD_W - half : at) - half + 3, ROOM_Y + 2);
}

static void bubble_say(const char *str, uint32_t border) {
    if (!w.bubble) {
        w.bubble = box(s_scr, 0, 0, 10, 10, CARD, 2);
        lv_obj_set_pos(text(w.bubble, "", SMALL, INK), 6, AT(4, 2));
    }
    lv_obj_t *label = lv_obj_get_child(w.bubble, 0);
    lv_point_t size;
    str = wrap(str, 98);
    lv_text_get_size(&size, str, SMALL, 0, 0, 100, LV_TEXT_FLAG_NONE);
    lv_obj_set_size(label, size.x, size.y);
    lv_label_set_text(label, str);
    lv_obj_set_size(w.bubble, size.x + AT(11, 12), size.y + 4);
    frame(w.bubble, 1, border);
    lv_obj_remove_flag(w.bubble, LV_OBJ_FLAG_HIDDEN);
    s_bubble_until = s_tick + BUBBLE_TICKS;
    bubble_follow();
}

// The first line of a visit, and what it says when it waves.
static void home_chat(void) {
    const bool done = bd_is_read(&s_save, s_today), egg = s_look.form == BD_EGG;
    const int n = s_today + s_chat;
    const char *line;
    s_warned = !bd_plat_storage_ok();
    if (s_warned) {
        bubble_say("Can't save!\nTell an adult.", 0xE8483F);
        return;
    }
    if (s_chat == 0 && s_doubtful && !bd_plat_wifi_known()) {
        line = "Grown-up:\nset up the Wi-Fi!";                 // see the settings
    } else if (egg) {
        line = "...";                                         // nobody has hatched who could talk
    } else if (!done && s_chat == 0 && bd_days_missed(&s_save, s_today) >= 1) {
        line = "You're back!\nI missed you!";                  // a gap is never scolded
    } else if (done) {
        line = s_chat % 2 ? HELLO[s_look.species]
             : n % 8 < BD_HABIT_LINES ? HABIT->full[n % 8] : FULL[n % 8 - BD_HABIT_LINES];
    } else {
        line = n % 4 == 3 ? "Done? Tick the calendar!" : HABIT->hungry[n % 4];
    }
    s_chat++;
    bubble_say(line, INK);
}

static void pet_talk(void) {
    const int n = s_today + s_chat;
    const char *line = NULL;
    if (s_look.form == BD_EGG) {
        bubble_say("...", INK);
        return;
    }
    switch (s_pet.act) {
    case BD_ACT_FEED:  line = PICK(ATE, n); break;
    case BD_ACT_POKE:  line = PICK(POKED, n); break;
    case BD_ACT_PAT:   line = PICK(PATTED, n); break;
    case BD_ACT_BALL:  line = PICK(PLAYED, n); break;
    case BD_ACT_DANCE: line = PICK(DANCED, n); break;
    case BD_ACT_HELLO: line = HELLO[s_look.species]; break;
    case BD_ACT_READ:  line = PICK(READS, n); break;
    case BD_ACT_CHASE: line = PICK(CHASES, n); break;
    case BD_ACT_NAP:   line = "Zzz... dreaming..."; break;
    case BD_ACT_COOK:  line = PICK(COOKED, n); break;
    case BD_ACT_BATH:  line = PICK(BATHED, n); break;
    case BD_ACT_BRUSH: line = PICK(BRUSHED, n); break;
    case BD_ACT_BUBBLES: line = PICK(POPPED, n); break;
    case BD_ACT_TUCK:  line = PICK(TUCKED, n); break;
    case BD_ACT_STORY: line = PICK(READS, n); break;
    default:           home_chat(); return;
    }
    s_chat++;
    bubble_say(line, INK);
}

// Moves the monster and its toys to where the last tick put them.
static void pet_draw(void) {
    const bd_art_t *art = ART[s_look.species];
    const lv_image_dsc_t *const IMAGES[BD_PROP_COUNT] = {
        NULL, art->snack, art->bitten, &bd_img_fire, &bd_img_poke_l, &bd_img_poke_r, &bd_img_pat,
        &bd_img_ball, &bd_img_note, &bd_img_zzz, &bd_img_fly1, &bd_img_fly2, &bd_img_book,
        &bd_img_heart, &bd_img_tub, &bd_img_bubble, &bd_img_pop, &bd_img_brush, &bd_img_pot,
        &bd_img_spoon, &bd_img_steam, &bd_img_quilt,
    };
    pal_at(s_look, s_pet.pic, s_pet.left, s_pet.draw_x, s_pet.draw_y);
    for (int i = 0; i < BD_PROPS; i++) {
        const bd_prop_t o = s_pet.prop[i];
        const lv_image_dsc_t *img = IMAGES[o.kind];
        if (!img) {
            lv_obj_add_flag(w.prop[i], LV_OBJ_FLAG_HIDDEN);
            continue;
        }
        if (lv_image_get_src(w.prop[i]) != img) lv_image_set_src(w.prop[i], img);
        lv_obj_set_pos(w.prop[i], o.x - (int)img->header.w / 2, o.y - (int)img->header.h / 2);
        lv_obj_remove_flag(w.prop[i], LV_OBJ_FLAG_HIDDEN);
    }
}

static void pet_tick(void) {
    static const bd_sfx_t SOUND[] = {
        [BD_CUE_NONE] = BD_SFX_NONE, [BD_CUE_MUNCH] = BD_SFX_MUNCH, [BD_CUE_POKE] = BD_SFX_POKE,
        [BD_CUE_PAT] = BD_SFX_PURR, [BD_CUE_BOUNCE] = BD_SFX_BOUNCE, [BD_CUE_DANCE] = BD_SFX_DANCE,
        [BD_CUE_HELLO] = BD_SFX_CHIRP, [BD_CUE_SPLASH] = BD_SFX_SPLASH, [BD_CUE_LULLABY] = BD_SFX_LULLABY,
    };
    bd_pet_tick(&s_pet);
    pet_draw();
    if (s_pet.cue) sfx(SOUND[s_pet.cue]);
    if (s_pet.talk && !s_warned) pet_talk();
    if (!w.bubble || lv_obj_has_flag(w.bubble, LV_OBJ_FLAG_HIDDEN)) return;
    if (s_tick >= s_bubble_until && !s_warned) lv_obj_add_flag(w.bubble, LV_OBJ_FLAG_HIDDEN);
    else bubble_follow();
}

#define TICK_SIZE 11

// A room looks different in the morning, by day and at night.
static const lv_image_dsc_t *room_art(bd_room_t room) {
    const int hour = bd_hour_of(now_or_guess());
    return bd_room_art[room][hour < 5 || hour >= 18 ? 2 : hour < 11 ? 0 : 1];
}

// The four signs in the top bar; the room it is in stands on gold.
static void doors(void) {
    static const lv_image_dsc_t *const SIGNS[BD_ROOM_COUNT] = { &bd_img_room0, &bd_img_room1, &bd_img_room2, &bd_img_room3 };
    for (int i = 0; i < BD_ROOM_COUNT; i++) {
        if (w.door[i]) lv_obj_delete(w.door[i]);
        w.door[i] = box(s_scr, 48 + i * 11, 2, 11, 11, i == (int)s_room ? GOLD : PAPER, 1);
        lv_obj_t *sign = image(w.door[i], SIGNS[i], 1, 2);
        lv_obj_set_style_image_recolor(sign, lv_color_hex(i == (int)s_room ? INK : FAINT), 0);
        lv_obj_set_style_image_recolor_opa(sign, LV_OPA_COVER, 0);
    }
}

// The footer mostly shows what the keys do, and now and then what holding one does.
static void home_hint(void) {
    if (s_tip) {
        lv_obj_delete(w.hint);
        w.hint = row(s_scr, 3);
        text(w.hint, "Hold", SMALL, MUTED);
        const bool games = s_tick % 400 >= 200;
        image(w.hint, games ? &bd_img_down : &bd_img_up, 0, 0);
        text(w.hint, games ? "for the arcade" : "for collection", SMALL, MUTED);
        lv_obj_align(w.hint, LV_ALIGN_TOP_MID, 0, AT(148, 147));
        return;
    }
    key_hint(148, "Room", "Calendar", NULL, MUTED);
    if (!bd_is_read(&s_save, s_today)) lv_obj_set_style_text_color(lv_obj_get_child(w.hint, -1), lv_color_hex(CORAL), 0);
}

static void home_pill(void) {
    if (w.c) lv_obj_delete(w.c);
    w.c = ok_pill(AT(133, 132), s_look.form == BD_EGG ? "Pat the egg" : PLAY[s_room], 0xCDEBDD, INK);
}

static void show_home(void) {
    if (bd_needs_egg(&s_save, today())) {
        show_egg();
        return;
    }
    const int64_t now = now_or_guess();
    const int hour = bd_hour_of(now);
    s_today = bd_day_of(now);
    s_doubtful = doubtful();
    s_chat = 0;
    s_new_coins = 0;                                          // in the purse already
    s_slide = 0;
    s_tip = false;
    const int total = bd_total(&s_save);
    const bd_pal_t pal = current();
    const bool done = bd_is_read(&s_save, s_today);

    screen_begin(BD_SCR_HOME, PAPER);
    w.room = image(s_scr, room_art(s_room), 0, ROOM_Y);
    pal_add(STAGE_FLOOR, look_of(pal));
    pal_dress();
    w.front = lv_image_create(s_scr);
    for (int i = 0; i < BD_PROPS; i++) {
        w.prop[i] = lv_image_create(s_scr);
        lv_obj_add_flag(w.prop[i], LV_OBJ_FLAG_HIDDEN);
    }
    // Its widest side while it stands still may just touch the edge, whichever way it looks.
    const int right = s_body.pic->x + s_body.pic->w - BD_ART_CENTRE, wide = BD_ART_CENTRE - s_body.pic->x;
    const int half = (right > wide ? right : wide) - 1;
    bd_pet_init(&s_pet, pal.form, half, BD_W - half, STAGE_FLOOR, lv_tick_get() ^ (uint32_t)now);
    bd_pet_enter(&s_pet, s_room);
    s_pet.sleepy = hour < 6 || hour >= 20;
    s_pet.hungry = !done;
    s_pet.spicy = s_look.species == 3;                        // the dragon
    pet_draw();

    // Above the room: date, rooms and battery.
    box(s_scr, 0, 0, BD_W, ROOM_Y - 1, PAPER, 0);
    box(s_scr, 0, ROOM_Y - 1, BD_W, 1, INK, 0);
    const bd_date_t d = bd_date_from_day(s_today);
    char buf[96];
    if (bd_lang() == BD_LANG_EN) snprintf(buf, sizeof(buf), "%d %.3s%s", d.day, BD_MONTHS[d.month - 1], s_doubtful ? "?" : "");
    else snprintf(buf, sizeof(buf), "%d/%d%s", d.month, d.day, s_doubtful ? "?" : "");
    lv_obj_set_pos(text(s_scr, buf, LATIN, INK), 11, 4);
    doors();
    battery(INK);

    // Below it: the numbers, this week's calendar row, OK to play, and where UP/DOWN lead.
    // The habit is ticked in the calendar, so its name stands out until today is done.
    box(s_scr, 0, PANEL_Y, BD_W, BD_H - PANEL_Y, PAPER, 0);
    box(s_scr, 0, PANEL_Y, BD_W, 1, INK, 0);
    const int left = bd_days_to_next(total);
    lv_obj_t *streak = row(s_scr, 2);
    image(streak, &bd_img_flame, 0, 0);
    snprintf(buf, sizeof(buf), "%d", bd_streak(&s_save, s_today));
    lv_obj_set_style_pad_top(text(streak, buf, &bd_font_bold, CORAL), 2, 0);
    lv_obj_align(streak, LV_ALIGN_TOP_LEFT, 7, 106);
    if (left == 0) snprintf(buf, sizeof(buf), bd_tr("%d days done"), total);
    else if (pal.form == BD_SUPER) snprintf(buf, sizeof(buf), bd_tr(pal.slot ? "%d super pals" : "%d super pal"), pal.slot + 1);
    else if (pal.form == BD_EGG) snprintf(buf, sizeof(buf), bd_tr(left == 1 ? "hatches in %d day" : "hatches in %d days"), left);
    else snprintf(buf, sizeof(buf), bd_tr(left == 1 ? "%d day till I grow" : "%d days till I grow"), left);
    lv_obj_align(text(s_scr, buf, SMALL, INK), LV_ALIGN_TOP_RIGHT, -6, AT(108, 105));
    const int32_t monday = s_today - bd_weekday(s_today);
    for (int i = 0; i < 7; i++) {
        const bool is_today = monday + i == s_today;
        lv_obj_t *cell = frame(box(s_scr, 6 + i * 16, 117, 14, 14, is_today ? GOLD : CARD, 1), 1, is_today ? INK : FAINT);
        if (is_today) w.a = cell;
        if (bd_is_read(&s_save, monday + i)) {                // the tick takes the place of the letter
            image(cell, &bd_img_tick11, 1, 1);
            if (is_today) w.a = NULL;
            continue;
        }
        lv_obj_align(text(cell, weekday(i, buf), SMALL, monday + i > s_today ? FAINT : INK), LV_ALIGN_TOP_MID, 1, AT(4, 1));
    }
    home_pill();
    home_hint();
    home_chat();
}

// ------------------------------------------------------------------------------- four rooms

#define SLIDE_TICKS 10

// The next room comes in from the right while the monster walks on the spot.
static void next_room(void) {
    if (s_slide) return;
    s_room = (bd_room_t)((s_room + 1) % BD_ROOM_COUNT);
    s_slide = SLIDE_TICKS;
    s_slide_from = s_pet.draw_x;
    bd_pet_enter(&s_pet, s_room);
    w.next_room = image(s_scr, room_art(s_room), BD_W, ROOM_Y);
    lv_obj_move_to_index(w.next_room, 1);                     // right in front of the old one
    for (int i = 0; i < BD_PROPS; i++) lv_obj_add_flag(w.prop[i], LV_OBJ_FLAG_HIDDEN);
    if (w.bubble && !s_warned) lv_obj_add_flag(w.bubble, LV_OBJ_FLAG_HIDDEN);
    doors();
    home_pill();
    sfx(BD_SFX_TICK);
}

static void slide_tick(void) {
    const int gone = SLIDE_TICKS - --s_slide, x = gone * BD_W / SLIDE_TICKS;
    lv_obj_set_x(w.room, -x);
    lv_obj_set_x(w.next_room, BD_W - x);
    const int to = s_slide_from + (s_pet.x - s_slide_from) * gone / SLIDE_TICKS;
    const bd_step_t *step = step_of(s_look, BD_CLIP_WALK, s_look.form == BD_EGG ? 0 : gone);
    pal_at(s_look, step->pic, false, to, s_pet.y - step->hop);
    if (s_slide) return;
    lv_obj_delete(w.room);
    w.room = w.next_room;
    w.next_room = NULL;
    if (!s_warned && s_look.form != BD_EGG) bubble_say(ROOMS[s_room][(unsigned)(s_today + s_chat++) % 3], INK);
}

static void home_tick(void) {
    // Midnight passed, or the internet corrected the clock, while this screen was open.
    if (s_tick % 20 == 0 && (today() != s_today || doubtful() != s_doubtful)) {
        show_home();
        return;
    }
    if (s_tick % 20 == 0) battery(s_battery_color);
    if (s_tick % 20 == 0 && !bd_plat_storage_ok() && !s_warned) home_chat();
    if (s_slide) slide_tick();
    else pet_tick();
    // Today's cell nudges gently while it is still open.
    if (w.a && s_tick % 40 < 8) lv_obj_set_y(w.a, s_tick % 40 < 4 ? 115 : 117);
    if ((s_tick % 200 >= 140) != s_tip) {
        s_tip = !s_tip;
        home_hint();
    }
}

// OK belongs to the monster alone; the calendar is the only place that changes a day.
static void home_ok(void) {
    if (s_slide) return;
    if (bd_pet_play(&s_pet) && w.bubble && !s_warned) lv_obj_add_flag(w.bubble, LV_OBJ_FLAG_HIDDEN);
}

// --------------------------------------------------------------------------------- calendar

static void cell_pos(int32_t day, int *x, int *y) {
    const bd_date_t d = bd_date_from_day(day);
    const int slot = bd_weekday(day - d.day + 1) + d.day - 1;
    *x = GRID_X + slot % 7 * CELL_W;
    *y = GRID_Y + slot / 7 * CELL_H;
}

static void month_header(int year, int month) {
    char buf[96];
    const int n = bd_month_total(&s_save, year, month);
    if (bd_lang() == BD_LANG_EN) snprintf(buf, sizeof(buf), n == 1 ? "%d day done" : "%d days done", n);
    else snprintf(buf, sizeof(buf), bd_lang() == BD_LANG_JA ? "%d日" : "%d天", n);
    lv_label_set_text(w.b, buf);
}

static void month_grid(int32_t selected, int32_t hide_tick) {
    const bd_date_t sel = bd_date_from_day(selected);
    const int32_t first = selected - sel.day + 1, now_day = today();
    char buf[24];
    month_name(buf, sizeof(buf), sel);
    if (bd_lang() == BD_LANG_EN) {
        title(buf, 5, BOLD, INK);
        w.b = title("", 15, SMALL, CORAL);
    } else {                                                  // both in one row
        lv_obj_t *r = row(s_scr, 5);
        text(r, buf, BOLD, INK);
        w.b = text(r, "", SMALL, CORAL);
        lv_obj_align(r, LV_ALIGN_TOP_MID, 0, 2);
    }
    month_header(sel.year, sel.month);
    for (int i = 0; i < 7; i++) {
        lv_obj_t *o = text(s_scr, weekday(i, buf), SMALL, MUTED);
        lv_obj_set_width(o, CELL_W);
        lv_obj_set_style_text_align(o, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_pos(o, GRID_X + i * CELL_W, AT(26, 16));
    }
    for (int i = 0; i < bd_days_in_month(sel.year, sel.month); i++) {
        const int32_t day = first + i;
        int x, y;
        cell_pos(day, &x, &y);
        lv_obj_t *cell = box(s_scr, x + 1, y + 1, CELL_W - 2, CELL_H - 2,
                             day == now_day ? GOLD : day > now_day ? SAND : CARD, 1);
        snprintf(buf, sizeof(buf), "%d", i + 1);
        lv_obj_t *label = text(cell, buf, LATIN, day > now_day ? 0x9A917A : INK);
        lv_obj_align(label, LV_ALIGN_TOP_MID, 1, 4);
        if (bd_is_read(&s_save, day)) {
            lv_obj_align(label, LV_ALIGN_TOP_LEFT, 1, 1);
            if (day != hide_tick) image(cell, &bd_img_tick11, CELL_W - 2 - TICK_SIZE, CELL_H - 2 - TICK_SIZE);
        }
    }
}

static void cursor_place(void) {
    int x, y;
    cell_pos(s_cursor_day, &x, &y);
    if (!w.cursor) {                                          // only a border, LVGL's own is crisp
        w.cursor = lv_obj_create(s_scr);
        lv_obj_remove_style_all(w.cursor);
        lv_obj_set_size(w.cursor, CELL_W + 2, CELL_H + 2);
        lv_obj_set_style_border_width(w.cursor, 2, 0);
        lv_obj_set_style_border_color(w.cursor, lv_color_hex(INK), 0);
    }
    lv_obj_set_pos(w.cursor, x - 1, y - 1);
}

// The last week can be corrected. A tick in the future can only come from a wrong date, so it
// may be taken away but never added.
static bool can_toggle(int32_t day) {
    return bd_can_edit(day, today()) || (day > today() && bd_is_read(&s_save, day));
}

// A few seconds after switching on: until the internet has answered, "today" may be wrong.
static bool checking_date(void) { return doubtful() && bd_plat_clock_busy(); }

// The calendar ends today, unless a wrong date once left a tick further on.
static int32_t calendar_end(void) {
    int32_t day = BD_LAST_DAY;
    while (day > today() && !bd_is_read(&s_save, day)) day--;
    return day;
}

static void calendar_footer(void) {
    if (w.a) lv_obj_delete(w.a);
    if (w.c) lv_obj_delete(w.c);
    w.a = row(s_scr, 4);
    s_checking = checking_date();
    if (s_checking) {
        text(w.a, "Checking the date...", SMALL, CORAL);
    } else if (s_asking) {
        image(w.a, &bd_img_up, 0, 0);
        text(w.a, "Hold: take it away", SMALL, CORAL);
    } else if (can_toggle(s_cursor_day)) {
        const bool ticked = bd_is_read(&s_save, s_cursor_day);
        lv_obj_t *key = box(w.a, 0, 0, 15, 9, INK, 1);
        lv_obj_align(text(key, "OK", LATIN, 0xFFFFFF), LV_ALIGN_TOP_LEFT, 3, 1);
        text(w.a, ticked ? "take tick away" : s_cursor_day == s_today ? HABIT->done : "add a tick", SMALL, INK);
    } else {
        text(w.a, s_cursor_day > today() ? "Not here yet!" : "Hold: change month",
             SMALL, MUTED);
    }
    lv_obj_align(w.a, LV_ALIGN_TOP_MID, 0, AT(138, 133));
    w.c = row(s_scr, 3);
    if (s_asking) {
        text(w.c, "OK: keep it", SMALL, INK);
    } else if (s_cursor_day >= calendar_end()) {
        image(w.c, &bd_img_down, 0, 0);
        text(w.c, "Garden  ", SMALL, CORAL);
        text(w.c, "Hold OK: back", SMALL, MUTED);
    } else {
        text(w.c, "Hold OK: back", SMALL, MUTED);
    }
    lv_obj_align(w.c, LV_ALIGN_TOP_MID, 0, AT(149, 146));
}

static void show_calendar(int32_t day) {
    s_cursor_day = day;
    s_today = today();
    s_doubtful = doubtful();
    s_asking = false;
    screen_begin(BD_SCR_CALENDAR, PAPER);
    month_grid(day, 0);
    cursor_place();
    calendar_footer();
}

static void calendar_move(int32_t day) {
    if (day > calendar_end()) day = calendar_end();
    if (day < BD_FIRST_DAY || day == s_cursor_day) return;
    const bd_date_t from = bd_date_from_day(s_cursor_day), to = bd_date_from_day(day);
    sfx(BD_SFX_TICK);
    if (from.month != to.month || from.year != to.year) {
        show_calendar(day);
        return;
    }
    s_cursor_day = day;
    s_asking = false;
    cursor_place();
    calendar_footer();
}

// Midnight passed, or the internet corrected the clock, while the calendar was open. True when
// it had to be drawn again; a cursor on the old today moves along to the new one.
static bool calendar_sync(void) {
    if (today() != s_today || doubtful() != s_doubtful) {
        const int32_t end = calendar_end();
        show_calendar(s_cursor_day == s_today ? today() : s_cursor_day > end ? end : s_cursor_day);
        return true;
    }
    if (checking_date() != s_checking) calendar_footer();
    return false;
}

static void calendar_toggle(void) {
    if (calendar_sync() || s_checking || !can_toggle(s_cursor_day)) return;
    const bool add = !bd_is_read(&s_save, s_cursor_day);
    if (!add) {                                               // pressing OK is easily done: another key must confirm
        s_asking = !s_asking;
        sfx(BD_SFX_TICK);
        calendar_footer();
        return;
    }
    if (!bd_set_read(&s_save, s_cursor_day, true)) return;
    store();                                                  // before any animation: power may go
    coins_earn(s_cursor_day);
    if (s_cursor_day == s_today) {
        show_stamp();                                         // today is celebrated
        return;
    }
    sfx(BD_SFX_STAMP);
    if (level_now() > s_save.best_level || bd_needs_egg(&s_save, today()) || bd_gift_due(&s_save)) {
        resume();
        return;
    }
    show_calendar(s_cursor_day);
    if (s_new_coins) {                                        // no fuss while catching up
        char buf[48];
        snprintf(buf, sizeof(buf), bd_tr(s_new_coins == 1 ? "%d coin for you!" : "%d coins for you!"), s_new_coins);
        lv_obj_delete(w.c);
        w.c = title(buf, 148, SMALL, CORAL);
        s_new_coins = 0;
    }
}

// UP was held while the calendar asked.
static void calendar_take_away(void) {
    if (calendar_sync() || s_checking || !can_toggle(s_cursor_day)) return;
    if (!bd_set_read(&s_save, s_cursor_day, false)) return;
    store();
    sfx(BD_SFX_TICK);
    show_calendar(s_cursor_day);
}

// ------------------------------------------------------------------- stamp, growth and reward

// Whatever has been earned and not shown yet, one thing at a time; then the question of the
// day, or home after a catch-up. Everything is decided from the stored record, so a power cut
// in the middle of a celebration only delays the rest.
static void advance(void) {
    const int total = bd_total(&s_save);
    const bd_pal_t pal = bd_pal(&s_save, total);
    if (total > 0 && bd_seed(&s_save) == 0) {                 // when she pressed is random enough
        bd_set_seed(&s_save, (uint32_t)lv_tick_get() ^ (uint32_t)now_or_guess() * 2654435761u);
        store();
    }
    if (level_now() > s_save.best_level) show_evolve();
    else if (pal.form != BD_EGG && s_save.name[pal.slot] == BD_NAME_UNSET) show_name(pal.slot, false);
    else if (bd_gift_due(&s_save)) show_gift();
    else if (s_quiet_growth) show_home();
    else show_reward();
}

static void after_stamp(void) {
    s_quiet_growth = false;
    show_jar(true);
}

static void show_stamp(void) {
    screen_begin(BD_SCR_STAMP, PAPER);
    month_grid(s_today, s_today);
    cursor_place();
    char buf[32];
    snprintf(buf, sizeof(buf), bd_tr("Day %d done!"), bd_total(&s_save));
    w.a = title(buf, 139, BOLD, 0x1E7A44);
    lv_obj_add_flag(w.a, LV_OBJ_FLAG_HIDDEN);
}

static void stamp_tick(void) {
    // The tick shrinks onto the cell using pre-drawn sizes; no run-time scaling is needed.
    static const struct { uint8_t tick; const lv_image_dsc_t *img; } FRAMES[] = {
        { 10, &bd_img_tick48 }, { 12, &bd_img_tick30 }, { 13, &bd_img_tick19 }, { 14, &bd_img_tick11 },
    };
    int x, y;
    for (int i = 0; i < COUNT(FRAMES); i++) {
        if (s_tick != FRAMES[i].tick) continue;
        const int size = (int)FRAMES[i].img->header.w;
        cell_pos(s_today, &x, &y);
        x += CELL_W - 1 - (TICK_SIZE + size) / 2;               // centred on its place in the cell
        y += CELL_H - 1 - (TICK_SIZE + size) / 2;
        if (!w.falling) w.falling = image(s_scr, FRAMES[i].img, x, y);
        lv_image_set_src(w.falling, FRAMES[i].img);
        lv_obj_set_pos(w.falling, x, y);
        if (i == 0) sfx(BD_SFX_STAMP);
        if (i == COUNT(FRAMES) - 1) lv_obj_remove_flag(w.a, LV_OBJ_FLAG_HIDDEN);
    }
    if (s_tick >= 38) after_stamp();
}

// Level n belongs to slot (n - 1) / 3 and brings that monster to form (n - 1) % 3 + 1.
static look_t level_look(int level, bool before) {
    const bd_form_t form = (bd_form_t)((level - 1) % 3 + (before ? 0 : 1));
    return (look_t){ .species = s_save.species[(level - 1) / 3], .form = form, .day = 2 };
}

static void show_evolve(void) {
    s_save.best_level = (uint8_t)level_now();
    store();
    screen_begin(BD_SCR_EVOLVE, NIGHT);
    const look_t old = level_look(s_save.best_level, true);
    w.a = title(old.form == BD_EGG ? "The egg is moving!" : "Something happens...", 14,
                BOLD, 0xFFF0CC);
    pal_add(104, old);
    w.b = title("", 109, SMALL, 0xFFFFFF);
    w.c = title("", AT(119, 123), BIG, GOLD);
    sfx(BD_SFX_MORPH);
}

#define EVOLVE_REVEAL 56

static void evolve_tick(void) {
    const int level = s_save.best_level;
    const look_t now = level_look(level, false);
    if (s_tick < EVOLVE_REVEAL) {
        // White silhouettes of the old and new shape alternate faster and faster.
        const uint32_t period = s_tick < 24 ? 8 : s_tick < 40 ? 4 : 2;
        const bool next = (s_tick / period) % 2;
        pal_place(next ? now : s_look, step_of(next ? now : s_look, BD_CLIP_IDLE, 0), s_tick % 2 ? 1 : -1, 0);
        lv_obj_set_style_image_recolor(w.pal, lv_color_hex(0xFFF8E7), 0);
        lv_obj_set_style_image_recolor_opa(w.pal, s_tick < 8 ? 0 : LV_OPA_COVER, 0);
        return;
    }
    if (s_tick == EVOLVE_REVEAL) {
        s_look = now;
        lv_obj_set_style_image_recolor_opa(w.pal, 0, 0);
        lv_label_set_text(w.a, bd_tr(now.form == BD_BABY ? "Hello, little one!"
                                     : now.form == BD_BIG ? "Look who has grown!" : "Super power up!"));
        char buf[96];
        if (now.form == BD_BABY) snprintf(buf, sizeof(buf), "%s", bd_tr("It is a baby"));
        else snprintf(buf, sizeof(buf), "%s", named(now.form == BD_BIG ? "%s is now a big" : "%s is now a super", (level - 1) / 3, "", lv_obj_get_style_text_font(w.b, 0), TITLE_W));
        lv_label_set_text(w.b, buf);
        const lv_font_t *was = lv_obj_get_style_text_font(w.b, 0), *font = font_for(buf, was);
        if (font != was) {                                    // a higher line: up, away from the next one
            lv_obj_set_style_text_font(w.b, font, 0);
            lv_obj_set_y(w.b, lv_obj_get_y(w.b) - 4);
        }
        lv_label_set_text(w.c, bd_tr(BD_SPECIES[now.species]));
        ok_pill(140, "Hooray!", GOLD, INK);
        confetti_add();
        pal_happy(60);
        sfx(BD_SFX_FANFARE);
    }
}

// ------------------------------------------------------------------------- presents and jar

#define GIFT_X 32
#define GIFT_Y 60

static void show_gift(void) {
    char buf[96];
    const int slot = bd_pal(&s_save, bd_total(&s_save)).slot;
    screen_begin(BD_SCR_GIFT, 0xFFE9C9);
    s_wrapped = true;
    title("A surprise!", AT(10, 14), BIG, CORAL);
    if (s_save.name[slot] == BD_NAME_UNSET) snprintf(buf, sizeof(buf), "%s", bd_tr("Something for you both"));
    else snprintf(buf, sizeof(buf), "%s", named("A present for %s", slot, "", SMALL, TITLE_W));
    title(buf, 32, SMALL, INK);
    w.falling = image(s_scr, &bd_img_gift, GIFT_X, GIFT_Y);
    ok_pill(134, "Open it!", GOLD, INK);
    sfx(BD_SFX_CHIRP);
}

static void gift_tick(void) {
    if (!s_wrapped) return;
    static const int8_t HOP[] = { 0, -3, -5, -6, -5, -3, 0, 0, -2, -2, -1, 0 };
    const uint32_t t = s_tick % 36;                           // it cannot wait to be opened
    lv_obj_set_pos(w.falling, t < 12 ? GIFT_X + (t % 4 < 2 ? 2 : -2) : GIFT_X, GIFT_Y + (t < 12 ? HOP[t] : 0));
}

// The monster shows itself with a thing it just got, or that was picked in the collection.
static void show_thing(int item, bool present) {
    char buf[48];
    screen_begin(present ? BD_SCR_GIFT : BD_SCR_THING, present ? 0xFFE08A : 0xBFE8DD);
    s_wrapped = false;
    if (present) confetti_add();
    title(BD_THINGS[item], AT(7, 9), BIG, CORAL);
    pal_add(102, look_of(current()));
    pal_dress();
    pal_happy(60);
    lv_obj_t *card = frame(box(s_scr, 8, 106, 104, 31, CARD, 2), 1, INK);
    lv_obj_t *r = row(card, 6);
    image(r, bd_wear_art[item].img, 0, 0);
    if (s_look.form == BD_EGG && item >= BD_KINDS) snprintf(buf, sizeof(buf), "%s", bd_tr("For when\nit hatches!"));
    else if (present) snprintf(buf, sizeof(buf), bd_tr("Surprise\n%d of %d"), bd_gifts(&s_save), BD_ITEMS);
    else snprintf(buf, sizeof(buf), "%s", bd_tr("How do\nI look?"));
    text(r, buf, SMALL, INK);
    lv_obj_center(r);
    ok_pill(141, present ? "I love it!" : "Great!", present ? CARD : GOLD, INK);
    sfx(present ? BD_SFX_FANFARE : BD_SFX_CHIRP);
}

static void gift_ok(void) {
    if (!s_wrapped) {
        advance();
        return;
    }
    const int item = bd_open_gift(&s_save);
    store();                                                  // hers from now on
    show_thing(item, true);
}

// Marble n (from 0) has the colour of the monster it fed; the last one of a monster is a star.
static const lv_image_dsc_t *marble(int n) {
    const int slot = n / BD_CYCLE;
    if (slot >= BD_MONSTERS) return (n + 1) % BD_JAR ? ART[n % BD_MONSTERS]->marble : &bd_img_marble_star;
    if (n % BD_CYCLE == BD_CYCLE - 1) return &bd_img_marble_star;
    return ART[slot < s_save.picked ? s_save.species[slot] : n % BD_MONSTERS]->marble;
}

// Rows of 7 and 8 lie in each other's gaps; within a row the places fill up in a mixed order.
static void marble_pos(int n, int *x, int *y) {
    const int r = n % 15, wide = r >= 7, place = wide ? (r - 7) * 3 % 8 : r * 3 % 7;
    *x = (wide ? 16 : 21) + place * 11;
    *y = 106 - (n / 15 * 2 + wide) * 19 / 2;
}

static void jar_words(void) {
    char buf[96];
    const int total = bd_total(&s_save), left = (BD_JAR - total % BD_JAR) % BD_JAR, jars = total / BD_JAR;
    snprintf(buf, sizeof(buf), bd_tr(total == 1 ? "%d marble" : "%d marbles"), total);
    title(buf, 122, BOLD, CORAL);
    if (total && left == 0) snprintf(buf, sizeof(buf), bd_tr(jars == 1 ? "The jar is full!" : "Jar %d is full!"), jars);
    else if (jars) snprintf(buf, sizeof(buf), bd_tr("%d more to fill jar %d"), left, jars + 1);
    else snprintf(buf, sizeof(buf), bd_tr("%d more to fill the jar"), left);
    title(buf, 134, SMALL, INK);
}

// The other view of the calendar: every tick is a marble. A full jar stays on show until
// the next marble starts a new one.
static void show_jar(bool drop) {
    const int total = bd_total(&s_save), first = total ? (total - 1) / BD_JAR * BD_JAR : 0;
    s_jar_drop = drop;
    s_landed = 0;
    screen_begin(BD_SCR_JAR, 0xBFE8DD);
    title(drop ? "A marble for today!" : "My marble jar", 7, BOLD, INK);
    frame(box(s_scr, 12, 36, 96, 84, 0xE6F6FA, 5), 2, INK);
    box(s_scr, 17, 50, 3, 40, 0xFFFFFF, 1);
    for (int n = first; n < total; n++) {
        int x, y;
        marble_pos(n - first, &x, &y);
        const bool falls = drop && n == total - 1;
        lv_obj_t *o = image(s_scr, marble(n), x, falls ? -11 : y);
        if (falls) w.falling = o;
    }
    frame(box(s_scr, 20, 28, 80, 10, 0xE6F6FA, 2), 2, INK);
    if (drop) return;
    jar_words();
    key_hint(147, "Garden", "Arcade", NULL, INK);
}

static void jar_tick(void) {
    if (!s_jar_drop || !w.falling) return;
    const int total = bd_total(&s_save);
    const bool full = total % BD_JAR == 0;
    int x, y;
    marble_pos((total - 1) % BD_JAR, &x, &y);
    if (!s_landed) {
        const int t = (int)s_tick - 4, fall = t < 0 ? -11 : -11 + t * t * 3 / 4;
        if (fall < y) {
            lv_obj_set_y(w.falling, fall);
            return;
        }
        s_landed = s_tick;
        jar_words();
        if (full) confetti_add();
        sfx(full ? BD_SFX_FANFARE : BD_SFX_BOUNCE);
    }
    static const int8_t BOUNCE[] = { 0, -3, -4, -3, 0, -1, 0 };
    const uint32_t t = s_tick - s_landed;
    lv_obj_set_y(w.falling, y + (t < sizeof(BOUNCE) ? BOUNCE[t] : 0));
    if (t >= (full ? 70 : 30)) advance();
}

// ---------------------------------------------------------------------------------- garden

// Between the calendar and the jar: four months at a glance. Every row is a month, every pot a week, and
// every tick helps its plant to grow. The page is only looked at, so UP and DOWN go on to the next page,
// until OK starts choosing a week: then s_pick is the week and s_garden_top the month of the first row.
static bool s_choosing;
static int  s_garden_top;

static int month_index(int32_t day) {
    const bd_date_t d = bd_date_from_day(day), first = bd_date_from_day(BD_FIRST_DAY);
    return (d.year - first.year) * 12 + d.month - 1;
}

static int week_month(int week) { return month_index(bd_week_monday(week) + 3); }

static const lv_image_dsc_t *plant(int stage, int month) {
    static const lv_image_dsc_t *const LEAVES[] = { &bd_img_plant_0, &bd_img_plant_1, &bd_img_plant_2 };
    static const lv_image_dsc_t *const BLOOMS[3][4] = {       // winter, spring, summer, autumn
        { &bd_img_plant_30, &bd_img_plant_31, &bd_img_plant_32, &bd_img_plant_33 },
        { &bd_img_plant_40, &bd_img_plant_41, &bd_img_plant_42, &bd_img_plant_43 },
        { &bd_img_plant_50, &bd_img_plant_51, &bd_img_plant_52, &bd_img_plant_53 },
    };
    return stage < 3 ? LEAVES[stage] : stage > 5 ? &bd_img_plant_6 : BLOOMS[stage - 3][month % 12 / 3];
}

static void garden_row(int y, int index) {
    char buf[16];
    const int year = bd_date_from_day(BD_FIRST_DAY).year + index / 12, month = index % 12 + 1;
    const int now = bd_week_of(today());
    lv_obj_t *band = box(s_scr, 2, y, 116, 23, 0xB4DDA9, 2);
    if (bd_lang() == BD_LANG_EN) {
        snprintf(buf, sizeof(buf), "%.3s", BD_MONTHS[month - 1]);
        lv_obj_align(text(band, buf, SMALL, INK), LV_ALIGN_LEFT_MID, 2, 0);
    } else {
        snprintf(buf, sizeof(buf), "%d", month);
        lv_obj_set_pos(text(band, buf, SMALL, INK), month < 10 ? 6 : 3, 0);
        lv_obj_set_pos(text(band, "月", SMALL, INK), 3, 11);
    }
    int week = bd_week_of(bd_day_from_date(year, month, 1));
    if (week_month(week) < index) week++;
    for (int x = 21; week_month(week) == index; week++, x += 19) {
        const bool on = s_choosing && week == s_pick;
        if (on || week == now) {
            lv_obj_t *cell = box(band, x, 0, 19, 23, CARD, 2);
            if (on) frame(cell, 1, CORAL);
        }
        lv_obj_t *pot = image(band, plant(bd_week_stage(bd_week_total(&s_save, week)), month), x - 1, 0);
        if (week > now && !bd_week_total(&s_save, week)) lv_obj_set_style_opa(pot, LV_OPA_40, 0);
    }
}

static void show_garden(int week, bool choosing) {
    char buf[64];
    const int end = bd_week_of(calendar_end());
    s_choosing = choosing;
    s_pick = week < 0 ? 0 : week > end ? end : week;
    const int month = week_month(s_pick), ticks = bd_week_total(&s_save, s_pick);
    if (!choosing || month > s_garden_top + 3) s_garden_top = month - 3;
    if (month < s_garden_top) s_garden_top = month;
    if (s_garden_top < 0) s_garden_top = 0;
    screen_begin(BD_SCR_GARDEN, 0xCDEBC4);
    snprintf(buf, sizeof(buf), bd_tr("My garden %d"), bd_date_from_day(BD_FIRST_DAY).year + month / 12);
    title(buf, AT(4, 2), BOLD, INK);
    for (int i = 0; i < 4; i++) garden_row(AT(15, 14) + i * 24, s_garden_top + i);
    snprintf(buf, sizeof(buf), bd_tr(choosing ? "%d of 7 days" : "This week: %d of 7"), ticks);
    title(buf, AT(113, 111), BOLD, CORAL);
    if (!choosing) {
        title("Each tick helps it grow!", AT(124, 122), SMALL, INK);
        lv_obj_align(text(s_scr, "OK: choose a week", SMALL, INK), LV_ALIGN_TOP_MID, 0, AT(136, 134));
        key_hint(147, "Calendar", "Jar", NULL, CORAL);
        return;
    }
    const bd_date_t a = bd_date_from_day(bd_week_monday(s_pick)), b = bd_date_from_day(bd_week_monday(s_pick) + 6);
    if (bd_lang() != BD_LANG_EN) {
        if (a.month == b.month) snprintf(buf, sizeof(buf), "%d月%d日 - %d日", a.month, a.day, b.day);
        else snprintf(buf, sizeof(buf), "%d月%d日 - %d月%d日", a.month, a.day, b.month, b.day);
    } else if (a.month == b.month) snprintf(buf, sizeof(buf), "%d - %d %.3s", a.day, b.day, BD_MONTHS[b.month - 1]);
    else snprintf(buf, sizeof(buf), "%d %.3s - %d %.3s", a.day, BD_MONTHS[a.month - 1], b.day, BD_MONTHS[b.month - 1]);
    title(buf, AT(124, 122), SMALL, INK);
    key_hint(AT(136, 134), NULL, NULL, "week  OK: see days", INK);
    title("Hold OK: done", AT(147, 147), SMALL, MUTED);
}

static void garden_move(int weeks) {
    const int end = bd_week_of(calendar_end());
    int to = s_pick + weeks;
    to = to < 0 ? 0 : to > end ? end : to;
    if (to == s_pick) return;
    sfx(BD_SFX_TICK);
    show_garden(to, true);
}

// OK first starts choosing, then opens the days of the week: this one on today, an earlier one on its Sunday.
static void garden_ok(void) {
    sfx(BD_SFX_TICK);
    if (!s_choosing) {
        show_garden(s_pick, true);
        return;
    }
    const int32_t sunday = bd_week_monday(s_pick) + 6, end = calendar_end();
    show_calendar(s_pick == bd_week_of(today()) ? today() : sunday < end ? sunday : end);
}

// ---------------------------------------------------------------------------------- arcade
//
// A ticked day brings coins, a coin plays one round. The rules and the games are in bd_games.c;
// this part shows them. A round that was left waits in memory until the device sleeps.

static void arcade_store(void) { bd_plat_arcade_save(&s_arcade); }

// Called for every tick that is added. The coins are stored before anybody cheers.
static void coins_earn(int32_t day) {
    const int got = bd_arcade_pay(&s_arcade, day);
    s_new_coins += got;
    if (got) arcade_store();
}

static lv_obj_t *coin(lv_obj_t *parent, int size) {
    lv_obj_t *o = frame(box(parent, 0, 0, size, size, GOLD, size / 3), 1, 0xB97A00);
    lv_obj_center(box(o, 0, 0, size / 8 + 1, size / 2, 0xFFF3C4, 0));
    return o;
}

static void show_coins(void) {
    char buf[48];
    screen_begin(BD_SCR_COINS, NIGHT);
    confetti_add();
    snprintf(buf, sizeof(buf), bd_tr(s_new_coins == 1 ? "%d coin for you!" : "%d coins for you!"), s_new_coins);
    pal_add(112, look_of(current()));                         // first: a tall hat stays behind the coins
    pal_dress();
    pal_happy(80);
    title(buf, 8, BOLD, GOLD);
    lv_obj_t *r = row(s_scr, 5);
    for (int i = 0; i < s_new_coins && i < BD_COINS_PER_DAY; i++) coin(r, 18);
    lv_obj_align(r, LV_ALIGN_TOP_MID, 0, 23);
    title("One coin, one game.", 117, SMALL, 0xFFF0CC);
    ok_pill(129, "To the arcade!", GOLD, INK);
    key_hint(148, NULL, "Not now", NULL, 0xFFF0CC);
    lv_obj_set_style_image_recolor(lv_obj_get_child(w.hint, 0), lv_color_hex(0xFFF0CC), 0);
    lv_obj_set_style_image_recolor_opa(lv_obj_get_child(w.hint, 0), LV_OPA_COVER, 0);
    s_new_coins = 0;
    sfx(BD_SFX_YUM);
}

// Home, unless there are coins to hand over first.
static void homeward(void) {
    if (s_new_coins) show_coins();
    else show_home();
}

// One thing of a game as a widget, placed by its centre. Games count in pixels, two for every dot.
static const lv_image_dsc_t *it_image(const bd_it_t *o) {
    const look_t me = look_of(current());
    switch (o->kind) {
    case BD_IT_PAL:    return ART[me.species]->mini[me.form];
    case BD_IT_SNACK:  return ART[me.species]->snack;
    case BD_IT_STAR:   return &bd_img_star;
    case BD_IT_NOTE:   return &bd_img_note;
    case BD_IT_UP:     return &bd_img_up;
    case BD_IT_DOWN:   return &bd_img_down;
    case BD_IT_MARBLE: return ART[o->n % BD_MONSTERS]->marble;
    default:           return NULL;
    }
}

static lv_obj_t *it_new(lv_obj_t *parent, const bd_it_t *o) {
    if (o->kind == BD_IT_BOX || o->kind == BD_IT_FLAT) {
        lv_obj_t *b = box(parent, 0, 0, o->w / 2, o->h / 2, o->color, (o->radius + 3) / 4);
        return o->kind == BD_IT_BOX ? frame(b, 1, INK) : b;
    }
    // The big letters belong to English words, so they never take the wider font.
    if (o->kind >= BD_IT_SMALL) return text(parent, o->str, o->kind == BD_IT_BIG ? &bd_font_big : o->kind == BD_IT_TEXT ? BOLD : SMALL, o->color);
    return image(parent, it_image(o), 0, 0);
}

static void it_place(lv_obj_t *obj, const bd_it_t *o) {
    const lv_image_dsc_t *img = it_image(o);
    int width = o->w < 2 ? 1 : o->w / 2, height = o->h < 2 ? 1 : o->h / 2;
    if (img) {
        width = (int)img->header.w;
        height = (int)img->header.h;
    } else if (o->kind >= BD_IT_SMALL) {
        lv_point_t size;
        lv_text_get_size(&size, lv_label_get_text(obj), lv_obj_get_style_text_font(obj, LV_PART_MAIN), 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
        width = size.x;
        height = size.y;
    } else {
        lv_obj_set_size(obj, width, height);
    }
    lv_obj_set_pos(obj, o->x / 2 - width / 2, o->y / 2 - height / 2);
}

// Brings the widgets in line with the list. Only what changed is touched, so the panel redraws
// little; a thing of another kind in the same place of the list gets a new widget.
static void field_draw(const bd_round_t *r) {
    for (int i = 0; i < BD_ITS; i++) {
        static const bd_it_t NOTHING;
        const bd_it_t *o = i < r->count ? &r->it[i] : &NOTHING;
        bd_it_t *was = &s_shown[i];
        if (w.it[i] && !memcmp(o, was, sizeof(*o))) continue;
        if (!o->kind) {
            if (w.it[i]) lv_obj_delete(w.it[i]);
            w.it[i] = NULL;
            continue;
        }
        if (w.it[i] && o->kind != was->kind) {
            lv_obj_delete(w.it[i]);
            w.it[i] = NULL;
        }
        if (!w.it[i]) {
            int behind = 0;                                   // the list is also the order in depth
            for (int k = 0; k < i; k++) behind += w.it[k] != NULL;
            w.it[i] = it_new(w.field, o);
            lv_obj_move_to_index(w.it[i], behind);
        } else if (o->kind == BD_IT_BOX || o->kind == BD_IT_FLAT) {
            if (o->color != was->color) lv_obj_set_style_outline_color(w.it[i], lv_color_hex(o->color), 0);
            if (o->radius != was->radius) lv_obj_set_style_line_width(w.it[i], (o->radius + 3) / 4, 0);
        } else if (o->kind >= BD_IT_SMALL) {
            if (strcmp(o->str, was->str)) lv_label_set_text(w.it[i], bd_tr(o->str));
            if (o->color != was->color) lv_obj_set_style_text_color(w.it[i], lv_color_hex(o->color), 0);
        } else {
            lv_image_set_src(w.it[i], it_image(o));
        }
        it_place(w.it[i], o);
        *was = *o;
    }
}

#define ARCADE_PAGE 6

static void show_arcade(void) {
    static bd_round_t icon;                                   // too large for the stack
    char buf[48];
    const int first = s_game / ARCADE_PAGE * ARCADE_PAGE;
    screen_begin(BD_SCR_ARCADE, NIGHT);
    title("Arcade", 5, BOLD, GOLD);
    lv_obj_t *purse = row(s_scr, 3);
    coin(purse, 9);
    snprintf(buf, sizeof(buf), bd_tr(s_arcade.coins == 1 ? "%d coin" : "%d coins"), s_arcade.coins);
    text(purse, buf, SMALL, 0xFFFFFF);
    lv_obj_align(purse, LV_ALIGN_TOP_MID, 0, AT(16, 14));
    for (int i = 0; i < ARCADE_PAGE && first + i < BD_GAME_COUNT; i++) {
        const int g = first + i, x = 6 + i % 2 * 56, y = AT(29, 27) + i / 2 * AT(32, 31);
        if (g == s_game) box(s_scr, x - 2, y - 2, 56, 33, GOLD, 2);
        lv_obj_t *cell = box(s_scr, x, y, 52, 29, BD_GAMES[g].sky, 2);
        bd_round_icon(&icon, g);
        for (int k = 0; k < icon.count; k++) it_place(it_new(cell, &icon.it[k]), &icon.it[k]);
    }
    title(BD_GAMES[s_game].name, AT(126, 121), BOLD, 0xFFFFFF);
    const bool broke = !s_arcade.coins && !s_round[s_game].live;
    title(s_round[s_game].live ? "OK: go on playing" : !broke ? "OK: play for 1 coin"
          : bd_is_read(&s_save, today()) ? "More coins tomorrow!" : "Tick today for coins!",
          AT(137, 134), SMALL, broke ? GOLD : 0xFFF0CC);
    title("Hold OK: home", AT(148, 147), SMALL, 0xA9B7DC);
}

static void game_leave(void) {
    s_stage = ST_READY;
    show_arcade();
}

// Before a round: what to do. OK pays the coin.
static void game_ready(void) {
    const bd_game_t *g = &BD_GAMES[s_game];
    s_stage = ST_READY;
    screen_begin(BD_SCR_GAME, g->sky);
    pal_add(88, look_of(current()));
    pal_dress();
    title(g->name, 9, BOLD, CORAL);
    frame(box(s_scr, 4, 92, 112, 31, CARD, 2), 1, INK);
    title(g->how[0], AT(97, 97), SMALL, INK);
    title(g->how[1], AT(109, 110), SMALL, INK);
    ok_pill(129, "Play: 1 coin", GOLD, INK);
    title("Hold OK: other games", 148, SMALL, INK);
}

static void clock_bar(void) {
    const int left = s_round[s_game].left, wide = 68 * left / BD_ROUND_TICKS;
    lv_obj_set_width(w.a, wide < 2 ? 2 : wide);
    lv_obj_set_style_outline_color(w.a, lv_color_hex(left < 200 ? 0xE8483F : GREEN), 0);   // ten seconds
}

static void score_text(void) {
    char buf[12];
    snprintf(buf, sizeof(buf), "%d", s_round[s_game].score);
    lv_label_set_text(w.b, buf);
    s_score = s_round[s_game].score;
}

static void game_play(void) {
    const bd_game_t *g = &BD_GAMES[s_game];
    s_stage = ST_PLAY;
    screen_begin(BD_SCR_GAME, g->sky);
    memset(s_shown, 0, sizeof(s_shown));
    w.field = lv_obj_create(s_scr);
    lv_obj_remove_style_all(w.field);
    lv_obj_set_size(w.field, BD_W, BD_H);
    lv_obj_remove_flag(w.field, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *bar = frame(box(s_scr, 24, 5, 72, 7, CARD, 1), 1, INK);
    w.a = box(bar, 2, 2, 68, 3, GREEN, 0);
    w.b = title("0", 15, &bd_font_bold, INK);
    lv_obj_t *foot = row(s_scr, 3);
    if (g->arrows) image(foot, &bd_img_up, 0, 0);
    if (g->arrows) image(foot, &bd_img_down, 0, 0);
    lv_obj_t *keys = g->keys ? text(foot, g->keys, SMALL, INK) : NULL;
    if (keys) lv_obj_set_style_pad_right(keys, 6, 0);
    text(foot, "Hold OK: stop", SMALL, INK);
    lv_obj_update_layout(foot);
    if (keys && lv_obj_get_width(foot) > 106) lv_obj_delete(keys);     // it was explained before the game
    lv_obj_align(foot, LV_ALIGN_TOP_MID, 0, AT(148, 147));
    clock_bar();
    score_text();
    field_draw(&s_round[s_game]);
}

static void game_start(void) {
    bd_round_t *r = &s_round[s_game];
    if (!r->live) {
        if (!s_arcade.coins) return;
        s_arcade.coins--;
        arcade_store();
        bd_round_start(r, s_game, lv_tick_get() * 2654435761u ^ (uint32_t)now_or_guess());
    }
    sfx(BD_SFX_CHIRP);
    game_play();
}

static void game_over(void) {
    const int score = s_round[s_game].score, best = s_arcade.best[s_game];
    char buf[48];
    s_stage = ST_OVER;
    if (score > best) {
        s_arcade.best[s_game] = (uint16_t)score;
        arcade_store();
    }
    screen_begin(BD_SCR_GAME, BD_GAMES[s_game].sky);
    if (score > best) confetti_add();
    pal_add(114, look_of(current()));                         // first: a tall hat stays behind the words
    pal_dress();
    pal_happy(60);
    title("Time's up!", 6, BOLD, INK);
    snprintf(buf, sizeof(buf), "%d", score);
    title(buf, 17, &bd_font_huge, CORAL);
    if (score > best) snprintf(buf, sizeof(buf), "%s", bd_tr("Your best ever!"));
    else snprintf(buf, sizeof(buf), bd_tr("Your best: %d"), best);
    title(buf, AT(41, 43), SMALL, INK);
    if (s_arcade.coins) {
        snprintf(buf, sizeof(buf), bd_tr(s_arcade.coins == 1 ? "%d coin left" : "%d coins left"), s_arcade.coins);
        title(buf, 118, SMALL, INK);
        ok_pill(129, "Again: 1 coin", GOLD, INK);
        key_hint(148, NULL, "Other games", NULL, INK);
    } else {
        title("That was the last coin.", 118, SMALL, INK);
        ok_pill(129, "Back home", GOLD, INK);
        title(bd_is_read(&s_save, today()) ? "More coins tomorrow!" : "Tick today for coins!", 148, SMALL, INK);
    }
    sfx(score > best ? BD_SFX_FANFARE : BD_SFX_YUM);
}

static void game_tick(void) {
    if (s_stage != ST_PLAY) return;
    bd_round_t *r = &s_round[s_game];
    bd_round_tick(r);
    if (r->cue) sfx(r->cue);
    r->cue = BD_SFX_NONE;
    if (!r->live) {
        game_over();
        return;
    }
    field_draw(r);
    if (s_tick % 10 == 0) clock_bar();
    if (r->score != s_score) score_text();
}

static void game_key(bd_key_t key, bd_key_ev_t event) {
    const bool ok = key == BD_KEY_OK && event == BD_EV_CLICK, back = key == BD_KEY_OK && event == BD_EV_LONG;
    if (s_stage == ST_PLAY) {
        if (event == BD_EV_PRESS) bd_round_key(&s_round[s_game], key);
        else if (back) game_leave();                          // the round waits
    } else if (s_stage == ST_READY) {
        if (ok) game_start();
        else if (back) game_leave();
    } else if (s_tick > 14) {                                 // a last eager press does not count
        if (ok && s_arcade.coins) game_start();
        else if (ok || back) show_home();
        else if (key == BD_KEY_DOWN && event == BD_EV_PRESS && s_arcade.coins) game_leave();
    }
}

// UP before the first game leads back to the jar, as in the calendar.
static void arcade_key(bd_key_t key, bd_key_ev_t event) {
    if (key == BD_KEY_OK) {
        if (event == BD_EV_LONG) show_home();
        else if (event != BD_EV_CLICK) return;
        else if (s_round[s_game].live) game_start();
        else if (s_arcade.coins) game_ready();
        else sfx(BD_SFX_POKE);
        return;
    }
    if (event != BD_EV_PRESS) return;
    const int to = s_game + (key == BD_KEY_DOWN ? 1 : -1);
    if (to >= BD_GAME_COUNT) return;
    sfx(BD_SFX_TICK);
    if (to < 0) {
        show_jar(false);
        return;
    }
    s_game = to;
    show_arcade();
}

static void show_reward(void) {
    const int total = bd_total(&s_save), streak = bd_streak(&s_save, today());
    const bd_pal_t pal = current();
    char buf[48];
    screen_begin(BD_SCR_REWARD, 0xFFE08A);
    confetti_add();                                           // first, so it falls behind the text
    const char *head = total % 2 ? PICK(HABIT->yum, total / 2) : PICK(YUM, total / 2);
    if (pal.form == BD_EGG && pal.day == 1) head = "Crack! It felt that!";
    else if (pal.form == BD_EGG && pal.day == 2) head = "Two eyes! Who is it?";
    else if (streak > 0 && streak % 7 == 0) {
        snprintf(buf, sizeof(buf), bd_tr("%d days in a row!"), streak);
        head = buf;
    }
    title(head, 6, BOLD, INK);
    pal_add(AT(84, 78), look_of(pal));
    pal_dress();
    pal_happy(60);

    lv_obj_t *card = frame(box(s_scr, 5, AT(87, 81), 110, AT(51, 58), CARD, 2), 1, INK);
    if (s_save.name[pal.slot] == BD_NAME_UNSET) snprintf(buf, sizeof(buf), "%s", bd_tr("Talk about it:"));
    else snprintf(buf, sizeof(buf), "%s", named("%s asks:", pal.slot, "", BOLD, 98));
    lv_obj_set_pos(text(card, buf, BOLD, CORAL), 6, AT(4, 3));
    lv_obj_t *q = text(card, wrap(PICK(HABIT->question, total - 1), 100), SMALL, INK);
    lv_obj_set_width(q, 100);
    lv_obj_set_pos(q, 6, 16);
    ok_pill(141, "I told someone!", 0xFFFFFF, INK);
    sfx(BD_SFX_YUM);
}

// ------------------------------------------------------------------------- name, collection

// A name typed on the website for this kind of monster stands after the app's own names.
static const char *typed_name(void) { return bd_own_text(s_own, s_save.species[s_name_slot]); }

static void name_refresh(void) {
    const char *name = s_pick == BD_NAME_OWN ? typed_name() : bd_tr(BD_NAMES[s_pick]);
    const lv_font_t *font = font_for(name, BIG);
    lv_point_t size;
    lv_text_get_size(&size, name, font, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    lv_label_set_text(w.c, name);
    lv_obj_set_style_text_font(w.c, size.x > 76 ? BOLD : font, 0);     // the box is 80 wide
}

static bool name_taken(int name) {
    for (int i = 0; i < BD_MONSTERS; i++) if (s_save.name[i] == name) return true;
    return false;
}

static void show_name(int slot, bool from_settings) {
    s_name_slot = slot;
    s_name_from_settings = from_settings;
    s_pick = s_save.name[slot];
    if (s_pick == BD_NAME_OWN && !typed_name()) s_pick = slot;
    if (s_pick == BD_NAME_UNSET && typed_name()) s_pick = BD_NAME_OWN;
    if (s_pick == BD_NAME_UNSET) {
        for (s_pick = 0; name_taken(s_pick); ) s_pick++;      // twice as many names as monsters
    }
    bd_pal_t pal = { .slot = slot, .form = BD_BABY };
    if (from_settings) pal = current();
    screen_begin(BD_SCR_NAME, 0xBFE8DD);
    title("What is my name?", 7, BOLD, INK);
    pal_add(84, look_of(pal));
    frame(box(s_scr, 20, 90, 80, 23, CARD, 2), 1, INK);
    w.c = title("", AT(94, 97), BIG, CORAL);
    name_refresh();
    key_hint(120, NULL, NULL, "more names", INK);
    ok_pill(136, "That's me!", GOLD, INK);
}

// Choosing an egg: its riddle hints at the animal inside, so there is something to read and guess.
static void egg_refresh(void) {
    screen_begin(BD_SCR_EGG, 0xFFE9C9);
    title(s_save.picked == 0 ? "Pick your first egg!" : "Pick a new egg!", 7, BOLD, INK);
    pal_add(AT(74, 73), (look_t){ .species = s_pick, .form = BD_EGG, .day = 0 });
    lv_obj_t *card = frame(box(s_scr, 7, AT(81, 78), 106, AT(37, 43), CARD, 2), 1, INK);
    lv_obj_t *clue = text(card, wrap(BD_CLUES[s_pick], 98), SMALL, INK);
    lv_obj_set_width(clue, AT(96, 100));
    lv_obj_set_style_text_align(clue, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(clue, LV_ALIGN_CENTER, 0, 1);
    if (s_save.picked < BD_MONSTERS - 1) key_hint(123, NULL, NULL, "more eggs", INK);
    ok_pill(136, "This one!", GOLD, INK);
}

static void show_egg(void) {
    for (s_pick = 0; !bd_species_free(&s_save, s_pick); ) s_pick++;
    egg_refresh();
}

static void egg_step(int dir) {
    do s_pick = (s_pick + dir + BD_MONSTERS) % BD_MONSTERS;
    while (!bd_species_free(&s_save, s_pick));                // the shown one is always free
    sfx(BD_SFX_TICK);
    egg_refresh();
}

// The n-th monster of the collection as it is now.
static bd_pal_t slot_pal(int slot) {
    bd_pal_t pal = bd_pal(&s_save, bd_total(&s_save));
    if (slot < pal.slot) pal = (bd_pal_t){ .form = BD_SUPER, .day = BD_CYCLE };
    else if (slot > pal.slot) pal = (bd_pal_t){ .form = BD_EGG };           // ticks were taken away
    pal.slot = slot;
    return pal;
}

static void silhouette(lv_obj_t *o, uint32_t color) {
    lv_obj_set_style_image_recolor(o, lv_color_hex(color), 0);
    lv_obj_set_style_image_recolor_opa(o, LV_OPA_COVER, 0);
}

// One monster large, and its four growth steps below; the ones to come are only shadows.
static void show_album(void) {
    const int total = bd_total(&s_save), slot = s_pick;
    const bool open = slot < s_save.picked;
    char buf[48];
    screen_begin(BD_SCR_ALBUM, open ? 0xBFE8DD : 0xC9D6DF);
    if (open) {
        const bd_pal_t pal = slot_pal(slot);
        title(pal.form == BD_EGG ? "Mystery egg" : pal_name(slot), 5, BIG, INK);
        pal_add(AT(80, 77), look_of(pal));
        title(pal.form == BD_EGG ? "Who is in there?" : BD_SPECIES[s_save.species[slot]], AT(84, 80),
              BOLD, INK);
        if (pal.form == BD_SUPER) snprintf(buf, sizeof(buf), bd_tr("Super after %d days!"), BD_CYCLE);
        else snprintf(buf, sizeof(buf), bd_tr("Day %d of %d"), pal.day, BD_CYCLE);
        title(buf, AT(95, 93), SMALL, 0x1C7466);
        for (int form = 0; form < 4; form++) {
            lv_obj_t *cell = box(s_scr, 5 + form * 28, 106, 26, 26, form <= (int)pal.form ? CARD : 0xA9D6CB, 2);
            frame(cell, form == (int)pal.form ? 2 : 1, form == (int)pal.form ? INK : MUTED);
            lv_obj_t *mini = image(cell, ART[s_save.species[slot]]->mini[form], 0, 0);
            lv_obj_center(mini);
            if (form > (int)pal.form) silhouette(mini, 0x7FB5A8);
        }
    } else {
        title("???", 5, BIG, INK);
        pal_add(84, (look_t){ .species = slot, .form = BD_EGG, .day = 0 });
        silhouette(w.pal, 0x7D92A2);
        image(s_scr, &bd_img_lock, 53, 58);
        const int left = slot * BD_CYCLE - total;
        if (left > 0) snprintf(buf, sizeof(buf), bd_tr(left == 1 ? "%d more day" : "%d more days"), left);
        else snprintf(buf, sizeof(buf), "%s", bd_tr("Come back tomorrow"));
        title(buf, 98, BOLD, INK);
        title("to pick this egg!", 110, BOLD, INK);
    }
    key_hint(AT(136, 133), NULL, NULL, "more monsters", INK);
    title("OK: back", 147, SMALL, INK);
}

// The collection: four pages of eight. One cursor walks through all of them, so the three keys
// do here what they do in the calendar.
enum { BOOK_CELLS = BD_MONSTERS + BD_ITEMS };

static void show_book(void) {
    static const char *const PAGES[] = { "My monsters", "Hats", "Funny faces", "Scarves and ties" };
    const int page = s_pick / 8, slot = page - 1, item = s_pick - BD_MONSTERS;
    int found = 0;
    char buf[48];
    screen_begin(BD_SCR_BOOK, 0xBFE8DD);
    title(PAGES[page], AT(5, 4), BOLD, INK);
    for (int i = 0; i < 8; i++) {
        const int n = page * 8 + i;
        const bool picked = page == 0 && i < s_save.picked, on = n == s_pick;
        const bd_form_t form = picked ? slot_pal(i).form : BD_EGG;
        const bool have = page ? bd_has_item(&s_save, n - BD_MONSTERS) : form != BD_EGG;
        found += have;
        lv_obj_t *cell = box(s_scr, 4 + i % 4 * 28, 27 + i / 4 * 31, 28, 30,
                             have || picked ? CARD : 0xA9D6CB, 2);
        frame(cell, on ? 2 : 1, on ? CORAL : 0xBFE8DD);
        lv_obj_t *o = image(cell, page ? bd_wear_art[n - BD_MONSTERS].img
                                       : ART[picked ? s_save.species[i] : i]->mini[form], 0, 0);
        lv_obj_center(o);
        if (!have && !picked) silhouette(o, 0x7FB5A8);
        if (page && bd_worn(&s_save, slot) == n - BD_MONSTERS) image(cell, &bd_img_check, 18, 1);
    }
    snprintf(buf, sizeof(buf), bd_tr("%d of 8 found"), found);
    title(buf, 15, SMALL, CORAL);

    const char *name = "???", *help = "Keep going to find it";
    if (page == 0 && s_pick < s_save.picked) {
        const bool egg = slot_pal(s_pick).form == BD_EGG;
        if (egg) snprintf(buf, sizeof(buf), "%s", bd_tr("Mystery egg"));
        else snprintf(buf, sizeof(buf), "%s", named("%s, %s", s_pick, bd_tr(BD_SPECIES[s_save.species[s_pick]]), BOLD, TITLE_W));
        name = buf;
        help = "OK: look closer";
    } else if (page == 0) {
        help = "OK: when will it come?";
    } else if (bd_has_item(&s_save, item)) {
        name = BD_THINGS[item];
        help = bd_worn(&s_save, slot) == item ? "OK: take it off" : "OK: put it on";
    }
    title(name, 92, BOLD, INK);
    title(help, 104, SMALL, 0x1C7466);
    for (int i = 0; i < BOOK_CELLS / 8; i++) box(s_scr, 43 + i * 9, 118, 6, 6, i == page ? CORAL : CARD, 1);
    key_hint(129, NULL, NULL, "next  Hold: page", INK);
    title("Hold OK: back", 142, SMALL, INK);
}

static void book_ok(void) {
    const int item = s_pick - BD_MONSTERS;
    if (item < 0) {
        sfx(BD_SFX_TICK);
        show_album();
    } else if (bd_worn(&s_save, item / BD_KINDS) == item) {
        bd_undress(&s_save, item / BD_KINDS);
        store();
        sfx(BD_SFX_TICK);
        show_book();
    } else if (bd_has_item(&s_save, item)) {
        bd_wear(&s_save, item);
        store();
        show_thing(item, false);
    }
}

// ------------------------------------------------------------------------------------- date

// First screen after switching on, and after catch-up ticks. The power may have gone during
// a celebration, so finish an uncelebrated growth step or a missing name before going home.
static void resume(void) {
    if (!s_save.lang && !s_save.picked) {                     // brand new; older records stay English
        lang_pick(BD_LANG_EN);
        return;
    }
    s_quiet_growth = true;
    advance();
}

static void clock_refresh(void) {
    const int32_t day = bd_day_of(s_clock);
    const int hour = bd_hour_of(s_clock);
    const bd_date_t d = bd_date_from_day(day);
    screen_begin(BD_SCR_CLOCK, 0xBFE8DD);
    title(s_clock_hour ? "What time is it?" : "What day is it?", 6, BOLD, INK);

    lv_obj_t *card = box(s_scr, 17, 20, 86, 68, CARD, 2);
    frame(card, s_clock_hour ? 1 : 2, s_clock_hour ? FAINT : INK);
    char buf[32];
    month_name(buf, sizeof(buf), d);
    lv_obj_align(text(card, buf, SMALL, CORAL), LV_ALIGN_TOP_MID, 0, AT(7, 4));
    snprintf(buf, sizeof(buf), "%d", d.day);
    lv_obj_align(text(card, buf, &bd_font_huge, INK), LV_ALIGN_TOP_MID, 0, 22);
    lv_obj_align(text(card, BD_WEEKDAYS[bd_weekday(day)], BOLD, INK), LV_ALIGN_BOTTOM_MID, 0, AT(-4, -3));

    lv_obj_t *time = box(s_scr, 17, 93, 86, 23, CARD, 2);
    frame(time, s_clock_hour ? 2 : 1, s_clock_hour ? INK : FAINT);
    lv_obj_t *r = row(time, 6);
    image(r, hour >= 6 && hour < 18 ? &bd_img_sun : &bd_img_moon, 0, 0);
    snprintf(buf, sizeof(buf), bd_tr(hour < 12 ? "%d am" : "%d pm"), hour % 12 ? hour % 12 : 12);
    text(r, buf, BOLD, INK);
    lv_obj_center(r);

    const int mid = s_clock_hour ? 104 : 54;
    image(s_scr, &bd_img_up, 107, mid - 7);
    image(s_scr, &bd_img_down, 107, mid + 3);
    ok_pill(122, s_clock_hour ? "Yes, set it!" : "Yes, today!", GOLD, INK);
    title(s_clock_hour ? "Hold: 6 hours" : "Hold: a month", 142, SMALL, INK);
}

static void show_clock(void) {
    s_clock_hour = false;
    s_clock = now_or_guess();
    clock_refresh();
}

static void clock_step(int dir, bool jump) {
    int64_t next;
    if (s_clock_hour) {
        const int hour = (bd_hour_of(s_clock) + dir * (jump ? 6 : 1) + 24) % 24;
        next = (int64_t)bd_day_of(s_clock) * 86400 + hour * 3600 + s_clock % 3600;
    } else {
        const int32_t day = bd_day_of(s_clock);
        const int32_t moved = jump ? bd_add_months(day, dir) : day + dir;
        if (moved < BD_FIRST_DAY || moved > BD_LAST_DAY) return;
        next = s_clock + (int64_t)(moved - day) * 86400;
    }
    s_clock = next;
    sfx(BD_SFX_TICK);
    clock_refresh();
}

static void clock_ok(void) {
    if (!s_clock_hour) {
        s_clock_hour = true;
        clock_refresh();
        return;
    }
    bd_plat_set_now(s_clock, true);
    store();
    resume();
}

// --------------------------------------------------------------------------------- settings

enum { SET_BOOK = 0, SET_HABIT, SET_SOUND, SET_NAME, SET_BACKUP, SET_WIFI, SET_CLOCK, SET_LANG, SET_BACK, SET_COUNT };

static void show_settings(void) {
    screen_begin(BD_SCR_SETTINGS, PAPER);
    title("Menu", AT(5, 4), BOLD, INK);
    char name[48], habit[48];
    const int slot = current().slot;
    snprintf(habit, sizeof(habit), bd_tr("Habit: %s"), bd_tr(HABIT->name));
    if (s_save.name[slot] == BD_NAME_UNSET) snprintf(name, sizeof(name), bd_tr("Name: %s"), bd_tr("still an egg"));
    else if (font_for(pal_name(slot), SMALL) != SMALL) snprintf(name, sizeof(name), "Name");      // the English rows are too low for it
    else snprintf(name, sizeof(name), "%s", named("Name: %s", slot, "", SMALL, 98));
    const char *const rows[SET_COUNT] = {
        "Collection", habit, s_save.sound ? "Sound: on" : "Sound: off", name, "Backup",
        bd_plat_wifi_known() ? "Wi-Fi clock: on" : "Wi-Fi clock: set up", "Day and time",
        "Language: English", "Back",
    };
    // All rows fit in English; the taller ones of the other languages move along with the choice.
    const int fit = AT(SET_COUNT, 7), pitch = AT(13, 16), first = s_pick < fit - 1 ? 0 : s_pick == SET_COUNT - 1 ? s_pick - fit + 1 : s_pick - fit + 2;
    for (int i = first; i < first + fit; i++) {
        const bool on = i == s_pick;
        lv_obj_t *r = frame(box(s_scr, 8, AT(16, 18) + (i - first) * pitch, 104, pitch - 1, on ? GOLD : CARD, 2), 1, on ? INK : FAINT);
        lv_obj_align(text(r, rows[i], SMALL, INK), LV_ALIGN_TOP_MID, 0, AT(2, 1));
    }
    key_hint(AT(135, 131), NULL, NULL, "choose", MUTED);
    title("OK to open", AT(146, 145), SMALL, MUTED);
}

// Every language is written in itself. The first screen of a new device; later in the menu.
static void show_lang(void) {
    screen_begin(BD_SCR_LANG, 0xBFE8DD);
    title("Language", AT(9, 11), BOLD, INK);
    for (int i = 0; i < BD_LANGS; i++) {
        const bool on = i == s_pick;
        lv_obj_t *r = frame(box(s_scr, 14, 30 + i * 24, 92, 20, on ? GOLD : CARD, 2), on ? 2 : 1, on ? INK : MUTED);
        const char *line = bd_tr_to((bd_lang_t)i, "Language: English"), *name = strstr(line, i ? "：" : ": ");
        lv_obj_center(text(r, name + (i ? 3 : 2), i ? FONT[i] : &bd_font_bold, INK));
    }
    key_hint(AT(130, 129), NULL, NULL, "choose", INK);
    title("OK to choose", 145, SMALL, INK);
}

static void lang_pick(int lang) {
    s_pick = lang;
    bd_lang_set((bd_lang_t)lang);                             // the screen shows at once what it means
    show_lang();
}

// A grown-up chooses what a tick stands for. The ticks and monsters collected so far stay.
static void show_habit(void) {
    const bd_habit_t *h = &BD_HABIT[s_pick];
    char buf[32];
    screen_begin(BD_SCR_HABIT, 0xBFE8DD);
    title("What earns a tick?", 7, BOLD, INK);
    pal_add(71, look_of(current()));
    lv_obj_t *card = frame(box(s_scr, 7, 74, 106, 44, CARD, 2), 1, INK);
    lv_obj_t *name = text(card, h->name, BIG, CORAL);
    lv_obj_align(name, LV_ALIGN_TOP_MID, 0, AT(2, 3));
    lv_obj_t *goal = text(card, wrap(h->goal, 98), SMALL, INK);
    lv_obj_set_width(goal, AT(98, 100));
    lv_obj_set_style_text_align(goal, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(goal, LV_ALIGN_TOP_MID, 0, AT(21, 16));
    snprintf(buf, sizeof(buf), bd_tr("%d of %d"), s_pick + 1, BD_HABITS);
    key_hint(122, NULL, NULL, buf, INK);
    ok_pill(136, s_pick == s_save.habit ? "Keep this one" : "Take this one", GOLD, INK);
}

// The whole record as one QR code: a photo of this screen is the backup. White to the edges, so
// the code keeps its quiet zone. 106 dots leave 2 per module in the first year and 1 in the tenth.
static void show_backup(void) {
    enum { SIZE = 106 };
    char code[BD_BACKUP_MAX_TEXT], buf[48];
    store();                                                  // the photo and the flash agree
    const int len = bd_backup_encode(&s_save, s_own, code), total = bd_total(&s_save);
    const bd_date_t d = bd_date_from_day(today());
    screen_begin(BD_SCR_BACKUP, 0xFFFFFF);
    title("Take a photo!", 7, BOLD, INK);
    lv_obj_t *qr = lv_qrcode_create(s_scr);
    lv_qrcode_set_size(qr, SIZE);
    lv_obj_set_pos(qr, (BD_W - SIZE) / 2, 23);
    lv_result_t drawn = lv_qrcode_update(qr, code, (uint32_t)len);
    if (drawn != LV_RESULT_OK) {                              // after many years: without the typed names
        drawn = lv_qrcode_update(qr, code, (uint32_t)bd_backup_encode(&s_save, NULL, code));
    }
    if (drawn != LV_RESULT_OK) {
        lv_obj_delete(qr);
        title("Please try again.", 73, SMALL, 0xE8483F);
    }
    if (bd_lang() == BD_LANG_EN) snprintf(buf, sizeof(buf), "%d days, %d %.3s %d", total, d.day, BD_MONTHS[d.month - 1], d.year);
    else snprintf(buf, sizeof(buf), "%d%s  %d/%d/%d", total, bd_lang() == BD_LANG_JA ? "日" : "天", d.year, d.month, d.day);
    title(buf, 134, SMALL, INK);
    title("OK: back", 146, SMALL, MUTED);
}

// The phone joins the device's own network by scanning the code; the page it opens asks for the
// home network. Everything happens in bd_net.c, this screen only follows its state.
static void show_wifi(void) {
    enum { SIZE = 66 };
    char buf[80];
    s_wifi = bd_plat_wifi_state();
    const bool open = s_wifi == BD_WIFI_READY || s_wifi == BD_WIFI_REFUSED || s_wifi == BD_WIFI_NO_TIME;
    screen_begin(BD_SCR_WIFI, open ? 0xFFFFFF : 0xBFE8DD);
    if (open) {
        title(s_wifi == BD_WIFI_READY ? "For a grown-up" : "Please try again", AT(6, 5), BOLD,
              s_wifi == BD_WIFI_READY ? INK : 0xC63A32);
        title(s_wifi == BD_WIFI_REFUSED ? "Check the password"
              : s_wifi == BD_WIFI_NO_TIME ? "No internet time"
              : "Scan with a phone:", 18, SMALL, INK);
        snprintf(buf, sizeof(buf), "WIFI:T:WPA;S:" BD_WIFI_AP ";P:%s;;", bd_plat_wifi_key());
        lv_obj_t *qr = lv_qrcode_create(s_scr);
        lv_qrcode_set_size(qr, SIZE);
        lv_obj_set_pos(qr, (BD_W - SIZE) / 2, AT(31, 30));
        if (lv_qrcode_update(qr, buf, (uint32_t)strlen(buf)) != LV_RESULT_OK) lv_obj_delete(qr);
        title("Wi-Fi: " BD_WIFI_AP, AT(100, 98), LATIN, INK);
        snprintf(buf, sizeof(buf), bd_tr("Password: %s"), bd_plat_wifi_key());
        title(buf, AT(110, 109), SMALL, INK);
        title("Then pick your Wi-Fi", 122, SMALL, CORAL);
        title("at 192.168.4.1", AT(132, 134), SMALL, CORAL);
        title("OK: stop", 147, SMALL, MUTED);
        return;
    }
    if (s_wifi == BD_WIFI_DONE) {
        const int64_t now = now_or_guess();
        const bd_date_t d = bd_date_from_day(bd_day_of(now));
        title("The clock is right!", 28, BOLD, INK);
        if (bd_lang() == BD_LANG_EN) snprintf(buf, sizeof(buf), "%.3s %d %.3s", BD_WEEKDAYS[bd_weekday(bd_day_of(now))], d.day, BD_MONTHS[d.month - 1]);
        else snprintf(buf, sizeof(buf), "%d月%d日 %s", d.month, d.day, bd_tr(BD_WEEKDAYS[bd_weekday(bd_day_of(now))]));
        title(buf, AT(50, 54), BIG, CORAL);
        snprintf(buf, sizeof(buf), "%02d:%02d", bd_hour_of(now), (int)(now / 60 % 60));
        title(buf, 70, &bd_font_big, CORAL);
        title("Now it sets itself.", 98, SMALL, INK);
        ok_pill(130, "Great!", GOLD, INK);
        return;
    }
    title(s_wifi == BD_WIFI_FAULT ? "No Wi-Fi" : s_wifi == BD_WIFI_JOINING ? "Joining..."
          : "Starting Wi-Fi...", 62, BOLD, INK);
    title(s_wifi == BD_WIFI_FAULT ? "Switch off and on,\nthen try again." : "Just a few seconds.",
          78, SMALL, INK);
    title("OK: stop", 147, SMALL, MUTED);
}

static void wifi_tick(void) {
    if (s_tick % 4 == 0 && bd_plat_wifi_state() != s_wifi) {
        if (bd_plat_wifi_state() == BD_WIFI_OFF) {            // nobody came: it closed itself
            resume();
            return;
        }
        if (bd_plat_wifi_state() == BD_WIFI_DONE) {
            store();
            sfx(BD_SFX_YUM);
        }
        show_wifi();
    }
}

static void wifi_close(void) {
    bd_plat_wifi_setup(false);
    resume();
}

static void settings_ok(void) {
    switch (s_pick) {
    case SET_BOOK:
        s_pick = current().slot;
        show_book();
        break;
    case SET_WIFI:
        bd_plat_wifi_setup(true);
        show_wifi();
        break;
    case SET_CLOCK:
        show_clock();
        break;
    case SET_LANG:
        s_pick = bd_lang();
        show_lang();
        break;
    case SET_HABIT:
        s_pick = s_save.habit;
        show_habit();
        break;
    case SET_SOUND:
        s_save.sound = !s_save.sound;
        store();
        sfx(BD_SFX_CHIRP);
        show_settings();
        break;
    case SET_NAME:
        if (s_save.name[current().slot] != BD_NAME_UNSET) show_name(current().slot, true);
        break;
    case SET_BACKUP:
        show_backup();
        break;
    default:
        show_home();
        break;
    }
}

// ------------------------------------------------------------------------------ input, ticks

static void step_pick(int dir, int count) {
    s_pick = (s_pick + dir + count) % count;
    sfx(BD_SFX_TICK);
}

void bd_ui_key(bd_key_t key, bd_key_ev_t event) {
    const int dir = key == BD_KEY_UP ? 1 : -1;                // UP increases dates and hours
    const bool move = key != BD_KEY_OK && event == BD_EV_PRESS;
    const bool jump = key != BD_KEY_OK && event == BD_EV_LONG;
    const bool ok = key == BD_KEY_OK && event == BD_EV_CLICK;
    const bool back = key == BD_KEY_OK && event == BD_EV_LONG;
    const bool up = key == BD_KEY_UP && event == BD_EV_CLICK && s_pressed_on == s_id;
    // A key held down since another screen has done its work there.
    if (event == BD_EV_PRESS) s_pressed_on = s_id;
    else if (jump && s_pressed_on == BD_SCR_HOME && s_id == BD_SCR_CALENDAR) {
        s_pressed_on = BD_SCR_NONE;                           // DOWN held at home: past the calendar
        show_arcade();
        return;
    } else if (jump && s_pressed_on != s_id) return;

    switch (s_id) {
    case BD_SCR_CLOCK:
        if (move) clock_step(dir, false);
        else if (jump) {
            clock_step(-dir, false);                          // undo the step taken on PRESS
            clock_step(dir, true);
        } else if (ok) clock_ok();
        else if (back && s_clock_hour) {
            s_clock_hour = false;
            clock_refresh();
        } else if (back) show_home();
        break;
    case BD_SCR_HOME:
        if (ok) home_ok();
        else if (back) {
            s_pick = 0;
            show_settings();
        } else if (up) {                                      // on release, as holding it does more
            next_room();
        } else if (jump && key == BD_KEY_UP) {
            sfx(BD_SFX_TICK);
            s_pick = current().slot;
            show_book();
        } else if (move && key == BD_KEY_DOWN) {
            sfx(BD_SFX_TICK);
            show_calendar(today());
        }
        break;
    case BD_SCR_STAMP:
        if (ok && s_tick > 16) after_stamp();
        break;
    case BD_SCR_EVOLVE:
        if (ok && s_tick > EVOLVE_REVEAL + 4) advance();
        break;
    case BD_SCR_NAME:
        if (move) {
            step_pick(-dir, BD_NAME_COUNT + (typed_name() ? 1 : 0));
            name_refresh();
        } else if (ok) {
            s_save.name[s_name_slot] = (uint8_t)s_pick;
            store();
            if (s_name_from_settings) show_home();
            else advance();
        }
        break;
    case BD_SCR_EGG:
        if (move) egg_step(-dir);
        else if (ok && bd_pick_egg(&s_save, s_pick)) {
            store();
            resume();                                         // ticks may already be waiting
        }
        break;
    case BD_SCR_REWARD:
        if (ok && s_tick > 8) homeward();
        break;
    case BD_SCR_CALENDAR:
        // UP walks back towards older days, matching the direction of the grid. While the calendar asks,
        // a short UP does nothing, so that letting go too early neither moves nor removes.
        if (s_asking && key == BD_KEY_UP) {
            if (jump) calendar_take_away();
        } else if (move && key == BD_KEY_DOWN && s_cursor_day >= calendar_end()) {
            sfx(BD_SFX_TICK);
            show_garden(bd_week_of(today()), false);
        } else if (move) calendar_move(s_cursor_day - dir);
        else if (jump) calendar_move(bd_add_months(s_cursor_day + dir, -dir));
        else if (ok) calendar_toggle();
        else if (back) show_home();
        break;
    case BD_SCR_ALBUM:
        if (move) {
            step_pick(-dir, BD_MONSTERS);
            show_album();
        } else if (ok || back) show_book();
        break;
    case BD_SCR_BOOK:
        if (move) {
            step_pick(-dir, BOOK_CELLS);
            show_book();
        } else if (jump) {
            s_pick = (s_pick + dir + BOOK_CELLS) % BOOK_CELLS;   // undo the step taken on PRESS
            step_pick(-dir * 8, BOOK_CELLS);
            show_book();
        } else if (ok) book_ok();
        else if (back) show_home();
        break;
    case BD_SCR_GIFT:
        if (ok && s_tick > 8) gift_ok();
        break;
    case BD_SCR_THING:
        if (ok || back) show_book();
        break;
    case BD_SCR_JAR:
        if (s_jar_drop) {
            if (ok && s_landed) advance();
        } else if (move && key == BD_KEY_UP) {
            sfx(BD_SFX_TICK);
            show_garden(bd_week_of(today()), false);
        } else if (move) {
            sfx(BD_SFX_TICK);
            s_game = 0;
            show_arcade();
        } else if (ok || back) show_home();
        break;
    case BD_SCR_COINS:
        if (s_tick <= 8) break;
        if (ok) show_arcade();
        else if (back || (move && key == BD_KEY_DOWN)) show_home();
        break;
    case BD_SCR_ARCADE:
        arcade_key(key, event);
        break;
    case BD_SCR_GAME:
        game_key(key, event);
        break;
    case BD_SCR_GARDEN:
        if (ok) garden_ok();
        else if (s_choosing) {
            if (move) garden_move(-dir);                      // UP walks back, as in the calendar
            else if (jump) garden_move(-dir * 3);             // with the step on PRESS: four weeks
            else if (back) {
                sfx(BD_SFX_TICK);
                show_garden(bd_week_of(today()), false);
            }
        } else if (move) {
            sfx(BD_SFX_TICK);
            if (key == BD_KEY_UP) show_calendar(calendar_end());
            else show_jar(false);
        } else if (back) show_home();
        break;
    case BD_SCR_SETTINGS:
        if (move) {
            step_pick(-dir, SET_COUNT);
            show_settings();
        } else if (ok) settings_ok();
        else if (back) show_home();
        break;
    case BD_SCR_HABIT:
        if (move) {
            step_pick(-dir, BD_HABITS);
            show_habit();
        } else if (ok) {
            s_save.habit = (unsigned)s_pick & 15;
            store();
            sfx(BD_SFX_CHIRP);
            show_home();
        } else if (back) {
            s_pick = SET_HABIT;
            show_settings();
        }
        break;
    case BD_SCR_BACKUP:
        if (ok || back) show_home();
        break;
    case BD_SCR_LANG:
        if (move) {
            step_pick(-dir, BD_LANGS);
            lang_pick(s_pick);
        } else if (ok) {
            s_save.lang = (unsigned)s_pick + 1;
            store();
            sfx(BD_SFX_CHIRP);
            resume();
        } else if (back && s_save.lang) {                     // leaves without a change
            bd_lang_set((bd_lang_t)(s_save.lang - 1));
            s_pick = SET_LANG;
            show_settings();
        }
        break;
    case BD_SCR_WIFI:
        if (ok || back) wifi_close();
        break;
    default:
        break;
    }
}

static void on_tick(lv_timer_t *timer) {
    (void)timer;
    s_tick++;
    switch (s_id) {
    case BD_SCR_HOME:   home_tick();   break;
    case BD_SCR_CALENDAR: if (s_tick % 20 == 0) calendar_sync(); break;
    case BD_SCR_STAMP:  stamp_tick();  break;
    case BD_SCR_EVOLVE: evolve_tick(); break;
    case BD_SCR_WIFI:   wifi_tick();   break;
    case BD_SCR_GIFT:   gift_tick();   break;
    case BD_SCR_JAR:    jar_tick();    break;
    case BD_SCR_GAME:   game_tick();   break;
    default: break;
    }
    const bool still = (s_id == BD_SCR_EVOLVE && s_tick <= EVOLVE_REVEAL) ||
                       (s_id == BD_SCR_ALBUM && s_pick >= s_save.picked);
    if (!still) pal_tick();
    confetti_tick();
}

void bd_ui_start(const bd_save_t *save, const bd_own_t *own) {
    s_save = *save;
    s_own = own;
    bd_lang_set(s_save.lang ? (bd_lang_t)(s_save.lang - 1) : BD_LANG_EN);
    if (!s_timer) s_timer = lv_timer_create(on_tick, TICK_MS, NULL);
    // The power was off: carry on from the best guess instead of asking anybody.
    const int64_t now = bd_plat_now(), guess = bd_guess_clock(&s_save, now, bd_plat_build_time());
    if (guess != now) bd_plat_set_now(guess, false);
    const int hour = bd_hour_of(guess);                       // breakfast, play or bedtime
    s_room = hour < 5 || hour >= 20 ? BD_ROOM_BED : hour < 10 ? BD_ROOM_KITCHEN : BD_ROOM_LIVING;
    memset(s_round, 0, sizeof(s_round));
    s_new_coins = 0;
    if (!bd_plat_arcade_load(&s_arcade)) {
        bd_arcade_init(&s_arcade, &s_save, today());
        arcade_store();
    }
    resume();
}

void bd_ui_checkpoint(void) {
    if (bd_plat_now() >= 0 && s_id != BD_SCR_CLOCK) store();
    // Sleep forgets the rounds that wait: one that had hardly begun gives its coin back.
    for (int i = 0; i < BD_GAME_COUNT; i++) {
        if (s_round[i].live && s_round[i].left > BD_ROUND_TICKS / 2 && s_arcade.coins < BD_COINS_MAX) {
            s_arcade.coins++;
            arcade_store();
        }
        s_round[i].live = false;
    }
    if (s_id == BD_SCR_GAME && s_stage == ST_PLAY) game_leave();
}

bd_screen_t bd_ui_screen(void) { return s_id; }
bool bd_ui_playing(void) { return s_id == BD_SCR_HOME && s_pet.game; }
bd_room_t bd_ui_room(void) { return s_room; }
const bd_save_t *bd_ui_save(void) { return &s_save; }
int bd_ui_coins(void) { return s_arcade.coins; }
int bd_ui_bot(void) {
    return s_id == BD_SCR_GAME && s_stage == ST_PLAY ? BD_GAMES[s_game].bot(&s_round[s_game]) : -1;
}
