# 10 — Kompatibilitas Interface, Migrasi Native ESP-IDF v5.4.4 & Lifecycle Hardening (Phase 9)

> **Status Phase 9: Teknis Migrasi, Hardening & Verifikasi `PASS` di Workbench Persisten; Impor ke Repositori Publik Tetap `PENDING` Otorisasi Kontributor.**  
> Seluruh migrasi CMake/Kconfig ke native **ESP-IDF `v5.4.4` (`esp32s3`)**, perbaikan lifecycle Wi-Fi SoftAP / HTTP Server / FreeRTOS UI Task, suite uji host *mocked* (`10/10 PASS`), serta verifikasi kompilasi/linking ELF telah diselesaikan di workbench persisten luar repositori: `interface_integration_workbench/` *(workspace lokal eksternal, tidak termasuk dalam arsip ZIP)*. Kode sumber kontributor (**Fakih**) **tidak** diimpor ke `components/` repositori Git publik ini karena persetujuan publikasi dan lisensi belum dikonfirmasi secara eksplisit.

---

## 1. Provenance Sumber Asli & Status Otorisasi

- **Sumber Asli (Tidak Diubah):** `blackbox_interface/` *(workspace lokal eksternal, tidak termasuk dalam arsip ZIP)*, kontribusi **Fakih** (12 file sumber/konfigurasi di luar `.pio/` dan `.vscode/`). Seluruh hash SHA-256 diverifikasi 100% identik sebelum dan sesudah Phase 9.
- **Karakteristik Proyek Asli:** Proyek **PlatformIO** (`env:esp32-s3-devkitc-1`, `framework = espidf`) dengan `sdkconfig.esp32-s3-devkitc-1` ter-generate oleh **ESP-IDF `6.1.0`** (`CONFIG_FREERTOS_HZ=100`, `CONFIG_FATFS_FS_LOCK=0`, `CONFIG_ESP_MAIN_TASK_STACK_SIZE=3584`), tata letak `src/main.c` (`FILE(GLOB_RECURSE ...)`), serta artefak build lokal `.pio/build/esp32-s3-devkitc-1/firmware.bin` (`813.136` byte).
- **Pemisahan Status:**
  - **Kesiapan Teknis:** Komponen `blackbox_interface` di workbench siap dikompilasi dan di-link di ESP-IDF `v5.4.4` (`esp32s3`).
  - **Izin Impor ke Repositori & Publikasi Publik:** Masih **`PENDING`** konfirmasi eksplisit dari Fakih (termasuk kesepakatan lisensi kode di repositori publik `Legorvey/embedded-blackbox`).

---

## 2. Temuan Kompatibilitas ESP-IDF `6.1.0` -> `v5.4.4` & Perubahan CMake

Audit langsung terhadap header dan sumber ESP-IDF `v5.4.4` (`esp_wifi.h`, `esp_netif.h`, `esp_event.h`, `esp_http_server.h`, `driver/gpio.h`) menunjukkan bahwa **seluruh API C runtime yang dipakai `blackbox_interface.c` kompatibel dengan ESP-IDF `v5.4.4`**. Cacat kompatibilitas aktual berada pada **dependensi CMake** dan **konfigurasi PlatformIO/sdkconfig**:

| Aspek | Kondisi Asli (`blackbox_interface/`) | Perubahan di Workbench (`v5.4.4`) | Alasan Teknis |
|---|---|---|---|
| **Dependensi `driver` Warisan** | `REQUIRES ... esp_driver_gpio driver ...` | Menghapus `driver`; hanya memakai `esp_driver_gpio` | Di ESP-IDF `v5.4.4`, komponen `driver` menarik seluruh 20 komponen `esp_driver_*` beserta `i2c/i2c.c` legacy yang berkonflik dengan `driver/i2c_master.h` pada `blackbox_imu_i2c` (MPU6050). |
| **`REQUIRES` vs `PRIV_REQUIRES`** | Seluruh dependensi diletakkan di `REQUIRES` | `REQUIRES esp_common`; `PRIV_REQUIRES esp_wifi esp_netif esp_event esp_http_server esp_driver_gpio freertos log` | Header publik `blackbox_interface.h` hanya memerlukan `<stdbool.h>`, `<stdint.h>`, dan `esp_err.h` (`esp_common`). Menambahkan `log` secara eksplisit menghilangkan ketergantungan transitif tersembunyi. |
| **Konfigurasi Build** | `sdkconfig.esp32-s3-devkitc-1` (`IDF 6.1.0`, `FREERTOS_HZ=100`, `FS_LOCK=0`) + `src/main.c` | Dikecualikan; memakai `Kconfig` komponen + `sdkconfig.defaults` Storage (`FREERTOS_HZ=1000`, `FS_LOCK=16`) | Mencegah penurunan presisi tick FreeRTOS, mencegah hilangnya lock FatFs, dan menghindari duplikasi `app_main()`. |

