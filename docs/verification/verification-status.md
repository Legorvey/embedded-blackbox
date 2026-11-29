# Status Verifikasi Jujur (*Verification Status*)

> **Aturan Keras:** Lulus *host test* atau *ELF build* **bukan** bukti perangkat keras fisik berfungsi. Seluruh subsistem saat ini berstatus **`UNVERIFIED ON HARDWARE`**.

| Komponen | Host / Mocked Tests | Cross-Compile / ELF Build | Hardware Fisik | Sumber Bukti Aktual |
|---|---|---|---|---|
| **`blackbox_storage` (Repo)** | **`9/9 PASS`** (GCC 4.9.2 & MATLAB lcc64) | Cross-compile `blackbox_storage_esp32s3.o` (`162,760` B, `0 warnings`); native ESP-IDF `v5.4.4` (`esp32s3`) post-migration clean build PASS (`2026-11-29`: `embedded_blackbox.bin` `205,056` B, `bootloader.bin` `20,928` B, `partition-table.bin` `3,072` B, `libblackbox_storage.a` `208,468` B) | **`UNVERIFIED`** | [`phase11-reader-lease-host-test-log.txt`](../../evidence/phase11-reader-lease-host-test-log.txt), [`build-and-test-log.txt`](../../evidence/build-and-test-log.txt) |
| **`blackbox_imu_spi` & `blackbox_imu_i2c` (Workbench)** | **`9/9 PASS`** (*mocked* host test) | ELF link ESP-IDF `v5.4.4` (`esp32s3`) PASS | **`UNVERIFIED`** | `imu_integration_workbench/tests/run_imu_tests.ps1` *(local-only, git-ignored)* |
| **`blackbox_interface` & `bb_oled_ssd1306` (Workbench)** | **`16/16 PASS`** (*mocked* host test, 3 executable) | Build gabungan ESP-IDF `v5.4.4` **`920,076` B** PASS | **`UNVERIFIED`** | `interface_integration_workbench/evidence/phase10-build-and-test-log.txt` *(local-only, git-ignored)* |
| **`blackbox_core`** | **Tidak ada** (`PLANNED`) | **Tidak ada** | **`UNVERIFIED`** | Kode belum diterima dari Trialdy |
