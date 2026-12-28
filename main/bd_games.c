// main/bd_games.c - see bd_games.h.
#include "bd_games.h"

#include <stdio.h>
#include <string.h>

#define INK    0x22384F
#define WHITE  0xFFFFFF
#define CORAL  0xF0805F
#define GOLD   0xFFC93C
#define GREEN  0x2E9C8B
#define MINT   0x7CCBB9
#define SKY    0x7FB8EA
#define PLUM   0x9C86D8

// ------------------------------------------------------------------------------------ coins

void bd_arcade_init(bd_arcade_t *a, const bd_save_t *s, int32_t today) {
    memset(a, 0, sizeof(*a));
    a->version = BD_ARCADE_VERSION;
    a->coins = BD_COINS_PER_DAY;
    a->paid_day = today;
    for (int i = 0; i < 32; i++) if (bd_is_read(s, today - i)) a->paid |= 1u << i;
}

bool bd_arcade_valid(const bd_arcade_t *a) {
    return a->version == BD_ARCADE_VERSION && a->coins <= BD_COINS_MAX;
}

int bd_arcade_pay(bd_arcade_t *a, int32_t day) {
    if (day > a->paid_day) {
        const int32_t gap = day - a->paid_day;
        a->paid = gap < 32 ? a->paid << gap : 0;
        a->paid_day = day;
    }
    const int32_t back = a->paid_day - day;
    if (back >= 32 || (a->paid >> back & 1)) return 0;
    a->paid |= 1u << back;
    const int room = BD_COINS_MAX - a->coins, got = room < BD_COINS_PER_DAY ? room : BD_COINS_PER_DAY;
    a->coins = (uint8_t)(a->coins + got);
    return got;
}

// ---------------------------------------------------------------------------------- helpers

#define STATE(type, r) ((type *)(void *)(r)->state.bytes)
#define SEEN(type, r)  ((const type *)(const void *)(r)->state.bytes)
#define FITS(type)     _Static_assert(sizeof(type) <= sizeof(((bd_round_t *)0)->state), "state too large")

static int rnd(bd_round_t *r, int n) {
    uint32_t s = r->seed;
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    r->seed = s;
    return (int)(s % (uint32_t)n);
}

static bd_it_t *put(bd_round_t *r, bd_it_kind_t kind, int x, int y) {
    static bd_it_t spill;                                     // never write past the list
    bd_it_t *o = r->count < BD_ITS ? &r->it[r->count++] : &spill;
    memset(o, 0, sizeof(*o));
    o->kind = (uint8_t)kind;
    o->x = (int16_t)x;
    o->y = (int16_t)y;
    return o;
}

static void slab(bd_round_t *r, bd_it_kind_t kind, int x, int y, int w, int h, uint32_t color, int radius) {
    bd_it_t *o = put(r, kind, x, y);
    o->w = (int16_t)w;
    o->h = (int16_t)h;
    o->color = color;
    o->radius = (uint8_t)radius;
}

static void words(bd_round_t *r, bd_it_kind_t kind, int x, int y, int w, const char *str, uint32_t color) {
    bd_it_t *o = put(r, kind, x, y);
    o->w = (int16_t)w;
    o->color = color;
    snprintf(o->str, sizeof(o->str), "%s", str);
}

// Three choices from left to right, in the order of the keys on the edge: UP, DOWN, OK.
static int choice_of(bd_key_t key) { return (int)key; }
static int key_of(int choice) { return choice; }
static int choice_x(int choice) { return 46 + choice * 74; }

static void key_names(bd_round_t *r, int y) {
    put(r, BD_IT_UP, choice_x(0), y);
    put(r, BD_IT_DOWN, choice_x(1), y);
    words(r, BD_IT_SMALL, choice_x(2), y, 40, "OK", INK);
}

// ------------------------------------------------------------------------------ Snack Catch

enum { FALLS = 4, LANES = 5 };
typedef struct {
    int8_t  lane, joy;
    int16_t wait;
    struct { int16_t y; int8_t lane; uint8_t kind; } fall[FALLS];
} catch_t;
FITS(catch_t);

static int lane_x(int lane) { return 32 + lane * 44; }

static void catch_start(bd_round_t *r) { STATE(catch_t, r)->lane = 2; }

