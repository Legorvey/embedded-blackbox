/*
 * Provenance & Status Notice (Local Migration & Hardening Workbench Copy):
 * - Original contributor: Fakih (blackbox_interface/components/blackbox_interface/).
 * - Adapted for native ESP-IDF v5.4.4 compatibility, lifecycle hardening,
 *   real Storage-backed HTTP event listing/streaming, and optional SSD1306 OLED.
 * - License and public repository publication authorization are pending explicit
 *   contributor approval. Do NOT assign an MIT license or publish without approval.
 */

#include "blackbox_interface.h"
#include "blackbox_storage.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#ifndef BB_INTERFACE_HOST_TEST
#include "sdkconfig.h"
#endif

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "driver/gpio.h"

static const char *TAG = "BB_INTERFACE";

/* Konfigurasi default melalui Kconfig dengan fallback deterministik */
#ifdef CONFIG_BB_INTERFACE_WIFI_SSID
#define BB_WIFI_SSID                CONFIG_BB_INTERFACE_WIFI_SSID
#else
#define BB_WIFI_SSID                "BlackBox_ESP32S3"
#endif

#ifdef CONFIG_BB_INTERFACE_WIFI_PASSWORD
#define BB_WIFI_PASS                CONFIG_BB_INTERFACE_WIFI_PASSWORD
#else
#define BB_WIFI_PASS                "blackbox123"
#endif

#ifdef CONFIG_BB_INTERFACE_WIFI_CHANNEL
#define BB_WIFI_CHANNEL             CONFIG_BB_INTERFACE_WIFI_CHANNEL
#else
#define BB_WIFI_CHANNEL             1
#endif

#ifdef CONFIG_BB_INTERFACE_WIFI_MAX_CONN
#define BB_WIFI_MAX_CONN            CONFIG_BB_INTERFACE_WIFI_MAX_CONN
#else
#define BB_WIFI_MAX_CONN            2
#endif

#ifdef CONFIG_BB_INTERFACE_LED_GPIO
#define BB_LED_GPIO                 ((gpio_num_t)CONFIG_BB_INTERFACE_LED_GPIO)
#else
#define BB_LED_GPIO                 GPIO_NUM_2
#endif

static gpio_num_t s_led_gpio = BB_LED_GPIO;

void bb_interface_set_led_gpio(gpio_num_t gpio_num)
{
    s_led_gpio = gpio_num;
}

#ifdef CONFIG_BB_INTERFACE_UI_TASK_STACK_SIZE
#define BB_UI_TASK_STACK_SIZE       CONFIG_BB_INTERFACE_UI_TASK_STACK_SIZE
#else
#define BB_UI_TASK_STACK_SIZE       4096
#endif

#ifdef CONFIG_BB_INTERFACE_UI_TASK_PRIORITY
#define BB_UI_TASK_PRIORITY         CONFIG_BB_INTERFACE_UI_TASK_PRIORITY
#else
#define BB_UI_TASK_PRIORITY         2
#endif

#ifdef CONFIG_BB_INTERFACE_UI_TASK_PERIOD_MS
#define BB_UI_TASK_PERIOD_MS        CONFIG_BB_INTERFACE_UI_TASK_PERIOD_MS
#else
#define BB_UI_TASK_PERIOD_MS        500
#endif

#ifdef CONFIG_BB_INTERFACE_MAX_LIST_EVENTS
#define BB_MAX_LIST_EVENTS          ((size_t)CONFIG_BB_INTERFACE_MAX_LIST_EVENTS)
#else
#define BB_MAX_LIST_EVENTS          ((size_t)BB_INTERFACE_DEFAULT_MAX_LIST_EVENTS)
#endif

#ifdef CONFIG_BB_INTERFACE_DOWNLOAD_CHUNK_SIZE
#define BB_DOWNLOAD_CHUNK_SIZE      ((size_t)CONFIG_BB_INTERFACE_DOWNLOAD_CHUNK_SIZE)
#else
#define BB_DOWNLOAD_CHUNK_SIZE      1024U
#endif

#ifdef CONFIG_BB_INTERFACE_HTTPD_STACK_SIZE
#define BB_HTTPD_STACK_SIZE         ((size_t)CONFIG_BB_INTERFACE_HTTPD_STACK_SIZE)
#else
#define BB_HTTPD_STACK_SIZE         8192U
#endif

#define BB_QUERY_BUF_SIZE           65U
#define BB_UI_STOP_POLL_MS          10U
#define BB_UI_STOP_MAX_ITERS        120U
#define BB_DRAIN_POLL_MS            10U
#define BB_DOWNLOAD_DRAIN_TIMEOUT_MS 500U
#define BB_MAX_CONCURRENT_DL_HARD_CAP 3U
#define BB_UI_STACK_MIN_BYTES       2048U
#define BB_UI_STACK_MAX_BYTES       16384U
#define BB_UI_PERIOD_MIN_MS         100U
#define BB_UI_PERIOD_MAX_MS         10000U
#define BB_HTTPD_STACK_MIN_BYTES    4096U
#define BB_HTTPD_STACK_MAX_BYTES    16384U

/* Variabel internal terenkapsulasi & spinlock FreeRTOS */
static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;
static esp_netif_t *s_ap_netif = NULL;
static httpd_handle_t s_httpd = NULL;
static TaskHandle_t s_ui_task = NULL;
static esp_event_handler_instance_t s_wifi_event_instance = NULL;

static bool s_initialized = false;
static bool s_started = false;
static bool s_stopping = false;
static bool s_owns_event_loop = false;
static bool s_owns_ap_netif = false;
static bool s_wifi_inited = false;
static bool s_wifi_started = false;
static bool s_gpio_configured = false;
static bool s_ui_task_stop_req = false;
static bool s_ui_task_exited = false;

static bool s_downloads_accepting = false;
static uint32_t s_active_downloads = 0U;
static uint8_t s_max_concurrent_downloads = 1U;
static char s_storage_mount_point[BB_STORAGE_MAX_MOUNT_PATH_LEN + 1U] = "/sdcard";
static bool s_oled_configured_enabled = false;
static bool s_oled_available = false;

static bb_ui_oled_task_config_t s_ui_task_cfg = {
    .core_id = 0,
    .priority = BB_UI_TASK_PRIORITY,
    .stack_bytes = BB_UI_TASK_STACK_SIZE,
    .period_ms = BB_UI_TASK_PERIOD_MS,
    .i2c_timeout_ms = BB_OLED_I2C_TIMEOUT_MS,
    .enabled = false
};
static bb_ui_oled_stats_t s_ui_stats = {0};
static int32_t s_httpd_core_id = 0;
static uint32_t s_httpd_priority = 5U;
static uint32_t s_httpd_stack_bytes = (uint32_t)BB_HTTPD_STACK_SIZE;

static bb_interface_status_t s_status = {
    .state = BB_STATE_BOOT,
    .imu_i2c_ok = false,
    .imu_spi_ok = false,
    .sd_ok = false,
    .event_count = 0,
    .ap_active = false,
    .connected_clients = 0,
    .status_valid = false,
    .sensor_health_explicit = false,
    .imu_i2c_health = BB_SENSOR_HEALTH_UNAVAILABLE,
    .imu_spi_health = BB_SENSOR_HEALTH_UNAVAILABLE
};

/* =========================================================================
 * Host-Test Storage Reader-Lease Abstraction (real blackbox_storage on target)
 * ========================================================================= */
#ifdef BB_INTERFACE_HOST_TEST
esp_err_t bb_iface_mock_open_completed_event(const char *filename,
                                             bb_storage_event_reader_t **out_reader,
                                             uint64_t *out_file_size);
esp_err_t bb_iface_mock_read_event_chunk(bb_storage_event_reader_t *reader,
                                         void *out_buf,
                                         size_t buf_size,
                                         size_t *out_bytes_read);
esp_err_t bb_iface_mock_close_event_reader(bb_storage_event_reader_t *reader);

#define iface_open_event(fn, rdr, sz)    bb_iface_mock_open_completed_event((fn), (rdr), (sz))
#define iface_read_chunk(rdr, buf, n, rd) bb_iface_mock_read_event_chunk((rdr), (buf), (n), (rd))
#define iface_close_reader(rdr)          bb_iface_mock_close_event_reader((rdr))
#else
#define iface_open_event(fn, rdr, sz)    bb_storage_open_completed_event((fn), (rdr), (sz))
#define iface_read_chunk(rdr, buf, n, rd) bb_storage_read_event_chunk((rdr), (buf), (n), (rd))
#define iface_close_reader(rdr)          bb_storage_close_event_reader((rdr))
#endif

