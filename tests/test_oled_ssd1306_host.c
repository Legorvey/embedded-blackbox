#include <stdio.h>
#include <string.h>

#include "bb_oled_ssd1306.h"
#include "blackbox_interface.h"
#include "interface_host_mocks.h"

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
    (void)bb_oled_ssd1306_deinit(); \
    int _rc = (fn)(); \
    (void)bb_oled_ssd1306_deinit(); \
    if (_rc == 0) { \
        printf("[PASS] %s\n", #fn); \
        g_passed++; \
    } else { \
        printf("[FAIL] %s\n", #fn); \
        g_failed++; \
    } \
} while (0)

static int g_dummy_shared_bus = 1;

static int test_oled_disabled_default_and_invalid_config(void)
{
    bb_oled_ssd1306_config_t def = BB_OLED_SSD1306_CONFIG_DEFAULT();
    ASSERT_EQ(def.enabled, false);
    ASSERT_EQ(bb_oled_ssd1306_init(&def), ESP_OK);
    ASSERT_EQ(bb_oled_ssd1306_is_ready(), false);
    ASSERT_EQ(g_mock_state.i2c_new_bus_calls, 0);
    ASSERT_EQ(g_mock_state.i2c_add_dev_calls, 0);
    ASSERT_EQ(g_mock_state.i2c_tx_calls, 0);

    ASSERT_EQ(bb_oled_ssd1306_init(NULL), ESP_ERR_INVALID_ARG);

    bb_oled_ssd1306_config_t cfg = BB_OLED_SSD1306_CONFIG_DEFAULT();
    cfg.enabled = true;
    cfg.existing_bus = (i2c_master_bus_handle_t)&g_dummy_shared_bus;

    cfg.i2c_addr = 0x3EU;
    ASSERT_EQ(bb_oled_ssd1306_init(&cfg), ESP_ERR_INVALID_ARG);
    cfg.i2c_addr = BB_OLED_I2C_ADDR_PRIMARY;

    cfg.height = (bb_oled_height_t)48;
    ASSERT_EQ(bb_oled_ssd1306_init(&cfg), ESP_ERR_INVALID_ARG);
    cfg.height = BB_OLED_HEIGHT_64;

    cfg.scl_speed_hz = 500000U;
    ASSERT_EQ(bb_oled_ssd1306_init(&cfg), ESP_ERR_INVALID_ARG);
    cfg.scl_speed_hz = 400000U;

    cfg.existing_bus = NULL;
    ASSERT_EQ(bb_oled_ssd1306_init(&cfg), ESP_ERR_INVALID_ARG);

    cfg.manage_i2c_bus = true;
    cfg.sda_io_num = GPIO_NUM_8;
    cfg.scl_io_num = GPIO_NUM_8; /* Duplicate pin */
    ASSERT_EQ(bb_oled_ssd1306_init(&cfg), ESP_ERR_INVALID_ARG);
    return 0;
}

static int test_oled_shared_bus_and_init_sequence(void)
{
    bb_oled_ssd1306_config_t cfg = BB_OLED_SSD1306_CONFIG_DEFAULT();
    cfg.enabled = true;
    cfg.manage_i2c_bus = false;
    cfg.existing_bus = (i2c_master_bus_handle_t)&g_dummy_shared_bus;
    cfg.i2c_addr = BB_OLED_I2C_ADDR_ALT;
    cfg.height = BB_OLED_HEIGHT_32;
    cfg.flip_display = true;

    ASSERT_EQ(bb_oled_ssd1306_init(&cfg), ESP_OK);
    ASSERT_EQ(bb_oled_ssd1306_is_ready(), true);
    ASSERT_EQ(g_mock_state.i2c_new_bus_calls, 0);
    ASSERT_EQ(g_mock_state.i2c_add_dev_calls, 1);
    ASSERT_EQ(g_mock_state.i2c_last_dev_addr, BB_OLED_I2C_ADDR_ALT);
    ASSERT_EQ(g_mock_state.i2c_first_tx_bytes[0], 0x00); /* Command control byte */
    ASSERT_EQ(g_mock_state.i2c_first_tx_bytes[1], 0xAE); /* Display OFF */
    ASSERT_EQ(g_mock_state.i2c_first_tx_bytes[5], 31U);  /* 128x32 mux ratio */
    ASSERT_TRUE(g_mock_state.i2c_max_tx_size <= (1U + BB_OLED_FLUSH_CHUNK_BYTES));

    /* Repeat init rejected */
    ASSERT_EQ(bb_oled_ssd1306_init(&cfg), ESP_ERR_INVALID_STATE);

    /* Deinit removes device ONLY, never deletes externally owned bus */
    ASSERT_EQ(bb_oled_ssd1306_deinit(), ESP_OK);
    ASSERT_EQ(bb_oled_ssd1306_is_ready(), false);
    ASSERT_EQ(g_mock_state.i2c_rm_dev_calls, 1);
    ASSERT_EQ(g_mock_state.i2c_del_bus_calls, 0);
    return 0;
}

static int test_oled_owned_bus_rollback_and_comm_failure(void)
{
    bb_oled_ssd1306_config_t cfg = BB_OLED_SSD1306_CONFIG_DEFAULT();
    cfg.enabled = true;
    cfg.manage_i2c_bus = true;
    cfg.i2c_port = I2C_NUM_0;
    cfg.sda_io_num = GPIO_NUM_8;
    cfg.scl_io_num = GPIO_NUM_9;

    /* Fail during init I2C command -> must roll back device AND owned bus */
    g_mock_faults.i2c_tx_fail_on_call = 2;
    g_mock_faults.i2c_tx_ret = ESP_ERR_TIMEOUT;
    ASSERT_EQ(bb_oled_ssd1306_init(&cfg), ESP_ERR_TIMEOUT);
    ASSERT_EQ(bb_oled_ssd1306_is_ready(), false);
    ASSERT_EQ(g_mock_state.i2c_new_bus_calls, 1);
    ASSERT_EQ(g_mock_state.i2c_rm_dev_calls, 1);
    ASSERT_EQ(g_mock_state.i2c_del_bus_calls, 1);

    /* Normal init + deinit on owned bus */
    mock_iface_reset();
    ASSERT_EQ(bb_oled_ssd1306_init(&cfg), ESP_OK);
    ASSERT_EQ(bb_oled_ssd1306_deinit(), ESP_OK);
    ASSERT_EQ(g_mock_state.i2c_rm_dev_calls, 1);
    ASSERT_EQ(g_mock_state.i2c_del_bus_calls, 1);
    return 0;
}

static int test_oled_bounded_render_and_dirty_skip(void)
{
    bb_oled_ssd1306_config_t cfg = BB_OLED_SSD1306_CONFIG_DEFAULT();
    cfg.enabled = true;
    cfg.manage_i2c_bus = false;
    cfg.existing_bus = (i2c_master_bus_handle_t)&g_dummy_shared_bus;
    cfg.height = BB_OLED_HEIGHT_64;

    ASSERT_EQ(bb_oled_ssd1306_init(&cfg), ESP_OK);

    /* Bounds checking on draw_text */
    ASSERT_EQ(bb_oled_ssd1306_draw_text(8U, 0U, "BAD"), ESP_ERR_INVALID_ARG);
    ASSERT_EQ(bb_oled_ssd1306_draw_text(0U, 128U, "BAD"), ESP_ERR_INVALID_ARG);
    ASSERT_EQ(bb_oled_ssd1306_draw_text(0U, 0U, NULL), ESP_ERR_INVALID_ARG);

    int tx_before = g_mock_state.i2c_tx_calls;
    ASSERT_EQ(bb_oled_ssd1306_render_status(
                  "STATE:IDLE",
                  "SD:OK E:5",
                  "I2C:OK SPI:OK",
                  "AP:ON (1) LONG_TEXT_CLIPPED"),
              ESP_OK);
    int tx_after_first = g_mock_state.i2c_tx_calls;
    ASSERT_TRUE(tx_after_first > tx_before);
    ASSERT_TRUE(g_mock_state.i2c_max_tx_size <= (1U + BB_OLED_FLUSH_CHUNK_BYTES));

    /* Identical second render skips I2C completely */
    ASSERT_EQ(bb_oled_ssd1306_render_status(
                  "STATE:IDLE",
                  "SD:OK E:5",
                  "I2C:OK SPI:OK",
                  "AP:ON (1) LONG_TEXT_CLIPPED"),
              ESP_OK);
    ASSERT_EQ(g_mock_state.i2c_tx_calls, tx_after_first);

    ASSERT_EQ(bb_oled_ssd1306_deinit(), ESP_OK);
    return 0;
}

static int test_interface_oled_unavailable_fallback(void)
{
    bb_interface_config_t cfg = BB_INTERFACE_CONFIG_DEFAULT();
    cfg.oled.enabled = true;
    cfg.oled.manage_i2c_bus = false;
    cfg.oled.existing_bus = (i2c_master_bus_handle_t)&g_dummy_shared_bus;

    /* Simulate disconnected OLED NACK/timeout on I2C */
    g_mock_faults.i2c_tx_fail_on_call = 1;
    g_mock_faults.i2c_tx_ret = ESP_ERR_TIMEOUT;

    /* Interface MUST still initialize and start LED/Wi-Fi/HTTP cleanly */
    ASSERT_EQ(bb_interface_init_with_config(&cfg), ESP_OK);
    ASSERT_EQ(bb_oled_ssd1306_is_ready(), false);
    ASSERT_EQ(bb_interface_start(), ESP_OK);
    ASSERT_TRUE(mock_iface_find_uri("/") != NULL);
    ASSERT_TRUE(mock_iface_find_uri("/download") != NULL);
    ASSERT_EQ(bb_interface_deinit(), ESP_OK);
    return 0;
}

int main(void)
{
    printf("=== Black Box SSD1306 OLED Host/Mocked Test Suite ===\n");
    RUN_TEST(test_oled_disabled_default_and_invalid_config);
    RUN_TEST(test_oled_shared_bus_and_init_sequence);
    RUN_TEST(test_oled_owned_bus_rollback_and_comm_failure);
    RUN_TEST(test_oled_bounded_render_and_dirty_skip);
    RUN_TEST(test_interface_oled_unavailable_fallback);

    printf("\nSummary: %d passed, %d failed\n", g_passed, g_failed);
    return (g_failed == 0) ? 0 : 1;
}