static void catch_key(bd_round_t *r, bd_key_t key) {
    catch_t *s = STATE(catch_t, r);
    if (key == BD_KEY_UP && s->lane > 0) s->lane--;
    if (key == BD_KEY_DOWN && s->lane < LANES - 1) s->lane++;
}

static void catch_tick(bd_round_t *r) {
    catch_t *s = STATE(catch_t, r);
    const int played = BD_ROUND_TICKS - r->left, speed = 4 + played / 300;
    if (s->joy) s->joy--;
    if (--s->wait <= 0) {
        for (int i = 0; i < FALLS; i++) {
            if (s->fall[i].kind) continue;
            s->fall[i].kind = rnd(r, 6) ? BD_IT_SNACK : BD_IT_STAR;
            s->fall[i].lane = (int8_t)rnd(r, LANES);
            s->fall[i].y = 66;
            break;
        }
        s->wait = (int16_t)(24 - played / 150);
    }
    for (int i = 0; i < FALLS; i++) {
        if (!s->fall[i].kind) continue;
        s->fall[i].y = (int16_t)(s->fall[i].y + speed);
        if (s->fall[i].lane == s->lane && s->fall[i].y > 222) {
            const bool star = s->fall[i].kind == BD_IT_STAR;
            r->score = (int16_t)(r->score + (star ? 3 : 1));
            r->cue = star ? BD_SFX_CHIRP : BD_SFX_MUNCH;
            s->fall[i].kind = 0;
            s->joy = 6;
        } else if (s->fall[i].y > 262) {
            s->fall[i].kind = 0;
        }
    }
}

static void catch_draw(bd_round_t *r) {
    const catch_t *s = SEEN(catch_t, r);
    slab(r, BD_IT_FLAT, 120, 278, 240, 24, MINT, 0);
    for (int i = 0; i < FALLS; i++) {
        if (s->fall[i].kind) put(r, (bd_it_kind_t)s->fall[i].kind, lane_x(s->fall[i].lane), s->fall[i].y);
    }
    put(r, BD_IT_PAL, lane_x(s->lane), 246 - (s->joy ? 5 : 0));
}

static void catch_icon(bd_round_t *r) {
    slab(r, BD_IT_FLAT, 52, 54, 98, 4, MINT, 0);
    put(r, BD_IT_SNACK, 22, 20);
    put(r, BD_IT_STAR, 84, 16);
    put(r, BD_IT_PAL, 56, 31);
}

static int catch_bot(const bd_round_t *r) {
    const catch_t *s = SEEN(catch_t, r);
    int low = -1;
    for (int i = 0; i < FALLS; i++) {
        if (s->fall[i].kind && (low < 0 || s->fall[i].y > s->fall[low].y)) low = i;
    }
    if (low < 0 || s->fall[low].lane == s->lane) return -1;
    return s->fall[low].lane < s->lane ? BD_KEY_UP : BD_KEY_DOWN;
}

// ------------------------------------------------------------------------------- Book Tower

enum { SHELF = 6, BOOK_H = 20, BOOK_W = 84 };
typedef struct {
    int16_t x, w, step;                    // the book on the move
    int16_t at[SHELF], wide[SHELF];        // the pile, newest first
    int16_t pile;
    int8_t  note, notice;                  // which word, and for how long
} tower_t;
FITS(tower_t);

static const uint32_t COVERS[] = { CORAL, SKY, GOLD, MINT, PLUM };

static void tower_new(tower_t *s) {
    s->pile = 1;
    s->at[0] = 120;
    s->wide[0] = s->w = BOOK_W;
    s->x = 40;
    s->step = 4;
}

static void tower_start(bd_round_t *r) { tower_new(STATE(tower_t, r)); }

