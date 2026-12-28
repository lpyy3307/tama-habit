// main/bd_games.h - the arcade: coins, and six little games for the three keys.
// Pure C without LVGL: a game only fills a list of things to draw, and bd_ui.c shows it.
// Games think in the 240 x 320 pixels of the panel; bd_ui.c halves that into dots.
//
// To add a game: write its functions in bd_games.c and add one line to BD_GAMES. The picker,
// coins, clock, pause, best score and sound come with it.
#pragma once

#include "bd_plat.h"
#include "bd_ui.h"

// ------------------------------------------------------------------------------------ coins

#define BD_COINS_PER_DAY  3                // for every day that is ticked
#define BD_COINS_MAX      9                // more are not saved up
#define BD_ROUND_TICKS    1200             // one coin plays for a minute (50 ms ticks)
#define BD_BEST_MAX       16               // room for games to come in the stored record
#define BD_ROUNDS_MAX     8                // and in memory; raise it with the ninth game

// Kept apart from the record, so nothing here can ever harm the ticks.
typedef struct bd_arcade {
    uint8_t  version;
    uint8_t  coins;
    uint8_t  spare[2];
    int32_t  paid_day;                     // newest day that brought coins...
    uint32_t paid;                         // ...bit n: so did the day n before it
    uint16_t best[BD_BEST_MAX];
} bd_arcade_t;

#define BD_ARCADE_VERSION 1

// A new arcade starts with a day's worth of coins; days ticked before it came bring none.
void bd_arcade_init(bd_arcade_t *a, const bd_save_t *s, int32_t today);
bool bd_arcade_valid(const bd_arcade_t *a);
// Coins for a tick. A day pays once, however often its tick is taken away and set again.
int  bd_arcade_pay(bd_arcade_t *a, int32_t day);

// ------------------------------------------------------------------------------------ games

typedef enum {
    BD_IT_NONE = 0,
    BD_IT_BOX,                             // w, h, radius, colour, dark outline
    BD_IT_FLAT,                            // the same without the outline
    BD_IT_PAL,                             // the child's own monster, small
    BD_IT_SNACK,                           // what it likes to eat
    BD_IT_STAR, BD_IT_NOTE, BD_IT_UP, BD_IT_DOWN,
    BD_IT_MARBLE,                          // n = colour
    BD_IT_SMALL, BD_IT_TEXT, BD_IT_BIG,    // str in a line w wide
} bd_it_kind_t;

typedef struct {
    int16_t  x, y, w, h;                   // x, y: centre
    uint32_t color;
    uint8_t  kind, n, radius;
    char     str[21];
} bd_it_t;

#define BD_ITS 24                          // things on screen at once

typedef struct {
    uint8_t  game;
    bool     live;                         // started and not over
    int16_t  left;                         // ticks
    int16_t  score;
    uint32_t seed;
    bd_sfx_t cue;                          // sound wanted since the last look
    int      count;
    bd_it_t  it[BD_ITS];
    union { int32_t align; uint8_t bytes[120]; } state;   // private to the game
} bd_round_t;

typedef struct {
    const char *name;
    const char *how[2];                    // two short lines
    const char *keys;                      // reminder while playing, or NULL
    bool        arrows;                    // UP and DOWN belong in front of it
    uint32_t    sky;
    void (*icon)(bd_round_t *r);           // a picture for the picker, 104 x 58
    void (*start)(bd_round_t *r);
    void (*key)(bd_round_t *r, bd_key_t key);
    void (*tick)(bd_round_t *r);
    void (*draw)(bd_round_t *r);           // in the space x 0..240, y 58..290
    int  (*bot)(const bd_round_t *r);      // plays by itself for tests: a key, or -1
} bd_game_t;

extern const bd_game_t BD_GAMES[];
extern const int BD_GAME_COUNT;

void bd_round_icon(bd_round_t *r, int game);
void bd_round_start(bd_round_t *r, int game, uint32_t seed);
void bd_round_key(bd_round_t *r, bd_key_t key);
void bd_round_tick(bd_round_t *r);         // clears `live` when the minute is over
