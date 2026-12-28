// main/bd_ui.h - Tama Habit screens. Call everything with the LVGL lock held.
#pragma once

#include "bd_core.h"
#include "bd_own.h"
#include "bd_pet.h"

typedef enum { BD_KEY_UP = 0, BD_KEY_DOWN, BD_KEY_OK } bd_key_t;
typedef enum { BD_EV_PRESS = 0, BD_EV_CLICK, BD_EV_LONG } bd_key_ev_t;

typedef enum {
    BD_SCR_NONE = 0,
    BD_SCR_CLOCK,      // set by hand, only from the settings
    BD_SCR_HOME,
    BD_SCR_STAMP,      // the tick lands on today's cell
    BD_SCR_EVOLVE,
    BD_SCR_NAME,
    BD_SCR_REWARD,
    BD_SCR_CALENDAR,
    BD_SCR_ALBUM,      // one monster of the collection and its growth steps
    BD_SCR_SETTINGS,
    BD_SCR_EGG,        // choose the next egg by its riddle
    BD_SCR_BACKUP,     // the record as a QR code
    BD_SCR_LANG,
    BD_SCR_WIFI,       // a grown-up connects the clock to the internet
    BD_SCR_BOOK,       // the collection: monsters and things to wear
    BD_SCR_GIFT,       // a present, first wrapped, then opened
    BD_SCR_THING,      // trying on something from the collection
    BD_SCR_JAR,        // one marble for every tick
    BD_SCR_GARDEN,     // four months at a glance: one plant for every week
    BD_SCR_COINS,      // coins for a ticked day
    BD_SCR_ARCADE,     // choose a game
    BD_SCR_GAME,       // before, during and after a round
    BD_SCR_HABIT,      // a grown-up chooses what a tick stands for
} bd_screen_t;

// Takes over the stored record and shows the first screen. The typed names must stay where they are.
void bd_ui_start(const bd_save_t *save, const bd_own_t *own);
void bd_ui_key(bd_key_t key, bd_key_ev_t event);
// Stores the record with the current time; call before sleeping so that the first guess after a
// power-off is a sensible day.
void bd_ui_checkpoint(void);

// Read-only views for the simulator and its tests.
bd_screen_t      bd_ui_screen(void);
bool             bd_ui_playing(void);  // a game with the monster is running
bd_room_t        bd_ui_room(void);     // the room that home shows
const bd_save_t *bd_ui_save(void);
int              bd_ui_coins(void);
int              bd_ui_bot(void);      // the key a game would like now, or -1: for tests