static void tower_key(bd_round_t *r, bd_key_t key) {
    tower_t *s = STATE(tower_t, r);
    if (key != BD_KEY_OK || (s->notice && s->note == 2)) return;  // a fallen tower takes a moment
    int off = s->x - s->at[0];
    const int far = off < 0 ? -off : off;
    s->notice = 16;
    if (far >= s->w - 8) {                                    // nothing left to stand on
        tower_new(s);
        s->note = 2;
        r->cue = BD_SFX_POKE;
        return;
    }
    if (far <= 4) {                                           // spot on: the book grows a little
        off = 0;
        s->x = s->at[0];
        s->w = (int16_t)(s->w + 8 > BOOK_W ? BOOK_W : s->w + 8);
        s->note = 1;
    } else {
        s->w = (int16_t)(s->w - far);
        s->x = (int16_t)(s->at[0] + off / 2);
        s->notice = 0;
    }
    for (int i = SHELF - 1; i > 0; i--) {
        s->at[i] = s->at[i - 1];
        s->wide[i] = s->wide[i - 1];
    }
    s->at[0] = s->x;
    s->wide[0] = s->w;
    s->pile++;
    r->score = (int16_t)(r->score + (far <= 4 ? 2 : 1));
    r->cue = far <= 4 ? BD_SFX_CHIRP : BD_SFX_BOUNCE;
    const int pace = 4 + (s->pile > 24 ? 4 : s->pile / 6);
    const bool from_left = s->pile % 2;
    s->x = from_left ? 32 : 208;
    s->step = (int16_t)(from_left ? pace : -pace);
}

static void tower_tick(bd_round_t *r) {
    tower_t *s = STATE(tower_t, r);
    if (s->notice) s->notice--;
    s->x = (int16_t)(s->x + s->step);
    if (s->x < 32) { s->x = 32; s->step = (int16_t)-s->step; }
    if (s->x > 208) { s->x = 208; s->step = (int16_t)-s->step; }
}

static void tower_draw(bd_round_t *r) {
    static const char *const NOTES[] = { "", "Perfect!", "Whoops! New tower." };
    const tower_t *s = SEEN(tower_t, r);
    const int shown = s->pile < SHELF ? s->pile : SHELF, top = 274 - (shown - 1) * BOOK_H;
    slab(r, BD_IT_FLAT, 120, 287, 240, 6, 0xC99B62, 0);
    for (int i = 0; i < shown; i++) {
        const uint32_t cover = COVERS[(s->pile - 1 - i) % 5];
        slab(r, BD_IT_BOX, s->at[i], top + i * BOOK_H, s->wide[i], BOOK_H, cover, 4);
        slab(r, BD_IT_FLAT, s->at[i] - s->wide[i] / 2 + 8, top + i * BOOK_H, 3, BOOK_H - 4, WHITE, 0);
    }
    const int y = top - BOOK_H;
    slab(r, BD_IT_BOX, s->x, y, s->w, BOOK_H, COVERS[s->pile % 5], 4);
    slab(r, BD_IT_FLAT, s->x - s->w / 2 + 8, y, 3, BOOK_H - 4, WHITE, 0);
    put(r, BD_IT_PAL, s->x, y - 30);
    if (s->notice) words(r, BD_IT_TEXT, 120, 72, 200, NOTES[s->note], INK);
}

static void tower_icon(bd_round_t *r) {
    static const int8_t X[] = { 52, 56, 50 };
    for (int i = 0; i < 3; i++) {
        slab(r, BD_IT_BOX, X[i], 49 - i * 13, 58, 14, COVERS[i], 3);
        slab(r, BD_IT_FLAT, X[i] - 22, 49 - i * 13, 3, 10, WHITE, 0);
    }
    slab(r, BD_IT_BOX, 66, 10, 58, 14, COVERS[3], 3);
}

static int tower_bot(const bd_round_t *r) {
    const tower_t *s = SEEN(tower_t, r);
    const int off = s->x - s->at[0];
    return off >= -4 && off <= 4 ? BD_KEY_OK : -1;
}

// ------------------------------------------------------------------------------- Puddle Hop

enum { WET = 3, HOP_X = 58, GROUND = 246 };
typedef struct {
    int16_t up, v;                         // height and speed in quarter pixels
    int16_t walk, wait, pace;              // pace in pixels per tick
    int8_t  splash;
    struct { int16_t x; uint8_t kind, met; } it[WET];     // 1 puddle, 2 star
} hop_t;
FITS(hop_t);

static void hop_start(bd_round_t *r) {
    STATE(hop_t, r)->pace = 5;
    STATE(hop_t, r)->wait = 100;
}

static void hop_key(bd_round_t *r, bd_key_t key) {
    hop_t *s = STATE(hop_t, r);
    (void)key;                                                // any key hops
    if (s->up > 0 || s->v > 0) return;
    s->v = 52;
    r->cue = BD_SFX_BOUNCE;
}

