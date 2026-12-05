# Peta Penelusuran Kode Sumber (`docs/CODE_WALKTHROUGH.md`)

Dokumen ini memandu Anda membaca kode sumber aktual di dalam repositori **berdasarkan urutan alur eksekusi**, bukan urutan abjad file.

> **Batas Ruang Lingkup:** Hanya kode di dalam repositori ini (`CMakeLists.txt`, `sdkconfig.defaults`, `main/`, `components/blackbox_storage/`, `tests/`) yang ditelusuri di sini. Kode `blackbox_imu_spi`, `blackbox_imu_i2c`, `blackbox_interface`, dan `blackbox_core` tidak ada di arsip ZIP ini.

---

## Cara Membaca Hubungan `.h` dan `.c`

1. **Header ([`../components/blackbox_storage/include/blackbox_storage.h`](../../../components/blackbox_storage/include/blackbox_storage.h)):**
   - Mendefinisikan **konstanta batas** (`BB_STORAGE_FORMAT_VERSION = 1U`, `BB_STORAGE_MAX_SAMPLES = 2048U`, `BB_STORAGE_MAX_EVENT_ID = 0x0FFFFFFFUL`, `BB_STORAGE_MAX_READER_SLOTS = 15U`).
   - Mendefinisikan **enum** status & kontrak (`bb_storage_status_t`, `bb_sensor_id_t`, `bb_event_flags_t`).
   - Mendefinisikan **struct** data (`bb_storage_config_t`, `bb_storage_sample_t`, `bb_event_record_t`, `bb_storage_stats_t`) dan tipe *opaque* (`bb_storage_event_reader_t`).
   - Mendeklarasikan **19 fungsi publik** `bb_storage_*` dan makro `BB_STORAGE_CONFIG_DEFAULT()`.
2. **Implementasi ([`../components/blackbox_storage/blackbox_storage.c`](../../../components/blackbox_storage/blackbox_storage.c)):**
   - Berisi seluruh fungsi `static` internal (helper mutex, parser CSV, CRC-32, validasi pin) serta badan lengkap ke-19 fungsi publik dari `.h`.
   - Blok `#ifdef BB_STORAGE_HOST_TEST` menyediakan *shim/mock* agar file `.c` yang sama persis dapat dikompilasi dan diuji di Windows/PC tanpa ESP32-S3.

---

## Diagram Alur Eksekusi Lengkap

```mermaid
flowchart TD
    B1["1. CMakeLists.txt & sdkconfig.defaults\n(Konfigurasi target esp32s3 & FATFS_FS_LOCK=16)"] --> B2["2. main/CMakeLists.txt & blackbox_storage/CMakeLists.txt\n(Registrasi komponen & REQUIRES)"]
    B2 --> B3["3. app_main() di main/main.c\nrun_synthetic_serialization_smoke_test()"]
    B3 --> B4{"4. cfg.gpio_cs == GPIO_NUM_NC?"}
    B4 -->|"Ya (Saat ini)"| B5["Log UNVERIFIED ON HARDWARE & return dini"]
    B4 -->|"Tidak (Pin terverifikasi)"| B6["5. bb_storage_init(&cfg)\nvalidate_config() -> spi_bus_initialize() -> mount FATFS"]
    B6 --> B7["6. bb_storage_write_event() / bb_storage_self_test()\nValidasi -> CRC-32 -> .TMP -> fsync -> rename .CSV"]
    B7 --> B8["7. bb_storage_list_completed_events()\n& Reader Lease (open -> read_chunk -> close)"]
    B8 --> B9["8. bb_storage_deinit()\nCek active_readers == 0 -> unmount -> spi_bus_free()"]
```

---

## Tahap 1â€“3: Konfigurasi Proyek & Registrasi Komponen ESP-IDF