/* =========================================================================
 * Portable Validation & Formatting Helpers
 * ========================================================================= */
static bool is_valid_sys_state(bb_sys_state_t st)
{
    return (st >= BB_STATE_BOOT && st <= BB_STATE_FAULT);
}

static const char *state_to_str(bb_sys_state_t st)
{
    switch (st) {
        case BB_STATE_BOOT:      return "BOOT";
        case BB_STATE_IDLE:      return "IDLE";
        case BB_STATE_RECORDING: return "RECORDING";
        case BB_STATE_FAULT:     return "FAULT";
        default:                 return "UNKNOWN";
    }
}

static const char *state_to_badge_class(bb_sys_state_t st)
{
    switch (st) {
        case BB_STATE_BOOT:      return "warn";
        case BB_STATE_IDLE:      return "ok";
        case BB_STATE_RECORDING: return "rec";
        case BB_STATE_FAULT:     return "err";
        default:                 return "err";
    }
}

static bool is_valid_sensor_health(bb_sensor_health_t h)
{
    return (h >= BB_SENSOR_HEALTH_UNAVAILABLE && h <= BB_SENSOR_HEALTH_FAULT);
}

static bb_sensor_health_t effective_sensor_health(const bb_interface_status_t *snap, bool is_i2c)
{
    if (!snap->status_valid) {
        return BB_SENSOR_HEALTH_UNAVAILABLE;
    }
    if (snap->sensor_health_explicit) {
        bb_sensor_health_t h = is_i2c ? snap->imu_i2c_health : snap->imu_spi_health;
        return is_valid_sensor_health(h) ? h : BB_SENSOR_HEALTH_UNAVAILABLE;
    }
    bool ok = is_i2c ? snap->imu_i2c_ok : snap->imu_spi_ok;
    return ok ? BB_SENSOR_HEALTH_OK : BB_SENSOR_HEALTH_UNAVAILABLE;
}

static const char *sensor_health_to_str(bb_sensor_health_t h)
{
    switch (h) {
        case BB_SENSOR_HEALTH_UNAVAILABLE: return "UNAVAILABLE";
        case BB_SENSOR_HEALTH_INIT_ONLY:   return "INIT ONLY";
        case BB_SENSOR_HEALTH_OK:          return "OK";
        case BB_SENSOR_HEALTH_FAULT:       return "FAULT";
        default:                           return "UNAVAILABLE";
    }
}

static const char *sensor_health_to_oled(bb_sensor_health_t h)
{
    switch (h) {
        case BB_SENSOR_HEALTH_UNAVAILABLE: return "--";
        case BB_SENSOR_HEALTH_INIT_ONLY:   return "IN";
        case BB_SENSOR_HEALTH_OK:          return "OK";
        case BB_SENSOR_HEALTH_FAULT:       return "ER";
        default:                           return "--";
    }
}

static const char *sensor_health_to_badge_class(bb_sensor_health_t h)
{
    switch (h) {
        case BB_SENSOR_HEALTH_UNAVAILABLE: return "unk";
        case BB_SENSOR_HEALTH_INIT_ONLY:   return "warn";
        case BB_SENSOR_HEALTH_OK:          return "ok";
        case BB_SENSOR_HEALTH_FAULT:       return "err";
        default:                           return "unk";
    }
}

static esp_err_t record_first_err(esp_err_t first, esp_err_t next)
{
    return (first == ESP_OK && next != ESP_OK) ? next : first;
}

static bool ascii_ieq_n(const char *a, const char *b, size_t n)
{
    for (size_t i = 0U; i < n; i++) {
        unsigned char ca = (unsigned char)tolower((unsigned char)a[i]);
        unsigned char cb = (unsigned char)tolower((unsigned char)b[i]);
        if (ca != cb) {
            return false;
        }
        if (ca == '\0') {
            return true;
        }
    }
    return true;
}

static bool is_valid_mount_point(const char *mount_point)
{
    if (mount_point == NULL) {
        return false;
    }

    size_t len = strlen(mount_point);
#ifndef BB_INTERFACE_HOST_TEST
    const size_t max_len = 13U; /* ESP-IDF v5.4.4 ESP_VFS_PATH_MAX (15) - 2 */
    if (mount_point[0] != '/') {
        return false;
    }
#else
    const size_t max_len = BB_STORAGE_MAX_MOUNT_PATH_LEN;
    if (!(mount_point[0] == '/' || (len >= 3U && strncmp(mount_point, "./", 2U) == 0))) {
        return false;
    }
#endif

    if (len < 2U || len > max_len) {
        return false;
    }
    if (mount_point[len - 1U] == '/' || mount_point[len - 1U] == '\\') {
        return false;
    }
    if (strstr(mount_point, "..") != NULL || strstr(mount_point, "//") != NULL) {
        return false;
    }
    for (size_t i = 0U; i < len; i++) {
        unsigned char c = (unsigned char)mount_point[i];
        if (c == '\\' || iscntrl(c) || isspace(c)) {
            return false;
        }
    }
    return true;
}

static bool is_storage_mounted(bb_storage_status_t st)
{
    return (st == BB_STORAGE_STATUS_READY ||
            st == BB_STORAGE_STATUS_WRITE_ERROR ||
            st == BB_STORAGE_STATUS_FULL);
}

#ifdef BB_INTERFACE_HOST_TEST
esp_err_t bb_interface_html_escape(const char *src, char *dst, size_t dst_size)
#else
static esp_err_t bb_interface_html_escape(const char *src, char *dst, size_t dst_size)
#endif
{
    if (src == NULL || dst == NULL || dst_size == 0U) {
        return ESP_ERR_INVALID_ARG;
    }

    size_t pos = 0U;
    for (size_t i = 0U; src[i] != '\0'; i++) {
        const char *rep = NULL;
        size_t rep_len = 0U;
        switch (src[i]) {
            case '&':  rep = "&amp;";  rep_len = 5U; break;
            case '<':  rep = "&lt;";   rep_len = 4U; break;
            case '>':  rep = "&gt;";   rep_len = 4U; break;
            case '"':  rep = "&quot;"; rep_len = 6U; break;
            case '\'': rep = "&#39;";  rep_len = 5U; break;
            default: break;
        }

        if (rep != NULL) {
            if (pos + rep_len + 1U > dst_size) {
                dst[0] = '\0';
                return ESP_ERR_INVALID_SIZE;
            }
            memcpy(dst + pos, rep, rep_len);
            pos += rep_len;
        } else {
            if (pos + 2U > dst_size) {
                dst[0] = '\0';
                return ESP_ERR_INVALID_SIZE;
            }
            dst[pos++] = src[i];
        }
    }

    dst[pos] = '\0';
    return ESP_OK;
}

static void reset_status_defaults(void)
{
    taskENTER_CRITICAL(&s_lock);
    s_status.state = BB_STATE_BOOT;
    s_status.imu_i2c_ok = false;
    s_status.imu_spi_ok = false;
    s_status.sd_ok = false;
    s_status.event_count = 0;
    s_status.ap_active = false;
    s_status.connected_clients = 0;
    s_status.status_valid = false;
    s_status.sensor_health_explicit = false;
    s_status.imu_i2c_health = BB_SENSOR_HEALTH_UNAVAILABLE;
    s_status.imu_spi_health = BB_SENSOR_HEALTH_UNAVAILABLE;
    taskEXIT_CRITICAL(&s_lock);
}

static void clear_network_status(void)
{
    taskENTER_CRITICAL(&s_lock);
    s_status.ap_active = false;
    s_status.connected_clients = 0;
    taskEXIT_CRITICAL(&s_lock);
}

/* =========================================================================
 * SUB-MODUL 1: Wi-Fi SoftAP Event Handler (AP-only, tanpa STA)
 * ========================================================================= */
