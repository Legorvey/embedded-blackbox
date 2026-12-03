#include "interface_host_mocks.h"
#include "blackbox_interface.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <io.h>
#define mock_fileno _fileno
#else
#include <unistd.h>
#define mock_fileno fileno
#endif

esp_event_base_t WIFI_EVENT = "WIFI_EVENT";

mock_iface_faults_t g_mock_faults;
mock_iface_state_t g_mock_state;

static int s_dummy_netif = 1;
static int s_dummy_httpd = 1;
static int s_dummy_task = 1;
static int s_dummy_ev_inst = 1;
static int s_dummy_i2c_bus = 1;
static int s_dummy_i2c_dev = 1;
static bool s_fread_forced_err = false;

static void record_seq(const char *name)
{
    if (g_mock_state.seq_len < MOCK_MAX_LOG_SEQ) {
        size_t len = strlen(name);
        if (len >= sizeof(g_mock_state.seq[0])) {
            len = sizeof(g_mock_state.seq[0]) - 1U;
        }
        memcpy(g_mock_state.seq[g_mock_state.seq_len], name, len);
        g_mock_state.seq[g_mock_state.seq_len][len] = '\0';
        g_mock_state.seq_len++;
    }
}

void mock_iface_reset(void)
{
    memset(&g_mock_faults, 0, sizeof(g_mock_faults));
    memset(&g_mock_state, 0, sizeof(g_mock_state));
    g_mock_faults.is_regular_override = -1;
    g_mock_state.last_nvs_enable = -1;
    g_mock_state.last_gpio_pin = -1;
    s_fread_forced_err = false;
}

void mock_iface_reset_http_resp(void)
{
    memset(g_mock_state.resp_type, 0, sizeof(g_mock_state.resp_type));
    memset(g_mock_state.resp_content_disp, 0, sizeof(g_mock_state.resp_content_disp));
    memset(g_mock_state.resp_cache_ctrl, 0, sizeof(g_mock_state.resp_cache_ctrl));
    memset(g_mock_state.resp_nosniff, 0, sizeof(g_mock_state.resp_nosniff));
    memset(g_mock_state.resp_custom_status, 0, sizeof(g_mock_state.resp_custom_status));
    memset(g_mock_state.resp_custom_msg, 0, sizeof(g_mock_state.resp_custom_msg));
    g_mock_state.resp_body[0] = '\0';
    g_mock_state.resp_len = 0U;
    g_mock_state.resp_chunk_calls = 0;
    g_mock_state.resp_chunk_terminated = false;
    g_mock_state.resp_err_calls = 0;
    g_mock_state.last_resp_err_code = (httpd_err_code_t)0;
}

const httpd_uri_t *mock_iface_find_uri(const char *uri)
{
    if (uri == NULL) {
        return NULL;
    }
    for (int i = 0; i < g_mock_state.registered_uri_count; i++) {
        if (strcmp(g_mock_state.registered_uris[i].uri, uri) == 0) {
            return &g_mock_state.registered_uris[i];
        }
    }
    return NULL;
}

/* =========================================================================
 * File I/O Mocks (defaulting to real host stdio for Storage-Interface tests)
 * ========================================================================= */
FILE *bb_iface_mock_fopen(const char *path, const char *mode)
{
    g_mock_state.fopen_calls++;
    s_fread_forced_err = false;
    if (g_mock_faults.fopen_fail_errno != 0) {
        errno = g_mock_faults.fopen_fail_errno;
        return NULL;
    }
    FILE *fp = fopen(path, mode);
    if (fp != NULL) {
        g_mock_state.open_file_count++;
    }
    return fp;
}

int bb_iface_mock_is_regular(FILE *fp, bool *out_regular)
{
    if (fp == NULL || out_regular == NULL) {
        return -1;
    }
    if (g_mock_faults.is_regular_override == 0) {
        *out_regular = false;
        return 0;
    }
    if (g_mock_faults.is_regular_override == 1) {
        *out_regular = true;
        return 0;
    }
    struct stat st;
    int fd = mock_fileno(fp);
    if (fd < 0 || fstat(fd, &st) != 0) {
        return -1;
    }
    *out_regular = ((st.st_mode & S_IFREG) != 0);
    return 0;
}

