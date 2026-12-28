// main/main.c - Tama Habit on the FoloToy AI Passport.
//
// Tasks:
//   LVGL port task  renders and runs the UI timer (bd_ui.c)
//   app_input       takes key events from a queue, drives the UI, handles dimming and sleep
//   app_worker      everything slow: stores the record in NVS, plays tunes, reads the battery
//   app_net         only when needed: fetches the time over Wi-Fi (bd_net.c)
// Button callbacks only enqueue. UI code calls the bd_plat_* functions below while holding the
// LVGL lock, so those only copy data and notify the worker.
#include "bd_games.h"
#include "bd_net.h"
#include "bd_pixels.h"
#include "bd_plat.h"
#include "bd_synth.h"
#include "bd_ui.h"
#include "key_guard.h"

#include "bsp_audio.h"
#include "bsp_battery.h"
#include "bsp_button.h"
#include "bsp_display.h"
#include "bsp_i2c.h"
#include "bsp_pins.h"

#include "driver/usb_serial_jtag.h"
#include "esp_attr.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_ops.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "lvgl.h"
#include "nvs.h"
#include "nvs_flash.h"
#include <stdio.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>

static const char *TAG = "tama_habit";

#define NVS_NAMESPACE     "book_monsters"    // the first name of the app; a change would lose the ticks
#define NVS_KEY           "record"
#define NVS_KEY_ARCADE    "arcade"           // coins and best scores, never mixed with the ticks
#define NVS_KEY_NAMES     "names"            // typed on the website, see bd_own.h
#define INPUT_QUEUE_DEPTH 8
#define DIM_AFTER_MS      45000       // no key: dim, long enough to talk about a question
#define SLEEP_AFTER_MS    90000       // no key: deep sleep, any function key wakes
#define BRIGHT_PERCENT    85
#define DIM_PERCENT       15
#define VOLUME_PERCENT    60
#define BATTERY_PERIOD_MS 30000
#define CLOCK_FRESH_SECS  (6 * 3600)  // asleep the clock drifts: check it again after this
#define CLOCK_RETRY_MS    (10 * 60 * 1000)
#define KEY_GUARD_MAX_US  (10LL * 1000 * 1000)

typedef struct {
    bsp_btn_t btn;
    bsp_btn_ev_t event;
} input_event_t;

enum { WORK_SAVE = 1 << 0, WORK_SFX = 1 << 1, WORK_STOP = 1 << 2, WORK_ARCADE = 1 << 3 };

static QueueHandle_t     s_input_queue;
static TaskHandle_t      s_worker;
static SemaphoreHandle_t s_worker_stopped;
static volatile bool     s_input_ready;
static key_guard_t       s_key_guard;

// Handed from the UI to the worker under s_lock.
static portMUX_TYPE  s_lock = portMUX_INITIALIZER_UNLOCKED;
static bd_save_t     s_pending;
static bd_arcade_t   s_pending_arcade;
static bd_arcade_t   s_loaded_arcade; // version 0 = nothing usable
static volatile int  s_pending_sfx;
static volatile int  s_soc = -1;
static volatile bool s_storage_ok = true;
static bd_own_t      s_own;           // names typed on the website; written only before the UI starts
static bd_save_t     s_loaded;        // read once by app_input when it builds the first screen

// ------------------------------------------------------------------------------------ clock
//
// The system time holds local seconds. It keeps running in deep sleep but restarts from 1970
// when the power switch is used. RTC memory remembers when the internet or a person last set it;
// 0 means that it runs on a guess.

#define CLOCK_MAGIC 0xB00CD4A6u

static RTC_NOINIT_ATTR struct {
    uint32_t magic;
    uint32_t check;
    int64_t  confirmed;
} s_rtc;

static uint32_t clock_check(int64_t t) {
    return CLOCK_MAGIC ^ (uint32_t)t ^ (uint32_t)((uint64_t)t >> 32) ^ 0x5A5A5A5Au;
}

static bool clock_known(void) {
    return s_rtc.magic == CLOCK_MAGIC && s_rtc.check == clock_check(s_rtc.confirmed);
}

int64_t bd_plat_now(void) {
    return clock_known() ? (int64_t)time(NULL) : -1;
}

int64_t bd_plat_confirmed(void) { return clock_known() ? s_rtc.confirmed : 0; }

void bd_plat_set_now(int64_t local_secs, bool sure) {
    const struct timeval tv = { .tv_sec = (time_t)local_secs };
    settimeofday(&tv, NULL);
    s_rtc.confirmed = sure ? local_secs : 0;
    s_rtc.check = clock_check(s_rtc.confirmed);
    s_rtc.magic = CLOCK_MAGIC;
}

