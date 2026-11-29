# Modul `blackbox_power_i2c` — Driver INA219 (I2C) (`PLANNED`)

> **Status:** `PLANNED / NOT IMPLEMENTED` (Phase 12B).  
> **Pemilik / PIC:** **`TBD`** *(belum ditetapkan; jangan mengasumsikan penugasan anggota tim sebelum konfirmasi resmi).*

---

## Peran & Kontrak Target (Berdasarkan SRS & Audit Phase 12A)

- **Perangkat Keras:** INA219 (modul CJMCU-219, shunt $0.1\ \Omega$, rentang $0\text{--}26\text{ V}$ / $3.2\text{ A}$), alamat I2C **`0x40`**, suplai **`Vcc = 3.3V`** (dilarang 5V), terhubung ke **`I2C_NUM_0`** bersama OLED SSD1306.
- **Laju Akuisisi & Matematika:** Pembacaan konteks kondisi tunak pada **10 Hz** (`100 ms`) di Core 0 menggunakan **aritmetika integer-only** (tanpa `float`), menghasilkan `uint16_t bus_mv`, `int16_t current_ma`, dan `uint16_t power_mw`.
- **Kebutuhan Desain Driver (`FR-07`, `NFR-02`):**
  - Menggunakan `driver/i2c_master.h` (ESP-IDF v5.4.4) dengan dukungan `manage_i2c_bus = false` + `existing_bus` untuk berbagi `I2C_NUM_0`.
  - Operasi I2C wajib dilindungi mutex FreeRTOS (atau diserahkan ke pemilik bus Core) dengan timeout terbatas ($\le 20\text{ ms}$) agar hang I2C tidak menyebabkan *deadlock*.
  - Wajib mendokumentasikan nilai register kalibrasi `0x05` dan batas saturasi `power_mw` (`uint16_t` maks `65,535 mW`).

## Referensi Belajar Terkait
- [`../../learning/ina219-and-current-shunts.md`](../../learning/ina219-and-current-shunts.md)
- [`../../learning/multi-rate-acquisition-and-safe-demo.md`](../../learning/multi-rate-acquisition-and-safe-demo.md)