size_t bb_iface_mock_fread(void *ptr, size_t size, size_t nmemb, FILE *fp)
{
    g_mock_state.fread_calls++;
    if (g_mock_faults.fread_fail_after_calls > 0 &&
        g_mock_state.fread_calls >= g_mock_faults.fread_fail_after_calls) {
        s_fread_forced_err = true;
        errno = EIO;
        return 0U;
    }
    return fread(ptr, size, nmemb, fp);
}

int bb_iface_mock_ferror(FILE *fp)
{
    if (s_fread_forced_err) {
        return 1;
    }
    return ferror(fp);
}

int bb_iface_mock_fclose(FILE *fp)
{
    g_mock_state.fclose_calls++;
    if (g_mock_state.open_file_count > 0) {
        g_mock_state.open_file_count--;
    }
    s_fread_forced_err = false;
    return fclose(fp);
}

/* =========================================================================
 * Wi-Fi / Netif / Event Loop Mocks
 * ========================================================================= */
esp_err_t esp_netif_init(void)
{
    g_mock_state.netif_init_calls++;
    record_seq("netif_init");
    return g_mock_faults.netif_init_ret;
}

esp_err_t esp_netif_deinit(void)
{
    g_mock_state.netif_deinit_calls++;
    record_seq("netif_deinit");
    return ESP_FAIL;
}

esp_err_t esp_event_loop_create_default(void)
{
    g_mock_state.event_loop_create_calls++;
    record_seq("ev_loop_create");
    return g_mock_faults.event_loop_create_ret;
}

esp_err_t esp_event_loop_delete_default(void)
{
    g_mock_state.event_loop_delete_calls++;
    record_seq("ev_loop_delete");
    return g_mock_faults.event_loop_delete_ret;
}

esp_netif_t *esp_netif_create_default_wifi_ap(void)
{
    g_mock_state.netif_create_ap_calls++;
    record_seq("netif_create_ap");
    if (g_mock_faults.netif_create_ap_fail) {
        return NULL;
    }
    return (esp_netif_t *)&s_dummy_netif;
}

void esp_netif_destroy_default_wifi(void *esp_netif)
{
    (void)esp_netif;
    g_mock_state.netif_destroy_ap_calls++;
    record_seq("netif_destroy_ap");
}

esp_err_t esp_wifi_init(const wifi_init_config_t *config)
{
    g_mock_state.wifi_init_calls++;
    record_seq("wifi_init");
    if (config != NULL) {
        g_mock_state.last_nvs_enable = config->nvs_enable;
    }
    return g_mock_faults.wifi_init_ret;
}

esp_err_t esp_wifi_deinit(void)
{
    g_mock_state.wifi_deinit_calls++;
    record_seq("wifi_deinit");
    return g_mock_faults.wifi_deinit_ret;
}

esp_err_t esp_event_handler_instance_register(esp_event_base_t event_base,
                                              int32_t event_id,
                                              esp_event_handler_t event_handler,
                                              void *event_handler_arg,
                                              esp_event_handler_instance_t *instance)
{
    (void)event_base;
    (void)event_id;
    g_mock_state.event_reg_calls++;
    record_seq("ev_reg");
    if (g_mock_faults.event_reg_ret != ESP_OK) {
        return g_mock_faults.event_reg_ret;
    }
    g_mock_state.registered_wifi_handler = event_handler;
    g_mock_state.registered_wifi_arg = event_handler_arg;
    if (instance != NULL) {
        *instance = &s_dummy_ev_inst;
    }
    return ESP_OK;
}

esp_err_t esp_event_handler_instance_unregister(esp_event_base_t event_base,
                                                int32_t event_id,
                                                esp_event_handler_instance_t instance)
{
    (void)event_base;
    (void)event_id;
    (void)instance;
    g_mock_state.event_unreg_calls++;
    record_seq("ev_unreg");
    if (g_mock_faults.event_unreg_ret == ESP_OK) {
        g_mock_state.registered_wifi_handler = NULL;
    }
    return g_mock_faults.event_unreg_ret;
}

