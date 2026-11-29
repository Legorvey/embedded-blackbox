# 11 — Integrasi Nyata Storage–Interface, Unduhan Event HTTP & Dukungan OLED SSD1306 (Phase 10)

> **Status Phase 10: Implementasi Teknis & Verifikasi Workbench `PASS`; Impor ke Repositori Publik Tetap `PENDING` Otorisasi Kontributor; Pengujian Fisik `UNVERIFIED ON HARDWARE`.**  
> Seluruh integrasi `blackbox_interface` dengan `blackbox_storage` kanonis, endpoint unduhan CSV ber-chunk, dashboard HTML responsif, kandidat opsional OLED SSD1306 (`driver/i2c_master.h`), prototipe *reader lease* eksperimental, serta build gabungan **ESP-IDF `v5.4.4` (`esp32s3`)** telah diselesaikan di workbench persisten luar repositori: `interface_integration_workbench/` *(workspace lokal eksternal, tidak termasuk dalam arsip ZIP)*. Kode sumber kontributor **Fakih** dan **Abraham/Dzikra** tetap tidak diimpor ke repositori Git publik sebelum izin tertulis & lisensi dikonfirmasi.

---

## 1. Arsitektur Sebelum vs Sesudah Phase 10

| Subsistem | Sebelum (Akhir Phase 9) | Sesudah (Phase 10 di Workbench) |
|---|---|---|
| **Dependensi `blackbox_storage`** | Tidak ada ketergantungan; `sd_ok` hanya flag pasif. | `PRIV_REQUIRES blackbox_storage` di `CMakeLists.txt`; membaca `bb_storage_get_status()`, `bb_storage_get_stats()`, `bb_storage_list_completed_events()`, dan `bb_storage_is_completed_event_filename()`. |
| **Dashboard `GET /`** | Buffer statis `char html[768]`, hanya tautan stub `/download`. | Rendering ber-chunk (`httpd_resp_send_chunk()`), tata letak responsif tanpa JS eksternal/CDN, status modul & kapasitas SD, serta daftar file `E<7-HEX>.CSV` terurut menurun (terbatas maks `32`). |
| **Unduhan `GET /download`** | Stub CSV statis (`"timestamp_ms,state,event_count\n0,IDLE,0\n"`). | Validasi query ketat `?file=E<7-HEX>.CSV`, stream *bounded chunked* (`1024` B) langsung dari berkas `.CSV` selesai tanpa memuat seluruh berkas ke RAM. |
| **Koordinasi Shutdown & File** | Tidak ada koordinasi stream aktif vs `bb_storage_deinit()`; `stop()` sempat mengosongkan handle walau gagal. | `bb_interface_quiesce_storage()`, `bb_interface_resume_storage()`, `bb_interface_get_active_download_count()`, pelestarian handle saat timeout/error, serta prototipe *reader lease* Storage di `experimental_storage_lease/`. |
| **Tampilan OLED** | Hanya simulasi log serial `[OLED-SIM]`. | Ditambahkan kandidat opsional `bb_oled_ssd1306` (`driver/i2c_master.h`, nonaktif secara default) dengan *framebuffer* statis `1024` B, penulisan *dirty-page* per chunk `32` byte, dan *fallback* aman ke LED/HTTP bila OLED gagal. |

---

## 2. Alur Interaksi HTTP → Storage → FATFS/VFS → microSD

