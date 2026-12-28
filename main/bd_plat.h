// main/bd_plat.h - what the Tama Habit UI needs from its host.
// Implemented by main.c on the device and by sim/sim_main.c in the simulator.
// Every function is called from UI code with the LVGL lock held and must not block.
#pragma once

#include "bd_core.h"

typedef enum {
    BD_SFX_NONE = 0,
    BD_SFX_TICK,       // moving a selection
    BD_SFX_STAMP,      // the tick lands on the calendar
    BD_SFX_YUM,        // reward jingle
    BD_SFX_CHIRP,      // petting the monster
    BD_SFX_MORPH,      // growing...
    BD_SFX_FANFARE,    // ...grown
    BD_SFX_MUNCH,      // games with the monster
    BD_SFX_POKE,
    BD_SFX_PURR,
    BD_SFX_BOUNCE,
    BD_SFX_DANCE,
    BD_SFX_SPLASH,     // bathroom and bedroom
    BD_SFX_LULLABY,
    BD_SFX_DRUM1,      // the three drums of the band
    BD_SFX_DRUM2,
    BD_SFX_DRUM3,
    BD_SFX_COUNT,
} bd_sfx_t;

// Setting the clock up over Wi-Fi.
typedef enum {
    BD_WIFI_OFF = 0,
    BD_WIFI_STARTING,
    BD_WIFI_READY,     // the device's own network is up; a phone can open the page
    BD_WIFI_JOINING,   // trying the network that was entered
    BD_WIFI_REFUSED,   // could not join it; the page is still open for another try
    BD_WIFI_NO_TIME,   // joined, but no time server answered; the page is still open
    BD_WIFI_DONE,      // saved, and the clock is right
    BD_WIFI_FAULT,
} bd_wifi_t;

int64_t bd_plat_now(void);                    // local seconds, < 0 when the power was off
void    bd_plat_set_now(int64_t local_secs, bool sure);  // sure: from a person or the internet
int64_t bd_plat_confirmed(void);              // when the clock was last sure, 0 = never
bool    bd_plat_clock_busy(void);             // the internet is being asked right now
int64_t bd_plat_build_time(void);             // best guess on the very first start
bool    bd_plat_wifi_known(void);             // a network has been saved
void    bd_plat_wifi_setup(bool on);
bd_wifi_t   bd_plat_wifi_state(void);
const char *bd_plat_wifi_key(void);           // password of the device's own network
#define BD_WIFI_AP "TamaHabit"

struct bd_arcade;
bool    bd_plat_arcade_load(struct bd_arcade *arcade);         // false: nothing usable stored
void    bd_plat_arcade_save(const struct bd_arcade *arcade);   // like bd_plat_save()
void    bd_plat_save(const bd_save_t *save);  // copies the record and stores it soon
bool    bd_plat_storage_ok(void);              // false once loading or storing has failed
void    bd_plat_sfx(bd_sfx_t sfx);
int     bd_plat_battery(void);                // percent, -1 when unavailable