esp_err_t esp_wifi_set_storage(wifi_storage_t storage)
{
    g_mock_state.last_wifi_storage = storage;
    return g_mock_faults.wifi_set_storage_ret;
}

esp_err_t esp_wifi_set_mode(wifi_mode_t mode)
{
    g_mock_state.last_wifi_mode = mode;
    return g_mock_faults.wifi_set_mode_ret;
}

esp_err_t esp_wifi_set_config(wifi_interface_t interface, wifi_config_t *conf)
{
    (void)interface;
    if (conf != NULL) {
        g_mock_state.last_wifi_config = *conf;
    }
    return g_mock_faults.wifi_set_config_ret;
}

esp_err_t esp_wifi_start(void)
{
    g_mock_state.wifi_start_calls++;
    record_seq("wifi_start");
    return g_mock_faults.wifi_start_ret;
}

esp_err_t esp_wifi_stop(void)
{
    g_mock_state.wifi_stop_calls++;
    record_seq("wifi_stop");
    return g_mock_faults.wifi_stop_ret;
}

/* =========================================================================
 * HTTP Server Mocks
 * ========================================================================= */
esp_err_t httpd_start(httpd_handle_t *handle, const httpd_config_t *config)
{
    g_mock_state.httpd_start_calls++;
    if (config != NULL) {
        g_mock_state.last_httpd_stack_size = config->stack_size;
    }
    record_seq("httpd_start");
    if (g_mock_faults.httpd_start_ret != ESP_OK) {
        return g_mock_faults.httpd_start_ret;
    }
    if (handle != NULL) {
        *handle = &s_dummy_httpd;
    }
    return ESP_OK;
}

esp_err_t httpd_stop(httpd_handle_t handle)
{
    (void)handle;
    g_mock_state.httpd_stop_calls++;
    record_seq("httpd_stop");
    return g_mock_faults.httpd_stop_ret;
}

esp_err_t httpd_register_uri_handler(httpd_handle_t handle, const httpd_uri_t *uri_handler)
{
    (void)handle;
    g_mock_state.httpd_reg_calls++;
    if (g_mock_faults.httpd_reg_fail_on_call == g_mock_state.httpd_reg_calls) {
        return (g_mock_faults.httpd_reg_ret != ESP_OK) ? g_mock_faults.httpd_reg_ret : ESP_FAIL;
    }
    if (uri_handler != NULL && g_mock_state.registered_uri_count < MOCK_MAX_URI_HANDLERS) {
        g_mock_state.registered_uris[g_mock_state.registered_uri_count++] = *uri_handler;
    }
    return ESP_OK;
}

esp_err_t httpd_resp_set_type(httpd_req_t *r, const char *type)
{
    (void)r;
    if (g_mock_faults.httpd_resp_set_type_ret != ESP_OK) {
        return g_mock_faults.httpd_resp_set_type_ret;
    }
    if (type != NULL) {
        size_t len = strlen(type);
        if (len >= sizeof(g_mock_state.resp_type)) {
            len = sizeof(g_mock_state.resp_type) - 1U;
        }
        memcpy(g_mock_state.resp_type, type, len);
        g_mock_state.resp_type[len] = '\0';
    }
    return ESP_OK;
}

esp_err_t httpd_resp_set_hdr(httpd_req_t *r, const char *field, const char *value)
{
    (void)r;
    if (g_mock_faults.httpd_resp_set_hdr_ret != ESP_OK) {
        return g_mock_faults.httpd_resp_set_hdr_ret;
    }
    if (field != NULL && value != NULL) {
        char *dst = NULL;
        size_t dst_sz = 0U;
        if (strcmp(field, "Content-Disposition") == 0) {
            dst = g_mock_state.resp_content_disp;
            dst_sz = sizeof(g_mock_state.resp_content_disp);
        } else if (strcmp(field, "Cache-Control") == 0) {
            dst = g_mock_state.resp_cache_ctrl;
            dst_sz = sizeof(g_mock_state.resp_cache_ctrl);
        } else if (strcmp(field, "X-Content-Type-Options") == 0) {
            dst = g_mock_state.resp_nosniff;
            dst_sz = sizeof(g_mock_state.resp_nosniff);
        }
        if (dst != NULL) {
            size_t len = strlen(value);
            if (len >= dst_sz) {
                len = dst_sz - 1U;
            }
            memcpy(dst, value, len);
            dst[len] = '\0';
        }
    }
    return ESP_OK;
}

