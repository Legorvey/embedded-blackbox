/*
 * Provenance & Status Notice (Phase 10 Workbench Candidate):
 * - Original configurable SSD1306 I2C candidate driver written for ESP-IDF v5.4.4
 *   (`driver/i2c_master.h`) inside `interface_integration_workbench/`.
 * - Team OLED hardware model, I2C address, resolution, and GPIO pins remain
 *   UNCONFIRMED and UNVERIFIED ON HARDWARE; disabled by default.
 * - Do NOT publish to the public repository without contributor authorization.
 */

#include "bb_oled_ssd1306.h"

#include <string.h>
#include "esp_log.h"

static const char *TAG = "BB_OLED_SSD1306";

#define SSD1306_CTRL_CMD        0x00U
#define SSD1306_CTRL_DATA       0x40U

#define OLED_STATUS_LINE_CHARS  21U
#define OLED_STATUS_BUF_STRIDE  24U

static i2c_master_bus_handle_t s_bus_handle = NULL;
static i2c_master_dev_handle_t s_dev_handle = NULL;
static bool s_bus_owned = false;
static bool s_initialized = false;
static uint8_t s_active_pages = BB_OLED_MAX_PAGES;
static int s_i2c_timeout_ms = BB_OLED_I2C_TIMEOUT_MS;

static uint8_t s_fb[BB_OLED_FB_MAX_BYTES];
static uint8_t s_dirty_pages = 0U;
static char s_last_lines[4][OLED_STATUS_BUF_STRIDE];
static bool s_has_rendered = false;

/*
 * Original minimal 5x7 column-major bitmap font for ASCII 0x20 (' ') .. 0x5F ('_').
 * Lowercase 'a'..'z' are folded to uppercase 'A'..'Z' to keep .rodata compact (320 B)
 * with zero external font license dependencies.
 */