static void hop_tick(bd_round_t *r) {
    hop_t *s = STATE(hop_t, r);
    s->walk++;
    if (s->splash) s->splash--;
    if (s->up > 0 || s->v > 0) {
        s->up = (int16_t)(s->up + s->v);
        s->v = (int16_t)(s->v - 6);
        if (s->up <= 0) s->up = s->v = 0;
    }
    s->wait = (int16_t)(s->wait - s->pace);
    if (s->wait <= 0) {
        for (int i = 0; i < WET; i++) {
            if (s->it[i].kind) continue;
            s->it[i].x = 262;
            s->it[i].kind = rnd(r, 4) ? 1 : 2;
            s->it[i].met = 0;
            break;
        }
        s->wait = (int16_t)(s->pace * 22 + 40 + rnd(r, 70));  // room to land in between
    }
    for (int i = 0; i < WET; i++) {
        if (!s->it[i].kind) continue;
        s->it[i].x = (int16_t)(s->it[i].x - s->pace);
        const int d = s->it[i].x - HOP_X;
        if (s->it[i].kind == 2 && d > -22 && d < 22 && s->up > 120) {
            r->score = (int16_t)(r->score + 2);
            r->cue = BD_SFX_CHIRP;
            s->it[i].kind = 0;
        } else if (s->it[i].kind == 1 && !s->it[i].met && d > -22 && d < 22 && s->up < 12) {
            s->it[i].met = 1;
            s->splash = 16;
            s->pace = 5;
            r->cue = BD_SFX_POKE;
        } else if (s->it[i].kind == 1 && !s->it[i].met && d <= -22) {
            s->it[i].met = 1;
            r->score++;
            if (r->score % 6 == 0 && s->pace < 9) s->pace++;
        } else if (s->it[i].x < -22) {
            s->it[i].kind = 0;
        }
    }
}

static void hop_draw(bd_round_t *r) {
    const hop_t *s = SEEN(hop_t, r);
    slab(r, BD_IT_FLAT, 210 - s->walk % 420, 96, 60, 16, WHITE, 8);
    slab(r, BD_IT_FLAT, 400 - (s->walk + 60) % 420, 126, 44, 13, WHITE, 7);
    slab(r, BD_IT_FLAT, 120, GROUND + 22, 240, 44, MINT, 0);
    for (int i = 0; i < WET; i++) {
        if (s->it[i].kind == 1) slab(r, BD_IT_BOX, s->it[i].x, GROUND + 4, 40, 12, SKY, 6);
        if (s->it[i].kind == 2) put(r, BD_IT_STAR, s->it[i].x, GROUND - 62);
    }
    const int bob = s->up == 0 && s->walk / 3 % 2 ? 2 : 0;
    put(r, BD_IT_PAL, HOP_X, GROUND - 19 - s->up / 4 - bob);
    if (s->splash) {
        words(r, BD_IT_TEXT, 120, 156, 160, "Splash!", INK);
        slab(r, BD_IT_FLAT, HOP_X - 26, GROUND - 10 - s->splash, 7, 9, SKY, 4);
        slab(r, BD_IT_FLAT, HOP_X + 26, GROUND - 10 - s->splash, 7, 9, SKY, 4);
    }
}

static void hop_icon(bd_round_t *r) {
    slab(r, BD_IT_FLAT, 52, 52, 98, 8, MINT, 0);
    slab(r, BD_IT_BOX, 74, 49, 34, 10, SKY, 5);
    put(r, BD_IT_PAL, 34, 24);
    put(r, BD_IT_STAR, 80, 16);
}

static int hop_bot(const bd_round_t *r) {
    const hop_t *s = SEEN(hop_t, r);
    for (int i = 0; i < WET; i++) {
        const int ahead = s->it[i].x - HOP_X;
        if (s->it[i].kind && !s->it[i].met && ahead > 0 && ahead < 9 * s->pace) return BD_KEY_OK;
    }
    return -1;
}

// ------------------------------------------------------------------------------ Marble Cups

typedef struct {
    int8_t  cup[3];                        // cup[place]: which cup stands there
    int8_t  marble;                        // the cup that hides it
    int8_t  level, swaps, a, b, picked;
    uint8_t color;
    enum { CUPS_SHOW = 0, CUPS_MIX, CUPS_ASK, CUPS_TELL } step;
    int16_t t;
} cups_t;
FITS(cups_t);

static int cups_pace(const cups_t *s) { return s->level > 8 ? 5 : 11 - s->level * 3 / 4; }

