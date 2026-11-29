# Status Verifikasi Jujur (*Verification Status*)

> **Aturan Keras:** Lulus *host test* atau *ELF build* **bukan** bukti perangkat keras fisik berfungsi. Seluruh subsistem fisik saat ini berstatus **`UNVERIFIED ON HARDWARE`**, dan hasil uji di bawah ini dibedakan tegas antara **baseline Storage/workbench yang sudah ada** dan **komponen baru DC Power Glitch (`NOT IMPLEMENTED`)**.

| Komponen / Baseline | Host / Mocked Tests | Cross-Compile / ELF Build | Hardware Fisik | Cakupan & Sumber Bukti Aktual |
|---|---|---|---|---|
| **`blackbox_storage` (Repo Kanonis — `CSV v1`)** | **`9/9 PASS`** (GCC 4.9.2 & MATLAB `lcc64`) | Cross-compile `blackbox_storage_esp32s3.o` (`162,760` B, `0 warnings`); native ESP-IDF `v5.4.4` (`esp32s3`) post-migration clean build PASS (`2026-11-29`: `embedded_blackbox.bin` `205,056` B, `bootloader.bin` `20,928` B, `partition-table.bin` `3,072` B, `libblackbox_storage.a` `208,468` B) | **`UNVERIFIED`** | Menguji mesin SDSPI/FATFS, `.TMP`→`.CSV`, CRC-32, & *reader-lease* pada skema `v1`. Belum menguji skema `CSV v2` Power. [`phase11-reader-lease-host-test-log.txt`](../../evidence/phase11-reader-lease-host-test-log.txt), [`build-and-test-log.txt`](../../evidence/build-and-test-log.txt) |
| **`blackbox_interface` & `bb_oled_ssd1306` (Workbench Lokal)** | **`16/16 PASS`** (*mocked* host test, 3 executable) | Build gabungan ESP-IDF `v5.4.4` **`920,076` B** PASS (baseline Motion + Storage + IMU) | **`UNVERIFIED`** | Memvalidasi pola SoftAP/HTTP chunked + OLED pada baseline sebelumnya; belum diadaptasi ke telemetri Power. `interface_integration_workbench/evidence/phase10-build-and-test-log.txt` *(local-only, git-ignored)* |
| **`blackbox_imu_spi` & `blackbox_imu_i2c` (Workbench Historis)** | **`9/9 PASS`** (*mocked* host test) | ELF link ESP-IDF `v5.4.4` (`esp32s3`) PASS | **`UNVERIFIED`** | **Arsitektur Motion historis (*superseded*)** — dipertahankan sebagai referensi pola driver. `imu_integration_workbench/tests/run_imu_tests.ps1` *(local-only, git-ignored)* |
| **`blackbox_adc_spi` (MCP3008)** | **Belum ada** | **Belum ada** | **`UNVERIFIED`** | `PLANNED` (Phase 12B, PIC `TBD`) |
| **`blackbox_power_i2c` (INA219)** | **Belum ada** | **Belum ada** | **`UNVERIFIED`** | `PLANNED` (Phase 12B, PIC `TBD`) |
| **`blackbox_storage` (`CSV v2` Power)** | **Belum ada** | **Belum ada** | **`UNVERIFIED`** | `REQUIRES_ADAPTATION` (Phase 12B/12C) |
| **`blackbox_core` (500 Hz + Ring/Snapshot + Writer)** | **Belum ada** | **Belum ada** | **`UNVERIFIED`** | `PLANNED` (kode dari Trialdy belum tersedia di workspace) |
