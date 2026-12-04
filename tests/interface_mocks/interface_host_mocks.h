#ifndef INTERFACE_HOST_MOCKS_H
#define INTERFACE_HOST_MOCKS_H

#include <setjmp.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"
#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "freertos/task.h"

#define MOCK_MAX_LOG_SEQ        64
#define MOCK_MAX_URI_HANDLERS   8
#define MOCK_MAX_RESP_BODY      131072
#define MOCK_MAX_HDR_VAL        128
#define MOCK_I2C_MAX_TX_LOG     64

typedef void (*mock_chunk_cb_t)(int chunk_call_idx, void *ctx);

typedef struct {
    esp_err_t netif_init_ret;
    esp_err_t event_loop_create_ret;
    esp_err_t event_loop_delete_ret;
    bool netif_create_ap_fail;
    esp_err_t wifi_init_ret;
    esp_err_t wifi_deinit_ret;
    esp_err_t event_reg_ret;
    esp_err_t event_unreg_ret;
    esp_err_t wifi_set_storage_ret;
    esp_err_t wifi_set_mode_ret;
    esp_err_t wifi_set_config_ret;
    esp_err_t wifi_start_ret;
    esp_err_t wifi_stop_ret;
    esp_err_t httpd_start_ret;
    esp_err_t httpd_stop_ret;
    int httpd_reg_fail_on_call; /* 0 = never, 1 = 1st, 2 = 2nd */
    esp_err_t httpd_reg_ret;
    esp_err_t httpd_resp_set_type_ret;
    esp_err_t httpd_resp_set_hdr_ret;
    esp_err_t httpd_resp_send_ret;
    int httpd_chunk_fail_on_call; /* 0 = never */
    esp_err_t httpd_chunk_fail_ret;
    mock_chunk_cb_t on_chunk_cb;
    void *on_chunk_ctx;
    bool task_create_fail;
    bool ui_task_hang_on_stop; /* true = xTaskNotifyGive does NOT invoke task exit */

    /* Storage reader-lease fault injection */
    esp_err_t reader_open_override_err; /* ESP_OK = delegate to real bb_storage_open_completed_event */
    int reader_read_fail_after_calls;   /* 0 = never, >0 = fail on Nth read call */
    esp_err_t reader_read_fail_ret;

    /* I2C master fault injection */
    esp_err_t i2c_new_bus_ret;
    esp_err_t i2c_add_dev_ret;
    esp_err_t i2c_rm_dev_ret;
    esp_err_t i2c_del_bus_ret;
    int i2c_tx_fail_on_call;    /* 0 = never */
    esp_err_t i2c_tx_ret;
} mock_iface_faults_t;

typedef struct {
    int netif_init_calls;
    int netif_deinit_calls;
    int event_loop_create_calls;
    int event_loop_delete_calls;
    int netif_create_ap_calls;
    int netif_destroy_ap_calls;
    int wifi_init_calls;
    int wifi_deinit_calls;
    int event_reg_calls;
    int event_unreg_calls;
    int wifi_start_calls;
    int wifi_stop_calls;
    int httpd_start_calls;
    int httpd_stop_calls;
    int httpd_reg_calls;
    int task_create_calls;
    int task_delete_calls;
    int task_notify_give_calls;

    size_t last_httpd_stack_size;
    int last_httpd_core_id;
    unsigned int last_httpd_priority;
    int last_nvs_enable;
    wifi_mode_t last_wifi_mode;
    wifi_storage_t last_wifi_storage;
    wifi_config_t last_wifi_config;
    uint32_t last_gpio_level;
    int last_gpio_pin;

    esp_event_handler_t registered_wifi_handler;
    void *registered_wifi_arg;

    httpd_uri_t registered_uris[MOCK_MAX_URI_HANDLERS];
    int registered_uri_count;

    char resp_type[64];
    char resp_content_disp[MOCK_MAX_HDR_VAL];
    char resp_cache_ctrl[MOCK_MAX_HDR_VAL];
    char resp_nosniff[MOCK_MAX_HDR_VAL];
    char resp_custom_status[64];
    char resp_custom_msg[128];
    char resp_body[MOCK_MAX_RESP_BODY];
    size_t resp_len;
    int resp_chunk_calls;
    bool resp_chunk_terminated;
    int resp_err_calls;
    httpd_err_code_t last_resp_err_code;

    /* Reader-lease tracking */
    int reader_open_calls;
    int reader_close_calls;
    int reader_read_calls;

    /* I2C tracking */
    int i2c_new_bus_calls;
    int i2c_del_bus_calls;
    int i2c_add_dev_calls;
    int i2c_rm_dev_calls;
    int i2c_tx_calls;
    size_t i2c_max_tx_size;
    uint16_t i2c_last_dev_addr;
    uint32_t i2c_last_scl_speed_hz;
    i2c_port_num_t i2c_last_port;
    uint8_t i2c_first_tx_bytes[MOCK_I2C_MAX_TX_LOG];
    size_t i2c_first_tx_len;
    uint8_t i2c_second_tx_bytes[MOCK_I2C_MAX_TX_LOG];
    size_t i2c_second_tx_len;

    TaskFunction_t last_task_fn;
    void *last_task_arg;
    uint32_t last_task_stack;
    UBaseType_t last_task_prio;
    BaseType_t last_task_core_id;
    int task_delay_until_calls;
    uint32_t mock_tick_count;
    int64_t mock_timer_us;
    UBaseType_t mock_hwm_words;

    char seq[MOCK_MAX_LOG_SEQ][24];
    int seq_len;

    bool task_exit_jmp_armed;
    jmp_buf task_exit_jmp;
    int notify_iterations_before_exit;
} mock_iface_state_t;

extern mock_iface_faults_t g_mock_faults;
extern mock_iface_state_t g_mock_state;

void mock_iface_reset(void);
void mock_iface_reset_http_resp(void);
const httpd_uri_t *mock_iface_find_uri(const char *uri);

#endif /* INTERFACE_HOST_MOCKS_H */