static void wifi_event_handler(void *arg, esp_event_base_t event_base,
                               int32_t event_id, void *event_data)
{
    (void)arg;
    (void)event_data;

    if (event_base != WIFI_EVENT) {
        return;
    }

    taskENTER_CRITICAL(&s_lock);
    if (event_id == WIFI_EVENT_AP_START) {
        s_status.ap_active = true;
    } else if (event_id == WIFI_EVENT_AP_STOP) {
        s_status.ap_active = false;
        s_status.connected_clients = 0;
    } else if (event_id == WIFI_EVENT_AP_STACONNECTED) {
        if (s_status.connected_clients < UINT8_MAX) {
            s_status.connected_clients++;
        }
    } else if (event_id == WIFI_EVENT_AP_STADISCONNECTED) {
        if (s_status.connected_clients > 0U) {
            s_status.connected_clients--;
        }
    }
    taskEXIT_CRITICAL(&s_lock);
}

/* =========================================================================
 * SUB-MODUL 2: Storage Event Listing, Query Validation & Chunked HTTP
 * ========================================================================= */
typedef struct {
    bool mounted;
    bool list_ok;
    bool truncated;
    size_t count;
    size_t total_reported;
    char files[BB_MAX_LIST_EVENTS][BB_STORAGE_MAX_FILENAME_LEN];
} bb_event_list_view_t;

static void sort_completed_events_desc(char files[][BB_STORAGE_MAX_FILENAME_LEN], size_t count)
{
    for (size_t i = 1U; i < count; i++) {
        char key[BB_STORAGE_MAX_FILENAME_LEN];
        memcpy(key, files[i], sizeof(key));
        size_t j = i;
        while (j > 0U && strcmp(files[j - 1U], key) < 0) {
            memcpy(files[j], files[j - 1U], BB_STORAGE_MAX_FILENAME_LEN);
            j--;
        }
        memcpy(files[j], key, sizeof(key));
    }
}

static void list_completed_events_bounded(bb_storage_status_t st, bb_event_list_view_t *out_view)
{
    memset(out_view, 0, sizeof(*out_view));
    out_view->mounted = is_storage_mounted(st);
    if (!out_view->mounted) {
        return;
    }

    size_t listed = 0U;
    esp_err_t err = bb_storage_list_completed_events(out_view->files, BB_MAX_LIST_EVENTS, &listed);
    if (err != ESP_OK) {
        out_view->list_ok = false;
        return;
    }

    out_view->list_ok = true;
    out_view->count = (listed <= BB_MAX_LIST_EVENTS) ? listed : BB_MAX_LIST_EVENTS;
    out_view->total_reported = out_view->count;

    if (out_view->count == BB_MAX_LIST_EVENTS) {
        size_t total = 0U;
        if (bb_storage_list_completed_events(NULL, 0U, &total) == ESP_OK && total > out_view->count) {
            out_view->total_reported = total;
            out_view->truncated = true;
        }
    }

    sort_completed_events_desc(out_view->files, out_view->count);
}

#ifdef BB_INTERFACE_HOST_TEST
esp_err_t bb_interface_parse_download_filename(httpd_req_t *req, char *out_filename, size_t out_size)
#else
static esp_err_t bb_interface_parse_download_filename(httpd_req_t *req, char *out_filename, size_t out_size)
#endif
{
    if (req == NULL || out_filename == NULL || out_size < BB_STORAGE_MAX_FILENAME_LEN) {
        return ESP_ERR_INVALID_ARG;
    }
    out_filename[0] = '\0';

    size_t qlen = httpd_req_get_url_query_len(req);
    if (qlen == 0U || qlen >= BB_QUERY_BUF_SIZE) {
        return ESP_ERR_INVALID_ARG;
    }

    char query[BB_QUERY_BUF_SIZE];
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) != ESP_OK) {
        return ESP_ERR_INVALID_ARG;
    }

    /*
     * Strict query scan before calling httpd_query_key_value():
     * rejects empty tokens, percent-encoding (%2e/%2f/%00), control/whitespace
     * chars, unknown parameters, and duplicate 'file' parameters.
     */
    size_t file_key_count = 0U;
    const char *p = query;
    while (*p != '\0') {
        const char *amp = strchr(p, '&');
        size_t tok_len = (amp != NULL) ? (size_t)(amp - p) : strlen(p);
        if (tok_len == 0U) {
            return ESP_ERR_INVALID_ARG;
        }

        const char *eq = NULL;
        for (size_t i = 0U; i < tok_len; i++) {
            unsigned char ch = (unsigned char)p[i];
            if (iscntrl(ch) || isspace(ch) || ch == '%') {
                return ESP_ERR_INVALID_ARG;
            }
            if (p[i] == '=' && eq == NULL) {
                eq = &p[i];
            }
        }
        if (eq == NULL || eq == p) {
            return ESP_ERR_INVALID_ARG;
        }

        size_t key_len = (size_t)(eq - p);
        if (key_len != 4U || !ascii_ieq_n(p, "file", 4U)) {
            return ESP_ERR_INVALID_ARG;
        }
        file_key_count++;
        if (file_key_count > 1U) {
            return ESP_ERR_INVALID_ARG;
        }

        if (amp == NULL) {
            break;
        }
        p = amp + 1;
        if (*p == '\0') {
            return ESP_ERR_INVALID_ARG;
        }
    }

    if (file_key_count != 1U) {
        return ESP_ERR_INVALID_ARG;
    }

    if (httpd_query_key_value(query, "file", out_filename, out_size) != ESP_OK) {
        out_filename[0] = '\0';
        return ESP_ERR_INVALID_ARG;
    }

    if (!bb_storage_is_completed_event_filename(out_filename)) {
        out_filename[0] = '\0';
        return ESP_ERR_INVALID_ARG;
    }

    return ESP_OK;
}

static bool is_downloads_accepting(void)
{
    bool ok = false;
    taskENTER_CRITICAL(&s_lock);
    ok = s_downloads_accepting;
    taskEXIT_CRITICAL(&s_lock);
    return ok;
}

static esp_err_t acquire_download_slot(void)
{
    esp_err_t err = ESP_ERR_INVALID_STATE;
    taskENTER_CRITICAL(&s_lock);
    if (s_downloads_accepting) {
        if (s_active_downloads < (uint32_t)s_max_concurrent_downloads) {
            s_active_downloads++;
            err = ESP_OK;
        } else {
            err = ESP_ERR_NO_MEM;
        }
    }
    taskEXIT_CRITICAL(&s_lock);
    return err;
}

static void release_download_slot(void)
{
    taskENTER_CRITICAL(&s_lock);
    if (s_active_downloads > 0U) {
        s_active_downloads--;
    }
    taskEXIT_CRITICAL(&s_lock);
}

static esp_err_t send_http_status_err(httpd_req_t *req, const char *status, const char *msg)
{
    esp_err_t err = httpd_resp_send_custom_err(req, status, msg);
    return (err == ESP_OK) ? ESP_OK : err;
}

static esp_err_t send_chunk_str(httpd_req_t *req, const char *str)
{
    size_t len = strlen(str);
    if (len == 0U) {
        return ESP_OK;
    }
    return httpd_resp_send_chunk(req, str, (ssize_t)len);
}

static esp_err_t send_chunk_fmt(httpd_req_t *req, char *buf, size_t buf_size, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(buf, buf_size, fmt, args);
    va_end(args);

    if (n < 0 || (size_t)n >= buf_size) {
        return ESP_ERR_INVALID_SIZE;
    }
    return httpd_resp_send_chunk(req, buf, (ssize_t)n);
}

