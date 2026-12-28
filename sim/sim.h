// sim/sim.h - simulator controls shared by the browser page and sim_test.c.
#pragma once

#include "bd_ui.h"

#include <stdint.h>

void      sim_init(double build_time);
void      sim_boot(int power_was_off);
void      sim_run(int ms);
void      sim_key(int key, int event);
void      sim_checkpoint(void);
void      sim_skip_days(int days);
void      sim_skip_hours(int hours);
double    sim_now(void);
double    sim_confirmed(void);
void      sim_restore_clock(double now, double confirmed);
int       sim_screen(void);
int       sim_total(void);
int       sim_save_count(void);
int       sim_flushes(void);
void      sim_set_battery(int percent);
void      sim_set_storage_ok(int ok);
void      sim_set_wifi(int state, int known);
int       sim_wifi_known(void);
uint8_t  *sim_nvs(void);
int       sim_nvs_size(void);
void      sim_nvs_set_valid(int valid);
int       sim_read_backup(const char *text);
uint8_t  *sim_backup(void);
int       sim_backup_total(void);
double    sim_backup_time(void);
void      sim_open_backup(void);
const char *sim_backup_name(int species);
uint8_t  *sim_own(void);
uint8_t  *sim_news(void);
int       sim_own_size(void);
int       sim_install(void);
int       sim_take_sfx(void);
int16_t  *sim_pcm(void);
int       sim_render_sfx(int sfx);
uint32_t *sim_rgba(void);
uint8_t  *sim_arcade(void);            // stored coins and best scores; all 0 = none
int       sim_arcade_size(void);
int       sim_arcade_saves(void);
int       sim_coins(void);
int       sim_bot(void);
