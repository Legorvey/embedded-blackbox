#ifndef MOCK_ESP_HTTP_SERVER_H
#define MOCK_ESP_HTTP_SERVER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

#if defined(_WIN32) && !defined(_SSIZE_T_DEFINED) && !defined(__ssize_t_defined)
typedef ptrdiff_t ssize_t;
#define _SSIZE_T_DEFINED
#define __ssize_t_defined
#endif

typedef void *httpd_handle_t;

typedef enum {
    HTTP_GET = 1
} httpd_method_t;

typedef enum {
    HTTPD_500_INTERNAL_SERVER_ERROR = 500,
    HTTPD_400_BAD_REQUEST = 400,
    HTTPD_404_NOT_FOUND = 404
} httpd_err_code_t;

#define ESP_ERR_HTTPD_BASE          0xb000
#define ESP_ERR_HTTPD_INVALID_REQ   (ESP_ERR_HTTPD_BASE + 3)
#define ESP_ERR_HTTPD_RESULT_TRUNC  (ESP_ERR_HTTPD_BASE + 4)
#define ESP_ERR_HTTPD_RESP_HDR      (ESP_ERR_HTTPD_BASE + 5)
#define ESP_ERR_HTTPD_RESP_SEND     (ESP_ERR_HTTPD_BASE + 6)

typedef struct httpd_req {
    const char *query_str;
    int dummy;
} httpd_req_t;

typedef esp_err_t (*httpd_uri_handler_t)(httpd_req_t *r);

typedef struct {
    const char *uri;
    httpd_method_t method;
    httpd_uri_handler_t handler;
    void *user_ctx;
} httpd_uri_t;

typedef struct {
    size_t stack_size;
    uint16_t max_uri_handlers;
    bool lru_purge_enable;
    int core_id;
    unsigned int task_priority;
} httpd_config_t;

#define HTTPD_DEFAULT_CONFIG() { .stack_size = 4096U, .max_uri_handlers = 8, .lru_purge_enable = false, .core_id = 0, .task_priority = 5U }

esp_err_t httpd_start(httpd_handle_t *handle, const httpd_config_t *config);
esp_err_t httpd_stop(httpd_handle_t handle);
esp_err_t httpd_register_uri_handler(httpd_handle_t handle, const httpd_uri_t *uri_handler);
esp_err_t httpd_resp_set_type(httpd_req_t *r, const char *type);
esp_err_t httpd_resp_set_hdr(httpd_req_t *r, const char *field, const char *value);
esp_err_t httpd_resp_send(httpd_req_t *r, const char *buf, ssize_t buf_len);
esp_err_t httpd_resp_send_chunk(httpd_req_t *r, const char *buf, ssize_t buf_len);
esp_err_t httpd_resp_send_err(httpd_req_t *req, httpd_err_code_t error, const char *msg);
esp_err_t httpd_resp_send_custom_err(httpd_req_t *req, const char *status, const char *msg);
size_t httpd_req_get_url_query_len(httpd_req_t *r);
esp_err_t httpd_req_get_url_query_str(httpd_req_t *r, char *buf, size_t buf_len);
esp_err_t httpd_query_key_value(const char *qry, const char *key, char *val, size_t val_size);

#endif /* MOCK_ESP_HTTP_SERVER_H */
