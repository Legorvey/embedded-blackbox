# Modul `bb_oled_ssd1306` — Kandidat Display OLED I2C

- **Status:** `CANDIDATE / REQUIRES DECISION` (`CONFIG_BB_INTERFACE_OLED_ENABLE=n` secara default di workbench).
- **Lokasi:** `interface_integration_workbench/components/blackbox_interface/include/bb_oled_ssd1306.h` *(local-only, git-ignored)*.
- **Provenance:** Ditambahkan pada Phase 10 sebagai implementasi kandidat di atas `driver/i2c_master.h`.

## Rekonsiliasi dengan SRS DC Power Glitch (`FR-05`)

- **Implementasi Workbench Saat Ini:** Menggunakan framebuffer `1024 B` (`128x64`) dengan API `bb_oled_ssd1306_render_status(line0..line3)` dan `existing_bus`.
- **Usulan SRS:** Mengusulkan driver *page-mode text-only* tanpa framebuffer 1 KB untuk menghemat RAM dan menghindari dependensi pustaka grafis eksternal.
- **Keputusan Terbuka:** Tim perlu memutuskan apakah memakai langsung `bb_oled_ssd1306` (sudah lolos host test) atau menulis varian *page-mode*, serta memastikan akses `I2C_NUM_0` (`0x3C`) dilindungi mutex bersama `INA219` (`0x40`) pada laju $\le 5\text{ Hz}$.
