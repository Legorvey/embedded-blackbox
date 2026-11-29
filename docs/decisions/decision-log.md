# Log Keputusan (*Decision Log*)

| ID | Keputusan | Status | Alasan Ringkas |
|---|---|---|---|
| **DEC-01** | Standar framework **Native ESP-IDF v5.4.4** (`esp32s3`, C) | **Confirmed** | Kontrol penuh atas `sdspi_host`, `driver/i2c_master.h`, `sdkconfig`, dan partisi. |
| **DEC-02** | Format penyimpanan **CSV v1** *fixed-point* (`mg`, `mdps`) + **CRC-32** | **Confirmed** | Deterministik, bebas bug `float`, mudah diaudit manusia. |
| **DEC-03** | Penulisan dua tahap **`.TMP` → `fsync()` → `.CSV`** + `format_if_mount_failed=false` | **Confirmed** | Mencegah pembacaan parsial dan mencegah kartu SD terformat otomatis. |
| **DEC-04** | *Reader lease* di luar mutex Storage + HTTP chunk `1024 B` | **Confirmed** | Unduhan Wi-Fi lambat tidak memblokir penulisan event dan menjaga RAM. |
| **DEC-05** | Pemisahan bus SPI (`SPI2_HOST` SD, `SPI3_HOST` ADXL345) | **Proposed** | Menghindari kontensi Mode 0 vs Mode 3 dan latensi `sdspi_host`. |
| **DEC-06** | Baseline **Motion Event Black Box** vs proposal **DC Power Glitch** | **Pending Team Approval** | Rekomendasi Phase 11B: bertahan di **Motion** karena kesiapan kode & risiko jadwal. |
| **DEC-07** | Pinout GPIO, board ESP32-S3, Flash/PSRAM, dan OLED fisik | **TBD** | Menunggu verifikasi perangkat keras fisik kelompok. |