```mermaid
sequenceDiagram
    autonumber
    actor Browser as Browser (SoftAP Client)
    participant HTTP as Interface HTTP Handler (httpd)
    participant Storage as blackbox_storage API
    participant VFS as FATFS / ESP-IDF VFS (vfs_fat.c)
    participant SD as microSD (SDSPI)

    Note over Browser,SD: 1. Permintaan Dashboard (GET /)
    Browser->>HTTP: GET /
    HTTP->>Storage: bb_storage_get_status() [lock-free atomic]
    Storage-->>HTTP: BB_STORAGE_STATUS_READY
    HTTP->>Storage: bb_storage_list_completed_events(files, 32, &listed)
    Storage->>VFS: opendir/readdir/stat di bawah bb_lock()
    VFS->>SD: Baca entri direktori FAT (hanya E<7-HEX>.CSV)
    SD-->>VFS: Entri berkas selesai (.TMP & BBTEST00 tersaring)
    VFS-->>Storage: Daftar terfilter
    Storage-->>HTTP: listed + opsional total count
    HTTP->>Storage: bb_storage_get_stats(&stats) [hanya saat GET /]
    HTTP-->>Browser: HTML responsif via httpd_resp_send_chunk()

    Note over Browser,SD: 2. Permintaan Unduhan Aman (GET /download?file=E0000001.CSV)
    Browser->>HTTP: GET /download?file=E0000001.CSV
    HTTP->>HTTP: Scan query ketat (tolak duplikat, %, kontrol, unknown key)
    HTTP->>Storage: bb_storage_is_completed_event_filename("E0000001.CSV")
    Storage-->>HTTP: true
    HTTP->>HTTP: Cek status mounted & acquire download lease (tanpa tahan s_lock saat I/O)
    HTTP->>VFS: fopen("/sdcard/E0000001.CSV", "rb") + fstat(fileno(fp))
    VFS->>SD: Buka berkas & baca metadata FIL
    loop Setiap chunk <= 1024 byte
        HTTP->>HTTP: Cek is_downloads_accepting()
        HTTP->>VFS: fread(chunk, 1, 1024, fp)
        VFS->>SD: Baca sektor FAT
        HTTP-->>Browser: httpd_resp_send_chunk(req, chunk, n)
    end
    HTTP->>VFS: fclose(fp)
    HTTP->>HTTP: Release download lease
    HTTP-->>Browser: httpd_resp_send_chunk(req, NULL, 0) [EOF]
```

---

## 3. Audit API Storage, Keamanan HTTP & Koordinasi Lifetime Berkas

### A. Mengapa File `.TMP` Wajib Tetap Tidak Dapat Diakses
`blackbox_storage` menulis rekaman event baru secara dua tahap: membuka `E<7-HEX>.TMP`, menulis header + sampel + footer `# END_EVENT,count=...,crc32=0x...`, menjalankan `fflush()` + `fsync()` + `fclose()`, lalu `rename()` menjadi `E<7-HEX>.CSV`. Selama masih `.TMP`, berkas bisa terpotong atau gagal CRC-32. Dengan memfilter via `bb_storage_list_completed_events()` dan `bb_storage_is_completed_event_filename()` (pola tepat `E` + 7 digit heksadesimal kapital + `.CSV`, ID != `0`), berkas `.TMP`, `BBTEST00.CSV`, maupun berkas tak terkait tidak pernah muncul di dashboard maupun dapat diunduh.