esp_err_t httpd_resp_send(httpd_req_t *r, const char *buf, ssize_t buf_len)
{
    (void)r;
    if (g_mock_faults.httpd_resp_send_ret != ESP_OK) {
        return g_mock_faults.httpd_resp_send_ret;
    }
    if (buf != NULL) {
        size_t copy_len = (buf_len < 0) ? strlen(buf) : (size_t)buf_len;
        if (copy_len >= sizeof(g_mock_state.resp_body)) {
            copy_len = sizeof(g_mock_state.resp_body) - 1U;
        }
        memcpy(g_mock_state.resp_body, buf, copy_len);
        g_mock_state.resp_body[copy_len] = '\0';
        g_mock_state.resp_len = copy_len;
    }
    return ESP_OK;
}

esp_err_t httpd_resp_send_chunk(httpd_req_t *r, const char *buf, ssize_t buf_len)
{
    (void)r;
    g_mock_state.resp_chunk_calls++;
    if (g_mock_faults.on_chunk_cb != NULL) {
        g_mock_faults.on_chunk_cb(g_mock_state.resp_chunk_calls, g_mock_faults.on_chunk_ctx);
    }
    if (g_mock_faults.httpd_chunk_fail_on_call > 0 &&
        g_mock_state.resp_chunk_calls >= g_mock_faults.httpd_chunk_fail_on_call) {
        return (g_mock_faults.httpd_chunk_fail_ret != ESP_OK)
            ? g_mock_faults.httpd_chunk_fail_ret
            : ESP_ERR_HTTPD_RESP_SEND;
    }

    if (buf_len == 0 || buf == NULL) {
        g_mock_state.resp_chunk_terminated = true;
        return ESP_OK;
    }

    size_t add_len = (buf_len < 0) ? strlen(buf) : (size_t)buf_len;
    size_t avail = (sizeof(g_mock_state.resp_body) - 1U) - g_mock_state.resp_len;
    size_t copy_len = (add_len <= avail) ? add_len : avail;
    if (copy_len > 0U) {
        memcpy(g_mock_state.resp_body + g_mock_state.resp_len, buf, copy_len);
        g_mock_state.resp_len += copy_len;
        g_mock_state.resp_body[g_mock_state.resp_len] = '\0';
    }
    return ESP_OK;
}

esp_err_t httpd_resp_send_err(httpd_req_t *req, httpd_err_code_t error, const char *msg)
{
    (void)req;
    (void)msg;
    g_mock_state.resp_err_calls++;
    g_mock_state.last_resp_err_code = error;
    return ESP_OK;
}

esp_err_t httpd_resp_send_custom_err(httpd_req_t *req, const char *status, const char *msg)
{
    (void)req;
    g_mock_state.resp_err_calls++;
    if (status != NULL) {
        strncpy(g_mock_state.resp_custom_status, status, sizeof(g_mock_state.resp_custom_status) - 1U);
        g_mock_state.resp_custom_status[sizeof(g_mock_state.resp_custom_status) - 1U] = '\0';
    }
    if (msg != NULL) {
        strncpy(g_mock_state.resp_custom_msg, msg, sizeof(g_mock_state.resp_custom_msg) - 1U);
        g_mock_state.resp_custom_msg[sizeof(g_mock_state.resp_custom_msg) - 1U] = '\0';
    }
    return ESP_OK;
}

size_t httpd_req_get_url_query_len(httpd_req_t *r)
{
    if (r == NULL || r->query_str == NULL) {
        return 0U;
    }
    return strlen(r->query_str);
}

esp_err_t httpd_req_get_url_query_str(httpd_req_t *r, char *buf, size_t buf_len)
{
    if (r == NULL || buf == NULL || buf_len == 0U) {
        return ESP_ERR_INVALID_ARG;
    }
    if (r->query_str == NULL || r->query_str[0] == '\0') {
        return ESP_ERR_NOT_FOUND;
    }
    size_t len = strlen(r->query_str);
    size_t copy_len = (len < buf_len) ? len : (buf_len - 1U);
    memcpy(buf, r->query_str, copy_len);
    buf[copy_len] = '\0';
    return (buf_len < len + 1U) ? ESP_ERR_HTTPD_RESULT_TRUNC : ESP_OK;
}