static esp_err_t root_get_handler(httpd_req_t *req)
{
    if (req == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    bb_interface_status_t snap = bb_interface_get_status();
    bb_storage_status_t st_status = bb_storage_get_status();
    uint32_t active_dl = bb_interface_get_active_download_count();
    bool oled_ready = bb_oled_ssd1306_is_ready();

    bb_event_list_view_t list_view;
    list_completed_events_bounded(st_status, &list_view);

    bb_storage_stats_t st_stats;
    memset(&st_stats, 0, sizeof(st_stats));
    bool have_stats = false;
    if (list_view.mounted && bb_storage_get_stats(&st_stats) == ESP_OK) {
        have_stats = true;
    }

    esp_err_t err = httpd_resp_set_type(req, "text/html; charset=utf-8");
    if (err != ESP_OK) {
        return err;
    }
    err = httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    if (err != ESP_OK) {
        return err;
    }

    char line[640];
    const char *oled_str = oled_ready ? "READY" : (s_oled_configured_enabled ? "UNAVAILABLE" : "DISABLED");
    const char *oled_cls = oled_ready ? "ok" : (s_oled_configured_enabled ? "warn" : "unk");
    const char *sys_cls = snap.status_valid ? state_to_badge_class(snap.state) : "unk";
    const char *sys_str = snap.status_valid ? state_to_str(snap.state) : "UNAVAILABLE";
    bb_sensor_health_t i2c_h = effective_sensor_health(&snap, true);
    bb_sensor_health_t spi_h = effective_sensor_health(&snap, false);

    char evt_str[24];
    if (snap.status_valid) {
        (void)snprintf(evt_str, sizeof(evt_str), "%lu", (unsigned long)snap.event_count);
    } else {
        (void)snprintf(evt_str, sizeof(evt_str), "Unavailable");
    }

    char cap_str[48];
    if (have_stats && st_stats.total_bytes > 0ULL) {
        unsigned long free_mb = (unsigned long)(st_stats.free_bytes / (1024ULL * 1024ULL));
        unsigned long total_mb = (unsigned long)(st_stats.total_bytes / (1024ULL * 1024ULL));
        (void)snprintf(cap_str, sizeof(cap_str), "%lu MiB free / %lu MiB total", free_mb, total_mb);
    } else {
        (void)snprintf(cap_str, sizeof(cap_str), "Unavailable");
    }

    char dur_str[48];
    if (!have_stats) {
        (void)snprintf(dur_str, sizeof(dur_str), "Unavailable");
    } else if (st_stats.events_written == 0U && st_stats.write_failures == 0U) {
        (void)snprintf(dur_str, sizeof(dur_str), "No writes yet");
    } else {
        (void)snprintf(dur_str, sizeof(dur_str), "Last: %lu ms / Max: %lu ms",
                       (unsigned long)st_stats.last_write_duration_ms,
                       (unsigned long)st_stats.max_write_duration_ms);
    }

    err = send_chunk_str(
        req,
        "<!DOCTYPE html><html lang='en'><head><meta charset='utf-8'>"
        "<meta name='viewport' content='width=device-width,initial-scale=1'>"
        "<meta http-equiv='refresh' content='15'>"
        "<title>ESP32-S3 Black Box</title>"
        "<style>"
        "*{box-sizing:border-box}"
        "body{font-family:system-ui,-apple-system,sans-serif;margin:0;padding:16px;background:#111317;color:#e6edf3;line-height:1.45}"
        ".wrap{max-width:880px;margin:0 auto}"
        "header{display:flex;flex-wrap:wrap;justify-content:space-between;align-items:center;gap:12px;margin-bottom:16px;padding-bottom:12px;border-bottom:1px solid #2a313c}"
        "h1{font-size:1.25rem;margin:0;color:#f3f4f6}h2{font-size:1rem;margin:0 0 10px 0;color:#e6edf3}"
        ".sub{margin:4px 0 0 0;color:#9ca3af;font-size:0.875rem}"
        ".card{background:#181c22;border:1px solid #2a313c;border-radius:6px;padding:14px;margin-bottom:14px}"
        ".grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(180px,1fr));gap:10px}"
        ".kv{background:#12151a;border:1px solid #252b34;border-radius:4px;padding:8px 10px}"
        ".k{display:block;font-size:0.75rem;color:#9ca3af;margin-bottom:4px}"
        ".v{font-size:0.95rem;font-weight:600;color:#f3f4f6}"
        ".b{display:inline-block;padding:2px 8px;border-radius:4px;font-weight:600;font-size:0.75rem}"
        ".ok{background:#14532d;color:#bbf7d0}.warn{background:#78350f;color:#fde68a}"
        ".rec{background:#164e63;color:#a5f3fc}.err{background:#7f1d1d;color:#fecaca}.unk{background:#262b34;color:#cbd5e1}"
        "table{width:100%;border-collapse:collapse}th,td{padding:10px 8px;border-bottom:1px solid #2a313c;text-align:left}"
        "th{font-size:0.8rem;color:#9ca3af}"
        "a.btn,a.btn-sec{display:inline-flex;align-items:center;min-height:44px;padding:0 14px;border-radius:4px;text-decoration:none;font-weight:600;font-size:0.875rem;cursor:pointer}"
        "a.btn{background:#0e7490;color:#ffffff}a.btn:hover{background:#0891b2}"
        "a.btn-sec{background:#222730;color:#e6edf3;border:1px solid #374151}a.btn-sec:hover{background:#2d3440}"
        "a:focus-visible{outline:2px solid #22d3ee;outline-offset:2px}"
        ".muted{color:#9ca3af;font-size:0.875rem}"
        "</style></head><body><div class='wrap'>"
        "<header><div><h1>ESP32-S3 Event Black Box</h1>"
        "<p class='sub'>Local SoftAP Diagnostic Portal (auto-refresh 15s)</p></div>"
        "<a class='btn-sec' href='/'>Refresh</a></header><main>");
    if (err != ESP_OK) {
        return err;
    }

    err = send_chunk_fmt(
        req, line, sizeof(line),
        "<section class='card'><h2>System Telemetry</h2><div class='grid'>"
        "<div class='kv'><span class='k'>System State</span><span class='b %s'>%s</span></div>"
        "<div class='kv'><span class='k'>MPU6050 I2C</span><span class='b %s'>%s</span></div>"
        "<div class='kv'><span class='k'>BMI160 SPI</span><span class='b %s'>%s</span></div>"
        "<div class='kv'><span class='k'>microSD Storage</span><span class='b %s'>%s</span></div>"
        "<div class='kv'><span class='k'>SoftAP</span><span class='v'>%s (%u clients)</span></div>",
        sys_cls, sys_str,
        sensor_health_to_badge_class(i2c_h), sensor_health_to_str(i2c_h),
        sensor_health_to_badge_class(spi_h), sensor_health_to_str(spi_h),
        list_view.mounted ? "ok" : "err", bb_storage_status_to_str(st_status),
        snap.ap_active ? "ACTIVE" : "INACTIVE", (unsigned int)snap.connected_clients);
    if (err != ESP_OK) {
        return err;
    }

    err = send_chunk_fmt(
        req, line, sizeof(line),
        "<div class='kv'><span class='k'>OLED Display</span><span class='b %s'>%s</span></div>"
        "<div class='kv'><span class='k'>Completed Events</span><span class='v'>%s</span></div>"
        "<div class='kv'><span class='k'>SD Capacity</span><span class='v'>%s</span></div>"
        "<div class='kv'><span class='k'>Write Duration</span><span class='v'>%s</span></div>"
        "<div class='kv'><span class='k'>Active Downloads</span><span class='v'>%lu</span></div>"
        "</div></section>",
        oled_cls, oled_str,
        evt_str,
        cap_str,
        dur_str,
        (unsigned long)active_dl);
    if (err != ESP_OK) {
        return err;
    }

    err = send_chunk_str(req, "<section class='card'><h2>Completed Event Recordings</h2>");
    if (err != ESP_OK) {
        return err;
    }

    if (!list_view.mounted) {
        err = send_chunk_str(req, "<p class='err b'>microSD Storage unavailable or unmounted.</p>");
    } else if (!list_view.list_ok) {
        err = send_chunk_str(req, "<p class='err b'>Failed to enumerate completed event files.</p>");
    } else if (list_view.count == 0U) {
        err = send_chunk_str(req, "<p class='muted'>No completed event files (.CSV) recorded yet.</p>");
    } else {
        if (list_view.truncated) {
            err = send_chunk_fmt(
                req, line, sizeof(line),
                "<p class='muted'>Showing %lu of %lu completed events (bounded dashboard limit).</p>",
                (unsigned long)list_view.count, (unsigned long)list_view.total_reported);
            if (err != ESP_OK) {
                return err;
            }
        }
        err = send_chunk_str(req, "<table><thead><tr><th>Event File</th><th>Action</th></tr></thead><tbody>");
        if (err != ESP_OK) {
            return err;
        }

        for (size_t i = 0U; i < list_view.count; i++) {
            char esc_name[BB_STORAGE_MAX_FILENAME_LEN * 2U];
            if (bb_interface_html_escape(list_view.files[i], esc_name, sizeof(esc_name)) != ESP_OK) {
                continue;
            }
            err = send_chunk_fmt(
                req, line, sizeof(line),
                "<tr><td><code>%s</code></td>"
                "<td><a class='btn' href='/download?file=%s'>Download CSV</a></td></tr>",
                esc_name, esc_name);
            if (err != ESP_OK) {
                return err;
            }
        }
        err = send_chunk_str(req, "</tbody></table>");
    }

    if (err != ESP_OK) {
        return err;
    }

    err = send_chunk_str(req, "</section></main></div></body></html>");
    if (err != ESP_OK) {
        return err;
    }

    return httpd_resp_send_chunk(req, NULL, 0);
}

static esp_err_t download_get_handler(httpd_req_t *req)
{
    if (req == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    char filename[BB_STORAGE_MAX_FILENAME_LEN];
    if (bb_interface_parse_download_filename(req, filename, sizeof(filename)) != ESP_OK) {
        return send_http_status_err(req, "400 Bad Request",
                                    "Invalid or missing 'file' parameter (expected E<7-HEX>.CSV)");
    }

    if (!is_storage_mounted(bb_storage_get_status())) {
        return send_http_status_err(req, "503 Service Unavailable",
                                    "microSD Storage is unmounted or unavailable");
    }

    esp_err_t lease_err = acquire_download_slot();
    if (lease_err != ESP_OK) {
        return send_http_status_err(req, "503 Service Unavailable",
                                    (lease_err == ESP_ERR_NO_MEM)
                                        ? "Download concurrency limit reached"
                                        : "Downloads paused for Storage shutdown");
    }

    bb_storage_event_reader_t *reader = NULL;
    uint64_t file_size = 0ULL;
    esp_err_t open_err = iface_open_event(filename, &reader, &file_size);
    if (open_err != ESP_OK) {
        release_download_slot();
        if (open_err == ESP_ERR_NOT_FOUND) {
            return send_http_status_err(req, "404 Not Found", "Requested event file not found");
        }
        if (open_err == ESP_ERR_NO_MEM || open_err == ESP_ERR_INVALID_STATE) {
            return send_http_status_err(req, "503 Service Unavailable",
                                        "Storage open-file limit reached or media unavailable");
        }
        if (open_err == ESP_ERR_INVALID_ARG) {
            return send_http_status_err(req, "400 Bad Request",
                                        "Invalid event filename");
        }
        return send_http_status_err(req, "500 Internal Server Error", "Failed to open event file");
    }
    (void)file_size;

    char disp_hdr[64];
    int disp_len = snprintf(disp_hdr, sizeof(disp_hdr), "attachment; filename=\"%s\"", filename);
    if (disp_len <= 0 || (size_t)disp_len >= sizeof(disp_hdr)) {
        (void)iface_close_reader(reader);
        release_download_slot();
        return send_http_status_err(req, "500 Internal Server Error", "Header format error");
    }

    esp_err_t err = httpd_resp_set_type(req, "text/csv; charset=utf-8");
    if (err == ESP_OK) {
        err = httpd_resp_set_hdr(req, "Content-Disposition", disp_hdr);
    }
    if (err == ESP_OK) {
        err = httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    }
    if (err == ESP_OK) {
        err = httpd_resp_set_hdr(req, "X-Content-Type-Options", "nosniff");
    }
    if (err != ESP_OK) {
        (void)iface_close_reader(reader);
        release_download_slot();
        return err;
    }

    char chunk[BB_DOWNLOAD_CHUNK_SIZE];
    bool headers_sent = false;
    bool aborted_for_quiesce = false;
    esp_err_t stream_err = ESP_OK;

    for (;;) {
        if (!is_downloads_accepting()) {
            aborted_for_quiesce = true;
            stream_err = ESP_ERR_INVALID_STATE;
            break;
        }

        size_t n = 0U;
        esp_err_t rd_err = iface_read_chunk(reader, chunk, sizeof(chunk), &n);
        if (rd_err != ESP_OK) {
            stream_err = rd_err;
            break;
        }
        if (n > 0U) {
            esp_err_t send_err = httpd_resp_send_chunk(req, chunk, (ssize_t)n);
            if (send_err != ESP_OK) {
                stream_err = send_err;
                break;
            }
            headers_sent = true;
        }

        if (n < sizeof(chunk)) {
            break;
        }
    }

    (void)iface_close_reader(reader);
    release_download_slot();

    if (stream_err == ESP_OK) {
        return httpd_resp_send_chunk(req, NULL, 0);
    }

    if (!headers_sent) {
        return send_http_status_err(req,
                                    aborted_for_quiesce ? "503 Service Unavailable" : "500 Internal Server Error",
                                    aborted_for_quiesce ? "Storage shutdown in progress" : "Failed to read event file");
    }

    /* Headers/body already started: return error without 0-chunk so httpd closes socket. */
    return stream_err;
}

static esp_err_t stop_http_server(void)
{
    if (s_httpd == NULL) {
        return ESP_OK;
    }

    esp_err_t err = httpd_stop(s_httpd);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "httpd_stop failed: 0x%x (preserving handle)", (unsigned int)err);
        return err;
    }

    s_httpd = NULL;
    return ESP_OK;
}