### B. Validasi Query Parameter & Pencegahan *Path Traversal*
Pada ESP-IDF `v5.4.4` (`httpd_parse.c`), `httpd_query_key_value()` melakukan pencocokan kunci *case-insensitive* dan mengambil kecocokan pertama bila ada kunci ganda. Oleh karena itu, `bb_interface_parse_download_filename()` memindai string query mentah (maks `64` byte) **sebelum** memanggil `httpd_query_key_value()`:
- Menolak query kosong, terlalu panjang, token kosong (`&&`), karakter kontrol/spasi, dan **seluruh karakter `'%'`** (memblokir *encoded traversal* seperti `%2e%2e%2f` atau `%00`).
- Menolak kunci selain `file` serta menolak parameter `file` duplikat (`file=...&file=...` atau `FILE=...`).
- Memeriksa nilai dengan `bb_storage_is_completed_event_filename()` sehingga `/`, `\`, `..`, ekstensi lain, huruf kecil, dan `E0000000.CSV` langsung ditolak dengan **`400 Bad Request`**.

### C. Streaming Terbatas (*Bounded Chunked Streaming*) & Penanganan Error
- Seluruh berkas `.CSV` (hingga ~120 KB untuk 2048 sampel) **tidak pernah dimuat penuh ke RAM**; handler hanya memakai buffer `1024` byte (`CONFIG_BB_INTERFACE_DOWNLOAD_CHUNK_SIZE`) dengan stack task `httpd` dinaikkan ke `6144` byte (`CONFIG_BB_INTERFACE_HTTPD_STACK_SIZE`).
- File dibuka langsung lewat `fopen(..., "rb")` diikuti `fstat(fileno(fp), &st)` (mematuhi larangan memanggil `opendir()`/`stat()` langsung di `/sdcard` sesuai audit `vfs_fat.c` ESP-IDF `v5.4.4`).
- `portMUX_TYPE s_lock` tidak pernah ditahan selama `fopen`, `fread`, atau `httpd_resp_send_chunk`.
- Jika terjadi error **sebelum** chunk pertama terkirim, handler mengirim status HTTP yang sesuai (`404 Not Found`, `503 Service Unavailable` untuk `ENFILE`/unmounted/quiesced, `500 Internal Server Error`). Jika error terjadi **setelah** chunk pertama terkirim (misal `ferror()` atau klien terputus), handler **tidak** mengirim terminator chunk `0` dan mengembalikan error ke `esp_http_server` agar soket TCP ditutup paksa sehingga klien mengetahui unduhan terpotong.

### D. Celah API Storage Kanonis & Prototipe *Reader Lease* Eksperimental
Audit API `blackbox_storage.h` menemukan dua celah kecil bila koordinasi murni di sisi Storage diinginkan pada fase mendatang:
1. `blackbox_storage` tidak mengekspor *getter* runtime `mount_point` dan `max_open_files` (sehingga `bb_interface_config_t` harus menyamakannya secara eksplisit).
2. `bb_storage_deinit()` tidak memiliki penghitung pembaca aktif internal; pemanggil eksternal (`Core`) wajib menghentikan pembaca HTTP sebelum memanggil `bb_storage_deinit()`.

Untuk menutup celah ini tanpa memodifikasi `components/blackbox_storage/` kanonis pada Phase 10, dibuat prototipe terpisah di `interface_integration_workbench/experimental_storage_lease/` *(workspace lokal eksternal, tidak termasuk dalam arsip ZIP)* berisi 5 fungsi *reader lease* (`bb_storage_exp_get_runtime_info`, `open_completed_event`, `read_event_chunk`, `close_event_reader`, dan `deinit` yang menolak unmount dengan `ESP_ERR_INVALID_STATE` selama `active_readers > 0`). *(Catatan: Pada Phase 11, kelima API reader-lease tersebut telah dipromosikan ke [`components/blackbox_storage/`](../components/blackbox_storage/include/blackbox_storage.h) kanonis dalam repositori ini.)* Di sisi Interface sendiri, `bb_interface_quiesce_storage(timeout_ms)` + pelestarian handle pada `bb_interface_stop()`/`deinit()` sudah melindungi umur berkas saat shutdown.

---

## 4. Kandidat Opsional OLED SSD1306 & Koordinasi Bus I2C / FreeRTOS

- **Status Hardware:** Model OLED fisik, alamat (`0x3C` vs `0x3D`), resolusi (`128x64` vs `128x32`), dan pin I2C tim **belum dikonfirmasi**. Oleh karena itu, kandidat `bb_oled_ssd1306` **dinonaktifkan secara default** (`CONFIG_BB_INTERFACE_OLED_ENABLE=n`, `enabled = false`).
- **Driver Modern `driver/i2c_master.h`:** Bebas dari `driver/i2c.h` warisan (`i2c_driver_install` = `0` matches di ELF). Mendukung `manage_i2c_bus = false` + `existing_bus` untuk berbagi `I2C_NUM_0` bersama `blackbox_imu_i2c` (MPU6050) tanpa mengambil alih atau menghapus bus milik eksternal.
- **Koordinasi Timing 100 Hz:** Audit `i2c_master.c` ESP-IDF `v5.4.4` menunjukkan `bus_lock_mux` adalah *binary semaphore* (bukan mutex dengan *priority inheritance*). Untuk menghindari *starvation* terhadap akuisisi MPU6050 100 Hz (periode `10 ms`):
  1. `bb_oled_ssd1306_render_status()` melewatkan I2C sama sekali bila 4 baris teks tidak berubah.
  2. `bb_oled_ssd1306_flush()` hanya mengirim halaman (*page*) yang kotor dalam chunk `<= 32` byte data (`33` byte total per transaksi I2C ≈ `0.75 ms` pada `400 kHz`).
  3. `ui_task` berjalan pada prioritas rendah (`2`) dengan periode `1000 ms`, dan tidak pernah memegang `s_lock` saat transaksi I2C berlangsung.
  4. **Tanggung Jawab `blackbox_core` (Phase 12):** Core wajib menginisialisasi `I2C_NUM_0` satu kali via `i2c_new_master_bus()`, meneruskan handle yang sama ke `bb_mpu6050_config_t.existing_bus` dan `bb_interface_config_t.oled.existing_bus`, memisahkan bus SPI (`SPI2_HOST` microSD, `SPI3_HOST` ADXL345), serta memanggil `bb_interface_quiesce_storage()` sebelum `bb_storage_deinit()`.

---

## 5. Perubahan API Publik (Workbench Phase 10)

Seluruh 6 simbol API Interface sebelumnya (`init`, `start`, `stop`, `deinit`, `update_status`, `get_status`) dipertahankan 100% kompatibel. Penambahan di `blackbox_interface.h`:
- `bb_interface_config_t` & `BB_INTERFACE_CONFIG_DEFAULT()`
- `esp_err_t bb_interface_init_with_config(const bb_interface_config_t *cfg);`
- `esp_err_t bb_interface_quiesce_storage(uint32_t timeout_ms);`
- `void bb_interface_resume_storage(void);`
- `uint32_t bb_interface_get_active_download_count(void);`

Header baru kandidat OLED opsional: `bb_oled_ssd1306.h` (`bb_oled_ssd1306_init`, `deinit`, `is_ready`, `clear`, `draw_text`, `flush`, `render_status`).

---

## 6. Analisis Ukuran Firmware, IRAM/DIRAM & Partisi (ESP-IDF `v5.4.4`, `esp32s3`)

Build verifikasi gabungan (`interface_integration_workbench/esp_idf_verify`, menautkan **Storage kanonis + Dual-IMU hardened + Interface + OLED**):

| Metrik Terukur (`esp_idf_size` & `idf.py build`) | Nilai Terukur | Catatan Teknis |
|---|---|---|
| **Binary App (`blackbox_interface_verify.bin`)** | **`920,128` B** (`0xe0a40`) | Sisa **`128,448` B (`12%`)** pada partisi default `1 MiB` (`0x100000`). |
| **Flash Code (`.text`) + Data (`.rodata`/`.appdesc`)** | **`657,970` B + `143,972` B** | Kontributor terbesar: Wi-Fi/TCP-IP (`net80211` `134.7 KB`, `lwip` `92.1 KB`, `wpa_supplicant` `63.8 KB`, `pp` `62.2 KB`, `phy` `36.1 KB`), diikuti `fatfs` (`23.8 KB`), `freertos` (`22.2 KB`), `sdmmc` (`15.0 KB`), `esp_http_server` (`10.4 KB`), `blackbox_interface` (`9.6 KB`), `blackbox_storage` (`7.1 KB`). |
| **Static IRAM (`16,383 / 16,384` B, `99.99%`)** | **`15,356` B `.text` + `1,027` B `.vectors`** | **Bukan** batas habis RAM! Di `memory.ld.in` ESP32-S3 (`ICACHE=16K` dari total `32 KiB` blok ICache/IRAM), `iram0_0_seg` (`0x40374000`, `0x57700` B) memiliki `16 KiB` IRAM khusus pertama, lalu overflow `.iram0.text` otomatis masuk ke kolam **DIRAM** bersama (`341,760` B). |
| **Static DIRAM (`119,011 / 341,760` B, `34.82%`)** | **`81,219` B `.text` + `20,432` B `.data` + `17,360` B `.bss`** | Sisa **`222,749` B** untuk heap Wi-Fi/lwIP, stack task (`httpd` `6144` B + `ui_task` `4096` B + `writer` `~6144` B + `main`), dan *rolling buffer* Core (`2048` sampel × `~48` B ≈ `98 KB`). |
| **Rekomendasi Partisi Phase 11** | Flash `>= 4 MB`, partisi app **`>= 1.5–2 MiB`** | Sisa `12%` (`128 KB`) pada partisi `1 MiB` terlalu sempit setelah `blackbox_core` masuk. |

---

## 7. Ringkasan Verifikasi Perangkat Lunak & Batas Hardware

- **Host Suites Phase 10 (`interface_integration_workbench/tests/run_interface_tests.ps1`, `-Wall -Wextra -Werror`):** **16/16 PASS** (`10/10` Interface + Storage-HTTP nyata, `5/5` SSD1306 OLED, `1/1` prototipe *reader lease* — *SIMULATED / MOCKED*).
- **Dual-IMU (`imu_integration_workbench/tests/run_imu_tests.ps1`):** **9/9 PASS** (*SIMULATED / MOCKED*).
- **Storage Kanonis (`embedded-blackbox-storage-starter/tests/run_tests.ps1`):** **8/8 PASS** (MinGW GCC `4.9.2` & MATLAB `lcc64`), cross-compile `esp32s3` `0` warnings.
- **Build Gabungan ESP-IDF `v5.4.4` & Root Storage Build:** Keduanya **EXIT CODE 0**, seluruh simbol publik hadir di `.text` ELF, `i2c_driver_install` = `0 matches`, seluruh file asli kontributor & Storage kanonis 100% identik (SHA-256).
- **Status Hardware & Otorisasi:** Seluruh eksekusi fisik microSD, Wi-Fi RF, HTTP klien, LED, OLED, dan IMU tetap **`UNVERIFIED ON HARDWARE`**. Impor kode kontributor ke repo publik tetap menunggu persetujuan tertulis & lisensi dari **Fakih**, **Abraham/Dzikra**, dan **Trialdy**.
