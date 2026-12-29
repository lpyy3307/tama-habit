// main/bd_pet.c - see bd_pet.h.
#include "bd_pet.h"

#include <string.h>

#define DEPTH    7                     // how far back into the room it wanders
#define STAGE_W  120
#define CEILING  20                    // food falls from here

static int pick(bd_pet_t *p, int n) {
    p->seed = p->seed * 1103515245u + 12345u;
    return (int)((p->seed >> 16) % (uint32_t)n);
}

static int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

// Heights above the feet, by form.
static int mouth(const bd_pet_t *p) { return (const int[]){ 14, 14, 22, 25 }[p->form]; }
static int top(const bd_pet_t *p)   { return (const int[]){ 35, 31, 41, 45 }[p->form]; }
// How far it is lifted so that its face shows above a tub, a pot or a quilt `h` dots high.
static int lift(const bd_pet_t *p, int h) { return clamp(h + 5 - mouth(p), 0, 20); }

// Height of a jump of `peak` dots that lasts `span` ticks.
static int arc(int t, int span, int peak) {
    return t <= 0 || t >= span ? 0 : 4 * peak * t * (span - t) / (span * span);
}

// -1, 0, 1, 0, ... changing every `step` ticks
static int sway(int t, int step) {
    static const int8_t S[] = { -1, 0, 1, 0 };
    return S[t / step % 4];
}

static void put(bd_pet_t *p, int i, bd_prop_kind_t kind, int x, int y) {
    p->prop[i] = (bd_prop_t){ kind, (int16_t)x, (int16_t)y };
}

// Hearts rise beside the head, one after the other.
static void hearts(bd_pet_t *p, int t) {
    for (int i = 0; i < 2; i++) {
        const int k = t - i * 9;
        if (k < 0 || k >= 28) continue;
        put(p, 1 + i, BD_PROP_HEART, p->x + (i ? 23 : -23) + sway(k, 4), p->y - top(p) + 8 - k / 2);
    }
}

// Something slides in from the nearer side and out again; returns its distance from the monster.
static int slide(const bd_pet_t *p, int t, int out) {
    const int side = p->x < STAGE_W / 2 ? -1 : 1, away = t < 12 ? 12 - t : t > out ? t - out : 0;
    return side * away * 8;
}

// Goes on with a movement, or begins it when it did something else until now. Returns the step it shows;
// `p->clip_t` is then the number of ticks since it began, this one included.
static const bd_step_t *play(bd_pet_t *p, bd_clip_id_t clip) {
    if (p->clip != clip) {
        p->clip = clip;
        p->clip_t = 0;
    }
    const int t = p->clip_t++;
    if (p->form == BD_EGG) {                                  // it has eyes at most
        const bool shut = clip == BD_CLIP_SLEEP || (clip == BD_CLIP_IDLE && t > 4 && t < 8);
        p->pic = shut ? BD_EGG_BLINK : clip == BD_CLIP_IDLE ? BD_EGG_OPEN : BD_EGG_HAPPY;
        static const bd_step_t STILL = { 0 };
        return &STILL;
    }
    const bd_step_t *s = bd_clip_at(p->form - 1, clip, t);
    p->pic = s->pic;
    p->draw_y -= s->hop;
    return s;
}

// The same movement from its beginning.
static void again(bd_pet_t *p, bd_clip_id_t clip) {
    p->clip = clip;
    p->clip_t = 0;
}

static int ticks(const bd_pet_t *p, bd_clip_id_t clip) { return bd_clips[p->form ? p->form - 1 : 0][clip].ticks; }

// Dots of a whole step. It only stops after one, with both feet on the floor.
static int stride(const bd_pet_t *p) { return p->form == BD_BABY ? 9 : 8; }

// One tick of a walk. It moves only when a new picture appears, so the foot on the floor stays put.
static void stride_on(bd_pet_t *p, int dir) {
    if (p->clip != BD_CLIP_WALK || p->left != (dir < 0)) again(p, BD_CLIP_WALK);
    const bd_step_t *was = p->clip_t ? bd_clip_at(p->form - 1, BD_CLIP_WALK, p->clip_t - 1) : NULL;
    p->left = dir < 0;
    const bd_step_t *s = play(p, BD_CLIP_WALK);
    if (s != was) p->x += dir * s->go;
    p->draw_x = p->x;
}

