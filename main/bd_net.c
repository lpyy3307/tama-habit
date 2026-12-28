// main/bd_net.c - see bd_net.h.
//
// One task owns the radio. bd_net_sync() and bd_net_setup() only set a wish and wake it; it
// brings Wi-Fi up, does the job, takes everything down again and frees the memory. The network
// password is never logged, and it is saved only after it has worked.
#include "bd_net.h"
#include "bd_lang.h"
#include "bd_portal.h"

#include "bsp_display.h"

#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_random.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "esp_wifi_default.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "lwip/netdb.h"
#include "lwip/sockets.h"
#include "nvs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const char *TAG = "bd_net";

#define NVS_NAMESPACE  "bd_wifi"
#define SETUP_LIMIT_US (10LL * 60 * 1000 * 1000)
#define JOIN_TIMEOUT   pdMS_TO_TICKS(12000)
#define NETWORKS       12
#define FORM_LIMIT     480             // 32 + 32 + 64 characters, all escaped, plus the names
#define PAGE_URL       "http://192.168.4.1/"

typedef struct { char ssid[33], pass[65]; } network_t;

enum { BIT_IP = 1 << 0, BIT_LOST = 1 << 1 };

static TaskHandle_t       s_task;
static EventGroupHandle_t s_bits;
static volatile bool      s_want_sync, s_want_setup, s_active, s_syncing, s_submitted;
static volatile bd_wifi_t s_state;
static volatile unsigned  s_request;   // tells a closed and reopened set-up from the same one
static volatile bool      s_known;
static network_t          s_saved;     // net task only, after bd_net_init()
static network_t          s_entered;   // written by the web server while !s_submitted
static char               s_key[9];
static char               s_found[NETWORKS][33];
static int                s_found_count;

// ------------------------------------------------------------------------------- saved network

void bd_net_init(void) {
    nvs_handle_t h;
    if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &h) != ESP_OK) return;
    size_t ssid = sizeof(s_saved.ssid), pass = sizeof(s_saved.pass);
    s_known = nvs_get_str(h, "ssid", s_saved.ssid, &ssid) == ESP_OK && s_saved.ssid[0] &&
              nvs_get_str(h, "pass", s_saved.pass, &pass) == ESP_OK;
    nvs_close(h);
}

static esp_err_t remember(const network_t *n) {
    nvs_handle_t h;
    esp_err_t e = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &h);
    if (e != ESP_OK) return e;
    e = nvs_set_str(h, "ssid", n->ssid);
    if (e == ESP_OK) e = nvs_set_str(h, "pass", n->pass);
    if (e == ESP_OK) e = nvs_commit(h);
    nvs_close(h);
    return e;
}

// --------------------------------------------------------------------------------------- radio

static esp_netif_t *s_sta, *s_ap;
static bool s_wifi_ready, s_wifi_started;

static void on_event(void *arg, esp_event_base_t base, int32_t id, void *data) {
    (void)arg;
    if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        xEventGroupSetBits(s_bits, BIT_IP);
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGI(TAG, "Not connected, reason %d", ((wifi_event_sta_disconnected_t *)data)->reason);
        xEventGroupSetBits(s_bits, BIT_LOST);
    }
}

static void radio_down(void) {
    if (s_wifi_started) esp_wifi_stop();
    esp_event_handler_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID, on_event);
    esp_event_handler_unregister(IP_EVENT, IP_EVENT_STA_GOT_IP, on_event);
    if (s_wifi_ready) esp_wifi_deinit();
    if (s_sta) esp_netif_destroy_default_wifi(s_sta);
    if (s_ap) esp_netif_destroy_default_wifi(s_ap);
    s_wifi_started = s_wifi_ready = false;
    s_sta = s_ap = NULL;
}