---

## 3. Ringkasan Hardening Lifecycle, Jaringan, HTTP & FreeRTOS

| Subsistem | Sebelum (Sumber Asli) | Sesudah (Workbench Phase 9) |
|---|---|---|
| **Error Handling Init/Start** | Memakai `ESP_ERROR_CHECK()` di dalam library (langsung *abort*/reboot jika gagal) tanpa rollback. | Mengembalikan `esp_err_t` dengan helper rollback penuh `cleanup_init_resources()` pada kegagalan parsial `init()` maupun `start()`. |
| **Kepemilikan Default Event Loop** | `ESP_ERROR_CHECK(esp_event_loop_create_default())` — langsung crash jika `blackbox_core` sudah membuatnya lebih dulu. | Menangani `ESP_ERR_INVALID_STATE` sebagai event loop bersama (`s_owns_event_loop = false`); `bb_interface_deinit()` hanya memanggil `esp_event_loop_delete_default()` jika dimiliki Interface. |
| **Wi-Fi SoftAP & Event Handler** | Kredensial hardcoded, tidak ada validasi panjang SSID/password/channel, tidak menyimpan `esp_event_handler_instance_t`, `connected_clients++` tanpa batas `UINT8_MAX`. | Opsi `Kconfig` dengan fallback aman, validasi `validate_softap_config()`, pelacakan `s_wifi_event_instance` untuk unregister saat `deinit()`, dan guard saturasi `UINT8_MAX`. `cfg.nvs_enable = 0` & `WIFI_STORAGE_RAM` dipertahankan agar tidak bergantung pada NVS. |
| **HTTP Server (`esp_http_server`)** | Buffer stack `char html[512]`, `snprintf()` tanpa cek truncasi, return `httpd_register_uri_handler()` diabaikan, `HTTPD_RESP_USE_STRLEN`. | Helper `bb_interface_format_status_html()` memeriksa truncasi (`ESP_ERR_INVALID_SIZE`), buffer dinaikkan ke `768` B, mengirim panjang pasti `(ssize_t)html_len`, memvalidasi `req != NULL`, memeriksa semua return `httpd_register_uri_handler()` dengan rollback `httpd_stop()`, serta memberi label eksplisit `demo-stub` pada `/download`. |
| **FreeRTOS UI Task & Spinlock** | `xTaskCreate(..., NULL)` tanpa menyimpan handle; task tidak bisa dihentikan; `bb_interface_update_status()` tidak memvalidasi `state`. | Menyimpan `TaskHandle_t s_ui_task`, shutdown kooperatif via `xTaskNotifyGive()` + `ulTaskNotifyTake()` + polling exit (`ESP_ERR_TIMEOUT` bila macet), validasi enum `bb_sys_state_t` di `update_status()`, serta membatasi `portMUX_TYPE s_lock` hanya untuk salin/tulis memori cepat. |
| **API Teardown (`stop` / `deinit`)** | Belum ada `bb_interface_stop()` maupun `bb_interface_deinit()`. | Ditambahkan `bb_interface_stop()` dan `bb_interface_deinit()` (idempoten, urutan terbalik: UI task -> `httpd_stop` -> `esp_wifi_stop` -> unregister handler -> `esp_wifi_deinit` -> `esp_netif_destroy_default_wifi` -> event loop milik sendiri). |

---

## 4. Perubahan API Publik & Dampak ke `blackbox_core`

Seluruh 4 fungsi dan tipe data asli (`bb_sys_state_t`, `bb_interface_status_t`, `bb_interface_init`, `bb_interface_start`, `bb_interface_update_status`, `bb_interface_get_status`) dipertahankan 100% kompatibel. Penambahan minimal:

- `esp_err_t bb_interface_stop(void);`
- `esp_err_t bb_interface_deinit(void);`

**Kontrak Integrasi `blackbox_core`:**
1. Core dapat memanggil `esp_event_loop_create_default()` sebelum atau sesudah `bb_interface_init()`.
2. Core memanggil `bb_interface_update_status()` hanya untuk field miliknya (`state`, `imu_i2c_ok`, `imu_spi_ok`, `sd_ok`, `event_count`); field `ap_active` dan `connected_clients` tetap dikelola internal oleh Interface.
3. Sebelum `bb_storage_deinit()` pada shutdown sistem, Core wajib memanggil `bb_interface_stop()` / `bb_interface_deinit()` (khususnya setelah integrasi download SD pada Phase 10).

---

## 5. Kompatibilitas Lintas Modul & Batas Phase 10