static void cups_deal(bd_round_t *r) {
    cups_t *s = STATE(cups_t, r);
    s->step = CUPS_SHOW;
    s->t = 0;
    s->marble = (int8_t)rnd(r, 3);
    s->color = (uint8_t)rnd(r, BD_MONSTERS);
    s->swaps = (int8_t)(2 + (s->level > 6 ? 6 : s->level));
}

static void cups_start(bd_round_t *r) {
    for (int i = 0; i < 3; i++) STATE(cups_t, r)->cup[i] = (int8_t)i;
    cups_deal(r);
}

static void cups_swap(bd_round_t *r) {
    static const int8_t PAIR[3][2] = { { 0, 1 }, { 1, 2 }, { 0, 2 } };
    cups_t *s = STATE(cups_t, r);
    const int n = rnd(r, 3);
    s->a = PAIR[n][0];
    s->b = PAIR[n][1];
}

static void cups_key(bd_round_t *r, bd_key_t key) {
    cups_t *s = STATE(cups_t, r);
    if (s->step != CUPS_ASK) return;
    s->picked = (int8_t)choice_of(key);
    s->step = CUPS_TELL;
    s->t = 0;
    if (s->cup[s->picked] == s->marble) {
        r->score++;
        s->level++;
        r->cue = BD_SFX_PURR;
    } else {
        if (s->level) s->level--;
        r->cue = BD_SFX_POKE;
    }
}

static void cups_tick(bd_round_t *r) {
    cups_t *s = STATE(cups_t, r);
    s->t++;
    if (s->step == CUPS_SHOW && s->t >= 24) {
        s->step = CUPS_MIX;
        s->t = 0;
        cups_swap(r);
    } else if (s->step == CUPS_MIX && s->t >= cups_pace(s)) {
        const int8_t was = s->cup[s->a];
        s->cup[s->a] = s->cup[s->b];
        s->cup[s->b] = was;
        s->t = 0;
        r->cue = BD_SFX_TICK;
        if (--s->swaps > 0) cups_swap(r);
        else s->step = CUPS_ASK;
    } else if (s->step == CUPS_TELL && s->t >= 22) {
        cups_deal(r);
    }
}

static void one_cup(bd_round_t *r, int x, int y) {
    slab(r, BD_IT_BOX, x, y, 50, 54, CORAL, 16);
    slab(r, BD_IT_BOX, x, y + 25, 62, 14, GOLD, 7);
}

static void cups_draw(bd_round_t *r) {
    static const char *const SAY[] = { "Look, a marble!", "Watch closely...", "Where is it?" };
    const cups_t *s = SEEN(cups_t, r);
    const bool open = s->step == CUPS_SHOW || s->step == CUPS_TELL;
    const bool right = s->step == CUPS_TELL && s->cup[s->picked] == s->marble;
    put(r, BD_IT_PAL, 120, 90 - (right && s->t / 3 % 2 ? 6 : 0));
    words(r, BD_IT_TEXT, 120, 130, 220, s->step == CUPS_TELL ? (right ? "You found it!" : "It was here!") : SAY[s->step], INK);
    slab(r, BD_IT_FLAT, 120, 247, 220, 8, 0xC99B62, 4);
    // The first cup of a pair passes behind, the second in front.
    int order[3] = { 0, 1, 2 };
    if (s->step == CUPS_MIX) { order[0] = s->a; order[1] = 3 - s->a - s->b; order[2] = s->b; }
    for (int i = 0; i < 3; i++) {
        const int place = order[i];
        int x = choice_x(place), y = 206;
        if (s->step == CUPS_MIX && (place == s->a || place == s->b)) {
            const int to = choice_x(place == s->a ? s->b : s->a), pace = cups_pace(s);
            x += (to - x) * s->t / pace;
            const int arc = s->t * (pace - s->t) * 56 / (pace * pace);
            y += place == s->a ? -arc : arc / 2;
        }
        if (open && s->cup[place] == s->marble) {
            put(r, BD_IT_MARBLE, x, 230)->n = s->color;
            y -= s->t < 18 || s->step == CUPS_TELL ? 40 : 40 - (s->t - 17) * 6;
        }
        one_cup(r, x, y);
    }
    if (s->step == CUPS_ASK) key_names(r, 268);
}