static const uint8_t k_font_5x7[64][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00}, /* 0x20 ' ' */
    {0x00, 0x00, 0x5F, 0x00, 0x00}, /* 0x21 '!' */
    {0x00, 0x07, 0x00, 0x07, 0x00}, /* 0x22 '"' */
    {0x14, 0x7F, 0x14, 0x7F, 0x14}, /* 0x23 '#' */
    {0x24, 0x2A, 0x7F, 0x2A, 0x12}, /* 0x24 '$' */
    {0x23, 0x13, 0x08, 0x64, 0x62}, /* 0x25 '%' */
    {0x36, 0x49, 0x55, 0x22, 0x50}, /* 0x26 '&' */
    {0x00, 0x05, 0x03, 0x00, 0x00}, /* 0x27 '\'' */
    {0x00, 0x1C, 0x22, 0x41, 0x00}, /* 0x28 '(' */
    {0x00, 0x41, 0x22, 0x1C, 0x00}, /* 0x29 ')' */
    {0x14, 0x08, 0x3E, 0x08, 0x14}, /* 0x2A '*' */
    {0x08, 0x08, 0x3E, 0x08, 0x08}, /* 0x2B '+' */
    {0x00, 0x50, 0x30, 0x00, 0x00}, /* 0x2C ',' */
    {0x08, 0x08, 0x08, 0x08, 0x08}, /* 0x2D '-' */
    {0x00, 0x60, 0x60, 0x00, 0x00}, /* 0x2E '.' */
    {0x20, 0x10, 0x08, 0x04, 0x02}, /* 0x2F '/' */
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, /* 0x30 '0' */
    {0x00, 0x42, 0x7F, 0x40, 0x00}, /* 0x31 '1' */
    {0x42, 0x61, 0x51, 0x49, 0x46}, /* 0x32 '2' */
    {0x21, 0x41, 0x45, 0x4B, 0x31}, /* 0x33 '3' */
    {0x18, 0x14, 0x12, 0x7F, 0x10}, /* 0x34 '4' */
    {0x27, 0x45, 0x45, 0x45, 0x39}, /* 0x35 '5' */
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, /* 0x36 '6' */
    {0x01, 0x71, 0x09, 0x05, 0x03}, /* 0x37 '7' */
    {0x36, 0x49, 0x49, 0x49, 0x36}, /* 0x38 '8' */
    {0x06, 0x49, 0x49, 0x29, 0x1E}, /* 0x39 '9' */
    {0x00, 0x36, 0x36, 0x00, 0x00}, /* 0x3A ':' */
    {0x00, 0x56, 0x36, 0x00, 0x00}, /* 0x3B ';' */
    {0x08, 0x14, 0x22, 0x41, 0x00}, /* 0x3C '<' */
    {0x14, 0x14, 0x14, 0x14, 0x14}, /* 0x3D '=' */
    {0x00, 0x41, 0x22, 0x14, 0x08}, /* 0x3E '>' */
    {0x02, 0x01, 0x51, 0x09, 0x06}, /* 0x3F '?' */
    {0x32, 0x49, 0x79, 0x41, 0x3E}, /* 0x40 '@' */
    {0x7E, 0x11, 0x11, 0x11, 0x7E}, /* 0x41 'A' */
    {0x7F, 0x49, 0x49, 0x49, 0x36}, /* 0x42 'B' */
    {0x3E, 0x41, 0x41, 0x41, 0x22}, /* 0x43 'C' */
    {0x7F, 0x41, 0x41, 0x22, 0x1C}, /* 0x44 'D' */
    {0x7F, 0x49, 0x49, 0x49, 0x41}, /* 0x45 'E' */
    {0x7F, 0x09, 0x09, 0x09, 0x01}, /* 0x46 'F' */
    {0x3E, 0x41, 0x49, 0x49, 0x7A}, /* 0x47 'G' */
    {0x7F, 0x08, 0x08, 0x08, 0x7F}, /* 0x48 'H' */
    {0x00, 0x41, 0x7F, 0x41, 0x00}, /* 0x49 'I' */
    {0x20, 0x40, 0x41, 0x3F, 0x01}, /* 0x4A 'J' */
    {0x7F, 0x08, 0x14, 0x22, 0x41}, /* 0x4B 'K' */
    {0x7F, 0x40, 0x40, 0x40, 0x40}, /* 0x4C 'L' */
    {0x7F, 0x02, 0x0C, 0x02, 0x7F}, /* 0x4D 'M' */
    {0x7F, 0x04, 0x08, 0x10, 0x7F}, /* 0x4E 'N' */
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, /* 0x4F 'O' */
    {0x7F, 0x09, 0x09, 0x09, 0x06}, /* 0x50 'P' */
    {0x3E, 0x41, 0x51, 0x21, 0x5E}, /* 0x51 'Q' */
    {0x7F, 0x09, 0x19, 0x29, 0x46}, /* 0x52 'R' */
    {0x46, 0x49, 0x49, 0x49, 0x31}, /* 0x53 'S' */
    {0x01, 0x01, 0x7F, 0x01, 0x01}, /* 0x54 'T' */
    {0x3F, 0x40, 0x40, 0x40, 0x3F}, /* 0x55 'U' */
    {0x1F, 0x20, 0x40, 0x20, 0x1F}, /* 0x56 'V' */
    {0x3F, 0x40, 0x38, 0x40, 0x3F}, /* 0x57 'W' */
    {0x63, 0x14, 0x08, 0x14, 0x63}, /* 0x58 'X' */
    {0x07, 0x08, 0x70, 0x08, 0x07}, /* 0x59 'Y' */
    {0x61, 0x51, 0x49, 0x45, 0x43}, /* 0x5A 'Z' */
    {0x00, 0x7F, 0x41, 0x41, 0x00}, /* 0x5B '[' */
    {0x02, 0x04, 0x08, 0x10, 0x20}, /* 0x5C '\' */
    {0x00, 0x41, 0x41, 0x7F, 0x00}, /* 0x5D ']' */
    {0x04, 0x02, 0x01, 0x02, 0x04}, /* 0x5E '^' */
    {0x40, 0x40, 0x40, 0x40, 0x40}  /* 0x5F '_' */
};

static bool is_valid_i2c_port(i2c_port_num_t port)
{
#if defined(SOC_HP_I2C_NUM) && (SOC_HP_I2C_NUM >= 2)
    return (port == I2C_NUM_0) || (port == I2C_NUM_1);
#else
    return (port == I2C_NUM_0);
#endif
}

static esp_err_t ssd1306_send_cmds(const uint8_t *cmds, size_t count)
{
    uint8_t packet[1U + 24U];
    if (s_dev_handle == NULL || cmds == NULL || count == 0U || count > 24U) {
        return ESP_ERR_INVALID_ARG;
    }

    packet[0] = SSD1306_CTRL_CMD;
    memcpy(&packet[1], cmds, count);
    return i2c_master_transmit(s_dev_handle, packet, 1U + count, s_i2c_timeout_ms);
}