void bd_pet_start(bd_pet_t *p, bd_act_t act) {
    static const int16_t LENGTH[BD_ACT_COUNT] = {
        [BD_ACT_WALK] = 200, [BD_ACT_JUMP] = 29, [BD_ACT_WOBBLE] = 18, [BD_ACT_WAVE] = 53,
        [BD_ACT_SNACK] = 66, [BD_ACT_READ] = 138, [BD_ACT_CHASE] = 150, [BD_ACT_NAP] = 170,
        [BD_ACT_FLY] = 110, [BD_ACT_FEED] = 96, [BD_ACT_POKE] = 68, [BD_ACT_PAT] = 66,
        [BD_ACT_BALL] = 108, [BD_ACT_DANCE] = 102, [BD_ACT_HELLO] = 78, [BD_ACT_COOK] = 160,
        [BD_ACT_BATH] = 148, [BD_ACT_BRUSH] = 102, [BD_ACT_BUBBLES] = 110, [BD_ACT_TUCK] = 140,
        [BD_ACT_STORY] = 138,
    };
    p->act = act;
    p->t = 0;
    p->clip = BD_CLIP_COUNT;           // whatever comes next begins at its first picture
    p->game = false;
    p->length = act != BD_ACT_STAND ? LENGTH[act] : p->form == BD_EGG ? 50 + pick(p, 70) : 24 + pick(p, 34);
    p->to_x = p->x;
    p->to_y = p->y;
    if (act == BD_ACT_WALK) {          // always a walk worth looking at: towards the farther side
        const bool right = p->x - p->lo < p->hi - p->x;
        const int far = right ? p->hi - p->x : p->x - p->lo;
        const int step = stride(p), most = far / step, way = (most + 1) / 2 + pick(p, most / 2 + 1);
        p->to_x = p->x + (right ? way : -way) * step;
        p->to_y = p->floor - pick(p, DEPTH + 1);
    }
    if (act != BD_ACT_STAND) p->last = act;
}

static void next_activity(bd_pet_t *p) {
    if (p->act != BD_ACT_STAND) {      // a short rest after everything
        bd_pet_start(p, BD_ACT_STAND);
        return;
    }
    uint8_t weight[BD_ACT_COUNT] = { 0 };
    if (p->form == BD_EGG) {
        weight[BD_ACT_WOBBLE] = 1;                            // an egg stays where it is and rocks a little
    } else {
        const bd_room_t room = p->room;
        weight[BD_ACT_WALK] = 12;
        weight[BD_ACT_JUMP] = 4;
        weight[BD_ACT_WAVE] = 4;
        weight[BD_ACT_SNACK] = room == BD_ROOM_KITCHEN && !p->hungry ? 8 : 0;   // stories come first
        weight[BD_ACT_READ] = room == BD_ROOM_LIVING ? 7 : room == BD_ROOM_BED ? 5 : 0;
        weight[BD_ACT_CHASE] = room == BD_ROOM_LIVING && !p->sleepy ? 5 : 0;
        weight[BD_ACT_NAP] = room == BD_ROOM_BED ? (p->sleepy ? 14 : 6) : p->sleepy && room == BD_ROOM_LIVING ? 6 : 0;
        weight[BD_ACT_DANCE] = room == BD_ROOM_LIVING || room == BD_ROOM_KITCHEN ? 3 : 0;
        weight[BD_ACT_BUBBLES] = room == BD_ROOM_BATH ? 9 : 0;
        weight[BD_ACT_FLY] = p->form == BD_SUPER ? 5 : 0;
    }
    if (p->last != BD_ACT_WALK && p->form != BD_EGG) weight[p->last] = 0;          // variety
    int sum = 0;
    for (int i = 0; i < BD_ACT_COUNT; i++) sum += weight[i];
    int n = pick(p, sum), act = 0;
    while (n >= weight[act]) n -= weight[act++];
    bd_pet_start(p, (bd_act_t)act);
}

