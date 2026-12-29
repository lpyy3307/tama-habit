// main/bd_pet.h - what the monster on the home screen does: its own little activities and the
// games a key press starts. Pure C without LVGL; bd_ui.c draws the result after every tick.
#pragma once

#include "bd_art.h"
#include "bd_core.h"

#define BD_PET_TICK_MS 50
#define BD_PROPS       4

// The pictures of an egg that peeks. Everybody else plays the movements of assets/bd_moves.h.
enum { BD_EGG_OPEN = 0, BD_EGG_BLINK, BD_EGG_HAPPY };

typedef enum { BD_ROOM_LIVING = 0, BD_ROOM_KITCHEN, BD_ROOM_BATH, BD_ROOM_BED, BD_ROOM_COUNT } bd_room_t;

typedef enum {
    // on its own
    BD_ACT_STAND = 0, BD_ACT_WALK, BD_ACT_JUMP, BD_ACT_WOBBLE, BD_ACT_WAVE, BD_ACT_SNACK,
    BD_ACT_READ, BD_ACT_CHASE, BD_ACT_NAP, BD_ACT_FLY,
    // with the child; it also dances and pops bubbles on its own
    BD_ACT_FEED, BD_ACT_POKE, BD_ACT_PAT, BD_ACT_BALL, BD_ACT_DANCE, BD_ACT_HELLO,
    BD_ACT_COOK, BD_ACT_BATH, BD_ACT_BRUSH, BD_ACT_BUBBLES, BD_ACT_TUCK, BD_ACT_STORY,
    BD_ACT_COUNT,
} bd_act_t;
#define BD_ACT_FIRST_GAME BD_ACT_FEED

typedef enum {
    BD_PROP_NONE = 0, BD_PROP_SNACK, BD_PROP_BITTEN, BD_PROP_FIRE,
    BD_PROP_POKE_L,    // a finger pointing left, so it comes from the right
    BD_PROP_POKE_R,
    BD_PROP_PAT, BD_PROP_BALL, BD_PROP_NOTE, BD_PROP_ZZZ, BD_PROP_FLY1, BD_PROP_FLY2,
    BD_PROP_BOOK, BD_PROP_HEART, BD_PROP_TUB, BD_PROP_BUBBLE, BD_PROP_POP, BD_PROP_BRUSH,
    BD_PROP_POT, BD_PROP_SPOON, BD_PROP_STEAM, BD_PROP_QUILT,
    BD_PROP_COUNT,
} bd_prop_kind_t;

typedef struct { bd_prop_kind_t kind; int16_t x, y; } bd_prop_t;   // x, y: centre

typedef enum {
    BD_CUE_NONE = 0, BD_CUE_MUNCH, BD_CUE_POKE, BD_CUE_PAT, BD_CUE_BOUNCE, BD_CUE_DANCE,
    BD_CUE_HELLO, BD_CUE_SPLASH, BD_CUE_LULLABY,
} bd_cue_t;

typedef struct {
    // Result of the last tick
    uint8_t   pic;                     // picture of its size, or BD_EGG_*
    bool      left;                    // looks left: the picture is mirrored
    int       draw_x, draw_y;          // under the feet, including hops and shakes
    bd_prop_t prop[BD_PROPS];
    bool      talk;                    // set for one tick: say the line that fits `act`
    bd_cue_t  cue;                     // set for one tick: sound of a game
    // State
    bd_act_t  act;
    int       t, length;               // ticks into the activity, and when it ends
    int       x, y;                    // where it stands
    int       to_x, to_y;
    bd_clip_id_t clip;                 // the movement, and for how many ticks
    int       clip_t;
    int       lo, hi, floor;           // stage: range of x, and the lowest row for the feet
    bd_form_t form;
    bd_room_t room;                    // decides what it does and plays
    bool      sleepy, hungry, spicy;
    bool      game;                    // the child started this activity
    bd_act_t  last, last_game;
    uint32_t  seed;
} bd_pet_t;

// `spicy`: this one's snack makes it breathe a little fire. `hungry`: not read yet today.
// Lengths are dots of the 120 x 160 screen.
void bd_pet_init(bd_pet_t *p, bd_form_t form, int lo, int hi, int floor, uint32_t seed);
void bd_pet_start(bd_pet_t *p, bd_act_t act);
// Starts a random game that fits the room, never the same twice in a row. False while the last one just began.
bool bd_pet_play(bd_pet_t *p);
// Another room: whatever it was doing ends, and it stands in the middle.
void bd_pet_enter(bd_pet_t *p, bd_room_t room);
void bd_pet_tick(bd_pet_t *p);