// The esp_netif_create_default_wifi_*() helpers abort on failure; these steps can fail politely.
static esp_err_t radio_up(bool own_network) {
    static bool once;
    esp_err_t e = ESP_OK;
    if (!once) {
        e = esp_netif_init();
        if (e == ESP_OK) e = esp_event_loop_create_default();
        if (e != ESP_OK) return e;
        once = true;
    }
    const esp_netif_config_t sta = ESP_NETIF_DEFAULT_WIFI_STA(), ap = ESP_NETIF_DEFAULT_WIFI_AP();
    s_sta = esp_netif_new(&sta);
    if (!s_sta) return ESP_ERR_NO_MEM;
    e = esp_netif_attach_wifi_station(s_sta);
    if (e == ESP_OK) e = esp_wifi_set_default_wifi_sta_handlers();
    if (e == ESP_OK && own_network) {
        s_ap = esp_netif_new(&ap);
        if (!s_ap) return ESP_ERR_NO_MEM;
        e = esp_netif_attach_wifi_ap(s_ap);
        if (e == ESP_OK) e = esp_wifi_set_default_wifi_ap_handlers();
    }
    if (e != ESP_OK) return e;
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    cfg.nvs_enable = false;                                   // the small NVS belongs to the ticks
    e = esp_wifi_init(&cfg);
    if (e != ESP_OK) return e;
    s_wifi_ready = true;
    e = esp_wifi_set_storage(WIFI_STORAGE_RAM);
    if (e == ESP_OK) e = esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_event, NULL);
    if (e == ESP_OK) e = esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_event, NULL);
    if (e == ESP_OK) e = esp_wifi_set_mode(own_network ? WIFI_MODE_APSTA : WIFI_MODE_STA);
    if (e == ESP_OK && own_network) {
        wifi_config_t c = { .ap = { .ssid = BD_WIFI_AP, .ssid_len = strlen(BD_WIFI_AP), .channel = 1,
                                    .authmode = WIFI_AUTH_WPA2_PSK, .max_connection = 2 } };
        snprintf(s_key, sizeof(s_key), "%08u", (unsigned)(esp_random() % 100000000u));
        memcpy(c.ap.password, s_key, sizeof(s_key));
        e = esp_wifi_set_config(WIFI_IF_AP, &c);
    }
    if (e == ESP_OK) e = esp_wifi_start();
    s_wifi_started = e == ESP_OK;
    return e;
}

static bool join(const network_t *n, const volatile bool *stop, bool stop_when) {
    wifi_config_t c = { 0 };
    memcpy(c.sta.ssid, n->ssid, strlen(n->ssid));             // both may fill their field completely
    memcpy(c.sta.password, n->pass, strlen(n->pass));
    c.sta.scan_method = WIFI_ALL_CHANNEL_SCAN;
    c.sta.sort_method = WIFI_CONNECT_AP_BY_SIGNAL;
    c.sta.threshold.authmode = n->pass[0] ? WIFI_AUTH_WPA_PSK : WIFI_AUTH_OPEN;
    c.sta.sae_pwe_h2e = WPA3_SAE_PWE_BOTH;
    c.sta.pmf_cfg.capable = true;
    if (esp_wifi_set_config(WIFI_IF_STA, &c) != ESP_OK) return false;
    for (int attempt = 0; attempt < 3 && *stop != stop_when; attempt++) {
        xEventGroupClearBits(s_bits, BIT_IP | BIT_LOST);
        if (esp_wifi_connect() != ESP_OK) return false;
        const EventBits_t got = xEventGroupWaitBits(s_bits, BIT_IP | BIT_LOST, pdFALSE, pdFALSE, JOIN_TIMEOUT);
        if (got & BIT_IP) return true;
        esp_wifi_disconnect();
        vTaskDelay(pdMS_TO_TICKS(500));
    }
    return false;
}

// ---------------------------------------------------------------------------------------- time

static int64_t ask(const char *server) {
    const struct addrinfo hints = { .ai_family = AF_INET, .ai_socktype = SOCK_DGRAM };
    struct addrinfo *at = NULL;
    if (getaddrinfo(server, "123", &hints, &at) != 0 || !at) return -1;
    int64_t local = -1;
    const int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s >= 0) {
        const struct timeval wait = { .tv_sec = 2 };
        uint8_t nonce[8], packet[BD_NTP_SIZE];
        esp_fill_random(nonce, sizeof(nonce));
        bd_ntp_question(packet, nonce);
        setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &wait, sizeof(wait));
        if (connect(s, at->ai_addr, at->ai_addrlen) == 0 &&
            send(s, packet, sizeof(packet), 0) == (int)sizeof(packet)) {
            const int n = recv(s, packet, sizeof(packet), 0);
            local = bd_ntp_local_time(packet, n, nonce);
        }
        close(s);
    }
    freeaddrinfo(at);
    return local;
}

