// sim/sim_main.c - host for the Tama Habit UI without hardware.
// Runs the very same main/bd_*.c sources as the firmware on LVGL 9.5.0 with the same 120 x 160
// dots, colour depth, partial draw buffer and enlargement to the panel's 240 x 320 pixels. Built twice: to WebAssembly for the
// browser simulator and natively for sim/sim_test.c.
#include "sim.h"

#include "bd_games.h"
#include "bd_backup.h"
#include "bd_pixels.h"
#include "bd_plat.h"
#include "bd_synth.h"
#include "lvgl.h"
#include <string.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#define SIM_API EMSCRIPTEN_KEEPALIVE
#else
#define SIM_API
#endif

#define W (BD_W * BD_ZOOM)
#define H (BD_H * BD_ZOOM)
#define LINES 20                       // rows of dots drawn at once, as in main.c

static uint16_t  s_frame[W * H];
static uint32_t  s_rgba[W * H];
static uint32_t  s_ms;
static int64_t   s_clock = -1;         // local seconds at s_clock_ms
static uint32_t  s_clock_ms;
static int64_t   s_confirmed, s_build_time;
static bd_save_t s_nvs;                // what the device would keep in flash
static bd_own_t  s_own, s_news;         // typed names: kept, and arriving with an installation
static bd_own_t  s_backup_own;
static bd_save_t s_backup;             // the last backup code that was read
static bd_arcade_t s_nvs_arcade;       // the same for coins and best scores
static int       s_arcade_saves;
static bool      s_nvs_valid, s_storage_ok = true;
static bool      s_wifi_known;
static bd_wifi_t s_wifi;
static uint32_t  s_wifi_at, s_sync_at;  // when set-up was opened; when the internet time arrives
static int64_t   s_real;               // what the internet clock would say at s_real_ms
static uint32_t  s_real_ms;
static int       s_save_count, s_battery = 85, s_sfx, s_flushes;
static int16_t   s_pcm[BD_SYNTH_HZ * 4];

static uint32_t tick_ms(void) { return s_ms; }

static void flush(lv_display_t *disp, const lv_area_t *a, uint8_t *px) {
    const uint16_t *src = (const uint16_t *)px;
    const uint32_t stride = lv_draw_buf_width_to_stride((uint32_t)lv_area_get_width(a),
                                                        LV_COLOR_FORMAT_RGB565) / 2;
    const int w = (int)lv_area_get_width(a), h = (int)lv_area_get_height(a);
    bd_pixels_enlarge((uint16_t *)px, a->x1, a->y1, w, h, (int)stride);
    for (int y = 0; y < h * BD_ZOOM; y++, src += w * BD_ZOOM) {
        memcpy(&s_frame[(a->y1 * BD_ZOOM + y) * W + a->x1 * BD_ZOOM], src, (size_t)w * BD_ZOOM * sizeof(*src));
    }
    s_flushes++;
    lv_display_flush_ready(disp);
}

int64_t bd_plat_now(void) {
    return s_clock < 0 ? -1 : s_clock + (int64_t)(s_ms - s_clock_ms) / 1000;
}
void bd_plat_set_now(int64_t t, bool sure) {
    s_clock = t;
    s_confirmed = sure ? t : 0;
    s_clock_ms = s_ms;
}
int64_t bd_plat_confirmed(void) { return s_confirmed; }
bool bd_plat_clock_busy(void) { return s_sync_at != 0; }
bool bd_plat_wifi_known(void) { return s_wifi_known; }
bd_wifi_t bd_plat_wifi_state(void) { return s_wifi; }
const char *bd_plat_wifi_key(void) { return "20262026"; }
void bd_plat_wifi_setup(bool on) {
    s_wifi = on ? BD_WIFI_STARTING : BD_WIFI_OFF;
    s_wifi_at = on ? s_ms : 0;
}
// A pretend phone finishes the set-up by itself; a test can also dictate every state.
SIM_API void sim_set_wifi(int state, int known) {
    s_wifi = (bd_wifi_t)state;
    s_wifi_known = known;
    s_wifi_at = 0;
}
SIM_API int sim_wifi_known(void) { return s_wifi_known; }

static void internet(void) {
    if (s_sync_at && s_ms >= s_sync_at) {
        s_sync_at = 0;
        bd_plat_set_now(s_real + (int64_t)(s_ms - s_real_ms) / 1000, true);
    }
    if (!s_wifi_at) return;
    const uint32_t t = s_ms - s_wifi_at;
    s_wifi = t < 1200 ? BD_WIFI_STARTING : t < 7000 ? BD_WIFI_READY : t < 9000 ? BD_WIFI_JOINING : BD_WIFI_DONE;
    if (s_wifi != BD_WIFI_DONE) return;
    s_wifi_known = true;
    s_wifi_at = 0;
    if (s_clock >= 0) bd_plat_set_now(bd_plat_now(), true);
}
int64_t bd_plat_build_time(void) { return s_build_time; }
void bd_plat_save(const bd_save_t *save) {
    s_nvs = *save;
    s_nvs_valid = true;
    s_save_count++;
}
bool bd_plat_arcade_load(bd_arcade_t *arcade) {
    *arcade = s_nvs_arcade;
    return bd_arcade_valid(arcade);
}
void bd_plat_arcade_save(const bd_arcade_t *arcade) {
    s_nvs_arcade = *arcade;
    s_arcade_saves++;
}
SIM_API uint8_t *sim_arcade(void) { return (uint8_t *)&s_nvs_arcade; }
SIM_API int sim_arcade_size(void) { return (int)sizeof(s_nvs_arcade); }
SIM_API int sim_arcade_saves(void) { return s_arcade_saves; }
SIM_API int sim_coins(void) { return bd_ui_coins(); }
SIM_API int sim_bot(void) { return bd_ui_bot(); }
bool bd_plat_storage_ok(void) { return s_storage_ok; }
SIM_API void sim_set_storage_ok(int ok) { s_storage_ok = ok; }
void bd_plat_sfx(bd_sfx_t sfx) { s_sfx = sfx; }
int bd_plat_battery(void) { return s_battery; }