static void cups_icon(bd_round_t *r) {
    static const int8_t Y[] = { 32, 18, 32 };
    put(r, BD_IT_MARBLE, 52, 46)->n = 4;
    for (int i = 0; i < 3; i++) {
        slab(r, BD_IT_BOX, 20 + i * 32, Y[i], 24, 28, CORAL, 8);
        slab(r, BD_IT_BOX, 20 + i * 32, Y[i] + 14, 30, 8, GOLD, 4);
    }
}

static int cups_bot(const bd_round_t *r) {
    const cups_t *s = SEEN(cups_t, r);
    if (s->step != CUPS_ASK || s->t < 6) return -1;
    for (int i = 0; i < 3; i++) if (s->cup[i] == s->marble) return key_of(i);
    return -1;
}

// ----------------------------------------------------------------------------- Monster Band

enum { TUNE = 12 };
typedef struct {
    uint8_t tune[TUNE];
    int8_t  length, at, lit, glow;
    enum { BAND_LISTEN = 0, BAND_PLAY, BAND_YES, BAND_NO } step;
    int16_t t;
} band_t;
FITS(band_t);

static void band_listen(band_t *s) {
    s->step = BAND_LISTEN;
    s->at = 0;
    s->t = -12;
    s->glow = 0;
}

static void band_deal(bd_round_t *r) {
    band_t *s = STATE(band_t, r);
    for (int i = 0; i < s->length; i++) s->tune[i] = (uint8_t)rnd(r, 3);
    band_listen(s);
}

static void band_start(bd_round_t *r) {
    STATE(band_t, r)->length = 2;
    band_deal(r);
}

static void band_hit(bd_round_t *r, int drum) {
    band_t *s = STATE(band_t, r);
    s->lit = (int8_t)drum;
    s->glow = 6;
    r->cue = (bd_sfx_t)(BD_SFX_DRUM1 + drum);
}

static void band_key(bd_round_t *r, bd_key_t key) {
    band_t *s = STATE(band_t, r);
    if (s->step != BAND_PLAY) return;
    const int drum = choice_of(key);
    band_hit(r, drum);
    s->t = 0;
    if (s->tune[s->at] != drum) {
        s->step = BAND_NO;
        r->cue = BD_SFX_POKE;
    } else if (++s->at == s->length) {
        r->score = (int16_t)(r->score + s->length);           // long tunes are worth more
        s->step = BAND_YES;
    }
}

static void band_tick(bd_round_t *r) {
    band_t *s = STATE(band_t, r);
    s->t++;
    if (s->glow) s->glow--;
    if (s->step == BAND_LISTEN) {
        if (s->t == 0) band_hit(r, s->tune[s->at]);
        else if (s->t >= 10) {
            s->t = -1;
            if (++s->at == s->length) {
                s->step = BAND_PLAY;
                s->at = 0;
            }
        }
    } else if (s->step == BAND_YES && s->t >= 16) {
        if (s->length < TUNE) s->length++;
        band_deal(r);
    } else if (s->step == BAND_NO && s->t >= 20) {
        if (s->length > 2) s->length--;
        band_deal(r);
    }
}

static void band_draw(bd_round_t *r) {
    static const char *const SAY[] = { "Listen...", "Your turn!", "Encore!", "Oops! A new tune." };
    static const uint32_t SKIN[] = { SKY, GOLD, CORAL };
    const band_t *s = SEEN(band_t, r);
    put(r, BD_IT_PAL, 120, 90 - (s->glow ? 7 : 0));
    words(r, BD_IT_TEXT, 120, 130, 200, SAY[s->step], INK);
    for (int i = 0; i < 3; i++) {
        const bool on = s->glow && s->lit == i;
        const int x = choice_x(i), y = on ? 212 : 208;
        slab(r, BD_IT_BOX, x, y + 14, 62, 44, SKIN[i], 12);
        slab(r, BD_IT_BOX, x, y - 6, 66, 22, on ? WHITE : 0xFFF3D6, 11);
        if (on) put(r, BD_IT_NOTE, x, 170);
    }
    key_names(r, 268);
}

static void band_icon(bd_round_t *r) {
    static const uint32_t SKIN[] = { SKY, GOLD, CORAL };
    for (int i = 0; i < 3; i++) {
        slab(r, BD_IT_BOX, 20 + i * 32, 43, 28, 20, SKIN[i], 6);
        slab(r, BD_IT_BOX, 20 + i * 32, 33, 30, 11, 0xFFF3D6, 5);
    }
    put(r, BD_IT_NOTE, 52, 14);
}