static void ssd1306_rollback_init(void)
{
    if (s_dev_handle != NULL) {
        (void)i2c_master_bus_rm_device(s_dev_handle);
        s_dev_handle = NULL;
    }
    if (s_bus_owned && s_bus_handle != NULL) {
        (void)i2c_del_master_bus(s_bus_handle);
        s_bus_owned = false;
    }
    s_bus_handle = NULL;
    s_initialized = false;
    s_has_rendered = false;
}

static void copy_bounded_line(char *dst, const char *src)
{
    size_t i = 0U;
    if (src != NULL) {
        while (src[i] != '\0' && i < OLED_STATUS_LINE_CHARS) {
            dst[i] = src[i];
            i++;
        }
    }
    dst[i] = '\0';
}

static const uint8_t *glyph_for_char(char ch)
{
    unsigned char uc = (unsigned char)ch;
    if (uc >= (unsigned char)'a' && uc <= (unsigned char)'z') {
        uc = (unsigned char)(uc - ((unsigned char)'a' - (unsigned char)'A'));
    }
    if (uc < 0x20U || uc > 0x5FU) {
        uc = (unsigned char)'?';
    }
    return k_font_5x7[uc - 0x20U];
}

esp_err_t bb_oled_ssd1306_init(const bb_oled_ssd1306_config_t *cfg)
{
    if (cfg == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (!cfg->enabled) {
        return ESP_OK;
    }
    if (s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    if (cfg->i2c_addr != BB_OLED_I2C_ADDR_PRIMARY && cfg->i2c_addr != BB_OLED_I2C_ADDR_ALT) {
        ESP_LOGE(TAG, "Invalid SSD1306 I2C address: 0x%02X", cfg->i2c_addr);
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->height != BB_OLED_HEIGHT_32 && cfg->height != BB_OLED_HEIGHT_64) {
        ESP_LOGE(TAG, "Unsupported SSD1306 height: %d", (int)cfg->height);
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->scl_speed_hz < BB_OLED_I2C_MIN_CLOCK_HZ ||
        cfg->scl_speed_hz > BB_OLED_I2C_MAX_CLOCK_HZ) {
        ESP_LOGE(TAG, "SSD1306 I2C clock out of range: %lu Hz", (unsigned long)cfg->scl_speed_hz);
        return ESP_ERR_INVALID_ARG;
    }
    if (cfg->i2c_timeout_ms > BB_OLED_I2C_MAX_TIMEOUT_MS) {
        ESP_LOGE(TAG, "SSD1306 I2C timeout out of range: %lu ms", (unsigned long)cfg->i2c_timeout_ms);
        return ESP_ERR_INVALID_ARG;
    }

    if (cfg->manage_i2c_bus) {
        if (!is_valid_i2c_port(cfg->i2c_port)) {
            ESP_LOGE(TAG, "Invalid I2C port: %d", (int)cfg->i2c_port);
            return ESP_ERR_INVALID_ARG;
        }
        if (!GPIO_IS_VALID_OUTPUT_GPIO(cfg->sda_io_num) ||
            !GPIO_IS_VALID_OUTPUT_GPIO(cfg->scl_io_num) ||
            cfg->sda_io_num == cfg->scl_io_num) {
            ESP_LOGE(TAG, "Invalid or conflicting OLED SDA/SCL GPIO (%d, %d)",
                     (int)cfg->sda_io_num, (int)cfg->scl_io_num);
            return ESP_ERR_INVALID_ARG;
        }
    } else if (cfg->existing_bus == NULL) {
        ESP_LOGE(TAG, "existing_bus is required when manage_i2c_bus=false");
        return ESP_ERR_INVALID_ARG;
    }

    s_bus_owned = false;
    s_bus_handle = NULL;
    s_dev_handle = NULL;
    s_active_pages = (uint8_t)((unsigned int)cfg->height / 8U);
    s_i2c_timeout_ms = (cfg->i2c_timeout_ms == 0U)
                           ? BB_OLED_I2C_TIMEOUT_MS
                           : (int)cfg->i2c_timeout_ms;

    if (cfg->manage_i2c_bus) {
        i2c_master_bus_config_t bus_cfg;
        memset(&bus_cfg, 0, sizeof(bus_cfg));
        bus_cfg.clk_source = I2C_CLK_SRC_DEFAULT;
        bus_cfg.i2c_port = cfg->i2c_port;
        bus_cfg.sda_io_num = cfg->sda_io_num;
        bus_cfg.scl_io_num = cfg->scl_io_num;
        bus_cfg.glitch_ignore_cnt = 7;
        bus_cfg.flags.enable_internal_pullup = true;

        esp_err_t err = i2c_new_master_bus(&bus_cfg, &s_bus_handle);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "i2c_new_master_bus failed: 0x%x", (unsigned int)err);
            return err;
        }
        s_bus_owned = true;
    } else {
        s_bus_handle = cfg->existing_bus;
    }

    i2c_device_config_t dev_cfg;
    memset(&dev_cfg, 0, sizeof(dev_cfg));
    dev_cfg.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dev_cfg.device_address = cfg->i2c_addr;
    dev_cfg.scl_speed_hz = cfg->scl_speed_hz;

    esp_err_t err = i2c_master_bus_add_device(s_bus_handle, &dev_cfg, &s_dev_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "i2c_master_bus_add_device failed: 0x%x", (unsigned int)err);
        ssd1306_rollback_init();
        return err;
    }

    const uint8_t mux_ratio = (uint8_t)((unsigned int)cfg->height - 1U);
    const uint8_t com_pins = (cfg->height == BB_OLED_HEIGHT_64) ? 0x12U : 0x02U;
    const uint8_t seg_remap = cfg->flip_display ? 0xA0U : 0xA1U;
    const uint8_t com_scan  = cfg->flip_display ? 0xC0U : 0xC8U;

    const uint8_t init_cmds1[17] = {
        0xAEU,             /* Display OFF */
        0xD5U, 0x80U,      /* Display clock divide */
        0xA8U, mux_ratio,  /* Multiplex ratio */
        0xD3U, 0x00U,      /* Display offset 0 */
        0x40U,             /* Start line 0 */
        0x8DU, 0x14U,      /* Enable charge pump */
        0x20U, 0x02U,      /* Page addressing mode */
        seg_remap,         /* Segment remap */
        com_scan,          /* COM output scan direction */
        0xDAU, com_pins,   /* COM pins hardware configuration */
        0x81U              /* Contrast control (next byte) */
    };
    const uint8_t init_cmds2[8] = {
        0x7FU,             /* Contrast value */
        0xD9U, 0xF1U,      /* Pre-charge period */
        0xDBU, 0x40U,      /* VCOMH deselect level */
        0xA4U,             /* Entire display ON follows RAM */
        0xA6U,             /* Normal display (non-inverted) */
        0x2EU              /* Deactivate scroll */
    };

    err = ssd1306_send_cmds(init_cmds1, sizeof(init_cmds1));
    if (err == ESP_OK) {
        err = ssd1306_send_cmds(init_cmds2, sizeof(init_cmds2));
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "SSD1306 init sequence failed: 0x%x", (unsigned int)err);
        ssd1306_rollback_init();
        return err;
    }

    s_initialized = true;
    s_has_rendered = false;
    memset(s_last_lines, 0, sizeof(s_last_lines));
    bb_oled_ssd1306_clear();

    err = bb_oled_ssd1306_flush();
    if (err == ESP_OK) {
        const uint8_t disp_on = 0xAFU;
        err = ssd1306_send_cmds(&disp_on, 1U);
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "SSD1306 initial clear/display-on failed: 0x%x", (unsigned int)err);
        ssd1306_rollback_init();
        return err;
    }

    ESP_LOGI(TAG, "SSD1306 OLED candidate ready (addr=0x%02X, 128x%d, %lu Hz, shared_bus=%d)",
             cfg->i2c_addr, (int)cfg->height, (unsigned long)cfg->scl_speed_hz,
             cfg->manage_i2c_bus ? 0 : 1);
    return ESP_OK;
}