bool bd_pet_play(bd_pet_t *p) {
    if (p->act >= BD_ACT_FIRST_GAME && p->game && p->t < 12) return false;
    static const bd_act_t GAMES[2][BD_ROOM_COUNT][4] = {      // STAND fills up the shorter lists
        { { BD_ACT_POKE, BD_ACT_PAT },                        // an egg only feels hands and a warm quilt
          { BD_ACT_POKE, BD_ACT_PAT },
          { BD_ACT_POKE, BD_ACT_PAT },
          { BD_ACT_TUCK, BD_ACT_PAT } },
        { { BD_ACT_BALL, BD_ACT_DANCE, BD_ACT_POKE, BD_ACT_HELLO },
          { BD_ACT_FEED, BD_ACT_COOK, BD_ACT_PAT },
          { BD_ACT_BATH, BD_ACT_BRUSH, BD_ACT_BUBBLES },
          { BD_ACT_TUCK, BD_ACT_STORY, BD_ACT_PAT } },
    };
    bd_act_t act;
    do act = GAMES[p->form != BD_EGG][p->room][pick(p, 4)];
    while (act == BD_ACT_STAND || act == p->last_game);
    p->last_game = act;
    bd_pet_start(p, act);
    p->game = true;
    return true;
}

void bd_pet_enter(bd_pet_t *p, bd_room_t room) {
    p->room = room;
    p->x = (p->lo + p->hi) / 2;
    p->y = p->floor - DEPTH / 2;
    bd_pet_start(p, BD_ACT_STAND);
}

void bd_pet_init(bd_pet_t *p, bd_form_t form, int lo, int hi, int floor, uint32_t seed) {
    memset(p, 0, sizeof(*p));
    p->form = form;
    p->lo = lo;
    p->hi = hi;
    p->floor = floor;
    p->seed = seed;
    bd_pet_enter(p, BD_ROOM_LIVING);
    p->draw_x = p->x;
    p->draw_y = p->y;
}

// Turns, walks and turns back. Returns false when it has arrived.
static bool walk(bd_pet_t *p, int t) {
    const int dx = p->to_x - p->x;
    if (t < 4 || !dx) {
        if (dx) p->left = dx < 0;
        play(p, BD_CLIP_TURN);
        return dx || p->clip_t < ticks(p, BD_CLIP_TURN);
    }
    if (t % 5 == 0 && p->y != p->to_y) p->y += p->y < p->to_y ? 1 : -1;
    p->draw_y = p->y;
    stride_on(p, dx < 0 ? -1 : 1);
    return true;
}

// Makes room for something wide: steps towards the middle while it comes in.
static void to_middle(bd_pet_t *p, int margin) {
    const int x = clamp(p->x, margin, STAGE_W - margin);
    p->x += x > p->x + 1 ? 2 : x < p->x - 1 ? -2 : x - p->x;
    p->draw_x = p->x;
}

// Hops of joy after something nice.
static void joy(bd_pet_t *p, int k) {
    play(p, BD_CLIP_JOY);
    if (p->form == BD_EGG) p->draw_x += sway(k, 2);
}

// Rising soap bubbles beside the head.
static void froth(bd_pet_t *p, int first, int t) {
    for (int i = first; i < BD_PROPS; i++) {
        const int k = (t + i * 13) % 39, side = i % 2 ? -1 : 1;
        put(p, i, k > 34 ? BD_PROP_POP : BD_PROP_BUBBLE, p->x + side * (19 + i * 3) + sway(k, 6) * 2, p->y - 28 - k);
    }
}

static void bubbles(bd_pet_t *p, int t) {
    // Three bubbles float in, one after the other; it hops up and pops each with its head.
    const int beat = 32, n = t / beat, k = t % beat, side = n % 2 ? -1 : 1, hit = 22;
    const int y = p->y - top(p) - 13;
    if (n < 3) {
        if (k < hit) put(p, 0, BD_PROP_BUBBLE, p->x + side * (hit - k) * 2, y + sway(k, 4));
        else if (k < hit + 5) put(p, 0, BD_PROP_POP, p->x, y);
        if (k == hit - 6) again(p, BD_CLIP_POP);
        play(p, k >= hit - 6 ? BD_CLIP_POP : BD_CLIP_IDLE);
        if (k == hit && p->game) p->cue = BD_CUE_POKE;
    } else joy(p, k);
}