static int band_bot(const bd_round_t *r) {
    const band_t *s = SEEN(band_t, r);
    return s->step == BAND_PLAY && s->t >= 5 ? key_of(s->tune[s->at]) : -1;
}

// ------------------------------------------------------------------------- Missing Letter

typedef struct { const char *word; char right; char wrong[3]; } gap_t;
// The two wrong letters never make another English word.
static const gap_t GAPS[] = {
    { "monst_r", 'e', "au" },   { "dr_gon", 'a', "eo" },    { "lib_ary", 'r', "ln" },
    { "beca_se", 'u', "oi" },   { "myst_ry", 'e', "au" },   { "isl_nd", 'a', "eo" },
    { "castl_", 'e', "ai" },    { "rob_t", 'o', "au" },     { "secr_t", 'e', "iu" },
    { "pict_re", 'u', "ae" },   { "autho_", 'r', "tn" },    { "chap_er", 't', "dk" },
    { "pir_te", 'a', "ei" },    { "treas_re", 'u', "ao" },  { "wiz_rd", 'a', "eo" },
    { "for_st", 'e', "iu" },    { "adv_nture", 'e', "au" }, { "kni_ht", 'g', "fc" },
    { "prin_ess", 'c', "sz" },  { "frien_", 'd', "tb" },    { "beaut_ful", 'i', "ea" },
    { "_onderful", 'w', "vh" }, { "lang_age", 'u', "wo" },  { "diff_rent", 'e', "ia" },
    { "answ_r", 'e', "ao" },    { "ex_iting", 'c', "st" },  { "surpri_e", 's', "zc" },
    { "favou_ite", 'r', "lw" }, { "dolph_n", 'i', "ea" },   { "butt_rfly", 'e', "ao" },
    { "eleph_nt", 'a', "eu" },  { "pengu_n", 'i', "ea" },   { "ele_en", 'v', "fw" },
    { "tom_rrow", 'o', "au" },  { "rememb_r", 'e', "ao" },  { "imag_ne", 'i', "ea" },
    { "jou_ney", 'r', "en" },   { "whi_per", 's', "zc" },   { "thu_der", 'n', "mr" },
    { "ques_ion", 't', "sh" },
};
enum { GAP_COUNT = sizeof(GAPS) / sizeof(GAPS[0]) };

typedef struct {
    int16_t word, step, t;                 // steps through the list without repeating
    int8_t  place, picked;                 // where the right letter stands; -1 = not answered
    char    letter[3];
} word_t;
FITS(word_t);

static void word_deal(bd_round_t *r) {
    word_t *s = STATE(word_t, r);
    s->word = (int16_t)((s->word + s->step) % GAP_COUNT);
    s->place = (int8_t)rnd(r, 3);
    s->picked = -1;
    s->t = 0;
    for (int i = 0, k = 0; i < 3; i++) s->letter[i] = i == s->place ? GAPS[s->word].right : GAPS[s->word].wrong[k++];
}

static void word_start(bd_round_t *r) {
    static const int8_t STEPS[] = { 7, 11, 13, 17, 19, 23, 27, 29 };   // none shares a factor with 40
    _Static_assert(GAP_COUNT == 40, "choose STEPS again");
    word_t *s = STATE(word_t, r);
    s->word = (int16_t)rnd(r, GAP_COUNT);
    s->step = STEPS[rnd(r, 8)];
    word_deal(r);
}

static void word_key(bd_round_t *r, bd_key_t key) {
    word_t *s = STATE(word_t, r);
    if (s->picked >= 0) return;
    s->picked = (int8_t)choice_of(key);
    s->t = 0;
    if (s->picked == s->place) r->score++;
    r->cue = s->picked == s->place ? BD_SFX_CHIRP : BD_SFX_POKE;
}

static void word_tick(bd_round_t *r) {
    word_t *s = STATE(word_t, r);
    s->t++;
    if (s->picked >= 0 && s->t >= (s->picked == s->place ? 14 : 34)) word_deal(r);
}