bool bd_plat_clock_busy(void) { return bd_net_syncing(); }
bool bd_plat_wifi_known(void) { return bd_net_known(); }
void bd_plat_wifi_setup(bool on) { bd_net_setup(on); }
bd_wifi_t bd_plat_wifi_state(void) { return bd_net_state(); }
const char *bd_plat_wifi_key(void) { return bd_net_key(); }

int64_t bd_plat_build_time(void) {
    char month[4] = "";
    int day = 0, year = 0, hour = 0;
    sscanf(__DATE__, "%3s %d %d", month, &day, &year);
    sscanf(__TIME__, "%d", &hour);
    for (int m = 0; m < 12; m++) {
        if (strncmp(month, BD_MONTHS[m], 3) == 0) {
            return (int64_t)bd_day_from_date(year, m + 1, day) * 86400 + hour * 3600;
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------------- storage

static void storage_load(bd_save_t *save) {
    // Deliberately no automatic erase: a failure is shown on the home screen instead of
    // silently replacing months of ticks with an empty calendar.
    bd_save_init(save);
    esp_err_t e = nvs_flash_init();
    nvs_handle_t h;
    if (e == ESP_OK) e = nvs_open(NVS_NAMESPACE, NVS_READONLY, &h);
    if (e == ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGI(TAG, "No record yet: starting with a new egg");
        return;
    }
    if (e == ESP_OK) {
        bd_save_t stored;
        size_t size = sizeof(stored);
        e = nvs_get_blob(h, NVS_KEY, &stored, &size);
        nvs_close(h);
        if (e == ESP_ERR_NVS_NOT_FOUND) return;
        if (e == ESP_OK && size == sizeof(stored) && bd_save_valid(&stored)) {
            *save = stored;
            ESP_LOGI(TAG, "Record loaded: %d days, habit %d", bd_total(save), save->habit);
            return;
        }
        if (e == ESP_OK) e = ESP_ERR_INVALID_VERSION;
    }
    s_storage_ok = false;
    ESP_LOGE(TAG, "Record could not be loaded (%s); nothing will be overwritten", esp_err_to_name(e));
}

static void storage_write(void) {
    static bd_save_t copy;                 // worker only; too large for its stack
    portENTER_CRITICAL(&s_lock);
    copy = s_pending;
    portEXIT_CRITICAL(&s_lock);
    if (!s_storage_ok) return;
    nvs_handle_t h;
    esp_err_t e = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &h);
    if (e == ESP_OK) {
        e = nvs_set_blob(h, NVS_KEY, &copy, sizeof(copy));
        if (e == ESP_OK) e = nvs_commit(h);
        nvs_close(h);
    }
    if (e != ESP_OK) {
        s_storage_ok = false;
        ESP_LOGE(TAG, "Record could not be stored: %s", esp_err_to_name(e));
    }
}

// The website writes typed names here, into its copy of the app file, right after the mark.
static const struct { char mark[16]; bd_own_t names; } s_inbox __attribute__((used, aligned(16))) = { "TAMA-NAMES-HERE", { 0 } };

static void names_load(void) {
    nvs_handle_t h;
    size_t size = sizeof(s_own);
    if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &h) == ESP_OK) {
        const esp_err_t e = nvs_get_blob(h, NVS_KEY_NAMES, &s_own, &size);
        nvs_close(h);
        if (e != ESP_OK || size != sizeof(s_own) || !bd_own_valid(&s_own)) memset(&s_own, 0, sizeof(s_own));
    }
    const bd_own_t *news = &s_inbox.names;
    __asm__ volatile("" : "+r"(news));                         // not the zeros that the compiler sees
    if (!s_storage_ok || !bd_own_merge(&s_own, news, &s_loaded)) return;
    esp_err_t e = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &h);
    if (e == ESP_OK) {
        // The record first: if the power fails in between, the names are merged again next time.
        e = nvs_set_blob(h, NVS_KEY, &s_loaded, sizeof(s_loaded));
        if (e == ESP_OK) e = nvs_set_blob(h, NVS_KEY_NAMES, &s_own, sizeof(s_own));
        if (e == ESP_OK) e = nvs_commit(h);
        nvs_close(h);
    }
    ESP_LOGI(TAG, "Typed names taken over: %s", esp_err_to_name(e));
}

void bd_plat_save(const bd_save_t *save) {
    portENTER_CRITICAL(&s_lock);
    s_pending = *save;
    portEXIT_CRITICAL(&s_lock);
    if (s_worker) xTaskNotify(s_worker, WORK_SAVE, eSetBits);
}