static void game(bd_pet_t *p, int t) {
    const int side = p->x < STAGE_W / 2 ? 1 : -1;             // the roomier side of the stage
    switch (p->act) {
    case BD_ACT_FEED: {
        const int fall = 16, bite = t - fall, y = p->y - mouth(p) + 8;
        if (bite < 0) {
            play(p, BD_CLIP_REACH);
            put(p, 0, BD_PROP_SNACK, p->x, CEILING + (y - CEILING) * t * t / (fall * fall));
        } else if (bite < ticks(p, BD_CLIP_EAT)) {
            play(p, BD_CLIP_EAT);
            if (bite == 9 || bite == 20) p->cue = BD_CUE_MUNCH;
            p->talk = bite == 9;
        } else {
            const int k = bite - ticks(p, BD_CLIP_EAT);
            joy(p, k);
            hearts(p, k);
            if (p->spicy && k < 14) {
                put(p, 0, BD_PROP_FIRE, p->x + side * (8 + k / 2), p->y - mouth(p));
            }
        }
        break;
    }
    case BD_ACT_COOK: {
        // Stirs a pot in front of it, then tastes what it made.
        const int out = 84, taste = out + 10 + ticks(p, BD_CLIP_EAT);
        if (t < out + 10) {
            to_middle(p, 30);
            const int x = p->x - 6 + slide(p, t, out), y = p->y - 11;
            if (t < out) p->draw_y -= lift(p, 19);
            put(p, 1, BD_PROP_POT, x, y);
            if (t >= 12 && t < out) {
                put(p, 2, BD_PROP_STEAM, x - 17, y - 20 - t / 3 % 6);
                put(p, 3, BD_PROP_STEAM, x - 9, y - 22 - (t / 3 + 3) % 6);
            }
            play(p, t < 12 || t >= out ? BD_CLIP_IDLE : BD_CLIP_STIR);
            if (t == 12 || t == 48) p->cue = BD_CUE_BOUNCE;
            p->talk = t == 12;
        } else if (t < taste) {
            play(p, BD_CLIP_EAT);
            if (t == out + 19) p->cue = BD_CUE_MUNCH;
        } else {
            joy(p, t - taste);
            hearts(p, t - taste);
        }
        break;
    }
    case BD_ACT_BATH: {
        const int out = 116, up = lift(p, 23);
        to_middle(p, 36);
        if (t < out + 12) put(p, 0, BD_PROP_TUB, p->x + slide(p, t, out), p->y - 13);
        if (t >= 10 && t < out + 4) {                         // hops in and settles
            p->draw_y -= up + arc(t - 10, 10, 8);
            play(p, BD_CLIP_BATH);
            if (t >= 22 && t < out) froth(p, 1, t - 22);
        } else if (t >= out + 4) {
            joy(p, t - out - 4);
        } else play(p, BD_CLIP_IDLE);
        if (t == 20 || t == 64) p->cue = BD_CUE_SPLASH;
        p->talk = t == 20;
        break;
    }
    case BD_ACT_BRUSH: {
        const int k = t - 4;
        if (t < 74) {
            play(p, k < 0 ? BD_CLIP_IDLE : BD_CLIP_BRUSH);
            if (k > 6) for (int i = 1; i < 3; i++) {
                const int f = (k + i * 9) % 18;
                put(p, i, f > 14 ? BD_PROP_POP : BD_PROP_BUBBLE, p->x + (i % 2 ? -10 : 13), p->y - mouth(p) - f / 2);
            }
        } else {                                              // look, so shiny
            joy(p, t - 74);
            hearts(p, t - 74);
        }
        if (k == 0 || k == 32) p->cue = BD_CUE_SPLASH;
        p->talk = k == 0;
        break;
    }
    case BD_ACT_BUBBLES:
        p->talk = t == 0;
        bubbles(p, t);
        break;
    case BD_ACT_TUCK: {
        const int out = 112, up = lift(p, 31);
        to_middle(p, 34);
        if (t < out + 12) put(p, 0, BD_PROP_QUILT, p->x + slide(p, t, out), p->y - 14);
        if (t < out) {
            p->draw_y -= t < 6 ? 0 : up;
            play(p, t < 26 ? BD_CLIP_IDLE : BD_CLIP_SLEEP);
            if (t > 40) put(p, 1, BD_PROP_ZZZ, p->x + side * (20 + t % 42 / 12), p->y - top(p) - t % 42 / 4);
        } else {
            joy(p, t - out);
            hearts(p, t - out);
        }
        if (t == 12) p->cue = BD_CUE_LULLABY;
        p->talk = t == 12;
        break;
    }
    case BD_ACT_STORY:
        if (t == 0) p->cue = BD_CUE_HELLO;
        p->talk = t == 0;
        if (t < 110) {
            play(p, BD_CLIP_READ);
        } else {
            joy(p, t - 110);
            hearts(p, t - 110);
        }
        break;
    case BD_ACT_POKE: {
        const int since = t < 8 ? -1 : t < 19 ? t - 8 : t < 30 ? t - 19 : 99;       // last touch
        const int gap = t < 8 ? (8 - t) * 5 : t < 30 ? (since < 6 ? since * 3 : (11 - since) * 3) / 2
                                            : (t - 30) * 5;
        const int x = p->x + side * (24 + gap);
        if (x > -10 && x < STAGE_W + 10) {
            put(p, 0, side > 0 ? BD_PROP_POKE_L : BD_PROP_POKE_R, x, p->y - mouth(p) + 1);
        }
        if (since == 0) p->cue = BD_CUE_POKE;
        p->talk = t == 8;
        if (since >= 0 && since < 11) {
            if (since == 0) again(p, BD_CLIP_OOPS);
            play(p, BD_CLIP_OOPS);
            p->draw_x -= side * (5 - since / 2) / 2;
        } else if (t >= 19 + ticks(p, BD_CLIP_OOPS)) {
            play(p, BD_CLIP_GIGGLE);
            if (p->form == BD_EGG) p->draw_x += sway(t, 2);
        } else play(p, t < 8 ? BD_CLIP_IDLE : BD_CLIP_OOPS);
        break;
    }
    case BD_ACT_PAT:
        put(p, 0, BD_PROP_PAT, p->x + 4 + sway(t, 5) * 5, p->y - top(p) - 2 - (t < 6 ? (6 - t) * 3 : 0));
        if (t >= 6) {
            play(p, t < 46 ? BD_CLIP_PAT : BD_CLIP_GIGGLE);
            if (p->form == BD_EGG) p->draw_x += sway(t, 5);
            hearts(p, t - 12);
        } else play(p, BD_CLIP_IDLE);
        if (t == 6 || t == 30) p->cue = BD_CUE_PAT;
        p->talk = t == 6;
        break;
    case BD_ACT_BALL: {
        // Thrown in, headed three times, and off it goes on the other side.
        const int beat = 22, k = t - 14, hit = k / beat, head = p->y - top(p) - 8;
        int x = p->x, y = head;
        if (k < 0) {
            x += side * -k * 6;
            y -= arc(t + 14, 28, 9);
        } else if (hit < 3) {
            x += (hit % 2 ? -1 : 1) * arc(k % beat, beat, 6);
            y -= arc(k % beat, beat, 12);
        } else {
            x -= side * (k - 3 * beat) * 4;
            y -= arc(k - 3 * beat + 2, 30, 9);
        }
        if (x > -10 && x < STAGE_W + 10) put(p, 0, BD_PROP_BALL, x, y);
        if (k >= 0 && hit <= 3 && k % beat == 0) {
            p->cue = BD_CUE_BOUNCE;
            p->talk = hit == 0;
        }
        const int around = (k + beat / 2 + 4 * beat) % beat - beat / 2;            // -11..10
        const bool near = hit <= 3 && k > -6 && around > -5 && around < 9;
        if (near && around == -4) again(p, BD_CLIP_BUTT);
        if (near) play(p, BD_CLIP_BUTT);
        else if (t > p->length - 24) joy(p, t);
        else play(p, BD_CLIP_IDLE);
        break;
    }
    case BD_ACT_HELLO:
        if (t == 0) p->cue = BD_CUE_HELLO;
        p->talk = t == 0;
        play(p, t < ticks(p, BD_CLIP_JUMP) - 4 ? BD_CLIP_JUMP : BD_CLIP_WAVE);
        break;
    default:
        break;
    }
}

