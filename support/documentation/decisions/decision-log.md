# Log Keputusan (*Decision Log*)

| ID | Keputusan | Status | Alasan Ringkas |
|---|---|---|---|
| **DEC-01** | Standar framework **Native ESP-IDF v5.4.4** (`esp32s3`, C) | **Confirmed** | Kontrol penuh atas `sdspi_host`, `driver/i2c_master.h`, `sdkconfig`, dan partisi. |
| **DEC-02** | Format penyimpanan **CSV v1** *fixed-point* (`mg`, `mdps`) + **CRC-32** | **Confirmed (Motion Baseline)** | Dipertahankan utuh di `components/blackbox_storage/` untuk kompatibilitas mundur. |
| **DEC-03** | Penulisan dua tahap **`.TMP` → `fsync()` → `.CSV`** + `format_if_mount_failed=false` | **Confirmed** | Mencegah pembacaan parsial dan mencegah kartu SD terformat otomatis. |
| **DEC-04** | *Reader lease* di luar mutex Storage + HTTP chunk `1024 B` | **Confirmed** | Merealisasikan kebutuhan `NFR-05` secara lebih aman tanpa memblokir writer. |
| **DEC-05** | Pemisahan bus SPI (`SPI2_HOST` SD, `SPI3_HOST` MCP3008) & `I2C_NUM_0` bersama | **Confirmed in Design** | Mencegah *erase stall* SD ($50\text{--}250\text{ ms}$) memblokir sampling 500 Hz. |
| **DEC-06** | Transisi arsitektur ke **DC Power Glitch Blackbox** | **Confirmed Direction (Phase 12A)** | Menggantikan arsitektur Motion sebagai arah aktif proyek setelah diskusi dengan Trialdy. |
| **DEC-07** | Skema **`CSV v2` Power (`bb_power_sample_t`)** terpisah dari `CSV v1` | **Recommended (Phase 12A)** | Mencegah perubahan diam-diam pada skema `v1` dan menjaga 9/9 host test Storage tetap hijau. |
| **DEC-08** | Pinout GPIO, board ESP32-S3, PIC driver MCP3008/INA219, & mode OLED | **TBD** | Menunggu konfirmasi perangkat keras fisik dan kesepakatan pembagian tugas tim. |