SIM_API void sim_init(double build_time) {
    // Only a quarter is for drawing; the rest is room for the enlarged picture.
    static uint8_t buffer[W * LINES * BD_ZOOM * 2] __attribute__((aligned(4)));
    s_build_time = (int64_t)build_time;
    lv_init();
    lv_tick_set_cb(tick_ms);
    lv_display_t *disp = lv_display_create(BD_W, BD_H);
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(disp, buffer, NULL, sizeof(buffer) / 4, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(disp, flush);
}

// Boots like the firmware: load the record; without a clock, guess and ask the internet if it can.
SIM_API void sim_boot(int power_was_off) {
    bd_save_t save;
    if (s_nvs_valid && bd_save_valid(&s_nvs)) save = s_nvs;
    else bd_save_init(&save);
    if (power_was_off) {
        s_real = bd_plat_now();
        s_real_ms = s_ms;
        s_sync_at = s_wifi_known && s_real >= 0 ? s_ms + 3000 : 0;
        s_clock = -1;
        s_confirmed = 0;
    }
    bd_ui_start(&save, &s_own);
}

SIM_API void sim_run(int ms) {
    for (int t = 0; t < ms; t += 5) {
        s_ms += 5;
        internet();
        lv_timer_handler();
    }
}
SIM_API void sim_key(int key, int event) { bd_ui_key((bd_key_t)key, (bd_key_ev_t)event); }
SIM_API void sim_checkpoint(void) { bd_ui_checkpoint(); }
SIM_API void sim_skip_days(int days) { if (s_clock >= 0) s_clock += (int64_t)days * 86400; }
SIM_API void sim_skip_hours(int hours) { if (s_clock >= 0) s_clock += (int64_t)hours * 3600; }
SIM_API double sim_now(void) { return (double)bd_plat_now(); }
SIM_API double sim_confirmed(void) { return (double)s_confirmed; }
SIM_API void sim_restore_clock(double now, double confirmed) {
    s_clock = (int64_t)now;
    s_clock_ms = s_ms;
    s_confirmed = (int64_t)confirmed;
}
SIM_API int sim_screen(void) { return bd_ui_screen(); }
SIM_API int sim_total(void) { return bd_total(bd_ui_save()); }
SIM_API int sim_save_count(void) { return s_save_count; }
SIM_API int sim_flushes(void) { return s_flushes; }
SIM_API void sim_set_battery(int percent) { s_battery = percent; }
SIM_API uint8_t *sim_nvs(void) { return (uint8_t *)&s_nvs; }
SIM_API int sim_nvs_size(void) { return (int)sizeof(s_nvs); }
SIM_API void sim_nvs_set_valid(int valid) { s_nvs_valid = valid; }

// Typed names, as the website writes them into the app file: fill sim_news(), then call sim_install().
SIM_API uint8_t *sim_own(void) { return (uint8_t *)&s_own; }
SIM_API uint8_t *sim_news(void) { return (uint8_t *)&s_news; }
SIM_API int sim_own_size(void) { return (int)sizeof(s_own); }
SIM_API int sim_install(void) {
    if (!s_nvs_valid) bd_save_init(&s_nvs);
    const bool ok = bd_own_merge(&s_own, &s_news, &s_nvs);
    s_nvs_valid = s_nvs_valid || ok;
    return ok;
}

// A backup is read first and only then, on request, put into the simulated flash.
SIM_API int sim_read_backup(const char *text) { return bd_backup_decode(text, &s_backup, &s_backup_own); }
SIM_API uint8_t *sim_backup(void) { return (uint8_t *)&s_backup; }
SIM_API int sim_backup_total(void) { return bd_total(&s_backup); }
SIM_API double sim_backup_time(void) { return (double)s_backup.last_seen; }
SIM_API const char *sim_backup_name(int species) { return s_backup_own.of[species].text; }
SIM_API void sim_open_backup(void) {
    s_nvs = s_backup;
    s_own = s_backup_own;
    s_nvs_valid = true;
}

SIM_API int sim_take_sfx(void) {
    const int sfx = s_sfx;
    s_sfx = BD_SFX_NONE;
    return sfx;
}
SIM_API int16_t *sim_pcm(void) { return s_pcm; }
SIM_API int sim_render_sfx(int sfx) {
    bd_synth_t synth;
    bd_synth_start(&synth, (bd_sfx_t)sfx);
    return (int)bd_synth_render(&synth, s_pcm, sizeof(s_pcm) / sizeof(s_pcm[0]));
}

SIM_API uint32_t *sim_rgba(void) {
    for (int i = 0; i < W * H; i++) {
        const uint32_t p = s_frame[i], r = p >> 11, g = (p >> 5) & 63, b = p & 31;
        s_rgba[i] = 0xFF000000u | ((b << 3 | b >> 2) << 16) | ((g << 2 | g >> 4) << 8) |
                    (r << 3 | r >> 2);
    }
    return s_rgba;
}
