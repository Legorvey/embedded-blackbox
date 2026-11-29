# Modul `blackbox_imu_spi` — Driver ADXL345 (SPI)

> **Catatan Historis (*Superseded Architecture*):** Modul ini merupakan bagian dari arsitektur sebelumnya (*Motion Event Black Box*). Untuk arsitektur aktif **DC Power Glitch Blackbox**, peran sensor SPI cepat beralih ke [`../adc-spi/README.md`](../adc-spi/README.md) (MCP3008). Kode *hardened* ini tetap dipertahankan di workbench lokal sebagai referensi pola driver ESP-IDF v5.4.4.

- **Provenance:** Dikirim oleh **Abraham** (`blackbox_imu_sensors/components/blackbox_imu_spi/`), di-hardening di `imu_integration_workbench/components/blackbox_imu_spi/include/blackbox_imu_spi.h` *(local-only, git-ignored)*. Pembagian aktual dengan **Dzikra** masih *pending*.
- **Status:** `HARDENED (Workbench)` â€” `9/9` host *mocked test* bersama MPU6050 + ELF link ESP-IDF `v5.4.4`; **`UNVERIFIED ON HARDWARE`**.

## API Publik (`blackbox_imu_spi.h`)

- `esp_err_t bb_adxl345_init(const bb_adxl345_config_t *cfg)` â€” Validasi clock (`100 kHz..5 MHz`), pin & konflik pin, buffer DMA statis (`DMA_ATTR`), verifikasi `DEVID == 0xE5`, konfigurasi `100 Hz`, `FULL_RES Â±16g` (`256 LSB/g`).
- `esp_err_t bb_adxl345_deinit(void)` â€” Melepas device & bus SPI (jika `manage_spi_bus == true`) dengan propagasi error penuh.
- `esp_err_t bb_adxl345_read_sample(bb_adxl345_sample_t *out_sample)` â€” Membaca 6 byte akselerasi (SPI Mode 3), menolak timestamp negatif, dan mengonversi ke `int32_t accel_x/y/z_mg`.
- `esp_err_t bb_adxl345_self_test(void)` â€” Memverifikasi komunikasi & register identitas.

## Keterbatasan & Integrasi

- Tidak memiliki mutex internal; harus diakses dari satu task sampling `blackbox_core` (100 Hz).
- Default header memakai `SPI3_HOST` (`MOSI=11, MISO=13, SCLK=12, CS=10`, `max_transfer_sz = 64`), belum diverifikasi pada hardware fisik.