static esp_err_t start_http_server(void)
{
    if (s_httpd != NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.max_uri_handlers = 4;
    config.lru_purge_enable = true;
    config.core_id = (BaseType_t)s_httpd_core_id;
    config.task_priority = s_httpd_priority;
    config.stack_size = s_httpd_stack_bytes;

    esp_err_t err = httpd_start(&s_httpd, &config);
    if (err != ESP_OK) {
        s_httpd = NULL;
        ESP_LOGE(TAG, "httpd_start failed: 0x%x", (unsigned int)err);
        return err;
    }

    httpd_uri_t root_uri = {
        .uri = "/",
        .method = HTTP_GET,
        .handler = root_get_handler,
        .user_ctx = NULL
    };
    httpd_uri_t download_uri = {
        .uri = "/download",
        .method = HTTP_GET,
        .handler = download_get_handler,
        .user_ctx = NULL
    };

    err = httpd_register_uri_handler(s_httpd, &root_uri);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to register '/' handler: 0x%x", (unsigned int)err);
        (void)stop_http_server();
        return err;
    }

    err = httpd_register_uri_handler(s_httpd, &download_uri);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to register '/download' handler: 0x%x", (unsigned int)err);
        (void)stop_http_server();
        return err;
    }

    return ESP_OK;
}

/* =========================================================================
 * SUB-MODUL 3: Indikator LED GPIO & OLED SSD1306 / Simulasi Log
 * ========================================================================= */
static void set_led_level_if_configured(uint32_t level)
{
    if (!s_gpio_configured || s_led_gpio == GPIO_NUM_NC) {
        return;
    }
    (void)gpio_set_level(s_led_gpio, level);
}

static void update_led_and_oled_ui(const bb_interface_status_t *snap, bool blink_toggle)
{
    uint32_t led_level = 0U;
    if (snap->status_valid && snap->state == BB_STATE_RECORDING) {
        led_level = 1U;
    } else if (snap->status_valid && (snap->state == BB_STATE_IDLE || snap->state == BB_STATE_FAULT)) {
        led_level = blink_toggle ? 1U : 0U;
    }
    set_led_level_if_configured(led_level);

    bb_storage_status_t st_status = bb_storage_get_status();
    if (bb_oled_ssd1306_is_ready()) {
        char l0[24];
        char l1[24];
        char l2[24];
        char l3[24];
        if (snap->status_valid) {
            (void)snprintf(l0, sizeof(l0), "ST:%s", state_to_str(snap->state));
            (void)snprintf(l2, sizeof(l2), "SD:%s EVT:%lu",
                           is_storage_mounted(st_status) ? "OK" : "NO",
                           (unsigned long)snap->event_count);
        } else {
            (void)snprintf(l0, sizeof(l0), "ST:UNAVAIL");
            (void)snprintf(l2, sizeof(l2), "SD:%s EVT:--",
                           is_storage_mounted(st_status) ? "OK" : "NO");
        }
        (void)snprintf(l1, sizeof(l1), "MPU:%s BMI:%s",
                       sensor_health_to_oled(effective_sensor_health(snap, true)),
                       sensor_health_to_oled(effective_sensor_health(snap, false)));
        (void)snprintf(l3, sizeof(l3), "AP:%s CLI:%u",
                       snap->ap_active ? "ON" : "OFF",
                       (unsigned int)snap->connected_clients);

        int64_t t0 = esp_timer_get_time();
        esp_err_t oled_err = bb_oled_ssd1306_render_status(l0, l1, l2, l3);
        int64_t dt_us = esp_timer_get_time() - t0;

        taskENTER_CRITICAL(&s_lock);
        if (oled_err == ESP_OK) {
            s_ui_stats.frames_rendered++;
            if (dt_us > 0 && (uint32_t)dt_us > s_ui_stats.max_flush_us) {
                s_ui_stats.max_flush_us = (uint32_t)dt_us;
            }
        } else {
            s_ui_stats.i2c_errors++;
        }
        taskEXIT_CRITICAL(&s_lock);

        if (oled_err != ESP_OK) {
            ESP_LOGW(TAG, "OLED render failed: 0x%x", (unsigned int)oled_err);
        }
        return;
    }

    ESP_LOGI(TAG, "[OLED-SIM] STATE:%s | SD:%s | AP:%s (%u) | EVT:%lu",
             snap->status_valid ? state_to_str(snap->state) : "UNAVAIL",
             bb_storage_status_to_str(st_status),
             snap->ap_active ? "ON" : "OFF",
             (unsigned int)snap->connected_clients,
             (unsigned long)snap->event_count);
}