// Coins are only for fun: when they cannot be read a new arcade opens, and when they cannot be
// stored the home screen does not raise the alarm that is meant for the ticks.
static void arcade_load(void) {
    nvs_handle_t h;
    size_t size = sizeof(s_loaded_arcade);
    if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &h) != ESP_OK) return;
    if (nvs_get_blob(h, NVS_KEY_ARCADE, &s_loaded_arcade, &size) != ESP_OK ||
        size != sizeof(s_loaded_arcade)) memset(&s_loaded_arcade, 0, sizeof(s_loaded_arcade));
    nvs_close(h);
}

static void arcade_write(void) {
    portENTER_CRITICAL(&s_lock);
    const bd_arcade_t copy = s_pending_arcade;
    portEXIT_CRITICAL(&s_lock);
    if (!s_storage_ok) return;
    nvs_handle_t h;
    esp_err_t e = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &h);
    if (e == ESP_OK) {
        e = nvs_set_blob(h, NVS_KEY_ARCADE, &copy, sizeof(copy));
        if (e == ESP_OK) e = nvs_commit(h);
        nvs_close(h);
    }
    if (e != ESP_OK) ESP_LOGW(TAG, "Coins could not be stored: %s", esp_err_to_name(e));
}

bool bd_plat_arcade_load(bd_arcade_t *arcade) {
    *arcade = s_loaded_arcade;
    return bd_arcade_valid(arcade);
}

void bd_plat_arcade_save(const bd_arcade_t *arcade) {
    portENTER_CRITICAL(&s_lock);
    s_pending_arcade = *arcade;
    portEXIT_CRITICAL(&s_lock);
    if (s_worker) xTaskNotify(s_worker, WORK_ARCADE, eSetBits);
}

bool bd_plat_storage_ok(void) { return s_storage_ok; }
int bd_plat_battery(void) { return s_soc; }

void bd_plat_sfx(bd_sfx_t sfx) {
    s_pending_sfx = sfx;
    if (s_worker) xTaskNotify(s_worker, WORK_SFX, eSetBits);
}

// --------------------------------------------------------------------------------- display

// LVGL draws 120 x 160 dots; here they become 240 x 320 pixels, in the buffer they were drawn in.
static void enlarge_flush(lv_display_t *disp, const lv_area_t *area, uint8_t *px) {
    const int w = (int)lv_area_get_width(area), h = (int)lv_area_get_height(area);
    const uint32_t stride = lv_draw_buf_width_to_stride((uint32_t)w, LV_COLOR_FORMAT_RGB565);
    bd_pixels_enlarge((uint16_t *)px, area->x1, area->y1, w, h, (int)(stride / sizeof(uint16_t)));
    lv_draw_sw_rgb565_swap(px, (uint32_t)(w * h * BD_ZOOM * BD_ZOOM));      // the panel is big-endian
    const esp_err_t e = esp_lcd_panel_draw_bitmap(bsp_display_panel(), area->x1 * BD_ZOOM, area->y1 * BD_ZOOM,
                                                  (area->x2 + 1) * BD_ZOOM, (area->y2 + 1) * BD_ZOOM, px);
    // The port reports the end of the transfer to LVGL; without a transfer nobody else would.
    if (e != ESP_OK) lv_display_flush_ready(disp);
}