esp_err_t bb_oled_ssd1306_deinit(void)
{
    if (!s_initialized) {
        return ESP_OK;
    }

    const uint8_t disp_off = 0xAEU;
    (void)ssd1306_send_cmds(&disp_off, 1U);

    esp_err_t rm_err = ESP_OK;
    esp_err_t del_err = ESP_OK;

    if (s_dev_handle != NULL) {
        rm_err = i2c_master_bus_rm_device(s_dev_handle);
        s_dev_handle = NULL;
    }
    if (s_bus_owned && s_bus_handle != NULL) {
        del_err = i2c_del_master_bus(s_bus_handle);
        s_bus_owned = false;
    }

    s_bus_handle = NULL;
    s_initialized = false;
    s_has_rendered = false;
    s_dirty_pages = 0U;
    memset(s_fb, 0, sizeof(s_fb));
    memset(s_last_lines, 0, sizeof(s_last_lines));

    return (rm_err != ESP_OK) ? rm_err : del_err;
}

bool bb_oled_ssd1306_is_ready(void)
{
    return s_initialized;
}

size_t bb_oled_ssd1306_get_active_fb_bytes(void)
{
    return s_initialized ? ((size_t)s_active_pages * BB_OLED_WIDTH) : 0U;
}

void bb_oled_ssd1306_clear(void)
{
    memset(s_fb, 0, (size_t)s_active_pages * BB_OLED_WIDTH);
    s_dirty_pages = (uint8_t)((1U << s_active_pages) - 1U);
}

