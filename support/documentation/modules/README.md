# Domain `modules/` — Dokumentasi Teknis per Modul

Setiap modul di workspace ini didokumentasikan berdasarkan kode sumber aktual yang tersedia, memisahkan secara jelas antara **kode kanonis terimplementasi**, **aset workbench lokal (*git-ignored*)**, **modul baru `PLANNED` untuk DC Power Glitch Blackbox**, dan **driver IMU historis (*superseded*)**.

## 1. Modul Aktif — DC Power Glitch Blackbox

| Modul | Sub-direktori | Pemilik / PIC | Status |
|---|---|---|---|
| **Storage (`blackbox_storage`)** | [`storage/`](./storage/README.md) | **Aditya** | `IMPLEMENTED` (`CSV v1` di repo Git kanonis; butuh adaptasi `CSV v2` Power) |
| **Fast ADC SPI (`blackbox_adc_spi` — MCP3008)** | [`adc-spi/`](./adc-spi/README.md) | **`TBD`** | `PLANNED / NOT IMPLEMENTED` |
| **Power Monitor I2C (`blackbox_power_i2c` — INA219)** | [`power-i2c/`](./power-i2c/README.md) | **`TBD`** | `PLANNED / NOT IMPLEMENTED` |
| **Interface (`blackbox_interface`)** | [`interface/`](./interface/README.md) | **Fakih** | `HARDENED (Workbench)` — perlu adaptasi telemetri Power |
| **OLED (`bb_oled_ssd1306`)** | [`oled/`](./oled/README.md) | Kandidat Phase 10 / **Fakih** | `CANDIDATE / REQUIRES DECISION` (framebuffer 1 KB vs *page-mode*) |
| **Core (`blackbox_core`)** | [`core/`](./core/README.md) | **Trialdy** | `PLANNED / NOT IMPLEMENTED` (kode belum tersedia di workspace) |

## 2. Modul Historis (Arsitektur Motion Sebelumnya — *Superseded*)

| Modul | Sub-direktori | Provenance | Status |
|---|---|---|---|
| **IMU SPI (`blackbox_imu_spi` — ADXL345)** | [`imu-spi/`](./imu-spi/README.md) | Abraham *(pembagian dg Dzikra pending)* | `HISTORICAL / SUPERSEDED` (tersimpan di `imu_integration_workbench/`) |
| **IMU I2C (`blackbox_imu_i2c` — MPU6050)** | [`imu-i2c/`](./imu-i2c/README.md) | Abraham & Dzikra *(atribusi & lisensi pending)* | `LEGACY_MOTION_ONLY` / `REQUIRES_AUTHORIZATION` (`imu_integration_workbench/`, `blackbox_imu/`) |
