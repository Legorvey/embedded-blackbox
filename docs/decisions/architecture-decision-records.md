# Architecture Decision Records (ADR)

## ADR-001: Penahanan Arsitektur Baseline *Motion Event Black Box* (Phase 11B)
- **Status:** **`SUPERSEDED BY ADR-003`** *(berlaku pada Phase 11B–11G sebelum konfirmasi transisi arsitektur).*
- **Konteks Historis:** Pada Phase 11B, analisis dampak awal merekomendasikan bertahan di arsitektur Motion (ADXL345 + MPU6050) karena kesiapan driver workbench sebelum tim memutuskan arah akhir.

## ADR-002: Isolasi Kode Kontributor di *Integration Workbenches*
- **Status:** **Aktif.**
- **Keputusan:** Kode *hardened* IMU (`imu_integration_workbench/`) dan Interface (`interface_integration_workbench/`) serta kiriman asli tetap disimpan di direktori lokal (*git-ignored*) dan **tidak** di-commit ke repositori publik tanpa persetujuan publikasi tertulis & kesepakatan lisensi dari kontributor terkait.

## ADR-003: Transisi Arsitektur ke *DC Power Glitch Blackbox* (Phase 12A)
- **Status:** **Aktif (Arah Proyek Terkonfirmasi — Menunggu Implementasi Firmware & Validasi Safety).**
- **Konteks:** Setelah diskusi dengan **Trialdy**, arah proyek dikonfirmasi beralih dari *Motion Event Black Box* ke **DC Power Glitch Blackbox** (pemantau anomali transien rel 12V DC: MCP3008 SPI 500 Hz + INA219 I2C 10 Hz + microSD SPI + SSD1306 I2C + Wi-Fi SoftAP).
- **Konsekuensi:**
  1. `components/blackbox_storage/` dipertahankan sebagai mesin persistensi kanonis.
  2. `blackbox_interface` & `bb_oled_ssd1306` di workbench tetap menjadi fondasi UI yang akan diadaptasi ke telemetri listrik (`rail_mv`, `bus_mv`, `current_ma`, `power_mw`).
  3. Driver `blackbox_imu_spi` (ADXL345) dan `blackbox_imu_i2c` (MPU6050) beserta dokumentasinya dipelihara sebagai **aset historis Motion** (*superseded*, tidak dihapus), sedangkan driver baru `blackbox_adc_spi` (MCP3008) & `blackbox_power_i2c` (INA219) berstatus `PLANNED` dengan PIC `TBD`.

## ADR-004: Skema Penyimpanan *Versioned* `CSV v2` Power (Melestarikan `CSV v1` Motion)
- **Status:** **Direkomendasikan (Menunggu Implementasi Phase 12B/12C).**
- **Keputusan:** Penambahan dukungan `bb_power_sample_t` pada `blackbox_storage` **dilarang** mengubah makna atau merusak kompatibilitas `BB_STORAGE_FORMAT_VERSION = 1U` (Motion `mg`/`mdps`). Skema Power harus menggunakan versi eksplisit **`BB_STORAGE_FORMAT_VERSION_POWER = 2U`** (`# schema=power_v1`) sehingga parser, host test `9/9` yang ada, dan file `v1` historis tetap valid.

## ADR-005: Gerbang Keselamatan Listrik & Determinisme Timing Sebelum Phase 12B / Bring-Up
- **Status:** **Aktif (Wajib Dipenuhi Sebelum Uji Fisik).**
- **Keputusan:** Tidak ada perakitan kabel fisik atau uji beban 12V yang disetujui sebelum:
  1. Masalah disipasi daya resistor uji $1\text{--}2.2\ \Omega$ **5 W** ($19.8\text{ W}$ pada $3.0\text{ A}$) diselesaikan dengan *bench supply* ber-current-limit atau resistor $\ge 25\text{ W}$ (*no mains voltage*).
  2. Strategi penjadwalan 500 Hz ($\pm 200\ \mu\text{s}$ target jitter) dievaluasi menggunakan `GPTimer`/`esp_timer` daripada mengandalkan `vTaskDelayUntil()` pada `CONFIG_FREERTOS_HZ=1000`.
  3. Kepemilikan *snapshot buffer* & kebijakan event kedua saat Writer sibuk dikunci secara eksplisit.