static bool set_clock_from_internet(void) {
    static const char *const SERVERS[] = { "ntp.aliyun.com", "pool.ntp.org", "time.cloudflare.com" };
    for (int i = 0; i < 6; i++) {
        const int64_t local = ask(SERVERS[i % 3]);
        // A time from before this app was built is wrong, whoever says it.
        if (local < 0 || local < bd_plat_build_time() - 2 * 86400) continue;
        if (!bsp_lvgl_lock(2000)) return false;               // the UI reads the clock
        const int64_t before = bd_plat_now();
        bd_plat_set_now(local, true);
        bsp_lvgl_unlock();
        ESP_LOGI(TAG, "Clock set, it was off by %lld s", (long long)(before - local));
        return true;
    }
    return false;
}

static void run_sync(void) {
    s_syncing = true;
    const esp_err_t e = radio_up(false);
    if (e != ESP_OK) ESP_LOGW(TAG, "Wi-Fi did not start: %s", esp_err_to_name(e));
    else if (!join(&s_saved, &s_want_setup, true)) ESP_LOGW(TAG, "Saved network not reachable");
    else if (!set_clock_from_internet()) ESP_LOGW(TAG, "No time server answered");
    radio_down();
    s_syncing = false;
}

// ------------------------------------------------------------------------------- phone set-up

#define PAGE_HEAD "<meta charset=utf-8>" \
    "<meta name=viewport content='width=device-width,initial-scale=1'><title>Tama Habit</title>" \
    "<style>body{font:18px/1.45 system-ui,sans-serif;background:#FFF8E7;color:#22384F;max-width:26em;" \
    "margin:0 auto;padding:24px 18px}h1{font-size:26px;margin:0 0 6px}label{display:block;margin:18px 0 4px;" \
    "font-weight:600}select,input,button{box-sizing:border-box;width:100%;font:inherit;padding:12px;" \
    "border:2px solid #22384F;border-radius:12px;background:#fff;color:#22384F}button{margin-top:24px;" \
    "background:#FFC93C;font-weight:700}small{color:#526879}</style>"

// Sends the pieces of a page one after the other; the last one is NULL.
static esp_err_t send_parts(httpd_req_t *r, const char *const *part) {
    esp_err_t e = ESP_OK;
    for (; *part && e == ESP_OK; part++) e = httpd_resp_sendstr_chunk(r, *part);
    return e;
}

static esp_err_t show_page(httpd_req_t *r) {
    httpd_resp_set_type(r, "text/html; charset=utf-8");
    httpd_resp_set_hdr(r, "Cache-Control", "no-store");
    esp_err_t e = send_parts(r, (const char *const[]){
        "<!doctype html><html lang=", bd_lang_code(), ">" PAGE_HEAD "<h1>", bd_tr("Set the clock"), "</h1><p>",
        bd_tr("Tama Habit uses your home Wi-Fi for a few seconds to get the date and time (GMT+8). Nothing else is sent."),
        "</p><form method=post action=/join><label for=s>", bd_tr("Home Wi-Fi"), "</label><select id=s name=ssid>", NULL });
    for (int i = 0; i < s_found_count && e == ESP_OK; i++) {
        char name[33 * 6], option[2 * sizeof(name) + 40];
        if (!bd_html_escape(s_found[i], name, sizeof(name))) continue;
        snprintf(option, sizeof(option), "<option value=\"%s\">%s</option>", name, name);
        e = httpd_resp_sendstr_chunk(r, option);
    }
    if (e == ESP_OK) {
        e = send_parts(r, (const char *const[]){
            "</select><small>", bd_tr("Only 2.4 GHz networks are listed."), "</small><label for=o>",
            bd_tr("Not in the list? Type its name"), "</label><input id=o name=other maxlength=32 "
            "autocapitalize=none autocorrect=off><label for=p>", bd_tr("Wi-Fi password"), "</label>"
            "<input id=p name=pass type=password maxlength=64 autocapitalize=none autocorrect=off><button>",
            bd_tr("Connect"), "</button></form>", NULL });
    }
    if (e == ESP_OK) e = httpd_resp_sendstr_chunk(r, NULL);
    return e;
}

static esp_err_t on_get(httpd_req_t *r) {
    // Phones test for internet with addresses of their own; sending them here opens the page.
    char host[24];
    if (httpd_req_get_hdr_value_str(r, "Host", host, sizeof(host)) == ESP_OK &&
        strcmp(host, "192.168.4.1") == 0) return show_page(r);
    httpd_resp_set_status(r, "302 Found");
    httpd_resp_set_hdr(r, "Location", PAGE_URL);
    return httpd_resp_send(r, NULL, 0);
}