static bool mock_ieq_n(const char *a, const char *b, size_t n)
{
    for (size_t i = 0U; i < n; i++) {
        if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i])) {
            return false;
        }
    }
    return true;
}

esp_err_t httpd_query_key_value(const char *qry, const char *key, char *val, size_t val_size)
{
    if (qry == NULL || key == NULL || val == NULL || val_size == 0U) {
        return ESP_ERR_INVALID_ARG;
    }
    const char *p = qry;
    size_t key_len = strlen(key);
    while (*p != '\0') {
        const char *eq = strchr(p, '=');
        if (eq == NULL) {
            break;
        }
        size_t cur_key_len = (size_t)(eq - p);
        const char *val_start = eq + 1;
        const char *amp = strchr(val_start, '&');
        const char *val_end = (amp != NULL) ? amp : (val_start + strlen(val_start));
        if (cur_key_len == key_len && mock_ieq_n(p, key, key_len)) {
            size_t needed = (size_t)(val_end - val_start) + 1U;
            size_t copy_len = (needed <= val_size) ? (needed - 1U) : (val_size - 1U);
            memcpy(val, val_start, copy_len);
            val[copy_len] = '\0';
            return (val_size < needed) ? ESP_ERR_HTTPD_RESULT_TRUNC : ESP_OK;
        }
        if (amp == NULL) {
            break;
        }
        p = amp + 1;
    }
    return ESP_ERR_NOT_FOUND;
}

/* =========================================================================
 * GPIO, FreeRTOS & I2C Master Mocks
 * ========================================================================= */
esp_err_t gpio_reset_pin(gpio_num_t gpio_num)
{
    g_mock_state.last_gpio_pin = gpio_num;
    return ESP_OK;
}

esp_err_t gpio_set_direction(gpio_num_t gpio_num, gpio_mode_t mode)
{
    (void)mode;
    g_mock_state.last_gpio_pin = gpio_num;
    return ESP_OK;
}

esp_err_t gpio_set_level(gpio_num_t gpio_num, uint32_t level)
{
    g_mock_state.last_gpio_pin = gpio_num;
    g_mock_state.last_gpio_level = level;
    return ESP_OK;
}

BaseType_t xTaskCreate(TaskFunction_t pvTaskCode,
                       const char *const pcName,
                       const uint32_t usStackDepth,
                       void *const pvParameters,
                       UBaseType_t uxPriority,
                       TaskHandle_t *const pxCreatedTask)
{
    (void)pcName;
    g_mock_state.task_create_calls++;
    record_seq("task_create");
    if (g_mock_faults.task_create_fail) {
        return pdFAIL;
    }
    g_mock_state.last_task_fn = pvTaskCode;
    g_mock_state.last_task_arg = pvParameters;
    g_mock_state.last_task_stack = usStackDepth;
    g_mock_state.last_task_prio = uxPriority;
    if (pxCreatedTask != NULL) {
        *pxCreatedTask = &s_dummy_task;
    }
    return pdPASS;
}

void vTaskDelete(TaskHandle_t xTaskToDelete)
{
    (void)xTaskToDelete;
    g_mock_state.task_delete_calls++;
    record_seq("task_delete");
    if (g_mock_state.task_exit_jmp_armed) {
        g_mock_state.task_exit_jmp_armed = false;
        longjmp(g_mock_state.task_exit_jmp, 1);
    }
}

void vTaskDelay(const TickType_t xTicksToDelay)
{
    (void)xTicksToDelay;
}

uint32_t ulTaskNotifyTake(BaseType_t xClearCountOnExit, TickType_t xTicksToWait)
{
    (void)xClearCountOnExit;
    (void)xTicksToWait;
    if (g_mock_state.notify_iterations_before_exit > 0) {
        g_mock_state.notify_iterations_before_exit--;
        if (g_mock_state.notify_iterations_before_exit == 0) {
            (void)bb_interface_stop();
        }
    }
    return 1U;
}