static void word_draw(bd_round_t *r) {
    const word_t *s = SEEN(word_t, r);
    const bool told = s->picked >= 0, right = s->picked == s->place;
    char word[12];
    snprintf(word, sizeof(word), "%s", GAPS[s->word].word);
    if (told) *strchr(word, '_') = GAPS[s->word].right;
    put(r, BD_IT_PAL, 120, 88 - (told && right && s->t / 3 % 2 ? 6 : 0));
    slab(r, BD_IT_BOX, 120, 146, 208, 52, WHITE, 14);
    words(r, BD_IT_BIG, 120, 146, 200, word, told ? (right ? GREEN : 0xD9502F) : INK);
    for (int i = 0; i < 3; i++) {
        const char one[2] = { s->letter[i], 0 };
        const uint32_t color = !told ? GOLD : i == s->place ? MINT : i == s->picked ? CORAL : 0xEADFC4;
        slab(r, BD_IT_BOX, choice_x(i), 218, 58, 58, color, 14);
        words(r, BD_IT_BIG, choice_x(i), 218, 50, one, INK);
    }
    key_names(r, 268);
}

static void word_icon(bd_round_t *r) {
    static const char *const ONE[] = { "a", "?", "c" };
    static const uint32_t CARD[] = { WHITE, GOLD, WHITE };
    for (int i = 0; i < 3; i++) {
        slab(r, BD_IT_BOX, 20 + i * 32, 29, 28, 36, CARD[i], 7);
        words(r, BD_IT_TEXT, 20 + i * 32, 29, 24, ONE[i], INK);
    }
}

static int word_bot(const bd_round_t *r) {
    const word_t *s = SEEN(word_t, r);
    return s->picked < 0 && s->t > 24 ? key_of(s->place) : -1;
}

// ------------------------------------------------------------------------------------ table

const bd_game_t BD_GAMES[] = {
    { "Snack Catch", { "Run left and right.", "Catch all the snacks!" }, "run", true,
      0xBFE3FF, catch_icon, catch_start, catch_key, catch_tick, catch_draw, catch_bot },
    { "Book Tower", { "OK drops a book.", "How high can you go?" }, "OK: drop", false,
      0xFFE9C9, tower_icon, tower_start, tower_key, tower_tick, tower_draw, tower_bot },
    { "Puddle Hop", { "Press OK to hop.", "Stay dry, get stars!" }, "OK: hop", false,
      0xD3ECFF, hop_icon, hop_start, hop_key, hop_tick, hop_draw, hop_bot },
    { "Marble Cups", { "The cups move around.", "Where is the marble?" }, NULL, false,
      0xE6DAF8, cups_icon, cups_start, cups_key, cups_tick, cups_draw, cups_bot },
    { "Monster Band", { "Listen to the drums.", "Then play it back!" }, NULL, false,
      0xFFDCE4, band_icon, band_start, band_key, band_tick, band_draw, band_bot },
    { "Missing Letter", { "One letter ran away.", "Which one fits?" }, NULL, false,
      0xFFF0B8, word_icon, word_start, word_key, word_tick, word_draw, word_bot },
};
const int BD_GAME_COUNT = sizeof(BD_GAMES) / sizeof(BD_GAMES[0]);
_Static_assert(sizeof(BD_GAMES) / sizeof(BD_GAMES[0]) <= BD_ROUNDS_MAX && BD_ROUNDS_MAX <= BD_BEST_MAX,
               "raise BD_ROUNDS_MAX");

static void redraw(bd_round_t *r) {
    r->count = 0;
    BD_GAMES[r->game].draw(r);
}

void bd_round_icon(bd_round_t *r, int game) {
    memset(r, 0, sizeof(*r));
    r->game = (uint8_t)game;
    BD_GAMES[game].icon(r);
}

void bd_round_start(bd_round_t *r, int game, uint32_t seed) {
    memset(r, 0, sizeof(*r));
    r->game = (uint8_t)game;
    r->live = true;
    r->left = BD_ROUND_TICKS;
    r->seed = seed ? seed : 1;
    BD_GAMES[game].start(r);
    redraw(r);
}

void bd_round_key(bd_round_t *r, bd_key_t key) {
    if (!r->live) return;
    BD_GAMES[r->game].key(r, key);
    redraw(r);
}

void bd_round_tick(bd_round_t *r) {
    if (!r->live) return;
    BD_GAMES[r->game].tick(r);
    if (--r->left <= 0) r->live = false;
    redraw(r);
}