/* =========================================================================
 * SUB-MODUL 4: FreeRTOS UI Task (Prioritas Rendah, Shutdown Kooperatif)
 * ========================================================================= */
static bool is_ui_stop_requested(void)
{
    bool stop_req = false;
    taskENTER_CRITICAL(&s_lock);
    stop_req = s_ui_task_stop_req;
    taskEXIT_CRITICAL(&s_lock);
    return stop_req;
}

static void interface_ui_task(void *pvParameters)
{
    (void)pvParameters;
    bool blink = false;
    uint32_t period_ticks_u32 = 0U;
    if (!bb_sched_ms_to_ticks(s_ui_task_cfg.period_ms, (uint32_t)configTICK_RATE_HZ, &period_ticks_u32) ||
        period_ticks_u32 == 0U) {
        period_ticks_u32 = (uint32_t)pdMS_TO_TICKS(BB_UI_TASK_PERIOD_MS);
        if (period_ticks_u32 == 0U) {
            period_ticks_u32 = 1U;
        }
    }
    TickType_t last_wake = xTaskGetTickCount();

    while (!is_ui_stop_requested()) {
        bb_interface_status_t snap = bb_interface_get_status();
        update_led_and_oled_ui(&snap, blink);
        blink = !blink;

        uint32_t hwm_bytes = (uint32_t)uxTaskGetStackHighWaterMark(NULL) * (uint32_t)sizeof(StackType_t);
        taskENTER_CRITICAL(&s_lock);
        s_ui_stats.stack_hwm_bytes = hwm_bytes;
        taskEXIT_CRITICAL(&s_lock);

        if (is_ui_stop_requested()) {
            break;
        }

        uint32_t last_wake_u32 = (uint32_t)last_wake;
        uint32_t missed = 0U;
        if (bb_sched_advance_on_overrun(&last_wake_u32, period_ticks_u32,
                                        (uint32_t)xTaskGetTickCount(), &missed)) {
            last_wake = (TickType_t)last_wake_u32;
        }
        (void)xTaskDelayUntil(&last_wake, (TickType_t)period_ticks_u32);
    }

    taskENTER_CRITICAL(&s_lock);
    s_ui_task = NULL;
    s_ui_task_exited = true;
    taskEXIT_CRITICAL(&s_lock);

    vTaskDelete(NULL);
}

static esp_err_t stop_ui_task(void)
{
    TaskHandle_t task_to_stop = NULL;

    taskENTER_CRITICAL(&s_lock);
    task_to_stop = s_ui_task;
    if (task_to_stop != NULL) {
        s_ui_task_stop_req = true;
        s_ui_task_exited = false;
    }
    taskEXIT_CRITICAL(&s_lock);

    if (task_to_stop == NULL) {
        return ESP_OK;
    }

    (void)xTaskNotifyGive(task_to_stop);

    for (uint32_t iter = 0U; iter < BB_UI_STOP_MAX_ITERS; iter++) {
        bool exited = false;
        taskENTER_CRITICAL(&s_lock);
        exited = (s_ui_task_exited || s_ui_task == NULL);
        taskEXIT_CRITICAL(&s_lock);
        if (exited) {
            return ESP_OK;
        }
        vTaskDelay(pdMS_TO_TICKS(BB_UI_STOP_POLL_MS));
    }

    ESP_LOGE(TAG, "Timed out waiting for ui_task shutdown (preserving handle)");
    return ESP_ERR_TIMEOUT;
}

/* =========================================================================
 * Helper Validasi & Cleanup Resource
 * ========================================================================= */
