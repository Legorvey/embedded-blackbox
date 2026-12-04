/*
 * Provenance & Status Notice (Phase 10 Workbench Candidate):
 * - Original configurable SSD1306 I2C candidate driver written for ESP-IDF v5.4.4
 *   (`driver/i2c_master.h`) inside `interface_integration_workbench/`.
 * - Team OLED hardware model, I2C address, resolution, and GPIO pins remain
 *   UNCONFIRMED and UNVERIFIED ON HARDWARE; disabled by default.
 * - Do NOT publish to the public repository without contributor authorization.
 */

#ifndef BB_OLED_SSD1306_H
#define BB_OLED_SSD1306_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Horizontal pixel width supported by the SSD1306 candidate. */
#define BB_OLED_WIDTH               128U

/** Maximum vertical pixel height supported (128x64). */
#define BB_OLED_MAX_HEIGHT          64U

/** Maximum number of 8-pixel-tall GDDRAM pages (64 / 8 = 8). */
#define BB_OLED_MAX_PAGES           8U

/** Bounded static framebuffer size in bytes (128 * 64 / 8 = 1024 B). */
#define BB_OLED_FB_MAX_BYTES        1024U

/** Active framebuffer size in bytes for 128x32 panels (128 * 32 / 8 = 512 B). */
#define BB_OLED_FB_32_BYTES         512U

/** Minimum supported I2C clock frequency in Hz. */
#define BB_OLED_I2C_MIN_CLOCK_HZ    10000U

/** Maximum supported SSD1306 I2C Fast-Mode clock frequency in Hz. */
#define BB_OLED_I2C_MAX_CLOCK_HZ    400000U

/** Standard 7-bit SSD1306 I2C addresses (SA0=0 -> 0x3C, SA0=1 -> 0x3D). */
#define BB_OLED_I2C_ADDR_PRIMARY    0x3CU
#define BB_OLED_I2C_ADDR_ALT        0x3DU

/**
 * Maximum GDDRAM payload bytes per I2C data transaction.
 * Keeps each transfer <= 33 bytes (~0.75 ms at 400 kHz) so shared-bus
 * 100 Hz MPU6050 sampling is not starved by `i2c_master` bus_lock_mux.
 */
#define BB_OLED_FLUSH_CHUNK_BYTES   32U

/** Bounded per-transaction I2C timeout in milliseconds. */
#define BB_OLED_I2C_TIMEOUT_MS      50

/** Maximum permitted OLED I2C transaction timeout in milliseconds. */
#define BB_OLED_I2C_MAX_TIMEOUT_MS  1000U

typedef enum {
    BB_OLED_HEIGHT_32 = 32,
    BB_OLED_HEIGHT_64 = 64
} bb_oled_height_t;

typedef struct {
    bool enabled;                          /**< false by default; true enables SSD1306 init */
    bool manage_i2c_bus;                   /**< false = share existing_bus; true = create/own bus */
    i2c_master_bus_handle_t existing_bus;  /**< Required non-NULL when enabled && !manage_i2c_bus */
    i2c_port_num_t i2c_port;               /**< I2C_NUM_0 or I2C_NUM_1 when manage_i2c_bus == true */
    gpio_num_t sda_io_num;                 /**< Valid GPIO when manage_i2c_bus == true; GPIO_NUM_NC default */
    gpio_num_t scl_io_num;                 /**< Valid GPIO when manage_i2c_bus == true; GPIO_NUM_NC default */
    uint8_t i2c_addr;                      /**< 0x3C or 0x3D */
    uint32_t scl_speed_hz;                 /**< 10000..400000 Hz */
    bb_oled_height_t height;               /**< BB_OLED_HEIGHT_32 or BB_OLED_HEIGHT_64 */
    bool flip_display;                     /**< true rotates display 180 degrees */
    uint32_t i2c_timeout_ms;               /**< Bounded per-tx timeout (0 = default 50 ms) */
} bb_oled_ssd1306_config_t;

#define BB_OLED_SSD1306_CONFIG_DEFAULT() { \
    .enabled = false,                      \
    .manage_i2c_bus = false,               \
    .existing_bus = NULL,                  \
    .i2c_port = I2C_NUM_0,                 \
    .sda_io_num = GPIO_NUM_NC,             \
    .scl_io_num = GPIO_NUM_NC,             \
    .i2c_addr = BB_OLED_I2C_ADDR_PRIMARY,  \
    .scl_speed_hz = BB_OLED_I2C_MAX_CLOCK_HZ, \
    .height = BB_OLED_HEIGHT_64,           \
    .flip_display = false,                 \
    .i2c_timeout_ms = BB_OLED_I2C_TIMEOUT_MS \
}

/**
 * @brief Initialize the optional SSD1306 OLED candidate driver.
 *
 * When `cfg->enabled == false`, returns `ESP_OK` immediately without touching I2C.
 */
esp_err_t bb_oled_ssd1306_init(const bb_oled_ssd1306_config_t *cfg);

/**
 * @brief Deinitialize the SSD1306 device (and owned I2C bus if `manage_i2c_bus == true`).
 */
esp_err_t bb_oled_ssd1306_deinit(void);

/**
 * @brief Return true if the OLED driver is enabled and initialized.
 */
bool bb_oled_ssd1306_is_ready(void);

/**
 * @brief Return active framebuffer size in bytes (512 for 128x32, 1024 for 128x64, 0 if not ready).
 */
size_t bb_oled_ssd1306_get_active_fb_bytes(void);

/**
 * @brief Clear the internal bounded framebuffer and mark active pages dirty.
 */
void bb_oled_ssd1306_clear(void);

/**
 * @brief Render a short ASCII string into the bounded framebuffer at `(page, col_px)`.
 */
esp_err_t bb_oled_ssd1306_draw_text(uint8_t page, uint8_t col_px, const char *text);

/**
 * @brief Flush dirty framebuffer pages to the SSD1306 in bounded 32-byte I2C chunks.
 */
esp_err_t bb_oled_ssd1306_flush(void);

/**
 * @brief Render up to 4 compact status lines, skipping I2C writes if unchanged.
 */
esp_err_t bb_oled_ssd1306_render_status(const char *line0,
                                        const char *line1,
                                        const char *line2,
                                        const char *line3);

#ifdef __cplusplus
}
#endif

#endif /* BB_OLED_SSD1306_H */