static esp_err_t on_join(httpd_req_t *r) {
    char body[FORM_LIMIT + 1];
    network_t n;
    if (r->content_len == 0 || r->content_len > FORM_LIMIT) {
        return httpd_resp_send_err(r, HTTPD_400_BAD_REQUEST, "The form is too long.");
    }
    size_t have = 0;
    for (int slow = 0; have < r->content_len; ) {
        const int got = httpd_req_recv(r, body + have, r->content_len - have);
        if (got == HTTPD_SOCK_ERR_TIMEOUT && ++slow < 3) continue;
        if (got <= 0) return ESP_FAIL;
        have += (size_t)got;
    }
    body[have] = 0;
    int ssid = bd_form_field(body, "other", n.ssid, sizeof(n.ssid));
    if (ssid == 0) ssid = bd_form_field(body, "ssid", n.ssid, sizeof(n.ssid));
    const int pass = bd_form_field(body, "pass", n.pass, sizeof(n.pass));
    memset(body, 0, sizeof(body));
    const bool good = ssid > 0 && (pass == 0 || (pass >= 8 && pass <= 64));
    httpd_resp_set_type(r, "text/html; charset=utf-8");
    httpd_resp_set_hdr(r, "Cache-Control", "no-store");
    esp_err_t e = send_parts(r, good ? (const char *const[]){
        "<!doctype html><html lang=", bd_lang_code(), ">" PAGE_HEAD "<h1>", bd_tr("Now look at the device"), "</h1><p>",
        bd_tr("It shows whether the clock is right. This phone goes back to its own network by itself."), "</p><p>",
        bd_tr("If the device says try again:"), " <a href='" PAGE_URL "'>", bd_tr("Back to the form"), "</a></p>", NULL }
      : (const char *const[]){
        "<!doctype html><html lang=", bd_lang_code(), ">" PAGE_HEAD "<h1>", bd_tr("Please check"), "</h1><p>",
        bd_tr("Choose a network. Its password has at least 8 characters."),
        "</p><p><a href='" PAGE_URL "'>", bd_tr("Back to the form"), "</a></p>", NULL });
    if (e == ESP_OK) e = httpd_resp_sendstr_chunk(r, NULL);
    if (good && !s_submitted) {
        s_entered = n;
        s_submitted = true;
    }
    memset(&n, 0, sizeof(n));
    return e;
}

static void scan(void) {
    s_found_count = 0;
    if (esp_wifi_scan_start(NULL, true) != ESP_OK) return;    // the name can still be typed
    uint16_t count = 24;
    wifi_ap_record_t *found = calloc(count, sizeof(*found));
    if (!found) {
        esp_wifi_clear_ap_list();
        return;
    }
    if (esp_wifi_scan_get_ap_records(&count, found) != ESP_OK) count = 0;
    for (int i = 0; i < count && s_found_count < NETWORKS; i++) {        // strongest first
        const char *name = (const char *)found[i].ssid;
        bool fresh = name[0] != 0;
        for (int k = 0; k < s_found_count; k++) fresh = fresh && strcmp(s_found[k], name) != 0;
        if (fresh) snprintf(s_found[s_found_count++], sizeof(s_found[0]), "%s", name);
    }
    free(found);
}

static httpd_handle_t start_pages(void) {
    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.stack_size = 6144;
    cfg.max_open_sockets = 4;
    cfg.lru_purge_enable = true;
    cfg.uri_match_fn = httpd_uri_match_wildcard;
    httpd_handle_t server = NULL;
    if (httpd_start(&server, &cfg) != ESP_OK) return NULL;
    const httpd_uri_t post = { .uri = "/join", .method = HTTP_POST, .handler = on_join };
    const httpd_uri_t get = { .uri = "/*", .method = HTTP_GET, .handler = on_get };
    if (httpd_register_uri_handler(server, &post) != ESP_OK ||
        httpd_register_uri_handler(server, &get) != ESP_OK) {
        httpd_stop(server);
        return NULL;
    }
    return server;
}

static int open_dns(void) {
    const int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) return -1;
    const struct sockaddr_in at = { .sin_family = AF_INET, .sin_port = htons(53),
                                    .sin_addr.s_addr = inet_addr("192.168.4.1") };
    const struct timeval wait = { .tv_usec = 200000 };
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &wait, sizeof(wait));
    if (bind(s, (const struct sockaddr *)&at, sizeof(at)) != 0) {
        close(s);
        return -1;
    }
    return s;
}

