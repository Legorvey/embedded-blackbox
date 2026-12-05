# Modul `bb_oled_ssd1306` — Driver OLED SSD1306 I2C

- **Pemilik Modul (Matriks 5-Owner):** **Fakih** (`components/blackbox_interface/bb_oled_ssd1306.c`).
- **Status Kanonis (Phase 15D):** Implementasi native ESP-IDF v5.4.4 (`driver/i2c_master.h`) siap pakai dengan target konfigurasi `I2C_NUM_1`, `SDA=GPIO1`, `SCL=GPIO2`, alamat `0x3C`, resolusi `128x32` (`512 B` framebuffer aktif dalam buffer statis `1024 B`). **Tetap nonaktif secara default pada profil aman (`BB_ENABLE_OLED = 0`, `GPIO_NUM_NC`) dan `UNVERIFIED ON HARDWARE`.**

## API Publik (`bb_oled_ssd1306.h`)

- `esp_err_t bb_oled_ssd1306_init(const bb_oled_ssd1306_config_t *cfg);`
- `esp_err_t bb_oled_ssd1306_deinit(void);`
- `bool bb_oled_ssd1306_is_ready(void);`
- `size_t bb_oled_ssd1306_get_active_fb_bytes(void);` (mengembalikan `512` untuk `128x32`, `1024` untuk `128x64`, `0` jika belum siap)
- `void bb_oled_ssd1306_clear(void);`
- `esp_err_t bb_oled_ssd1306_draw_text(uint8_t page, uint8_t col_px, const char *text);`
- `esp_err_t bb_oled_ssd1306_flush(void);`
- `esp_err_t bb_oled_ssd1306_render_status(const char *line0, const char *line1, const char *line2, const char *line3);`

## Batasan & Isolasi Kegagalan

- **Geometri & Memori:** Mendukung `BB_OLED_HEIGHT_32` (`4` page, `512 B` aktif) dan `BB_OLED_HEIGHT_64` (`8` page, `1024 B` aktif) melalui satu framebuffer statis `s_fb[BB_OLED_FB_MAX_BYTES]` (nol alokasi heap, transfer chunked `<= 32 B` per transaksi I2C).
- **Timeout Terbatas:** `cfg->i2c_timeout_ms` (`<= 1000 ms`, default `50 ms`) diteruskan ke setiap `i2c_master_transmit()`.
- **Isolasi Kegagalan:** Kegagalan inisialisasi atau render OLED hanya menaikkan `i2c_errors` pada `bb_ui_oled_stats_t` dan tidak menghentikan HTTP server, SoftAP, Storage, maupun sensor.