static esp_err_t validate_softap_config(wifi_config_t *out_cfg)
{
    if (out_cfg == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    const size_t ssid_len = strlen(BB_WIFI_SSID);
    const size_t pass_len = strlen(BB_WIFI_PASS);

    if (ssid_len == 0U || ssid_len > 32U) {
        ESP_LOGE(TAG, "Invalid SoftAP SSID length: %u", (unsigned int)ssid_len);
        return ESP_ERR_INVALID_ARG;
    }

    if (pass_len != 0U && (pass_len < 8U || pass_len > 63U)) {
        ESP_LOGE(TAG, "Invalid SoftAP password length: %u (must be 0 or 8..63)",
                 (unsigned int)pass_len);
        return ESP_ERR_INVALID_ARG;
    }

    if (BB_WIFI_CHANNEL < 1 || BB_WIFI_CHANNEL > 13 ||
        BB_WIFI_MAX_CONN < 1 || BB_WIFI_MAX_CONN > 10) {
        ESP_LOGE(TAG, "Invalid SoftAP channel (%d) or max_conn (%d)",
                 (int)BB_WIFI_CHANNEL, (int)BB_WIFI_MAX_CONN);
        return ESP_ERR_INVALID_ARG;
    }

    memset(out_cfg, 0, sizeof(*out_cfg));
    memcpy(out_cfg->ap.ssid, BB_WIFI_SSID, ssid_len);
    out_cfg->ap.ssid_len = (uint8_t)ssid_len;
    out_cfg->ap.channel = (uint8_t)BB_WIFI_CHANNEL;
    out_cfg->ap.max_connection = (uint8_t)BB_WIFI_MAX_CONN;

    if (pass_len == 0U) {
        out_cfg->ap.authmode = WIFI_AUTH_OPEN;
    } else {
        memcpy(out_cfg->ap.password, BB_WIFI_PASS, pass_len);
        out_cfg->ap.authmode = WIFI_AUTH_WPA2_PSK;
    }

    return ESP_OK;
}

static esp_err_t cleanup_init_resources(void)
{
    esp_err_t first_err = ESP_OK;

    if (s_oled_available || bb_oled_ssd1306_is_ready()) {
        esp_err_t err = bb_oled_ssd1306_deinit();
        first_err = record_first_err(first_err, err);
        if (err == ESP_OK) {
            s_oled_available = false;
        }
    }

    if (s_wifi_event_instance != NULL) {
        esp_err_t err = esp_event_handler_instance_unregister(
            WIFI_EVENT, ESP_EVENT_ANY_ID, s_wifi_event_instance);
        first_err = record_first_err(first_err, err);
        if (err == ESP_OK) {
            s_wifi_event_instance = NULL;
        }
    }

    if (s_wifi_inited) {
        esp_err_t err = esp_wifi_deinit();
        first_err = record_first_err(first_err, err);
        if (err == ESP_OK) {
            s_wifi_inited = false;
        }
    }

    if (s_owns_ap_netif && s_ap_netif != NULL && !s_wifi_inited) {
        esp_netif_destroy_default_wifi(s_ap_netif);
        s_ap_netif = NULL;
        s_owns_ap_netif = false;
    }

    if (s_owns_event_loop && s_wifi_event_instance == NULL) {
        esp_err_t err = esp_event_loop_delete_default();
        first_err = record_first_err(first_err, err);
        if (err == ESP_OK) {
            s_owns_event_loop = false;
        }
    }

    if (s_gpio_configured && s_led_gpio != GPIO_NUM_NC) {
        (void)gpio_set_level(s_led_gpio, 0U);
        (void)gpio_reset_pin(s_led_gpio);
        s_gpio_configured = false;
    }

    if (!s_oled_available && s_wifi_event_instance == NULL &&
        !s_wifi_inited && !s_owns_ap_netif && !s_owns_event_loop && !s_gpio_configured) {
        s_initialized = false;
    }
    return first_err;
}

/* =========================================================================
 * API Publik (blackbox_interface.h)
 * ========================================================================= */
static bool is_valid_core_id(int32_t core_id)
{
    return (core_id == 0 || core_id == 1 || core_id == (int32_t)tskNO_AFFINITY);
}

esp_err_t bb_interface_validate_ui_task_config(const bb_ui_oled_task_config_t *cfg)
{
    if (cfg == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (!is_valid_core_id(cfg->core_id)) {
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->priority < 1U || cfg->priority > 24U) {
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->stack_bytes < BB_UI_STACK_MIN_BYTES || cfg->stack_bytes > BB_UI_STACK_MAX_BYTES) {
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->period_ms < BB_UI_PERIOD_MIN_MS || cfg->period_ms > BB_UI_PERIOD_MAX_MS) {
        return ESP_ERR_INVALID_ARG;
    }
    uint32_t ticks = 0U;
    if (!bb_sched_ms_to_ticks(cfg->period_ms, (uint32_t)configTICK_RATE_HZ, &ticks) || ticks == 0U) {
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->i2c_timeout_ms > BB_OLED_I2C_MAX_TIMEOUT_MS) {
        return ESP_ERR_INVALID_ARG;
    }
    return ESP_OK;
}

esp_err_t bb_interface_init_with_config(const bb_interface_config_t *cfg)
{
    if (cfg == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    if (!is_valid_mount_point(cfg->storage_mount_point)) {
        ESP_LOGE(TAG, "Invalid storage_mount_point");
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->max_concurrent_downloads < 1U ||
        cfg->max_concurrent_downloads > BB_MAX_CONCURRENT_DL_HARD_CAP) {
        ESP_LOGE(TAG, "Invalid max_concurrent_downloads: %u",
                 (unsigned int)cfg->max_concurrent_downloads);
        return ESP_ERR_INVALID_ARG;
    }
    if (bb_interface_validate_ui_task_config(&cfg->ui_task) != ESP_OK) {
        ESP_LOGE(TAG, "Invalid ui_task configuration");
        return ESP_ERR_INVALID_ARG;
    }
    if (!is_valid_core_id(cfg->httpd_core_id) ||
        cfg->httpd_priority < 1U || cfg->httpd_priority > 24U ||
        cfg->httpd_stack_bytes < BB_HTTPD_STACK_MIN_BYTES ||
        cfg->httpd_stack_bytes > BB_HTTPD_STACK_MAX_BYTES) {
        ESP_LOGE(TAG, "Invalid httpd task configuration");
        return ESP_ERR_INVALID_ARG;
    }

    strncpy(s_storage_mount_point, cfg->storage_mount_point, BB_STORAGE_MAX_MOUNT_PATH_LEN);
    s_storage_mount_point[BB_STORAGE_MAX_MOUNT_PATH_LEN] = '\0';
    s_max_concurrent_downloads = cfg->max_concurrent_downloads;
    s_ui_task_cfg = cfg->ui_task;
    s_httpd_core_id = cfg->httpd_core_id;
    s_httpd_priority = cfg->httpd_priority;
    s_httpd_stack_bytes = cfg->httpd_stack_bytes;
    s_oled_configured_enabled = cfg->oled.enabled;
    s_oled_available = false;

    taskENTER_CRITICAL(&s_lock);
    memset(&s_ui_stats, 0, sizeof(s_ui_stats));
    taskEXIT_CRITICAL(&s_lock);

    bb_oled_ssd1306_config_t oled_cfg = cfg->oled;
    if (oled_cfg.i2c_timeout_ms == 0U && cfg->ui_task.i2c_timeout_ms > 0U) {
        oled_cfg.i2c_timeout_ms = cfg->ui_task.i2c_timeout_ms;
    }

    if (oled_cfg.enabled) {
        esp_err_t oled_err = bb_oled_ssd1306_init(&oled_cfg);
        if (oled_err == ESP_ERR_INVALID_ARG) {
            return oled_err;
        }
        if (oled_err != ESP_OK) {
            ESP_LOGW(TAG, "Optional OLED init failed (0x%x); continuing with LED/HTTP only",
                     (unsigned int)oled_err);
        } else {
            s_oled_available = true;
        }
    }

    /* 1. Inisialisasi GPIO LED indikator bila diaktifkan */
    if (s_led_gpio != GPIO_NUM_NC) {
        if (!GPIO_IS_VALID_OUTPUT_GPIO(s_led_gpio)) {
            ESP_LOGE(TAG, "Invalid LED GPIO: %d", (int)s_led_gpio);
            (void)cleanup_init_resources();
            return ESP_ERR_INVALID_ARG;
        }
        esp_err_t err = gpio_reset_pin(s_led_gpio);
        if (err != ESP_OK) {
            (void)cleanup_init_resources();
            return err;
        }
        err = gpio_set_direction(s_led_gpio, GPIO_MODE_OUTPUT);
        if (err != ESP_OK) {
            (void)gpio_reset_pin(s_led_gpio);
            (void)cleanup_init_resources();
            return err;
        }
        err = gpio_set_level(s_led_gpio, 0U);
        if (err != ESP_OK) {
            (void)gpio_reset_pin(s_led_gpio);
            (void)cleanup_init_resources();
            return err;
        }
        s_gpio_configured = true;
    }

    /* 2. Inisialisasi TCP/IP Netif & Default Event Loop (koeksis dengan Core) */
    esp_err_t err = esp_netif_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_netif_init failed: 0x%x", (unsigned int)err);
        (void)cleanup_init_resources();
        return err;
    }

    err = esp_event_loop_create_default();
    if (err == ESP_OK) {
        s_owns_event_loop = true;
    } else if (err == ESP_ERR_INVALID_STATE) {
        s_owns_event_loop = false;
    } else {
        ESP_LOGE(TAG, "esp_event_loop_create_default failed: 0x%x", (unsigned int)err);
        (void)cleanup_init_resources();
        return err;
    }

    s_ap_netif = esp_netif_create_default_wifi_ap();
    if (s_ap_netif == NULL) {
        ESP_LOGE(TAG, "esp_netif_create_default_wifi_ap returned NULL");
        (void)cleanup_init_resources();
        return ESP_FAIL;
    }
    s_owns_ap_netif = true;

    /* 3. Inisialisasi Wi-Fi tanpa NVS Flash agar tidak berkonflik dengan pemakaian NVS Core */
    wifi_init_config_t wifi_cfg = WIFI_INIT_CONFIG_DEFAULT();
    wifi_cfg.nvs_enable = 0;
    err = esp_wifi_init(&wifi_cfg);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_wifi_init failed: 0x%x", (unsigned int)err);
        (void)cleanup_init_resources();
        return err;
    }
    s_wifi_inited = true;

    err = esp_event_handler_instance_register(
        WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL, &s_wifi_event_instance);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_event_handler_instance_register failed: 0x%x", (unsigned int)err);
        (void)cleanup_init_resources();
        return err;
    }

    reset_status_defaults();
    s_stopping = false;
    s_initialized = true;
    return ESP_OK;
}

esp_err_t bb_interface_init(void)
{
    if (s_initialized) {
        return ESP_OK;
    }
    bb_interface_config_t cfg = BB_INTERFACE_CONFIG_DEFAULT();
    return bb_interface_init_with_config(&cfg);
}