esp_err_t bb_oled_ssd1306_draw_text(uint8_t page, uint8_t col_px, const char *text)
{
    if (text == NULL || page >= s_active_pages || col_px >= BB_OLED_WIDTH) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t x = col_px;
    for (size_t i = 0U; text[i] != '\0'; i++) {
        if ((uint16_t)x + 6U > BB_OLED_WIDTH) {
            break;
        }
        const uint8_t *glyph = glyph_for_char(text[i]);
        uint8_t *dst = &s_fb[(size_t)page * BB_OLED_WIDTH + x];
        memcpy(dst, glyph, 5U);
        dst[5] = 0x00U;
        x = (uint8_t)(x + 6U);
    }

    s_dirty_pages |= (uint8_t)(1U << page);
    return ESP_OK;
}

esp_err_t bb_oled_ssd1306_flush(void)
{
    if (!s_initialized || s_dev_handle == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    uint8_t tx_buf[1U + BB_OLED_FLUSH_CHUNK_BYTES];

    for (uint8_t page = 0U; page < s_active_pages; page++) {
        if ((s_dirty_pages & (uint8_t)(1U << page)) == 0U) {
            continue;
        }

        for (uint8_t col = 0U; col < BB_OLED_WIDTH; col = (uint8_t)(col + BB_OLED_FLUSH_CHUNK_BYTES)) {
            const uint8_t page_cmds[3] = {
                (uint8_t)(0xB0U | (page & 0x07U)),
                (uint8_t)(0x00U | (col & 0x0FU)),
                (uint8_t)(0x10U | ((col >> 4) & 0x0FU))
            };
            esp_err_t err = ssd1306_send_cmds(page_cmds, sizeof(page_cmds));
            if (err != ESP_OK) {
                return err;
            }

            tx_buf[0] = SSD1306_CTRL_DATA;
            memcpy(&tx_buf[1], &s_fb[(size_t)page * BB_OLED_WIDTH + col], BB_OLED_FLUSH_CHUNK_BYTES);
            err = i2c_master_transmit(s_dev_handle, tx_buf, sizeof(tx_buf), s_i2c_timeout_ms);
            if (err != ESP_OK) {
                return err;
            }
        }

        s_dirty_pages &= (uint8_t)~(1U << page);
    }

    return ESP_OK;
}

esp_err_t bb_oled_ssd1306_render_status(const char *line0,
                                        const char *line1,
                                        const char *line2,
                                        const char *line3)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    char next_lines[4][OLED_STATUS_BUF_STRIDE];
    memset(next_lines, 0, sizeof(next_lines));
    copy_bounded_line(next_lines[0], line0);
    copy_bounded_line(next_lines[1], line1);
    copy_bounded_line(next_lines[2], line2);
    copy_bounded_line(next_lines[3], line3);

    if (s_has_rendered && memcmp(s_last_lines, next_lines, sizeof(s_last_lines)) == 0) {
        return ESP_OK;
    }

    bb_oled_ssd1306_clear();
    const uint8_t row_step = (s_active_pages >= 8U) ? 2U : 1U;
    for (uint8_t i = 0U; i < 4U; i++) {
        uint8_t page = (uint8_t)(i * row_step);
        if (page < s_active_pages && next_lines[i][0] != '\0') {
            esp_err_t err = bb_oled_ssd1306_draw_text(page, 0U, next_lines[i]);
            if (err != ESP_OK) {
                return err;
            }
        }
    }

    esp_err_t err = bb_oled_ssd1306_flush();
    if (err == ESP_OK) {
        memcpy(s_last_lines, next_lines, sizeof(s_last_lines));
        s_has_rendered = true;
    }
    return err;
}