// Tries what the phone sent. True once the network is saved and the clock is right.
static bool try_entered(void) {
    s_state = BD_WIFI_JOINING;
    if (!join(&s_entered, &s_want_setup, false)) {
        s_state = BD_WIFI_REFUSED;
        return false;
    }
    if (!set_clock_from_internet()) {
        esp_wifi_disconnect();
        s_state = BD_WIFI_NO_TIME;
        return false;
    }
    s_saved = s_entered;
    s_known = true;
    const esp_err_t e = remember(&s_entered);
    if (e != ESP_OK) ESP_LOGE(TAG, "Network could not be saved: %s", esp_err_to_name(e));
    s_state = BD_WIFI_DONE;
    return true;
}

static void run_setup(void) {
    static const uint8_t HERE[4] = { 192, 168, 4, 1 };
    httpd_handle_t pages = NULL;
    int dns = -1;
    const unsigned request = s_request;
    s_submitted = false;
    esp_err_t e = radio_up(true);
    if (e == ESP_OK) {
        scan();
        pages = start_pages();
        dns = open_dns();
        ESP_LOGI(TAG, "Set-up open: %d networks, free heap %u, minimum %u", s_found_count,
                 (unsigned)esp_get_free_heap_size(), (unsigned)esp_get_minimum_free_heap_size());
    } else {
        ESP_LOGE(TAG, "Wi-Fi did not start: %s", esp_err_to_name(e));
    }
    const bool good = pages && dns >= 0;
    if (s_want_setup && request == s_request) s_state = good ? BD_WIFI_READY : BD_WIFI_FAULT;
    const int64_t until = esp_timer_get_time() + SETUP_LIMIT_US;
    bool done = false;
    while (good && !done && s_want_setup && request == s_request && esp_timer_get_time() < until) {
        uint8_t q[300], a[320];
        struct sockaddr_in from;
        socklen_t size = sizeof(from);
        const int n = recvfrom(dns, q, sizeof(q), 0, (struct sockaddr *)&from, &size);
        const int len = n > 0 ? bd_dns_answer(q, n, HERE, a, sizeof(a)) : 0;
        if (len > 0) sendto(dns, a, (size_t)len, 0, (struct sockaddr *)&from, size);
        if (!s_submitted) continue;
        vTaskDelay(pdMS_TO_TICKS(700));                       // let the phone receive its page
        done = try_entered();
        memset(&s_entered, 0, sizeof(s_entered));
        s_submitted = false;
    }
    if (dns >= 0) close(dns);
    if (pages) httpd_stop(pages);
    radio_down();
    if (request != s_request) return;                         // opened again meanwhile: start over
    if (good && !done) s_state = BD_WIFI_OFF;                 // closed by a key or after ten minutes
    s_want_setup = false;
}

// ------------------------------------------------------------------------------- task and wishes

static void net_task(void *arg) {
    (void)arg;
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        s_active = true;
        if (s_want_sync && !s_want_setup) run_sync();
        s_want_sync = false;
        while (s_want_setup) run_setup();
        s_active = false;
    }
}

static bool wake(void) {
    if (!s_bits) s_bits = xEventGroupCreate();
    if (s_bits && !s_task && xTaskCreate(net_task, "app_net", 6144, NULL, 4, &s_task) != pdPASS) s_task = NULL;
    if (!s_task) {
        ESP_LOGE(TAG, "Out of memory");
        return false;
    }
    xTaskNotifyGive(s_task);
    return true;
}

bool bd_net_known(void) { return s_known; }
bd_wifi_t bd_net_state(void) { return s_state; }
const char *bd_net_key(void) { return s_key; }
bool bd_net_syncing(void) { return s_syncing || s_want_sync; }
bool bd_net_setup_open(void) { return s_want_setup; }
bool bd_net_active(void) { return s_active || s_want_sync || s_want_setup; }

void bd_net_sync(void) {
    if (!s_known || bd_net_active()) return;
    s_want_sync = true;
    if (!wake()) s_want_sync = false;
}

void bd_net_setup(bool on) {
    if (!on) {
        s_want_setup = false;
        s_state = BD_WIFI_OFF;
        return;
    }
    s_request++;
    s_state = BD_WIFI_STARTING;
    s_want_setup = true;
    if (!wake()) {
        s_want_setup = false;
        s_state = BD_WIFI_FAULT;
    }
}