BaseType_t xTaskNotifyGive(TaskHandle_t xTaskToNotify)
{
    (void)xTaskToNotify;
    g_mock_state.task_notify_give_calls++;
    record_seq("task_notify");

    if (!g_mock_faults.ui_task_hang_on_stop && g_mock_state.last_task_fn != NULL) {
        g_mock_state.task_exit_jmp_armed = true;
        if (setjmp(g_mock_state.task_exit_jmp) == 0) {
            g_mock_state.last_task_fn(g_mock_state.last_task_arg);
        }
        g_mock_state.task_exit_jmp_armed = false;
    }
    return pdPASS;
}

esp_err_t i2c_new_master_bus(const i2c_master_bus_config_t *bus_config,
                             i2c_master_bus_handle_t *ret_bus_handle)
{
    g_mock_state.i2c_new_bus_calls++;
    if (bus_config != NULL) {
        g_mock_state.i2c_last_port = bus_config->i2c_port;
    }
    if (g_mock_faults.i2c_new_bus_ret != ESP_OK) {
        return g_mock_faults.i2c_new_bus_ret;
    }
    if (ret_bus_handle != NULL) {
        *ret_bus_handle = &s_dummy_i2c_bus;
    }
    return ESP_OK;
}

esp_err_t i2c_del_master_bus(i2c_master_bus_handle_t bus_handle)
{
    (void)bus_handle;
    g_mock_state.i2c_del_bus_calls++;
    return g_mock_faults.i2c_del_bus_ret;
}

esp_err_t i2c_master_bus_add_device(i2c_master_bus_handle_t bus_handle,
                                    const i2c_device_config_t *dev_config,
                                    i2c_master_dev_handle_t *ret_handle)
{
    (void)bus_handle;
    g_mock_state.i2c_add_dev_calls++;
    if (dev_config != NULL) {
        g_mock_state.i2c_last_dev_addr = dev_config->device_address;
        g_mock_state.i2c_last_scl_speed_hz = dev_config->scl_speed_hz;
    }
    if (g_mock_faults.i2c_add_dev_ret != ESP_OK) {
        return g_mock_faults.i2c_add_dev_ret;
    }
    if (ret_handle != NULL) {
        *ret_handle = &s_dummy_i2c_dev;
    }
    return ESP_OK;
}

esp_err_t i2c_master_bus_rm_device(i2c_master_dev_handle_t handle)
{
    (void)handle;
    g_mock_state.i2c_rm_dev_calls++;
    return g_mock_faults.i2c_rm_dev_ret;
}

esp_err_t i2c_master_transmit(i2c_master_dev_handle_t i2c_dev,
                              const uint8_t *write_buffer,
                              size_t write_size,
                              int xfer_timeout_ms)
{
    (void)i2c_dev;
    (void)xfer_timeout_ms;
    g_mock_state.i2c_tx_calls++;
    if (write_size > g_mock_state.i2c_max_tx_size) {
        g_mock_state.i2c_max_tx_size = write_size;
    }
    if (write_buffer != NULL) {
        size_t copy_len = (write_size <= MOCK_I2C_MAX_TX_LOG) ? write_size : MOCK_I2C_MAX_TX_LOG;
        if (g_mock_state.i2c_tx_calls == 1) {
            memcpy(g_mock_state.i2c_first_tx_bytes, write_buffer, copy_len);
            g_mock_state.i2c_first_tx_len = copy_len;
        } else if (g_mock_state.i2c_tx_calls == 2) {
            memcpy(g_mock_state.i2c_second_tx_bytes, write_buffer, copy_len);
            g_mock_state.i2c_second_tx_len = copy_len;
        }
    }
    if (g_mock_faults.i2c_tx_fail_on_call > 0 &&
        g_mock_state.i2c_tx_calls >= g_mock_faults.i2c_tx_fail_on_call) {
        return (g_mock_faults.i2c_tx_ret != ESP_OK) ? g_mock_faults.i2c_tx_ret : ESP_ERR_TIMEOUT;
    }
    return ESP_OK;
}
