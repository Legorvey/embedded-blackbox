#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define test_mkdir(p) _mkdir(p)
#else
#include <sys/stat.h>
#define test_mkdir(p) mkdir((p), 0777)
#endif

#include "blackbox_interface.h"
#include "blackbox_storage.h"
#include "interface_host_mocks.h"

/* Exposed under BB_INTERFACE_HOST_TEST in blackbox_interface.c */
esp_err_t bb_interface_html_escape(const char *src, char *dst, size_t dst_size);
esp_err_t bb_interface_parse_download_filename(httpd_req_t *req, char *out_filename, size_t out_size);

static int g_passed = 0;
static int g_failed = 0;

#define ASSERT_TRUE(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "  [FAIL] %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        return 1; \
    } \
} while (0)

#define ASSERT_EQ(actual, expected) do { \
    long _a = (long)(actual); \
    long _e = (long)(expected); \
    if (_a != _e) { \
        fprintf(stderr, "  [FAIL] %s:%d: %s == %ld (expected %ld)\n", \
                __FILE__, __LINE__, #actual, _a, _e); \
        return 1; \
    } \
} while (0)

#define RUN_TEST(fn) do { \
    mock_iface_reset(); \
    (void)bb_interface_deinit(); \
    (void)bb_storage_deinit(); \
    int _rc = (fn)(); \
    (void)bb_interface_deinit(); \
    (void)bb_storage_deinit(); \
    if (_rc == 0) { \
        printf("[PASS] %s\n", #fn); \
        g_passed++; \
    } else { \
        printf("[FAIL] %s\n", #fn); \
        g_failed++; \
    } \
} while (0)

static const char *TEST_SD_DIR = "./host_iface10_sd";

static void clean_test_sd_dir(void)
{
    char path[64];
    for (uint32_t id = 1U; id <= 40U; id++) {
        (void)snprintf(path, sizeof(path), "%s/E%07lX.CSV", TEST_SD_DIR, (unsigned long)id);
        (void)remove(path);
        (void)snprintf(path, sizeof(path), "%s/E%07lX.TMP", TEST_SD_DIR, (unsigned long)id);
        (void)remove(path);
    }
    (void)snprintf(path, sizeof(path), "%s/BBTEST00.CSV", TEST_SD_DIR);
    (void)remove(path);
    (void)snprintf(path, sizeof(path), "%s/README.TXT", TEST_SD_DIR);
    (void)remove(path);
}

static esp_err_t mount_host_storage(void)
{
    (void)bb_storage_deinit();
    (void)test_mkdir(TEST_SD_DIR);
    clean_test_sd_dir();

    bb_storage_config_t cfg = BB_STORAGE_CONFIG_DEFAULT();
    cfg.mount_point = TEST_SD_DIR;
    cfg.host_id = SPI2_HOST;
    cfg.gpio_mosi = 11;
    cfg.gpio_miso = 13;
    cfg.gpio_sclk = 12;
    cfg.gpio_cs = 10;
    cfg.max_open_files = 4;
    return bb_storage_init(&cfg);
}

static esp_err_t write_host_event(uint32_t event_id, size_t sample_count, char *out_path, size_t out_sz)
{
    bb_storage_sample_t *samples = (bb_storage_sample_t *)calloc(sample_count, sizeof(bb_storage_sample_t));
    if (samples == NULL) {
        return ESP_ERR_NO_MEM;
    }
    for (size_t i = 0U; i < sample_count; i++) {
        samples[i].timestamp_us = 1000000ULL + (uint64_t)i * 10000ULL;
        samples[i].offset_ms = (int32_t)i * 10;
        samples[i].sensor_id = (uint8_t)((i % 2U == 0U) ? BB_SENSOR_MPU6050_I2C : BB_SENSOR_ADXL345_SPI);
        samples[i].accel_x_mg = 100 + (int32_t)i;
        samples[i].accel_y_mg = -50;
        samples[i].accel_z_mg = 1000;
        samples[i].gyro_x_mdps = (samples[i].sensor_id == BB_SENSOR_MPU6050_I2C) ? 250 : 0;
        samples[i].gyro_y_mdps = -120;
        samples[i].gyro_z_mdps = 45;
    }

    bb_event_record_t ev = {
        .format_version = BB_STORAGE_FORMAT_VERSION,
        .sample_rate_hz = 100U,
        .event_id = event_id,
        .trigger_timestamp_us = 1000000ULL,
        .flags = (uint32_t)BB_EVENT_FLAG_SIMULATED,
        .pre_event_samples = 0U,
        .post_event_samples = sample_count,
        .sample_count = sample_count,
        .samples = samples
    };

    esp_err_t err = bb_storage_write_event(&ev, out_path, out_sz);
    free(samples);
    return err;
}

static int init_iface_with_test_sd(void)
{
    bb_interface_config_t cfg = BB_INTERFACE_CONFIG_DEFAULT();
    cfg.storage_mount_point = TEST_SD_DIR;
    cfg.max_concurrent_downloads = 1U;
    ASSERT_EQ(bb_interface_init_with_config(&cfg), ESP_OK);
    ASSERT_EQ(bb_interface_start(), ESP_OK);
    return 0;
}

/* 1. Status API & validation */
static int test_status_api_and_validation(void)
{
    bb_interface_status_t st = bb_interface_get_status();
    ASSERT_EQ(st.state, BB_STATE_BOOT);
    ASSERT_EQ(st.imu_i2c_ok, false);
    ASSERT_EQ(st.imu_spi_ok, false);
    ASSERT_EQ(st.sd_ok, false);
    ASSERT_EQ(st.event_count, 0);
    ASSERT_EQ(st.ap_active, false);
    ASSERT_EQ(st.connected_clients, 0);

    bb_interface_update_status(NULL);
    ASSERT_EQ(bb_interface_get_status().state, BB_STATE_BOOT);

    bb_interface_status_t upd = {
        .state = BB_STATE_RECORDING,
        .imu_i2c_ok = true,
        .imu_spi_ok = true,
        .sd_ok = true,
        .event_count = 42U,
        .ap_active = true,
        .connected_clients = 9U
    };
    bb_interface_update_status(&upd);
    st = bb_interface_get_status();
    ASSERT_EQ(st.state, BB_STATE_RECORDING);
    ASSERT_EQ(st.event_count, 42U);
    ASSERT_EQ(st.ap_active, false);
    ASSERT_EQ(st.connected_clients, 0);

    upd.state = (bb_sys_state_t)-1;
    upd.event_count = 999U;
    bb_interface_update_status(&upd);
    ASSERT_EQ(bb_interface_get_status().state, BB_STATE_RECORDING);
    ASSERT_EQ(bb_interface_get_status().event_count, 42U);
    return 0;
}

/* 2. Normal lifecycle + reverse teardown + config validation */
static int test_normal_lifecycle_and_config_validation(void)
{
    bb_interface_config_t bad = BB_INTERFACE_CONFIG_DEFAULT();
    ASSERT_EQ(bb_interface_init_with_config(NULL), ESP_ERR_INVALID_ARG);
    bad.storage_mount_point = "sdcard"; /* Missing leading '/' */
    ASSERT_EQ(bb_interface_init_with_config(&bad), ESP_ERR_INVALID_ARG);
    bad.storage_mount_point = "/sdcard/"; /* Trailing slash */
    ASSERT_EQ(bb_interface_init_with_config(&bad), ESP_ERR_INVALID_ARG);
    bad.storage_mount_point = "/sdcard";
    bad.max_concurrent_downloads = 4U; /* Exceeds hard cap 3 */
    ASSERT_EQ(bb_interface_init_with_config(&bad), ESP_ERR_INVALID_ARG);

    ASSERT_EQ(bb_interface_init(), ESP_OK);
    ASSERT_EQ(g_mock_state.last_nvs_enable, 0);
    ASSERT_EQ(bb_interface_start(), ESP_OK);
    ASSERT_EQ(g_mock_state.last_httpd_stack_size, 8192U);
    ASSERT_EQ(g_mock_state.last_httpd_core_id, 0);
    ASSERT_EQ(g_mock_state.last_httpd_priority, 5U);
    ASSERT_EQ(g_mock_state.last_task_core_id, 0);
    ASSERT_EQ(g_mock_state.last_task_prio, 2U);
    ASSERT_EQ(g_mock_state.last_task_stack, 4096U);
    ASSERT_EQ(g_mock_state.httpd_reg_calls, 2);

    g_mock_state.seq_len = 0;
    ASSERT_EQ(bb_interface_stop(), ESP_OK);
    ASSERT_EQ(bb_interface_deinit(), ESP_OK);
    ASSERT_EQ(g_mock_state.netif_deinit_calls, 0);
    ASSERT_EQ(strcmp(g_mock_state.seq[0], "task_notify"), 0);
    ASSERT_EQ(strcmp(g_mock_state.seq[1], "task_delete"), 0);
    ASSERT_EQ(strcmp(g_mock_state.seq[2], "httpd_stop"), 0);
    ASSERT_EQ(strcmp(g_mock_state.seq[3], "wifi_stop"), 0);
    ASSERT_EQ(strcmp(g_mock_state.seq[4], "ev_unreg"), 0);
    ASSERT_EQ(strcmp(g_mock_state.seq[5], "wifi_deinit"), 0);
    ASSERT_EQ(strcmp(g_mock_state.seq[6], "netif_destroy_ap"), 0);
    ASSERT_EQ(strcmp(g_mock_state.seq[7], "ev_loop_delete"), 0);

    /* Re-init cleanly */
    ASSERT_EQ(bb_interface_init(), ESP_OK);
    ASSERT_EQ(bb_interface_start(), ESP_OK);
    ASSERT_EQ(bb_interface_deinit(), ESP_OK);
    return 0;
}

/* 3. Shared event loop & partial init/start rollback */
static int test_shared_event_loop_and_rollbacks(void)
{
    g_mock_faults.event_loop_create_ret = ESP_ERR_INVALID_STATE;
    ASSERT_EQ(bb_interface_init(), ESP_OK);
    ASSERT_EQ(bb_interface_start(), ESP_OK);
    ASSERT_EQ(bb_interface_deinit(), ESP_OK);
    ASSERT_EQ(g_mock_state.event_loop_delete_calls, 0);

    mock_iface_reset();
    ASSERT_EQ(bb_interface_init(), ESP_OK);
    g_mock_faults.task_create_fail = true;
    ASSERT_EQ(bb_interface_start(), ESP_ERR_NO_MEM);
    ASSERT_EQ(g_mock_state.httpd_stop_calls, 1);
    ASSERT_EQ(g_mock_state.wifi_stop_calls, 1);
    ASSERT_EQ(bb_interface_deinit(), ESP_OK);
    return 0;
}

/* 4. Hardened shutdown: UI timeout & httpd_stop failure preserve handles & allow retry */
static int test_hardened_shutdown_timeout_and_httpd_fail(void)
{
    ASSERT_EQ(bb_interface_init(), ESP_OK);
    ASSERT_EQ(bb_interface_start(), ESP_OK);

    /* Case A: UI task hangs -> stop() returns ESP_ERR_TIMEOUT, deinit() refuses cleanup */
    g_mock_faults.ui_task_hang_on_stop = true;
    ASSERT_EQ(bb_interface_stop(), ESP_ERR_TIMEOUT);
    ASSERT_EQ(bb_interface_deinit(), ESP_ERR_TIMEOUT);
    /* Wi-Fi & event loop must NOT have been destroyed while ui_task handle is still live */
    ASSERT_EQ(g_mock_state.wifi_deinit_calls, 0);
    ASSERT_EQ(g_mock_state.event_loop_delete_calls, 0);

    /* Clear hang and retry deinit -> cleans up cleanly */
    g_mock_faults.ui_task_hang_on_stop = false;
    ASSERT_EQ(bb_interface_deinit(), ESP_OK);
    ASSERT_EQ(g_mock_state.wifi_deinit_calls, 1);
    ASSERT_EQ(g_mock_state.event_loop_delete_calls, 1);

    /* Case B: httpd_stop fails -> handle preserved, Wi-Fi NOT stopped, retry succeeds */
    mock_iface_reset();
    ASSERT_EQ(bb_interface_init(), ESP_OK);
    ASSERT_EQ(bb_interface_start(), ESP_OK);
    g_mock_faults.httpd_stop_ret = ESP_FAIL;
    ASSERT_EQ(bb_interface_stop(), ESP_FAIL);
    ASSERT_EQ(g_mock_state.wifi_stop_calls, 0);
    ASSERT_EQ(bb_interface_deinit(), ESP_FAIL);
    ASSERT_EQ(g_mock_state.wifi_deinit_calls, 0);

    g_mock_faults.httpd_stop_ret = ESP_OK;
    ASSERT_EQ(bb_interface_deinit(), ESP_OK);
    ASSERT_EQ(g_mock_state.httpd_stop_calls, 3);
    ASSERT_EQ(g_mock_state.wifi_stop_calls, 1);
    ASSERT_EQ(g_mock_state.wifi_deinit_calls, 1);
    return 0;
}

/* 5. Dashboard event listing: unmounted, empty, valid sorted, bounded truncation, HTML escape */
static int test_dashboard_event_listing_and_escaping(void)
{
    char esc[32];
    ASSERT_EQ(bb_interface_html_escape("<a&\"b'>", esc, sizeof(esc)), ESP_OK);
    ASSERT_EQ(strcmp(esc, "&lt;a&amp;&quot;b&#39;&gt;"), 0);
    ASSERT_EQ(bb_interface_html_escape("<script>", esc, 6U), ESP_ERR_INVALID_SIZE);

    /* Unmounted Storage */
    (void)bb_storage_deinit();
    ASSERT_EQ(init_iface_with_test_sd(), 0);
    const httpd_uri_t *root = mock_iface_find_uri("/");
    ASSERT_TRUE(root != NULL);

    httpd_req_t req = {0};
    mock_iface_reset_http_resp();
    ASSERT_EQ(root->handler(&req), ESP_OK);
    ASSERT_TRUE(g_mock_state.resp_chunk_terminated);
    ASSERT_TRUE(strstr(g_mock_state.resp_body, "unavailable or unmounted") != NULL);

    /* Mounted but empty */
    ASSERT_EQ(mount_host_storage(), ESP_OK);
    mock_iface_reset_http_resp();
    ASSERT_EQ(root->handler(&req), ESP_OK);
    ASSERT_TRUE(strstr(g_mock_state.resp_body, "No completed event files") != NULL);

    /* Write 2 completed events + 1 .TMP + 1 unrelated file */
    ASSERT_EQ(write_host_event(1U, 3U, NULL, 0U), ESP_OK);
    ASSERT_EQ(write_host_event(5U, 4U, NULL, 0U), ESP_OK);
    {
        char tmp_path[64];
        (void)snprintf(tmp_path, sizeof(tmp_path), "%s/E0000009.TMP", TEST_SD_DIR);
        FILE *fp = fopen(tmp_path, "wb");
        ASSERT_TRUE(fp != NULL);
        fputs("partial", fp);
        fclose(fp);

        (void)snprintf(tmp_path, sizeof(tmp_path), "%s/README.TXT", TEST_SD_DIR);
        fp = fopen(tmp_path, "wb");
        ASSERT_TRUE(fp != NULL);
        fputs("ignore", fp);
        fclose(fp);
    }

    mock_iface_reset_http_resp();
    ASSERT_EQ(root->handler(&req), ESP_OK);
    const char *p5 = strstr(g_mock_state.resp_body, "E0000005.CSV");
    const char *p1 = strstr(g_mock_state.resp_body, "E0000001.CSV");
    ASSERT_TRUE(p5 != NULL && p1 != NULL);
    ASSERT_TRUE(p5 < p1); /* Descending order: newest ID first */
    ASSERT_TRUE(strstr(g_mock_state.resp_body, "E0000009.TMP") == NULL);
    ASSERT_TRUE(strstr(g_mock_state.resp_body, "README.TXT") == NULL);
    ASSERT_TRUE(strstr(g_mock_state.resp_body, "/download?file=E0000005.CSV") != NULL);

    /* Bounded list capacity (> 32 events -> capped + truncation message) */
    for (uint32_t id = 6U; id <= 36U; id++) {
        ASSERT_EQ(write_host_event(id, 2U, NULL, 0U), ESP_OK);
    }
    mock_iface_reset_http_resp();
    ASSERT_EQ(root->handler(&req), ESP_OK);
    ASSERT_TRUE(strstr(g_mock_state.resp_body, "Showing 32 of 33 completed events") != NULL);

    ASSERT_EQ(bb_interface_deinit(), ESP_OK);
    clean_test_sd_dir();
    (void)bb_storage_deinit();
    return 0;
}

/* 6. HTTP download security: invalid/malicious query & filename rejection */
static int test_http_download_security_and_validation(void)
{
    ASSERT_EQ(mount_host_storage(), ESP_OK);
    ASSERT_EQ(write_host_event(1U, 3U, NULL, 0U), ESP_OK);
    ASSERT_EQ(init_iface_with_test_sd(), 0);

    const httpd_uri_t *dl = mock_iface_find_uri("/download");
    ASSERT_TRUE(dl != NULL);
    ASSERT_EQ(dl->handler(NULL), ESP_ERR_INVALID_ARG);

    const char *bad_queries[] = {
        NULL,
        "",
        "other=E0000001.CSV",
        "file=",
        "file=E0000001.TMP",
        "file=E0000000.CSV",
        "file=e0000001.csv",
        "file=BBTEST00.CSV",
        "file=README.TXT",
        "file=../E0000001.CSV",
        "file=/sdcard/E0000001.CSV",
        "file=..\\E0000001.CSV",
        "file=%2e%2e%2fE0000001.CSV",
        "file=E0000001%2ECSV",
        "file=E0000001.CSV%00",
        "file=E0000001.CSV&file=E0000002.CSV",
        "file=E0000001.CSV&FILE=E0000002.CSV",
        "file=E0000001.CSV&extra=1",
        "file=E0000001.CSV\r\nX-Inject:1",
        "file=E0000001.CSV_OVERSIZED_FILENAME_VALUE_1234567890"
    };

    for (size_t i = 0U; i < sizeof(bad_queries) / sizeof(bad_queries[0]); i++) {
        httpd_req_t req = { .query_str = bad_queries[i] };
        mock_iface_reset_http_resp();
        ASSERT_EQ(dl->handler(&req), ESP_OK);
        ASSERT_EQ(strcmp(g_mock_state.resp_custom_status, "400 Bad Request"), 0);
        ASSERT_EQ(g_mock_state.reader_open_calls, 0);
        ASSERT_EQ(bb_storage_get_active_reader_count(), 0U);
    }

    ASSERT_EQ(bb_interface_deinit(), ESP_OK);
    clean_test_sd_dir();
    (void)bb_storage_deinit();
    return 0;
}

/* 7. Real bounded chunked CSV download + Storage CRC32 verification */
static int test_http_download_valid_multi_chunk_and_crc(void)
{
    ASSERT_EQ(mount_host_storage(), ESP_OK);
    char saved_path[BB_STORAGE_MAX_PATH_LEN];
    /* 120 samples -> > 4500 bytes -> exercises multiple 1024-byte chunks */
    ASSERT_EQ(write_host_event(0x1AU, 120U, saved_path, sizeof(saved_path)), ESP_OK);
    ASSERT_EQ(bb_storage_verify_event_file(saved_path, 0x1AU, 120U), ESP_OK);

    ASSERT_EQ(init_iface_with_test_sd(), 0);
    const httpd_uri_t *dl = mock_iface_find_uri("/download");
    ASSERT_TRUE(dl != NULL);

    httpd_req_t req = { .query_str = "file=E000001A.CSV" };
    mock_iface_reset_http_resp();
    ASSERT_EQ(dl->handler(&req), ESP_OK);

    ASSERT_EQ(strcmp(g_mock_state.resp_type, "text/csv; charset=utf-8"), 0);
    ASSERT_EQ(strcmp(g_mock_state.resp_content_disp, "attachment; filename=\"E000001A.CSV\""), 0);
    ASSERT_TRUE(g_mock_state.resp_chunk_calls >= 5);
    ASSERT_TRUE(g_mock_state.resp_chunk_terminated);
    ASSERT_EQ(bb_storage_get_active_reader_count(), 0U);
    ASSERT_EQ(bb_interface_get_active_download_count(), 0U);

    /* Compare streamed HTTP bytes byte-for-byte with file on disk */
    FILE *fp = fopen(saved_path, "rb");
    ASSERT_TRUE(fp != NULL);
    char disk_buf[16384];
    size_t disk_len = fread(disk_buf, 1U, sizeof(disk_buf), fp);
    fclose(fp);
    ASSERT_EQ(g_mock_state.resp_len, disk_len);
    ASSERT_EQ(memcmp(g_mock_state.resp_body, disk_buf, disk_len), 0);

    ASSERT_EQ(bb_interface_deinit(), ESP_OK);
    clean_test_sd_dir();
    (void)bb_storage_deinit();
    return 0;
}

/* 8. Download errors: missing file, unmounted SD, ENFILE limit, read error, send failure */
static int test_http_download_errors_and_cleanup(void)
{
    ASSERT_EQ(mount_host_storage(), ESP_OK);
    ASSERT_EQ(write_host_event(2U, 100U, NULL, 0U), ESP_OK);
    ASSERT_EQ(init_iface_with_test_sd(), 0);
    const httpd_uri_t *dl = mock_iface_find_uri("/download");
    ASSERT_TRUE(dl != NULL);

    /* Missing file -> 404 */
    httpd_req_t req_missing = { .query_str = "file=E0000099.CSV" };
    mock_iface_reset_http_resp();
    ASSERT_EQ(dl->handler(&req_missing), ESP_OK);
    ASSERT_EQ(strcmp(g_mock_state.resp_custom_status, "404 Not Found"), 0);
    ASSERT_EQ(bb_storage_get_active_reader_count(), 0U);

    /* Open-file / reader-lease limit -> 503 */
    httpd_req_t req_ok = { .query_str = "file=E0000002.CSV" };
    mock_iface_reset_http_resp();
    g_mock_faults.reader_open_override_err = ESP_ERR_NO_MEM;
    ASSERT_EQ(dl->handler(&req_ok), ESP_OK);
    ASSERT_EQ(strcmp(g_mock_state.resp_custom_status, "503 Service Unavailable"), 0);
    ASSERT_EQ(bb_storage_get_active_reader_count(), 0U);
    g_mock_faults.reader_open_override_err = ESP_OK;

    /* Mid-stream read failure (after chunk 1) -> returns ESP_FAIL, NO 0-chunk, releases reader */
    mock_iface_reset_http_resp();
    g_mock_state.reader_read_calls = 0;
    g_mock_faults.reader_read_fail_after_calls = 2;
    g_mock_faults.reader_read_fail_ret = ESP_FAIL;
    ASSERT_EQ(dl->handler(&req_ok), ESP_FAIL);
    ASSERT_TRUE(!g_mock_state.resp_chunk_terminated);
    ASSERT_EQ(bb_storage_get_active_reader_count(), 0U);
    ASSERT_EQ(bb_interface_get_active_download_count(), 0U);
    g_mock_faults.reader_read_fail_after_calls = 0;

    /* Mid-stream client disconnect / send failure on chunk 2 -> returns send err, releases reader */
    mock_iface_reset_http_resp();
    g_mock_faults.httpd_chunk_fail_on_call = 2;
    g_mock_faults.httpd_chunk_fail_ret = ESP_ERR_HTTPD_RESP_SEND;
    ASSERT_EQ(dl->handler(&req_ok), ESP_ERR_HTTPD_RESP_SEND);
    ASSERT_TRUE(!g_mock_state.resp_chunk_terminated);
    ASSERT_EQ(bb_storage_get_active_reader_count(), 0U);
    ASSERT_EQ(bb_interface_get_active_download_count(), 0U);
    g_mock_faults.httpd_chunk_fail_on_call = 0;

    /* Unmounted Storage -> 503 */
    ASSERT_EQ(bb_storage_deinit(), ESP_OK);
    mock_iface_reset_http_resp();
    ASSERT_EQ(dl->handler(&req_ok), ESP_OK);
    ASSERT_EQ(strcmp(g_mock_state.resp_custom_status, "503 Service Unavailable"), 0);
    ASSERT_EQ(bb_storage_get_active_reader_count(), 0U);

    ASSERT_EQ(bb_interface_deinit(), ESP_OK);
    clean_test_sd_dir();
    return 0;
}

/* 9. Quiesce during active download + concurrency cap */
static void quiesce_on_chunk_1_cb(int chunk_call_idx, void *ctx)
{
    int *called = (int *)ctx;
    if (chunk_call_idx == 1) {
        *called = 1;
        /* Simulate Storage unmount coordinator pausing downloads mid-stream */
        (void)bb_interface_quiesce_storage(0U);
    }
}

static int test_quiesce_coordination_mid_stream(void)
{
    ASSERT_EQ(mount_host_storage(), ESP_OK);
    ASSERT_EQ(write_host_event(3U, 100U, NULL, 0U), ESP_OK);
    ASSERT_EQ(init_iface_with_test_sd(), 0);
    const httpd_uri_t *dl = mock_iface_find_uri("/download");
    ASSERT_TRUE(dl != NULL);

    int cb_fired = 0;
    g_mock_faults.on_chunk_cb = quiesce_on_chunk_1_cb;
    g_mock_faults.on_chunk_ctx = &cb_fired;

    httpd_req_t req = { .query_str = "file=E0000003.CSV" };
    mock_iface_reset_http_resp();
    /* Quiesce aborted stream on iteration 2 after chunk 1 was sent */
    ASSERT_EQ(dl->handler(&req), ESP_ERR_INVALID_STATE);
    ASSERT_EQ(cb_fired, 1);
    ASSERT_EQ(bb_storage_get_active_reader_count(), 0U);
    ASSERT_EQ(bb_interface_get_active_download_count(), 0U);
    ASSERT_TRUE(!g_mock_state.resp_chunk_terminated);

    /* New download rejected while quiesced */
    g_mock_faults.on_chunk_cb = NULL;
    mock_iface_reset_http_resp();
    ASSERT_EQ(dl->handler(&req), ESP_OK);
    ASSERT_EQ(strcmp(g_mock_state.resp_custom_status, "503 Service Unavailable"), 0);

    /* Resume storage -> download works again */
    bb_interface_resume_storage();
    mock_iface_reset_http_resp();
    ASSERT_EQ(dl->handler(&req), ESP_OK);
    ASSERT_TRUE(g_mock_state.resp_chunk_terminated);
    ASSERT_EQ(bb_storage_get_active_reader_count(), 0U);

    ASSERT_EQ(bb_interface_deinit(), ESP_OK);
    clean_test_sd_dir();
    (void)bb_storage_deinit();
    return 0;
}

/* 10. Wi-Fi SoftAP tracking & LED UI task loop */
static int test_wifi_tracking_and_led_ui_task(void)
{
    ASSERT_EQ(bb_interface_init(), ESP_OK);
    ASSERT_EQ(bb_interface_start(), ESP_OK);

    g_mock_state.registered_wifi_handler(
        g_mock_state.registered_wifi_arg, WIFI_EVENT, WIFI_EVENT_AP_START, NULL);
    g_mock_state.registered_wifi_handler(
        g_mock_state.registered_wifi_arg, WIFI_EVENT, WIFI_EVENT_AP_STACONNECTED, NULL);
    ASSERT_EQ(bb_interface_get_status().ap_active, true);
    ASSERT_EQ(bb_interface_get_status().connected_clients, 1);

    bb_interface_status_t st = {
        .state = BB_STATE_RECORDING,
        .imu_i2c_ok = true,
        .imu_spi_ok = true,
        .sd_ok = false,
        .event_count = 7U
    };
    bb_interface_update_status(&st);

    g_mock_state.notify_iterations_before_exit = 2;
    g_mock_state.task_exit_jmp_armed = true;
    if (setjmp(g_mock_state.task_exit_jmp) == 0) {
        g_mock_state.last_task_fn(g_mock_state.last_task_arg);
    }
    g_mock_state.task_exit_jmp_armed = false;

    ASSERT_EQ(g_mock_state.last_gpio_pin, GPIO_NUM_2);
    ASSERT_EQ(g_mock_state.last_gpio_level, 0U);
    ASSERT_EQ(bb_interface_deinit(), ESP_OK);
    return 0;
}

/* 11. Status snapshot consistency, unavailable telemetry & write duration display */
static int test_status_snapshot_and_unavailable_telemetry(void)
{
    ASSERT_EQ(init_iface_with_test_sd(), 0);
    const httpd_uri_t *root = mock_iface_find_uri("/");
    ASSERT_TRUE(root != NULL);

    /* Before Core/main pushes status, telemetry must report UNAVAILABLE (no fake zero/healthy) */
    httpd_req_t req = {0};
    mock_iface_reset_http_resp();
    ASSERT_EQ(root->handler(&req), ESP_OK);
    ASSERT_TRUE(strstr(g_mock_state.resp_body, "UNAVAILABLE") != NULL);
    ASSERT_TRUE(strstr(g_mock_state.resp_body, "Unavailable") != NULL);
    ASSERT_TRUE(strstr(g_mock_state.resp_body, "microSD Storage unavailable or unmounted") != NULL);

    /* Mount Storage and write one event -> dashboard shows write duration */
    ASSERT_EQ(mount_host_storage(), ESP_OK);
    ASSERT_EQ(write_host_event(1U, 3U, NULL, 0U), ESP_OK);

    bb_interface_status_t st = {
        .state = BB_STATE_IDLE,
        .imu_i2c_ok = false,
        .imu_spi_ok = true,
        .sd_ok = true,
        .event_count = 1U,
        .status_valid = true,
        .sensor_health_explicit = true,
        .imu_i2c_health = BB_SENSOR_HEALTH_INIT_ONLY,
        .imu_spi_health = BB_SENSOR_HEALTH_OK
    };
    bb_interface_update_status(&st);

    mock_iface_reset_http_resp();
    ASSERT_EQ(root->handler(&req), ESP_OK);
    ASSERT_TRUE(strstr(g_mock_state.resp_body, "INIT ONLY") != NULL);
    ASSERT_TRUE(strstr(g_mock_state.resp_body, "Last:") != NULL);
    ASSERT_TRUE(strstr(g_mock_state.resp_body, "Max:") != NULL);

    ASSERT_EQ(bb_interface_deinit(), ESP_OK);
    clean_test_sd_dir();
    (void)bb_storage_deinit();
    return 0;
}

/* 12. Duplicate init/start rejection & real Storage reader-lease writer reservation */
static int test_duplicate_init_start_and_reader_lease_slot_cap(void)
{
    (void)bb_storage_deinit();
    ASSERT_TRUE(test_mkdir(TEST_SD_DIR) == 0 || errno == EEXIST);
    clean_test_sd_dir();

    bb_storage_config_t sd_cfg = BB_STORAGE_CONFIG_DEFAULT();
    sd_cfg.mount_point = TEST_SD_DIR;
    sd_cfg.host_id = SPI2_HOST;
    sd_cfg.gpio_mosi = 11;
    sd_cfg.gpio_miso = 13;
    sd_cfg.gpio_sclk = 12;
    sd_cfg.gpio_cs = 10;
    sd_cfg.max_open_files = 2; /* Reserves 1 slot for writer -> max 1 reader */
    ASSERT_EQ(bb_storage_init(&sd_cfg), ESP_OK);
    ASSERT_EQ(write_host_event(1U, 5U, NULL, 0U), ESP_OK);

    bb_interface_config_t cfg = BB_INTERFACE_CONFIG_DEFAULT();
    cfg.storage_mount_point = TEST_SD_DIR;
    ASSERT_EQ(bb_interface_init_with_config(&cfg), ESP_OK);
    ASSERT_EQ(bb_interface_init_with_config(&cfg), ESP_ERR_INVALID_STATE);
    ASSERT_EQ(bb_interface_start(), ESP_OK);
    ASSERT_EQ(bb_interface_start(), ESP_ERR_INVALID_STATE);

    /* Hold the 1 permitted reader lease -> HTTP download must get 503 */
    bb_storage_event_reader_t *held_reader = NULL;
    ASSERT_EQ(bb_storage_open_completed_event("E0000001.CSV", &held_reader, NULL), ESP_OK);
    ASSERT_EQ(bb_storage_get_active_reader_count(), 1U);

    const httpd_uri_t *dl = mock_iface_find_uri("/download");
    ASSERT_TRUE(dl != NULL);
    httpd_req_t req = { .query_str = "file=E0000001.CSV" };
    mock_iface_reset_http_resp();
    ASSERT_EQ(dl->handler(&req), ESP_OK);
    ASSERT_EQ(strcmp(g_mock_state.resp_custom_status, "503 Service Unavailable"), 0);

    ASSERT_EQ(bb_storage_close_event_reader(held_reader), ESP_OK);
    ASSERT_EQ(bb_storage_get_active_reader_count(), 0U);

    ASSERT_EQ(bb_interface_deinit(), ESP_OK);
    clean_test_sd_dir();
    (void)bb_storage_deinit();
    return 0;
}

int main(void)
{
    printf("=== Black Box Phase 15D Interface & Storage-HTTP Host Test Suite ===\n");
    RUN_TEST(test_status_api_and_validation);
    RUN_TEST(test_normal_lifecycle_and_config_validation);
    RUN_TEST(test_shared_event_loop_and_rollbacks);
    RUN_TEST(test_hardened_shutdown_timeout_and_httpd_fail);
    RUN_TEST(test_dashboard_event_listing_and_escaping);
    RUN_TEST(test_http_download_security_and_validation);
    RUN_TEST(test_http_download_valid_multi_chunk_and_crc);
    RUN_TEST(test_http_download_errors_and_cleanup);
    RUN_TEST(test_quiesce_coordination_mid_stream);
    RUN_TEST(test_wifi_tracking_and_led_ui_task);
    RUN_TEST(test_status_snapshot_and_unavailable_telemetry);
    RUN_TEST(test_duplicate_init_start_and_reader_lease_slot_cap);

    printf("\nSummary: %d passed, %d failed\n", g_passed, g_failed);
    return (g_failed == 0) ? 0 : 1;
}
