# Modul `blackbox_adc_spi` — Driver MCP3008 (SPI) (`PLANNED`)

> **Status:** `PLANNED / NOT IMPLEMENTED` (Phase 12B).  
> **Pemilik / PIC:** **`TBD`** *(belum ditetapkan; jangan mengasumsikan penugasan anggota tim sebelum konfirmasi resmi).*

---

## Peran & Kontrak Target (Berdasarkan SRS & Audit Phase 12A)

- **Perangkat Keras:** MCP3008-I/P (10-bit SAR ADC, PDIP-16), suplai dan referensi **`3.3V`** (`VDD = VREF = 3.3V`), terhubung ke **`SPI3_HOST`** (terpisah dari `SPI2_HOST` microSD).
- **Laju Akuisisi & Clock:** Sampling **500 Hz** (`2 ms`) pada `CH0` melalui pembagi tegangan `10:49` ($R_1=39\text{ k}\Omega, R_2=10\text{ k}\Omega$, `100 nF`, clamp `3.3V`). Clock SPI **$\le 1\text{ MHz}$** (transaksi 3 byte $\approx 24\ \mu\text{s}$).
- **Kebutuhan Desain Driver (`FR-07`):**
  - Komponen ESP-IDF `.h`/`.c` murni tanpa `vTaskDelay()` pemblokir, tanpa alokasi heap di loop, dan tanpa spam `ESP_LOG` di jalur cepat 500 Hz.
  - Mengembalikan nilai tegangan rel terkalibrasi dalam `uint16_t rail_mv` dan status error eksplisit `esp_err_t`.
  - Mendukung `manage_spi_bus` (`true`/`false`) sesuai pola arsitektur ESP-IDF v5.4.4.

## Referensi Belajar Terkait
- [`../../learning/mcp3008-spi-adc.md`](../../learning/mcp3008-spi-adc.md)
- [`../../learning/analog-front-end-and-rc-filtering.md`](../../learning/analog-front-end-and-rc-filtering.md)