// Takes over the display that the BSP has set up for full-size drawing.
static bool pixel_art_display(lv_display_t *disp) {
    if (!disp || !bsp_lvgl_lock(1000)) return false;
    // The BSP's last callback blackens the corners of a 240 x 320 picture; bd_pixels.c does it here.
    lv_display_delete_event(disp, lv_display_get_event_count(disp) - 1);
    const lv_draw_buf_t *buf = lv_display_get_buf_active(disp);
    lv_display_set_buffers(disp, buf->data, NULL, buf->data_size / (BD_ZOOM * BD_ZOOM), LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(disp, enlarge_flush);
    lv_display_set_resolution(disp, BD_W, BD_H);
    bsp_lvgl_unlock();
    return true;
}

// ----------------------------------------------------------------------------------- worker

static void play(bd_synth_t *synth, bool *playing) {
    static int16_t pcm[256];
    const size_t n = bd_synth_render(synth, pcm, sizeof(pcm) / sizeof(pcm[0]));
    if (n == 0) {
        *playing = false;
        return;
    }
    memset(pcm + n, 0, sizeof(pcm) - n * sizeof(pcm[0]));
    if (bsp_audio_write(pcm, sizeof(pcm)) != ESP_OK) *playing = false;
}

static void worker_task(void *arg) {
    (void)arg;
    // Both share the I2C bus and may be slow, so they start here, after the first screen.
    const bool battery = bsp_battery_init() == ESP_OK;
    if (battery) s_soc = bsp_battery_soc();
    bool audio = bsp_audio_init() == ESP_OK &&
                 bsp_audio_set_format(BD_SYNTH_HZ, 16, 1) == ESP_OK;
    if (audio) bsp_audio_set_volume(VOLUME_PERCENT);
    ESP_LOGI(TAG, "Battery %s, audio %s, free heap %u, minimum %u, largest block %u",
             battery ? "ok" : "missing", audio ? "ok" : "missing",
             (unsigned)esp_get_free_heap_size(), (unsigned)esp_get_minimum_free_heap_size(),
             (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));

    bd_synth_t synth;
    bool playing = false;
    for (;;) {
        uint32_t work = 0;
        // While a tune plays, bsp_audio_write() paces the loop; a new request interrupts it.
        xTaskNotifyWait(0, UINT32_MAX, &work, playing ? 0 : pdMS_TO_TICKS(BATTERY_PERIOD_MS));
        if (work & WORK_SAVE) storage_write();     // first: the ticks matter more than sound
        if (work & WORK_ARCADE) arcade_write();
        if (work & WORK_STOP) break;
        if ((work & WORK_SFX) && audio) {
            bd_synth_start(&synth, (bd_sfx_t)s_pending_sfx);
            playing = true;
        }
        if (playing) play(&synth, &playing);
        else if (battery && !work) s_soc = bsp_battery_soc();
    }
    xSemaphoreGive(s_worker_stopped);
    for (;;) vTaskSuspend(NULL);
}

// ------------------------------------------------------------------------------------ sleep

static void warn(const char *step, esp_err_t e) {
    if (e != ESP_OK) ESP_LOGW(TAG, "Sleep continues, %s failed: %s", step, esp_err_to_name(e));
}

// Stores the record, shuts every peripheral down in the order the BSP requires and sleeps until
// a function key pulls GPIO0 low. Returns only if a key is held or work could not be stopped.
static void go_to_sleep(void) {
    const int mv = bsp_button_read_mv();
    if (mv >= 0 && mv < BSP_BTN_MV_RELEASED_MIN) return;       // would wake again at once
    if (bd_net_active()) return;                               // the radio finishes first
    if (!bsp_lvgl_lock(1000)) return;
    bd_ui_checkpoint();
    bsp_lvgl_unlock();
    xTaskNotify(s_worker, WORK_STOP, eSetBits);
    if (xSemaphoreTake(s_worker_stopped, pdMS_TO_TICKS(8000)) != pdTRUE) {
        ESP_LOGE(TAG, "Worker did not stop; restarting");
        esp_restart();
    }

    // From here on the button and bus hand-over is final: any way out is a restart.
    int level = 0;
    if (bsp_button_prepare_deep_sleep(&level) != ESP_OK) esp_restart();
    // The first argument is a pin mask, not a pin number.
    if (esp_deep_sleep_enable_gpio_wakeup(1ULL << BSP_BTN_GPIO, ESP_GPIO_WAKEUP_GPIO_LOW) != ESP_OK) {
        ESP_LOGE(TAG, "No wake source; restarting instead of sleeping forever");
        esp_restart();
    }
    warn("CW2017", bsp_battery_sleep());
    warn("ES8311", bsp_audio_sleep());
    warn("I2S pins", bsp_audio_prepare_deep_sleep());
    warn("I2C pins", bsp_i2c_prepare_deep_sleep());
    if (!bsp_lvgl_lock(1000)) esp_restart();                   // finishes the current flush
    warn("ST7789", bsp_display_prepare_deep_sleep());
    esp_deep_sleep_start();
    esp_restart();
}

// ------------------------------------------------------------------------------------ input

// Runs in the shared esp_timer task: enqueue only.
static void on_key(bsp_btn_t btn, bsp_btn_ev_t ev, void *user) {
    (void)user;
    // The key that woke the board is still down while it boots; ignore it until released.
    if (key_guard_consume(&s_key_guard, ev == BSP_BTN_RELEASE, esp_timer_get_time())) return;
    if (!s_input_ready) return;
    const input_event_t input = { .btn = btn, .event = ev };
    (void)xQueueSend(s_input_queue, &input, 0);
}

static bool translate(const input_event_t *in, bd_key_t *key, bd_key_ev_t *event) {
    *key = in->btn == BSP_BTN_UP ? BD_KEY_UP : in->btn == BSP_BTN_DOWN ? BD_KEY_DOWN : BD_KEY_OK;
    switch (in->event) {
    case BSP_BTN_PRESS:  *event = BD_EV_PRESS; return true;
    case BSP_BTN_CLICK:
    case BSP_BTN_DOUBLE: *event = BD_EV_CLICK; return true;    // an eager double press is one OK
    case BSP_BTN_LONG:   *event = BD_EV_LONG;  return true;
    default: return false;
    }
}

// Building screens needs more stack than the 3.5 KB main task has, so it happens in app_input;
// rendering stays in the LVGL task.
static void first_screen(void) {
    if (!bsp_lvgl_lock(5000)) return;
    bd_ui_start(&s_loaded, &s_own);
    bsp_lvgl_unlock();
    vTaskDelay(pdMS_TO_TICKS(150));                            // let it draw before the light
    bsp_display_backlight(BRIGHT_PERCENT);
}

static bool clock_stale(void) {
    const int64_t now = bd_plat_now(), sure = bd_plat_confirmed();
    return bd_clock_doubtful(now, sure) || now - sure > CLOCK_FRESH_SECS;
}

static void input_task(void *arg) {
    (void)arg;
    if (clock_stale()) bd_net_sync();                          // before the first key can count
    first_screen();
    s_input_ready = true;
    TickType_t last_key = xTaskGetTickCount(), last_sync = last_key;
    bool dimmed = false;
    for (;;) {
        input_event_t input;
        if (xQueueReceive(s_input_queue, &input, pdMS_TO_TICKS(500)) == pdTRUE) {
            last_key = xTaskGetTickCount();
            if (dimmed) {
                bsp_display_backlight(BRIGHT_PERCENT);
                dimmed = false;
            }
            bd_key_t key;
            bd_key_ev_t event;
            if (translate(&input, &key, &event) && bsp_lvgl_lock(1000)) {
                bd_ui_key(key, event);
                bsp_lvgl_unlock();
            }
            continue;
        }
        if (bd_net_setup_open()) {                             // a grown-up is busy with a phone
            last_key = xTaskGetTickCount();
            continue;
        }
        if (xTaskGetTickCount() - last_sync > pdMS_TO_TICKS(CLOCK_RETRY_MS)) {
            last_sync = xTaskGetTickCount();
            if (clock_stale()) bd_net_sync();
        }
        const TickType_t idle = xTaskGetTickCount() - last_key;
        if (!dimmed && idle > pdMS_TO_TICKS(DIM_AFTER_MS)) {
            bsp_display_backlight(DIM_PERCENT);
            dimmed = true;
        }
        // Deep sleep drops the USB port, so stay up (dimmed) while a computer is connected.
        if (idle > pdMS_TO_TICKS(SLEEP_AFTER_MS) && !usb_serial_jtag_is_connected()) {
            go_to_sleep();
            last_key = xTaskGetTickCount();
        }
    }
}

// ------------------------------------------------------------------------------------- main

void app_main(void) {
    ESP_LOGI(TAG, "Tama Habit starting");
    if (esp_sleep_get_wakeup_causes() & (1u << ESP_SLEEP_WAKEUP_GPIO)) {
        key_guard_arm(&s_key_guard, esp_timer_get_time(), KEY_GUARD_MAX_US);
    }
    storage_load(&s_loaded);
    names_load();
    arcade_load();
    bd_net_init();

    bsp_i2c_init();
    if (bsp_display_init() != ESP_OK || !pixel_art_display(bsp_lvgl_init())) {
        ESP_LOGE(TAG, "Display failed; the app cannot run without it");
        return;
    }

    s_input_queue = xQueueCreate(INPUT_QUEUE_DEPTH, sizeof(input_event_t));
    s_worker_stopped = xSemaphoreCreateBinary();
    if (!s_input_queue || !s_worker_stopped ||
        xTaskCreate(worker_task, "app_worker", 4096, NULL, 6, &s_worker) != pdPASS) {
        ESP_LOGE(TAG, "Out of memory while starting");
        return;
    }

    const esp_err_t e = bsp_button_init(on_key, NULL);
    if (e != ESP_OK) ESP_LOGE(TAG, "Buttons failed: %s", esp_err_to_name(e));
    else if (s_key_guard.armed) {
        // A wake key released before the driver started never reports a release event.
        key_guard_sync_released(&s_key_guard, bsp_button_read_mv() >= BSP_BTN_MV_RELEASED_MIN);
    }
    if (xTaskCreate(input_task, "app_input", 6144, NULL, 5, NULL) != pdPASS) {
        ESP_LOGE(TAG, "Out of memory while starting input");
    }
}
