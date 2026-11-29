# Modul `bb_oled_ssd1306` â€” Kandidat Opsional Display OLED

- **Status:** `OPTIONAL / DISABLED BY DEFAULT` (`CONFIG_BB_INTERFACE_OLED_ENABLE=n`).
- **Lokasi:** `interface_integration_workbench/components/blackbox_interface/include/bb_oled_ssd1306.h` *(local-only, git-ignored)*.
- **Provenance:** Ditambahkan pada Phase 10 sebagai implementasi kandidat untuk menggantikan simulasi `ESP_LOGI("[OLED] ...")` milik kiriman awal Fakih.

## API Publik (`bb_oled_ssd1306.h`)

- `bb_oled_ssd1306_init(cfg)` â€” Mendukung `128x64` (`1024 B` framebuffer) atau `128x32`, alamat `0x3C` / `0x3D`, clock `10..400 kHz`, serta `manage_i2c_bus = false` + `existing_bus` memakai `driver/i2c_master.h`.
- `bb_oled_ssd1306_deinit()`, `bb_oled_ssd1306_is_ready()`, `bb_oled_ssd1306_clear()`.
- `bb_oled_ssd1306_draw_text(page, col_px, text)`, `bb_oled_ssd1306_flush()`, `bb_oled_ssd1306_render_status(line0, line1, line2, line3)`.

## Batasan

- Belum diuji pada OLED SSD1306 fisik (`UNVERIFIED ON HARDWARE`).
- Jika diaktifkan bersama MPU6050 pada `I2C_NUM_0`, wajib berbagi `i2c_master_bus_handle_t` yang sama.