- **Kanonis `blackbox_storage`:** Terverifikasi header/CMake koeksis di `esp_idf_verify`. Pada **Phase 10**, `blackbox_interface` akan menambahkan `PRIV_REQUIRES blackbox_storage` (atau `REQUIRES`), memakai `bb_storage_list_completed_events()` dan `bb_storage_is_completed_event_filename()` untuk daftar & validasi unduhan `.CSV`, memakai `bb_storage_get_status()` untuk status SD non-blocking, serta mematuhi larangan `opendir()`/`stat()` langsung di `/sdcard` sesuai [`02-KONTRAK-INTEGRASI.md`](02-KONTRAK-INTEGRASI.md).
- **Hardened Dual-IMU (`blackbox_imu_spi` & `blackbox_imu_i2c`):** Dengan dihapuskannya komponen `driver` warisan, ELF `blackbox_interface_verify.elf` terbukti bebas dari `i2c_driver_install` (legacy I2C). Pada **Phase 10**, driver OLED SSD1306 wajib memakai `driver/i2c_master.h` dan berbagi `i2c_master_bus_handle_t` pada `I2C_NUM_0` bersama MPU6050.
- **Batas GPIO & Fitur Belum Selesai:** `BB_LED_GPIO` default `GPIO_NUM_2` masih berstatus **placeholder belum terverifikasi hardware** (bisa disetel `-1` via Kconfig). OLED saat ini masih simulasi log serial (`[OLED-SIM]`), dan `/download` masih stub CSV statis.

---

## 6. Hasil Verifikasi Phase 9 (29 November 2026)

> **Catatan Kejujuran:** Uji host *mocked* bersifat simulasi perangkat lunak; build ESP-IDF membuktikan kompilasi, linking ELF, dan analisis memori pada target `esp32s3` — **bukan** verifikasi radio Wi-Fi, HTTP klien, LED, atau OLED di perangkat keras fisik (`UNVERIFIED ON HARDWARE`).

1. **Uji Host *Mocked* (`interface_integration_workbench/tests/run_interface_tests.ps1`, MinGW GCC `4.9.2`, `-std=c11 -Wall -Wextra -Werror`):**
   - **Exit Code `0`**, `0` warnings, **`10/10 passed, 0 failed` (SIMULATED / MOCKED)** mencakup status validation, normal & reverse-order lifecycle, shared event loop ownership, repeated/out-of-order guards, partial init rollback, partial start & `xTaskCreate` rollback, cleanup error propagation + `ESP_ERR_TIMEOUT`, Wi-Fi SoftAP events + overflow/underflow guard, HTTP `GET /` & `GET /download` + truncasi HTML, serta pola LED & loop `interface_ui_task`.
2. **Build & Linking Native ESP-IDF `v5.4.4` (`esp32s3`) (`interface_integration_workbench/esp_idf_verify`, build dir `$env:TEMP\bb_iface9_build`):**
   - **Exit Code `0`**, `0` warnings pada `blackbox_interface.c`:
     - `blackbox_interface_verify.bin`: `780,784` byte (`0xbe9f0`) pada partisi default `1 MB` (`0x100000`) → sisa `267,792` byte (`26%`).
     - `blackbox_interface_verify.elf`: `8,612,052` byte; `libblackbox_interface.a`: `98,592` byte.
     - `idf.py size`: Flash Code `558,442` B, Flash Data `113,464` B, DIRAM `108,123` B (`31.64%`), IRAM `16,383` B (`99.99%`).
     - **Catatan Partisi Phase 11:** Meskipun build verifikasi muat di partisi `1 MB` (sisa `26%`), firmware terpadu 5 modul dengan Core, handler download SD, dan driver OLED di Phase 10–11 sangat disarankan memakai Flash `>= 4 MB` dengan partisi aplikasi `>= 1.5–2 MB`.
   - **Verifikasi Simbol ELF (`xtensa-esp32s3-elf-nm`):** Seluruh 6 fungsi publik dipertahankan di `.text` (`T`): `bb_interface_init`, `bb_interface_start`, `bb_interface_stop`, `bb_interface_deinit`, `bb_interface_update_status`, `bb_interface_get_status`. Simbol legacy I2C `i2c_driver_install` **tidak ada (`0 matches`)**.
3. **Verifikasi Regresi Lintas Modul:**
   - **Hardened Dual-IMU (`imu_integration_workbench/tests/run_imu_tests.ps1`):** **Exit Code `0`**, **`9/9 passed, 0 failed`** (SIMULATED / MOCKED).
   - **Storage Host Regression (`embedded-blackbox-storage-starter/tests/run_tests.ps1`):** **Exit Code `0`**, cross-compile `esp32s3` `0` warnings, **`8/8 passed, 0 failed`** pada MinGW GCC `4.9.2` dan MATLAB `lcc64`.
   - **Storage Root Firmware Build (`idf.py -B "$env:TEMP\bb_storage_reg_build" build`):** **Exit Code `0`**, `Total image size: 204,936 bytes`.