1. **Root CMake ([`../CMakeLists.txt`](../../../CMakeLists.txt), baris 1â€“6):** Memanggil `include($ENV{IDF_PATH}/tools/cmake/project.cmake)` lalu `project(embedded_blackbox)`. Inilah titik awal sistem build ESP-IDF.
2. **Konfigurasi SDK ([`../sdkconfig.defaults`](../../../sdkconfig.defaults), baris 1â€“14):**
   - `CONFIG_IDF_TARGET="esp32s3"`
   - `CONFIG_FATFS_FS_LOCK=16` *(wajib > 0 agar kunci file konkuren FatFs aktif)*
   - `CONFIG_FATFS_LFN_HEAP=y`, `CONFIG_FATFS_MAX_LFN=64`
   - `CONFIG_FREERTOS_HZ=1000`, `CONFIG_ESP_MAIN_TASK_STACK_SIZE=6144`
3. **Registrasi Komponen:**
   - [`../components/blackbox_storage/CMakeLists.txt`](../../../components/blackbox_storage/CMakeLists.txt): mendaftarkan `blackbox_storage.c`, `INCLUDE_DIRS "include"`, `REQUIRES esp_driver_sdspi esp_driver_spi esp_driver_gpio`, dan `PRIV_REQUIRES fatfs sdmmc vfs log freertos`.
   - [`../main/CMakeLists.txt`](../../../main/CMakeLists.txt): mendaftarkan `main.c` dengan `REQUIRES blackbox_storage` dan `PRIV_REQUIRES log`.

---

## Tahap 4: Titik Masuk Firmware (`app_main`)