void bd_pet_tick(bd_pet_t *p) {
    const int t = p->t;
    p->left = p->left && (p->act == BD_ACT_WALK || p->act == BD_ACT_CHASE);
    p->draw_x = p->x;
    p->draw_y = p->y;
    p->talk = false;
    p->cue = BD_CUE_NONE;
    memset(p->prop, 0, sizeof(p->prop));

    switch (p->act) {
    case BD_ACT_STAND:                                        // breathes
        play(p, BD_CLIP_IDLE);
        break;
    case BD_ACT_WALK:
        if (!walk(p, t)) p->length = 0;
        break;
    case BD_ACT_JUMP:
        play(p, BD_CLIP_JUMP);
        break;
    case BD_ACT_WOBBLE:
        play(p, BD_CLIP_IDLE);
        p->draw_x += sway(t, 2) * 2;
        break;
    case BD_ACT_WAVE:
        p->talk = t == 0;
        play(p, BD_CLIP_WAVE);
        break;
    case BD_ACT_SNACK:
        if (t < ticks(p, BD_CLIP_EAT)) play(p, BD_CLIP_EAT);
        else joy(p, t);
        break;
    case BD_ACT_READ:
        p->talk = t == 0;
        play(p, t < 110 ? BD_CLIP_READ : BD_CLIP_JOY);
        break;
    case BD_ACT_CHASE: {
        // The butterfly crosses the room; the monster trots after it and hops at the end.
        const int fly = -8 + t;
        const bool there = fly < STAGE_W + 8;
        p->talk = t == 20;
        if (there) {
            put(p, 0, t / 3 % 2 ? BD_PROP_FLY1 : BD_PROP_FLY2, fly, p->y - top(p) - 12 + sway(t, 6) * 3);
            p->to_x = clamp(fly, p->lo, p->hi);
            const int away = p->to_x - p->x;
            // It finishes a step it has begun, and looks after the butterfly when it is close.
            const bool stepping = p->clip == BD_CLIP_WALK && p->clip_t % ticks(p, BD_CLIP_WALK) % (p->form == BD_BABY ? 9 : 8);
            const int dir = stepping ? (p->left ? -1 : 1) : away < 0 ? -1 : 1;
            const int room = dir < 0 ? p->x - p->lo : p->hi - p->x;
            if (stepping || ((away >= stride(p) || away <= -stride(p)) && room >= stride(p))) stride_on(p, dir);
            else {
                p->left = false;
                play(p, BD_CLIP_TURN);
            }
        } else {
            joy(p, t);
        }
        break;
    }
    case BD_ACT_NAP: {
        const int k = t % 42;
        p->talk = t == 0;
        play(p, BD_CLIP_SLEEP);
        put(p, 0, BD_PROP_ZZZ, p->x + (p->x < STAGE_W / 2 ? 1 : -1) * (21 + k / 12), p->y - top(p) + 4 - k / 4);
        break;
    }
    case BD_ACT_FLY: {
        const int up = t < 24 ? t : t > p->length - 24 ? p->length - t : 24;
        p->draw_y -= up / 2 + (up == 24 ? sway(t, 5) : 0);
        play(p, up < 2 ? BD_CLIP_IDLE : BD_CLIP_FLY);         // the wings beat
        if (t == 20) p->to_x = p->x < STAGE_W / 2 ? p->hi : p->lo;
        if (up == 24 && p->x != p->to_x) p->x += clamp(p->to_x - p->x, -1, 1);
        p->draw_x = p->x;
        break;
    }
    case BD_ACT_DANCE: {
        if (p->game && t == 0) p->cue = BD_CUE_DANCE;
        p->talk = t == 0;
        play(p, BD_CLIP_DANCE);
        for (int i = 0; i < 2; i++) {
            const int rise = (t + i * 14) % 28;
            put(p, i, BD_PROP_NOTE, p->x + (i ? 27 : -27) + sway(rise, 4), p->y - top(p) + 10 - rise / 2);
        }
        break;
    }
    default:
        game(p, t);
        break;
    }

    if (++p->t >= p->length) next_activity(p);
}
