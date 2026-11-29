# Inventaris Modul Tim & Pemetaan Kontribusi — DC Power Glitch Blackbox

> **Repositori Kanonis:** `Black Box/` (`feat/system-integration`, ESP-IDF `v5.4.4`).  
> **Dokumen Serah Terima Storage:** Lihat [`TEAM_HANDOFF.md`](./TEAM_HANDOFF.md).  
> **Status Phase 12A:** Proyek telah resmi bertransisi dari arsitektur *Motion Event Black Box* ke **DC Power Glitch Blackbox** setelah konfirmasi bersama Trialdy.

---

## 1. Gambaran Umum Proyek & 5 Tanggung Jawab Sistem

**DC Power Glitch Blackbox** adalah *Electrical Event Data Recorder* berbasis **ESP32-S3** (ESP-IDF v5.4.4 + FreeRTOS) yang memantau rel **12V DC** secara kontinu untuk menangkap anomali singkat (*voltage sag* / *brownout*) menggunakan jendela **500 sampel *pre-event* (1.0 s)** dan **1000 sampel *post-event* (2.0 s)** pada **500 Hz**, menyimpannya ke microSD (`.TMP` → `fsync` → `.CSV` + CRC-32), serta menyajikannya melalui **OLED SSD1306** dan **Wi-Fi SoftAP + HTTP**.

1. **Storage (`blackbox_storage`)** — microSD via `SPI2_HOST` (SDSPI, FATFS, VFS, CRC-32, *reader-lease*).
2. **Core (`blackbox_core`)** — Orkestrasi FreeRTOS dual-core, sampling 500 Hz, *ring/snapshot buffer*, detektor glitch, Writer Queue, & `app_main()`.
3. **Interface (`blackbox_interface` + OLED)** — Wi-Fi SoftAP, HTTP portal unduhan CSV, LED status, & OLED SSD1306 (`0x3C`).
4. **Fast ADC SPI (`blackbox_adc_spi`)** — Akuisisi tegangan rel 12V via **MCP3008** (`SPI3_HOST`, 500 Hz).
5. **Power Monitor I2C (`blackbox_power_i2c`)** — Akuisisi `bus_mv`, `current_ma`, `power_mw` via **INA219** (`I2C_NUM_0`, `0x40`, 10 Hz).

---

## 2. Matriks Tanggung Jawab Tim (Jujur & Tanpa Asumsi)

| Anggota | Status Penugasan | Tanggung Jawab / Modul | Lokasi Sumber / Catatan |
|---|---|---|---|
| **Aditya** | **Terkonfirmasi** | **Storage (`blackbox_storage`)** — mesin SDSPI/FATFS/CRC-32/*reader-lease* + rencana adaptasi `CSV v2` Power | [`components/blackbox_storage/`](./components/blackbox_storage/README.md) (`9/9` host test `v1` PASS) |
| **Trialdy** | **Terkonfirmasi** *(sumber belum tersedia di workspace)* | **Core (`blackbox_core`)** + penyusun ConOps & SRS *DC Power Glitch Blackbox* | *Belum ada kode sumber di workspace* |
| **Fakih** | **Terkonfirmasi** | **Interface (`blackbox_interface`)** — SoftAP, HTTP, LED, & adaptasi telemetri Power / OLED | Asli di `blackbox_interface/`, *hardened* di `interface_integration_workbench/` *(git-ignored)* |
| **Abraham** | **Driver Power `TBD`** *(Pengirim paket historis dual-IMU)* | Pengirim `blackbox_imu_spi` (ADXL345) & `blackbox_imu_i2c` (MPU6050) pada arsitektur Motion sebelumnya | Asli di `blackbox_imu_sensors/`, *hardened* di `imu_integration_workbench/` *(git-ignored, superseded)* |
| **Dzikra** | **Audit `blackbox_imu/` Selesai (Power PIC `TBD`)** | Mengirim `blackbox_imu/` (driver MPU6050 I2C `LEGACY_MOTION_ONLY`; `.c`/`.h` identik dg `blackbox_imu_sensors/`). Penugasan driver Power (`blackbox_adc_spi` / `blackbox_power_i2c`) & kepenulisan/lisensi masih `TBD` | Asli di `blackbox_imu/` *(local-only, git-ignored)* |

---

## 3. Catatan Aset Lokal (*Git-Ignored*) & Integrasi

- Direktori `blackbox_imu/`, `blackbox_imu_sensors/`, `blackbox_interface/`, `imu_integration_workbench/`, dan `interface_integration_workbench/` tetap disimpan secara lokal (*git-ignored*) tanpa dihapus atau di-commit ke Git sebelum ada izin publikasi tertulis.
- Salinan lama `blackbox_imu_sensors/components/blackbox_storage/` **dilarang** digunakan; satu-satunya Storage kanonis berada di [`components/blackbox_storage/`](./components/blackbox_storage/README.md).
- Seluruh pin GPIO dan ketersediaan fisik hardware (ESP32-S3, MCP3008, INA219, microSD, SSD1306, *test-rig* 12V) masih **`TBD` / `UNVERIFIED ON HARDWARE`**.
- Detail audit `FR-01`..`FR-08`, `NFR-01`..`NFR-07`, dan gerbang keselamatan resistor 5 W tersedia di [`docs/architecture/requirements-and-audit.md`](./docs/architecture/requirements-and-audit.md).