- **Fungsi:** `app_main(void)` di [`../main/main.c`](../../../main/main.c#L72-L105)
- **Alur Eksekusi:**
  1. Memanggil `run_synthetic_serialization_smoke_test()` ([`main/main.c`](../../../main/main.c#L40-L70)), yang menyusun 3 sampel sintetis (`BB_EVENT_FLAG_SIMULATED`) dan memanggil `bb_storage_format_event_csv()` ke buffer stack `char csv_buf[1024]`.
  2. Menginisialisasi `bb_storage_config_t cfg = BB_STORAGE_CONFIG_DEFAULT()` lalu mengisi pin dari makro `BB_STORAGE_PIN_*` (default `GPIO_NUM_NC`).
  3. **Guard keselamatan:** Jika `cfg.gpio_cs == GPIO_NUM_NC`, mencetak peringatan `UNVERIFIED ON HARDWARE` dan langsung `return` tanpa menyentuh hardware.
  4. Jika pin terkonfigurasi, memanggil `bb_storage_init(&cfg)` â†’ `bb_storage_self_test()` â†’ `bb_storage_deinit()`.

---

## Tahap 5â€“7: Konfigurasi, Inisialisasi SPI & Mount microSD

- **Fungsi:** `bb_storage_init(const bb_storage_config_t *cfg)` di [`../components/blackbox_storage/blackbox_storage.c`](../../../components/blackbox_storage/blackbox_storage.c#L863-L1033)
- **Tujuan & Alasan:** Memvalidasi parameter konfigurasi secara ketat sebelum menyentuh hardware SPI/FATFS dan mencegah pemformatan kartu SD secara tidak sengaja.
- **Parameter & Return:** Menerima `const bb_storage_config_t *cfg`. Mengembalikan `ESP_OK`, `ESP_ERR_INVALID_ARG`, `ESP_ERR_INVALID_STATE` (bila sudah terinisialisasi), atau error dari SPI/VFS.
- **Prasyarat:** `cfg != NULL`, `cfg->format_if_mount_failed == false`, `cfg->gpio_cs` valid untuk ESP32-S3; bila `manage_spi_bus == false`, bus SPI harus sudah di-init pemilik eksternal dengan DMA.
- **Alur Internal:**
  1. Memanggil `bb_ensure_mutex()` lalu `bb_lock()`.
  2. Memanggil `validate_config(cfg)` (baris 558â€“626) yang memakai `is_valid_mount_point()` (maks 13 karakter di ESP-IDF) dan `is_valid_esp32s3_gpio()` (menolak `< 0`, `22..25`, `>= 49`, serta duplikasi pin).
  3. Jika `cfg->manage_spi_bus == true`, memanggil `spi_bus_initialize(cfg->host_id, &bus_cfg, SDSPI_DEFAULT_DMA)` dengan `max_transfer_sz = 4000`.
  4. Memanggil `esp_vfs_fat_sdspi_mount()` dengan `allocation_unit_size = 16 * 1024` dan `format_if_mount_failed = false`.
  5. **Rollback & State:** Jika mount gagal, memanggil `spi_bus_free()` (bila bus dibuat oleh Storage), menyetel status atomik ke `BB_STORAGE_STATUS_MOUNT_FAILED`, dan melepaskan mutex. Jika sukses, menyimpan `s_ctx.card`, mereset `unmounting = false`, dan menyetel status ke `BB_STORAGE_STATUS_READY`.

---

## Tahap 8â€“10: Validasi Record, Serialisasi CSV `v1` & CRC-32

1. **Validasi Event â€” `bb_storage_validate_event(const bb_event_record_t *event)`** ([`blackbox_storage.c`](../../../components/blackbox_storage/blackbox_storage.c#L628-L653)):
   - Memeriksa `event != NULL`, `format_version == 1`, `event_id` dalam `1 .. 0x0FFFFFFF`, `sample_count` dalam `1 .. 2048`, `samples != NULL`, serta pencegahan *integer overflow* (`pre_event_samples <= sample_count` dan `post_event_samples <= sample_count - pre_event_samples`).
2. **Perhitungan CRC-32 â€” `bb_storage_compute_samples_crc32(const bb_storage_sample_t *samples, size_t count)`** ([`blackbox_storage.c`](../../../components/blackbox_storage/blackbox_storage.c#L458-L482)):
   - Menghitung **IEEE 802.3 CRC-32** (`0xEDB88320`) di atas representasi biner *little-endian* ke-9 field `bb_storage_sample_t` (total 37 byte per sampel) memakai `crc32_update_u64_le()`, `crc32_update_u32_le()`, dan `crc32_update_byte()`. Menjamin hasil identik di host maupun ESP32-S3.
3. **Serialisasi RAM â€” `bb_storage_format_event_csv(...)`** ([`blackbox_storage.c`](../../../components/blackbox_storage/blackbox_storage.c#L801-L861)):
   - Memanggil `bb_storage_validate_event()`, lalu menyusun 8 baris header `# `, baris nama kolom, baris data sampel, dan footer `# END_EVENT,count=...,crc32=0x...` ke `out_buf` tanpa alokasi heap (memakai `append_str()` dan `format_u64_dec()`).

---

## Tahap 11â€“12: Persistensi `.TMP` â†’ `.CSV` & Verifikasi File

```mermaid
sequenceDiagram
    participant Caller as Pemanggil (Core / main)
    participant API as bb_storage_write_event()
    participant Helper as write_event_to_paths_locked()
    participant VFS as FATFS / VFS (/sdcard)

    Caller->>API: bb_storage_write_event(event, out_path, sz)
    API->>API: bb_storage_validate_event() & bb_lock()
    API->>API: bb_storage_build_event_paths() -> .TMP & .CSV
    API->>Helper: write_event_to_paths_locked()
    Helper->>VFS: Cek file_exists(.CSV) -> tolak jika sudah ada
    Helper->>VFS: remove(.TMP) basi -> fopen(.TMP, "wb")
    Helper->>VFS: Tulis header + sampel + CRC-32 footer
    Helper->>VFS: fflush() -> fsync(fileno(fp)) -> fclose()
    Helper->>VFS: rename(.TMP, .CSV)
    Helper-->>API: ESP_OK (atau hapus .TMP & set error stats)
    API->>API: bb_unlock()
    API-->>Caller: Return ESP_OK / kode error
```

- **Fungsi:** `bb_storage_write_event()` ([`blackbox_storage.c`](../../../components/blackbox_storage/blackbox_storage.c#L1383-L1433)) & `write_event_to_paths_locked()` (baris 1169â€“1381).
- **Kepemilikan Memori:** Bersifat **sinkron (*blocking*)**; selesai membaca `event` dan `event->samples` sebelum *return*, sehingga pemanggil bebas memakai ulang buffer-nya setelah fungsi kembali.
- **Finalisasi & Verifikasi:** `bb_storage_verify_event_file()` (baris 1718â€“1736, membungkus `verify_event_file_locked()`) membaca ulang file baris demi baris (maks 384 byte/baris, tanpa `sscanf`), memastikan indeks sampel berurutan `0..N-1`, tidak ada baris liar setelah `# END_EVENT`, dan membandingkan CRC-32 (`ESP_ERR_INVALID_CRC` bila tidak cocok).

---

## Tahap 13â€“16: Listing & *Reader-Lease Lifetime* (Phase 11)

1. **Predikat Nama File â€” `bb_storage_is_completed_event_filename(const char *filename)`** (baris 701â€“732): Mengembalikan `true` **hanya** untuk `E<7-hex-kapital>.CSV` (`id != 0`), memblokir `.TMP`, `BBTEST00.CSV`, `/`, `\`, dan `..`.
2. **Listing Direktori â€” `bb_storage_list_completed_events(...)`** (baris 1738â€“1824): Memegang `bb_lock()`, membuka direktori mount, menyaring entri menggunakan `bb_storage_is_completed_event_filename()`. Jika `out_filenames == NULL`, hanya menghitung jumlah total.
3. **Runtime Info â€” `bb_storage_get_runtime_info(...)`** (baris 1885â€“1906): Mengembalikan `mount_point` aktif dan `max_open_files` saat `initialized && !unmounting`.
4. **Akuisisi Lease â€” `bb_storage_open_completed_event(filename, &reader, &file_size)`** (baris 1908â€“1992):
   - Memvalidasi `filename` lewat `bb_storage_is_completed_event_filename()`.
   - Di bawah `bb_lock()`: memastikan `!unmounting`, membatasi `max_readers = max_open_files - 1` (selalu menyisakan 1 slot untuk writer, maks `15`), menandai slot `reader_slots[i].in_use = true`, menaikkan `active_readers`, lalu **melepas mutex**.
   - Membuka `fopen(full_path, "rb")` dan menghitung ukuran file **di luar mutex** agar I/O lambat tidak memblokir `bb_storage_write_event()`. Jika gagal, kembali mengunci mutex untuk mengembalikan slot.
5. **Baca Chunk â€” `bb_storage_read_event_chunk(reader, out_buf, buf_size, &bytes_read)`** (baris 1994â€“2015): Memanggil `fread()` **tanpa** memegang mutex Storage.
6. **Lepas Lease â€” `bb_storage_close_event_reader(reader)`** (baris 2017â€“2041) & **`bb_storage_get_active_reader_count()`** (baris 2043â€“2051): Menutup `FILE *`, lalu di bawah mutex menyetel `in_use = false` dan menurunkan `active_readers`.

---

## Tahap 17â€“18: Penanganan Error, Self-Test & Deinit

- **Error Handling & Pemulihan (`map_errno_to_err()`, baris 1164â€“1167):** Pada `write_event_to_paths_locked()`, `errno` ditangkap segera sebelum logging. `ENOSPC` dipetakan ke `ESP_ERR_NO_MEM` (`BB_STORAGE_STATUS_FULL`); error lain ke `ESP_FAIL` (`BB_STORAGE_STATUS_WRITE_ERROR`). File `.TMP` selalu dihapus saat gagal, dan `out_final_path[0] = '\0'`. Penulisan berikutnya tetap diizinkan dan akan memulihkan status ke `BB_STORAGE_STATUS_READY` bila berhasil.
- **Self-Test â€” `bb_storage_self_test()`** (baris 1826â€“1880): Memegang `bb_lock()`, menulis + memverifikasi + menghapus `BBTEST00.TMP`/`.CSV` (`BB_EVENT_FLAG_SIMULATED`), dan mengembalikan penghitung `events_written` seperti semula bila lulus.
- **Deinit Aman â€” `bb_storage_deinit()`** (baris 1035â€“1098):
  1. Di bawah `bb_lock()`: jika `!initialized` â†’ `ESP_ERR_INVALID_STATE`; jika `active_readers > 0` â†’ tolak dengan `ESP_ERR_INVALID_STATE` agar HTTP reader tidak *crash*.
  2. Menyetel `s_ctx.unmounting = true` (mencegah reader baru masuk setelah mutex dilepas), lalu memanggil `esp_vfs_fat_sdcard_unmount()`.
  3. Selalu membersihkan `s_ctx.initialized = false`, `s_ctx.card = NULL`, `s_ctx.unmounting = false`, status = `BB_STORAGE_STATUS_UNINITIALIZED`, kapasitas = `0`, serta memanggil `spi_bus_free()` bila `manage_spi_bus == true` bahkan jika `unmount()` gagal (mencegah *use-after-free* di ESP-IDF v5.4.4).

---

## Tahap 19: Suite Pengujian Host & Mocks

- **File:** [`../tests/test_blackbox_storage_host.c`](../../../tests/test_blackbox_storage_host.c) & [`../tests/run_tests.ps1`](../../../tests/run_tests.ps1).
- **Mekanisme:** Dikompilasi dengan `-DBB_STORAGE_HOST_TEST` sehingga API ESP-IDF digantikan *stub* lokal dan `bb_storage_test_set_faults()` dapat menyuntikkan error pada `fopen`, `fprintf`, `ENOSPC`, `EIO`, `fflush`, `fsync`, `fclose`, `rename`, dan `mount`/`unmount`.
- **9 Suite Pengujian di `test_blackbox_storage_host.c`:**
  1. `test_config_validation` (baris 148)
  2. `test_lifecycle_and_mount_failures` (baris 259)
  3. `test_event_input_validation` (baris 363)
  4. `test_paths_and_filename_predicate` (baris 423)
  5. `test_csv_serialization_and_crc32` (baris 480)
  6. `test_write_verify_and_corruption_detection` (baris 536)
  7. `test_fault_injection_recovery_and_listing` (baris 729)
  8. `test_concurrent_multithreaded_access` (baris 931, 4 thread Win32)
  9. `test_reader_lease_and_deinit_safety` (baris 989, ditambahkan pada Phase 11 commit `f6cf432`)
- **Log Verifikasi:** Hasil aktual **9/9 PASS** di kedua compiler + cross-compile `esp32s3` (`0 warnings`) tersimpan di [`../evidence/phase11-reader-lease-host-test-log.txt`](../../../evidence/phase11-reader-lease-host-test-log.txt), sedangkan log historis `2026-11-14` (`8/8 PASS` + full `idf.py build`) tetap dipertahankan di [`../evidence/build-and-test-log.txt`](../../../evidence/build-and-test-log.txt).

---

## Ringkasan Konteks Modul Eksternal (*Sumber Tidak Ada di Repositori Ini*)

- **`blackbox_imu_spi` (ADXL345) & `blackbox_imu_i2c` (MPU6050):** Sumber berada di *workbench* eksternal. Dirancang untuk menghasilkan sampel terkalibrasi dalam satuan `mg` dan `mdps` yang nantinya dikonsumsi oleh `blackbox_core` (lihat [`docs/modules/imu-spi/README.md`](../imu-spi/README.md)).
- **`blackbox_interface` (SoftAP, HTTP, OLED opsional):** Sumber berada di *workbench* eksternal. Terintegrasi dengan `bb_storage_list_completed_events()` dan *reader lease* / streaming chunk `1024` B (lihat [`docs/modules/interface/README.md`](../interface/README.md)).
- **`blackbox_core`:** Kode sumber belum tersedia; nantinya akan memiliki *task* sampling 100 Hz, *rolling buffer*, detektor event, dan memanggil `bb_storage_write_event()` dari *writer task* terpisah.