esp_err_t bb_interface_start(void)
{
    if (!s_initialized || s_started) {
        return ESP_ERR_INVALID_STATE;
    }

    wifi_config_t wifi_config;
    esp_err_t err = validate_softap_config(&wifi_config);
    if (err != ESP_OK) {
        return err;
    }

    err = esp_wifi_set_storage(WIFI_STORAGE_RAM);
    if (err != ESP_OK) {
        return err;
    }

    err = esp_wifi_set_mode(WIFI_MODE_AP);
    if (err != ESP_OK) {
        return err;
    }

    err = esp_wifi_set_config(WIFI_IF_AP, &wifi_config);
    if (err != ESP_OK) {
        return err;
    }

    err = esp_wifi_start();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_wifi_start failed: 0x%x", (unsigned int)err);
        return err;
    }
    s_wifi_started = true;

    ESP_LOGI(TAG, "SoftAP started: ssid=%s ch=%u max_conn=%u auth=%s ip=192.168.4.1",
             BB_WIFI_SSID,
             (unsigned int)wifi_config.ap.channel,
             (unsigned int)wifi_config.ap.max_connection,
             (wifi_config.ap.authmode == WIFI_AUTH_OPEN) ? "OPEN" : "WPA2-PSK");

    taskENTER_CRITICAL(&s_lock);
    s_stopping = false;
    s_downloads_accepting = true;
    taskEXIT_CRITICAL(&s_lock);

    err = start_http_server();
    if (err != ESP_OK) {
        taskENTER_CRITICAL(&s_lock);
        s_downloads_accepting = false;
        taskEXIT_CRITICAL(&s_lock);
        (void)esp_wifi_stop();
        s_wifi_started = false;
        clear_network_status();
        return err;
    }

    taskENTER_CRITICAL(&s_lock);
    s_ui_task_stop_req = false;
    s_ui_task_exited = false;
    taskEXIT_CRITICAL(&s_lock);

    TaskHandle_t created_task = NULL;
    BaseType_t res = xTaskCreatePinnedToCore(
        interface_ui_task,
        "ui_oled_task",
        s_ui_task_cfg.stack_bytes,
        NULL,
        s_ui_task_cfg.priority,
        &created_task,
        (BaseType_t)s_ui_task_cfg.core_id
    );
    if (res != pdPASS || created_task == NULL) {
        ESP_LOGE(TAG, "Failed to create ui_oled_task");
        taskENTER_CRITICAL(&s_lock);
        s_downloads_accepting = false;
        taskEXIT_CRITICAL(&s_lock);
        (void)stop_http_server();
        (void)esp_wifi_stop();
        s_wifi_started = false;
        clear_network_status();
        return ESP_ERR_NO_MEM;
    }

    taskENTER_CRITICAL(&s_lock);
    s_ui_task = created_task;
    taskEXIT_CRITICAL(&s_lock);

    s_started = true;
    return ESP_OK;
}

esp_err_t bb_interface_quiesce_storage(uint32_t timeout_ms)
{
    taskENTER_CRITICAL(&s_lock);
    s_downloads_accepting = false;
    taskEXIT_CRITICAL(&s_lock);

    uint32_t elapsed = 0U;
    for (;;) {
        if (bb_interface_get_active_download_count() == 0U) {
            return ESP_OK;
        }
        if (elapsed >= timeout_ms) {
            return ESP_ERR_TIMEOUT;
        }
        vTaskDelay(pdMS_TO_TICKS(BB_DRAIN_POLL_MS));
        elapsed += BB_DRAIN_POLL_MS;
    }
}

void bb_interface_resume_storage(void)
{
    taskENTER_CRITICAL(&s_lock);
    if (s_started && !s_stopping && s_httpd != NULL) {
        s_downloads_accepting = true;
    }
    taskEXIT_CRITICAL(&s_lock);
}

uint32_t bb_interface_get_active_download_count(void)
{
    uint32_t count = 0U;
    taskENTER_CRITICAL(&s_lock);
    count = s_active_downloads;
    taskEXIT_CRITICAL(&s_lock);
    return count;
}

esp_err_t bb_interface_stop(void)
{
    bool any_runtime = false;
    taskENTER_CRITICAL(&s_lock);
    any_runtime = (s_started || s_ui_task != NULL || s_httpd != NULL ||
                   s_wifi_started || s_active_downloads > 0U);
    if (any_runtime) {
        s_stopping = true;
        s_downloads_accepting = false;
    }
    taskEXIT_CRITICAL(&s_lock);

    if (!any_runtime) {
        return ESP_OK;
    }

    esp_err_t first_err = ESP_OK;

    esp_err_t drain_err = bb_interface_quiesce_storage(BB_DOWNLOAD_DRAIN_TIMEOUT_MS);
    first_err = record_first_err(first_err, drain_err);

    esp_err_t ui_err = stop_ui_task();
    first_err = record_first_err(first_err, ui_err);

    if (bb_interface_get_active_download_count() == 0U) {
        esp_err_t http_err = stop_http_server();
        first_err = record_first_err(first_err, http_err);
    } else {
        ESP_LOGE(TAG, "Cannot stop HTTP server while %lu downloads remain active",
                 (unsigned long)bb_interface_get_active_download_count());
    }

    if (s_wifi_started && s_httpd == NULL) {
        esp_err_t wifi_err = esp_wifi_stop();
        first_err = record_first_err(first_err, wifi_err);
        if (wifi_err == ESP_OK) {
            s_wifi_started = false;
        }
    }

    bool ui_alive = false;
    bool dl_alive = false;
    taskENTER_CRITICAL(&s_lock);
    ui_alive = (s_ui_task != NULL);
    dl_alive = (s_active_downloads > 0U);
    taskEXIT_CRITICAL(&s_lock);

    if (!ui_alive && !dl_alive && s_httpd == NULL && !s_wifi_started) {
        clear_network_status();
        set_led_level_if_configured(0U);
        s_started = false;
        s_stopping = false;
    }

    return first_err;
}

esp_err_t bb_interface_deinit(void)
{
    if (!s_initialized) {
        return ESP_OK;
    }

    esp_err_t first_err = ESP_OK;
    esp_err_t stop_err = bb_interface_stop();
    first_err = record_first_err(first_err, stop_err);

    bool runtime_active = false;
    taskENTER_CRITICAL(&s_lock);
    runtime_active = (s_started || s_ui_task != NULL || s_httpd != NULL ||
                      s_wifi_started || s_active_downloads > 0U);
    taskEXIT_CRITICAL(&s_lock);

    if (stop_err != ESP_OK || runtime_active) {
        ESP_LOGE(TAG, "Deferring resource deinit while runtime resources remain active");
        return (first_err != ESP_OK) ? first_err : ESP_ERR_INVALID_STATE;
    }

    esp_err_t cleanup_err = cleanup_init_resources();
    first_err = record_first_err(first_err, cleanup_err);

    if (!s_initialized) {
        reset_status_defaults();
    }
    return first_err;
}

void bb_interface_update_status(const bb_interface_status_t *new_status)
{
    if (new_status == NULL || !is_valid_sys_state(new_status->state)) {
        return;
    }
    if (new_status->sensor_health_explicit &&
        (!is_valid_sensor_health(new_status->imu_i2c_health) ||
         !is_valid_sensor_health(new_status->imu_spi_health))) {
        return;
    }

    taskENTER_CRITICAL(&s_lock);
    s_status.state = new_status->state;
    s_status.imu_i2c_ok = new_status->imu_i2c_ok;
    s_status.imu_spi_ok = new_status->imu_spi_ok;
    s_status.sd_ok = new_status->sd_ok;
    s_status.event_count = new_status->event_count;
    s_status.status_valid = true;
    s_status.sensor_health_explicit = new_status->sensor_health_explicit;
    if (new_status->sensor_health_explicit) {
        s_status.imu_i2c_health = new_status->imu_i2c_health;
        s_status.imu_spi_health = new_status->imu_spi_health;
    } else {
        s_status.imu_i2c_health = new_status->imu_i2c_ok
                                      ? BB_SENSOR_HEALTH_OK
                                      : BB_SENSOR_HEALTH_UNAVAILABLE;
        s_status.imu_spi_health = new_status->imu_spi_ok
                                      ? BB_SENSOR_HEALTH_OK
                                      : BB_SENSOR_HEALTH_UNAVAILABLE;
    }
    taskEXIT_CRITICAL(&s_lock);
}

bb_interface_status_t bb_interface_get_status(void)
{
    bb_interface_status_t copy;
    taskENTER_CRITICAL(&s_lock);
    copy = s_status;
    taskEXIT_CRITICAL(&s_lock);
    return copy;
}

esp_err_t bb_interface_get_ui_stats(bb_ui_oled_stats_t *out_stats)
{
    if (out_stats == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    taskENTER_CRITICAL(&s_lock);
    *out_stats = s_ui_stats;
    taskEXIT_CRITICAL(&s_lock);
    return ESP_OK;
}
