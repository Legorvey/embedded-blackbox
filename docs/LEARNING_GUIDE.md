# Panduan Belajar Bertahap — Embedded Event Black Box (`docs/LEARNING_GUIDE.md`)

Panduan ini disusun khusus untuk mahasiswa mata kuliah **Sistem Tertanam (*Embedded Systems*)** yang ingin memahami proyek **Embedded Event Black Box** dari nol. Anda tidak perlu memiliki pengalaman ESP32, bahasa C untuk mikrokontroler, atau FreeRTOS sebelumnya.

Setiap level mengikuti alur: **konsep dasar terlebih dahulu → contoh nyata di kode proyek ini → kesalahpahaman umum → latihan singkat**. Untuk daftar istilah ringkas, buka [`GLOSSARY.md`](GLOSSARY.md).

---

## Level 1 — Fondasi Sistem Tertanam

### Tujuan Belajar
Memahami apa itu sistem tertanam, perbedaan mikrokontroler dan komputer biasa, fungsi memori (RAM vs Flash), peran ESP32-S3 dan ESP-IDF, serta fungsi file `.h` dan `.c`.

### Penjelasan Sederhana
- **Sistem Tertanam (*Embedded System*):** Komputer berukuran kecil yang dirancang khusus untuk melakukan satu atau beberapa tugas spesifik di dalam sebuah perangkat (contohnya kotak hitam perekam guncangan, bukan laptop serbaguna).
- **Mikrokontroler vs Komputer Biasa:** Laptop punya CPU sangat cepat, RAM bergiga-giga, dan sistem operasi besar (Windows/Linux). Mikrokontroler seperti **ESP32-S3** menggabungkan CPU, **RAM** (memori kerja sementara yang hilang saat listrik mati), **Flash** (memori permanen tempat program disimpan), dan **periferal** (pin I/O, SPI, I2C, Wi-Fi) dalam satu chip kecil.
- **Firmware:** Program yang ditulis dalam bahasa C, dikompilasi menjadi kode mesin, lalu ditanamkan ke memori Flash mikrokontroler.
- **Mengapa ESP32-S3 & ESP-IDF?** **ESP32-S3** dipilih karena memiliki CPU dual-core, dukungan Wi-Fi bawaan, dan beberapa jalur komunikasi periferal sekaligus (I2C serta dua bus SPI pengguna: `SPI2_HOST` dan `SPI3_HOST`). **ESP-IDF (v5.4.4)** adalah *framework* resmi dari Espressif yang menyediakan driver perangkat keras, sistem build (CMake/Ninja), dan OS *real-time* (FreeRTOS).
- **Peran `.h` dan `.c`:** File **`.h` (*header*)** adalah "daftar menu/kontrak" berisi deklarasi fungsi dan struktur data agar modul lain tahu cara memanggilnya. File **`.c` (*source*)** adalah "dapurnya" tempat logika fungsi benar-benar ditulis.

### Contoh di Proyek Ini
- [`../CMakeLists.txt`](../CMakeLists.txt) mendefinisikan proyek ESP-IDF bernama `embedded_blackbox`.
- [`../components/blackbox_storage/include/blackbox_storage.h`](../components/blackbox_storage/include/blackbox_storage.h) adalah kontrak publik Storage (berisi `bb_storage_config_t`, `bb_storage_init()`, dll.).
- [`../components/blackbox_storage/blackbox_storage.c`](../components/blackbox_storage/blackbox_storage.c) adalah implementasinya.
- [`../main/main.c`](../main/main.c) adalah titik masuk (*entry point*) firmware *starter* (`app_main()`).

### File Relevan untuk Dibaca
- [`../README.md`](../README.md) (bagian Ringkasan Proyek)
- [`../CMakeLists.txt`](../CMakeLists.txt) dan [`../main/main.c`](../main/main.c) (baris 1–105)

### Kesalahpahaman Umum
- *"VS Code itu framework pemrograman."* → **Salah.** VS Code hanyalah editor teks; *framework*-nya adalah **ESP-IDF**.
- *"Semua program yang dikompilasi di laptop langsung berjalan di ESP32-S3."* → **Salah.** Program C biasa dikompilasi untuk CPU laptop (x86/x64), sedangkan firmware harus di-*cross-compile* oleh toolchain `xtensa-esp32s3-elf-gcc` untuk chip `esp32s3`.

### Pertanyaan Latihan Singkat
1. Mengapa data sampel sensor di RAM harus segera dipindahkan ke microSD agar tidak hilang saat listrik padam?
2. Jika tim `Core` ingin memanggil `bb_storage_write_event()`, file `.h` mana yang harus di-`#include`?

### Bacaan Berikutnya
Lanjut ke **Level 2** di bawah, atau baca [`06-BELAJAR-STORAGE.md`](06-BELAJAR-STORAGE.md) bagian 4–5.

---

## Level 2 — Komunikasi Perangkat Keras (GPIO, SPI, I2C)

### Tujuan Belajar
Memahami cara mikrokontroler berbicara dengan sensor dan kartu microSD melalui pin fisik (**GPIO**) serta protokol **SPI** dan **I2C**.

### Penjelasan Sederhana
- **GPIO (*General-Purpose Input/Output*):** Kaki/pin pada chip ESP32-S3 yang dapat diatur perangkat lunak sebagai sinyal digital keluar/masuk atau dipetakan ke periferal seperti SPI/I2C.
- **I2C (*Inter-Integrated Circuit*):** Komunikasi serial 2 kabel: **`SDA`** (data) dan **`SCL`** (detak *clock*). Setiap perangkat punya alamat unik (seperti nomor rumah). Cocok untuk sensor berkecepatan sedang seperti **MPU6050** dan layar **OLED**. Membutuhkan **resistor *pull-up*** ke `3.3V` agar jalur `SDA`/`SCL` kembali ke logika *HIGH* saat tidak ada yang menariknya ke *LOW*.
- **SPI (*Serial Peripheral Interface*):** Komunikasi serial 4 kabel yang jauh lebih cepat:
  - **`SCLK`**: sinyal detak dari master (ESP32-S3).
  - **`MOSI`**: data dari Master ke Slave (*Master Out Slave In*).
  - **`MISO`**: data dari Slave ke Master (*Master In Slave Out*).
  - **`CS` (*Chip Select*)**: saklar pemilih perangkat (aktif *LOW*). Jika ada 2 perangkat di satu bus SPI, masing-masing wajib punya pin `CS` sendiri agar tidak berbicara bersamaan!
- **Kepemilikan Bus (*Bus Ownership*):** Siapa yang menginisialisasi pengendali SPI/I2C. Jika microSD (`SPI2_HOST`) dan sensor ADXL345 (`SPI3_HOST`) memakai bus berbeda, keduanya tidak saling mengganggu. Jika berbagi satu bus, hanya satu pihak yang boleh memanggil `spi_bus_initialize()`.
- **Protokol Hardware vs Driver Software:** SPI/I2C adalah aturan sinyal listrik dan bit di kabel, sedangkan **driver** (seperti `sdspi_host` atau `driver/i2c_master.h`) adalah kode C di ESP-IDF yang mengatur register hardware ESP32-S3 untuk mengirim sinyal tersebut.

### Contoh di Proyek Ini
- Di [`../components/blackbox_storage/include/blackbox_storage.h`](../components/blackbox_storage/include/blackbox_storage.h) (baris 148–182), `bb_storage_config_t` memiliki `host_id` (`SPI2_HOST` atau `SPI3_HOST`), pin `gpio_mosi`, `gpio_miso`, `gpio_sclk`, `gpio_cs`, serta flag `manage_spi_bus`.
- Semua pin default disetel ke `GPIO_NUM_NC` (`-1`) di `main/main.c` karena pinout board fisik belum dikonfirmasi tim.
- Di [`12-HARDWARE-AND-CONFIGURATION.md`](12-HARDWARE-AND-CONFIGURATION.md), diusulkan `SPI2_HOST` untuk microSD, `SPI3_HOST` untuk ADXL345, dan `I2C_NUM_0` bersama untuk MPU6050 + OLED opsional.

### File Relevan untuk Dibaca
- [`../components/blackbox_storage/include/blackbox_storage.h`](../components/blackbox_storage/include/blackbox_storage.h) (baris 126–182)
- [`06-BELAJAR-STORAGE.md`](06-BELAJAR-STORAGE.md) (bagian 1–2)
- [`07-HARDWARE-BRINGUP-CHECKLIST.md`](07-HARDWARE-BRINGUP-CHECKLIST.md)

### Kesalahpahaman Umum
- *"Pin GPIO boleh diisi angka acak dari tutorial internet."* → **Berbahaya!** Pada ESP32-S3, pin `22..25` tidak tersedia di banyak varian/dipakai internal, pin `26..32` sering terhubung ke Flash/PSRAM internal, dan pin `>= 49` tidak ada. `is_valid_esp32s3_gpio()` di `blackbox_storage.c` secara aktif menolak pin terlarang tersebut.
- *"Jika `manage_spi_bus = false`, microSD tidak butuh pin `gpio_cs`."* → **Salah.** Setiap perangkat SPI selalu membutuhkan pin `CS` tersendiri, plus *pull-up* `3.3V` pada `SD_CS` saat berbagi bus.

### Pertanyaan Latihan Singkat
1. Mengapa `SPI1_HOST` ditolak oleh `validate_config()` di `blackbox_storage.c`?
2. Apa konsekuensinya jika dua perangkat pada satu bus SPI sama-sama memiliki pin `CS` bernilai *LOW*?

### Bacaan Berikutnya
Lanjut ke **Level 3** di bawah.

---

## Level 3 — Penyimpanan Data (`blackbox_storage`)

### Tujuan Belajar
Memahami bagaimana data sensor diubah menjadi berkas `.CSV` di kartu **microSD** menggunakan **SDSPI**, **FATFS**, **VFS**, **CRC-32**, serta teknik penulisan aman **`.TMP` → `.CSV`**.

### Penjelasan Sederhana
- **microSD & FAT32:** Kartu microSD hanyalah deretan blok sektor berukuran 512 byte. Agar file bisa dibaca oleh Windows/Mac/Linux, kartu diformat dengan sistem berkas **FAT16/FAT32**.
- **FATFS & VFS (*Virtual Filesystem*):** **FatFs** adalah library yang menerjemahkan folder/file menjadi sektor FAT32. **ESP-IDF VFS** menempelkan (*mount*) sistem berkas tersebut ke alamat path seperti `/sdcard` sehingga kode C bisa memakai fungsi standar `fopen()`, `fprintf()`, `fflush()`, `fsync()`, `fclose()`, dan `rename()`.
- **File Handle (`FILE *`) & `fsync()`:** Saat memanggil `fopen()`, sistem mengalokasikan pegangan berkas (*file handle*). Data yang ditulis lewat `fprintf()` sering kali masih mengantre di *buffer* RAM; `fflush()` mendorongnya ke layer OS, dan `fsync()` memaksa penulisan fisik ke kartu SD sebelum file ditutup.
- **CSV `v1` & *Fixed-Point* (`mg`, `mdps`):** Format teks *Comma-Separated Values* agar mudah dibuka di Excel/Python. Data disimpan sebagai bilangan bulat (*integer*) dalam satuan **milli-g (`mg`)** dan **milli-deg/s (`mdps`)** supaya tidak terkena masalah pembulatan atau `NaN`/`Inf` pada *floating-point*.
- **CRC-32:** Rumus matematika **IEEE 802.3 CRC-32** menghasilkan angka heksadesimal 8 digit dari seluruh sampel. Saat file dibaca kembali, angka CRC-32 dihitung ulang; jika berbeda, berarti file rusak atau terpotong!
- **Mengapa Menulis ke `.TMP` Dulu Lalu `rename()` ke `.CSV`?** Bayangkan ada server web (`blackbox_interface`) yang ingin mengunduh file saat Storage masih menulis. Jika ditulis langsung ke `.CSV`, web bisa mengunduh file setengah jadi. Dengan menulis ke `E0000001.TMP` hingga selesai (`fflush` + `fsync` + `fclose`) lalu me-`rename` menjadi `E0000001.CSV`, pembaca hanya pernah melihat file yang sudah 100% tuntas.

### Contoh di Proyek Ini
- Contoh hasil CSV terverifikasi ada di [`../evidence/example-event-simulated.csv`](../evidence/example-event-simulated.csv) (441 byte, 4 sampel sintetis, CRC `0x10BF5ABE`).
- Fungsi inti di [`../components/blackbox_storage/blackbox_storage.c`](../components/blackbox_storage/blackbox_storage.c): `bb_storage_init()`, `bb_storage_write_event()`, `bb_storage_compute_samples_crc32()`, `bb_storage_verify_event_file()`, dan `bb_storage_deinit()`.
- Kebijakan keselamatan: `format_if_mount_failed` wajib `false` agar kabel longgar tidak pernah memformat kartu microSD.

### File Relevan untuk Dibaca
- [`../evidence/example-event-simulated.csv`](../evidence/example-event-simulated.csv)
- [`06-BELAJAR-STORAGE.md`](06-BELAJAR-STORAGE.md) (bagian 3, 6, 7, 8)
- [`CODE_WALKTHROUGH.md`](CODE_WALKTHROUGH.md) (Tahap 6–12)

### Kesalahpahaman Umum
- *"Teknik `.TMP -> .CSV` membuat FAT32 kebal mati listrik 100%."* → **Tidak sepenuhnya.** `.TMP -> .CSV` mencegah pembaca runtime melihat file parsial, tetapi FAT32 sendiri tidak *power-loss atomic* jika listrik padam persis saat tabel alokasi cluster FAT diperbarui.
- *"CRC-32 adalah enkripsi keamanan."* → **Salah.** CRC-32 mendeteksi kerusakan bit/file terpotong secara tidak sengaja, bukan melindungi dari manipulasi kriptografis.

### Pertanyaan Latihan Singkat
1. Apa yang dilakukan `bb_storage_write_event()` terhadap file `.TMP` jika di tengah penulisan terjadi error `ENOSPC` (kartu penuh)?
2. Mengapa `bb_storage_list_completed_events()` memeriksa pola tepat `E<7-hex-kapital>.CSV`?

### Bacaan Berikutnya
Lanjut ke **Level 4** di bawah.

---

## Level 4 — Sistem Real-Time (FreeRTOS)

### Tujuan Belajar
Memahami cara kerja **FreeRTOS**, *task*, *scheduler*, *mutex*, *race condition*, *ring buffer*, serta mengapa penulisan SD harus dipisahkan dari pembacaan sensor 100 Hz.

### Penjelasan Sederhana
- **FreeRTOS & Scheduler:** Di dalam mikrokontroler hanya ada 1–2 inti CPU, tetapi sistem harus membaca sensor, menulis SD, dan melayani Wi-Fi seolah-olah bersamaan. **FreeRTOS** membagi pekerjaan menjadi ***task*** (tugas kecil) dan **scheduler** bergantian menjalankannya berdasarkan **prioritas**.
- ***Race Condition* & Mutex:** Jika dua *task* mengakses resource yang sama (misalnya kartu SD atau struktur status internal) secara bersamaan tanpa koordinasi, data bisa korup. **Mutex** (*Mutual Exclusion*) bertindak seperti "kunci kamar mandi": hanya 1 *task* yang boleh masuk ke bagian kode kritis pada satu waktu.
- ***Blocking* vs *Non-Blocking*:** Penulisan microSD lewat SPI bisa memakan waktu puluhan hingga ratusan milidetik (*blocking*). Jika sensor harus dibaca setiap 10 ms (`100 Hz`), kita **tidak boleh** menulis SD di dalam *task* sensor atau *Interrupt Service Routine* (ISR)!
- **Arsitektur *Producer-Consumer* & *Ring Buffer* (Rencana `blackbox_core`):** *Task* sensor (*producer*) terus mengisi ***ring buffer*** (penyangga melingkar di RAM yang selalu menimpa data terlama dengan data terbaru). Saat guncangan terdeteksi, snapshot *pre-event + post-event* dikirim lewat **FreeRTOS Queue** ke *task* penulis Storage (*consumer*) berprioritas lebih rendah.

> **Penting — Batas Implementasi Saat Ini:**  
> - **Sudah diimplementasikan di repositori ini (`blackbox_storage`):** Mutex statis (`xSemaphoreCreateMutexStatic`) untuk melindungi I/O SD dan status *lock-free* atomik (`bb_storage_get_status()`) agar UI tidak macet saat penulisan SD berlangsung.  
> - **Masih direncanakan (`blackbox_core`, kode belum diterima):** *Task* akuisisi sensor, *ring buffer* 100 Hz, *event detector*, dan FreeRTOS Queue.

### Contoh di Proyek Ini
- Di `blackbox_storage.c` (baris 142–177), `bb_ensure_mutex()` membuat mutex statis tanpa alokasi *heap* dinamis, dan `bb_lock()`/`bb_unlock()` menjaga seluruh operasi tulis/verifikasi/listing.
- Di `blackbox_storage.c` (baris 1100–1121), `bb_storage_get_status()` membaca `status_atomic` dengan `__atomic_load_n` sehingga tetap *non-blocking*.

### File Relevan untuk Dibaca
- [`../components/blackbox_storage/blackbox_storage.c`](../components/blackbox_storage/blackbox_storage.c) (baris 140–248)
- [`02-KONTRAK-INTEGRASI.md`](02-KONTRAK-INTEGRASI.md)
- [`06-BELAJAR-STORAGE.md`](06-BELAJAR-STORAGE.md) (bagian 9)

### Kesalahpahaman Umum
- *"Semakin tinggi prioritas task penulis SD, semakin bagus."* → **Salah.** Jika task penulis SD berprioritas lebih tinggi dari task sensor dan memblokir CPU/bus, pembacaan sensor 100 Hz akan kehilangan sampel (*missed deadline*).

### Pertanyaan Latihan Singkat
1. Mengapa `bb_storage_get_status()` tidak memakai `bb_lock()`?
2. Apa keuntungan menggunakan `xSemaphoreCreateMutexStatic()` dibandingkan alokasi mutex dinamis di RAM?

### Bacaan Berikutnya
Lanjut ke **Level 5** di bawah.

---

## Level 5 — Konektivitas & Integrasi Sistem

### Tujuan Belajar
Memahami bagaimana data yang sudah tersimpan di microSD dapat dipantau dan diunduh pengguna lewat **Wi-Fi SoftAP** dan **HTTP**, serta bagaimana **reader lease** mencegah konflik antara pengunduhan web dan `deinit()`.

> **Peringatan Ruang Lingkup:** Kode `blackbox_interface` (Wi-Fi SoftAP, HTTP server, dan kandidat OLED SSD1306) dan driver IMU (`blackbox_imu_spi`, `blackbox_imu_i2c`) dikembangkan di ***workbench* eksternal** dan **tidak ada di dalam arsip ZIP ini**. Namun, API pendukungnya di `blackbox_storage` sudah ada di repositori ini (Phase 11).

### Penjelasan Sederhana
- **Wi-Fi SoftAP (*Software Access Point*):** ESP32-S3 membuat jaringan Wi-Fi sendiri (seperti router mini) sehingga ponsel atau laptop bisa terhubung langsung tanpa internet.
- **HTTP Request/Response & Dashboard:** Browser mengirim permintaan `GET /` (untuk melihat halaman status dan daftar berkas `E*.CSV`) atau `GET /download?file=E0000001.CSV` (untuk mengunduh rekaman).
- **Bounded Chunked Streaming:** Berkas `.CSV` 2048 sampel berukuran sekitar ~120 KB—terlalu besar jika dimuat sekaligus ke buffer RAM sementara. Karena itu, file dibaca sedikit demi sedikit (misal per *chunk* `1024` byte) langsung ke jaringan.
- **Reader Lease (Phase 11):** Saat HTTP sedang mengunduh berkas secara ber-chunk, `blackbox_storage` tidak boleh menahan *mutex* terus-menerus (nanti penulisan event baru macet), tetapi `bb_storage_deinit()` juga tidak boleh meng-unmount kartu SD di tengah jalan! Solusinya adalah mekanisme **reader lease**:
  1. `bb_storage_open_completed_event()` memesan 1 slot pembaca (selalu menyisakan minimal 1 slot untuk writer).
  2. `bb_storage_read_event_chunk()` membaca via `fread()` **tanpa** memegang mutex Storage.
  3. `bb_storage_close_event_reader()` melepas slot pembaca.
  4. Selama `active_readers > 0`, `bb_storage_deinit()` menolak unmount (`ESP_ERR_INVALID_STATE`).
- **Berbagi I2C dengan OLED:** Di *workbench* eksternal, layar OLED SSD1306 (opsional, nonaktif default) berbagi bus `I2C_NUM_0` dengan sensor MPU6050 menggunakan transaksi pendek agar tidak mengganggu sampling 100 Hz.

### Contoh di Proyek Ini
- API *reader lease* di [`../components/blackbox_storage/include/blackbox_storage.h`](../components/blackbox_storage/include/blackbox_storage.h) (baris 484–522) dan implementasinya di `blackbox_storage.c` (baris 1885–2051).
- Detail integrasi Storage–Interface dijelaskan di [`11-STORAGE-INTERFACE-INTEGRATION.md`](11-STORAGE-INTERFACE-INTEGRATION.md).

### File Relevan untuk Dibaca
- [`../components/blackbox_storage/blackbox_storage.c`](../components/blackbox_storage/blackbox_storage.c) (baris 1885–2051)
- [`11-STORAGE-INTERFACE-INTEGRATION.md`](11-STORAGE-INTERFACE-INTEGRATION.md)
- [`12-HARDWARE-AND-CONFIGURATION.md`](12-HARDWARE-AND-CONFIGURATION.md)

### Kesalahpahaman Umum
- *"Kode web server HTTP ada di dalam `components/blackbox_storage/`."* → **Salah.** Di dalam ZIP ini hanya ada sisi Storage (termasuk API *reader lease*); kode `blackbox_interface` berada di *workbench* eksternal menunggu izin publikasi kontributor.

### Pertanyaan Latihan Singkat
1. Mengapa `bb_storage_open_completed_event()` membatasi jumlah pembaca maksimal `max_open_files - 1`?
2. Apa yang terjadi jika `bb_storage_deinit()` dipanggil saat sebuah file `.CSV` masih sedang dibaca oleh HTTP reader?

### Bacaan Berikutnya
Lanjut ke **Level 6** di bawah.

---

## Level 6 — Verifikasi Rekayasa (*Testing, Build & Hardware*)

### Tujuan Belajar
Membedakan antara *unit test* di PC, *mocking*, *fault injection*, kompilasi & *linking* firmware, dan pengujian perangkat keras fisik.

### Penjelasan Sederhana
- **Unit Test & Mocking (`BB_STORAGE_HOST_TEST`):** Menguji logika C (`blackbox_storage.c`) langsung di PC Windows (MinGW GCC & MATLAB `lcc64`) tanpa board ESP32-S3. Fungsi driver ESP-IDF (seperti `esp_vfs_fat_sdspi_mount`) diganti dengan tiruan (**mock/stub**) yang menulis ke folder lokal `./build_test_sdcard`.
- **Fault Injection:** Pengujian sengaja menyuntikkan kegagalan buatan (`bb_storage_test_faults_t`) seperti kartu penuh (`ENOSPC`), error SPI (`EIO`), atau kegagalan `fsync()`/`rename()` untuk membuktikan kode cleanup `.TMP` benar-benar bekerja.
- **Compilation vs Linking vs Firmware Binary:**
  - *Cross-compilation* menghasilkan berkas objek `.o` per file.
  - *Linking* (`idf.py build`) menggabungkan seluruh `.o` dan library ESP-IDF menjadi file executable `.elf` dan citra biner `.bin` siap flash.
- **Mengapa Build Sukses BUKAN Bukti Hardware Berfungsi:** Compiler hanya mengecek sintaks, tipe data, dan simbol fungsi yang tersambung. Compiler **tidak bisa** memeriksa apakah kabel `MOSI`/`MISO` Anda tertukar, apakah kartu microSD Anda rusak, apakah tegangan `3.3V` turun saat menulis, atau apakah pin GPIO yang dipilih bentrok dengan komponen lain di PCB!

### Contoh di Proyek Ini
- Runner uji otomatis: [`../tests/run_tests.ps1`](../tests/run_tests.ps1).
- Suite uji host (kini 9 suite termasuk `test_reader_lease_and_deinit_safety` dari Phase 11): [`../tests/test_blackbox_storage_host.c`](../tests/test_blackbox_storage_host.c).
- Log bukti tanggal 14 November 2026: [`../evidence/build-and-test-log.txt`](../evidence/build-and-test-log.txt) (8/8 suite host PASS & `idf.py build` `0 warnings`, menghasilkan `embedded_blackbox.bin` `205,056` B).
- Daftar periksa sebelum menyalakan hardware fisik: [`07-HARDWARE-BRINGUP-CHECKLIST.md`](07-HARDWARE-BRINGUP-CHECKLIST.md).

### File Relevan untuk Dibaca
- [`../tests/test_blackbox_storage_host.c`](../tests/test_blackbox_storage_host.c)
- [`../evidence/build-and-test-log.txt`](../evidence/build-and-test-log.txt)
- [`03-PENGUJIAN-DAN-BUKTI.md`](03-PENGUJIAN-DAN-BUKTI.md)
- [`07-HARDWARE-BRINGUP-CHECKLIST.md`](07-HARDWARE-BRINGUP-CHECKLIST.md)

### Kesalahpahaman Umum
- *"Karena `idf.py build` sukses dengan 0 warning, alat sudah siap didemokan."* → **Salah.** Starter `main/main.c` sengaja keluar dini karena pin masih `GPIO_NUM_NC`. Seluruh pengujian microSD fisik masih berstatus `UNVERIFIED ON HARDWARE`.

### Pertanyaan Latihan Singkat
1. Apa perbedaan antara apa yang dibuktikan oleh `tests/run_tests.ps1` Step 1 vs Step 2 vs `idf.py build`?
2. Mengapa log `evidence/build-and-test-log.txt` (14 Nov 2026) baru mencatat 8 suite, sedangkan `test_blackbox_storage_host.c` saat ini memiliki 9 fungsi `test_*`?

### Bacaan Berikutnya
Buka [`CODE_WALKTHROUGH.md`](CODE_WALKTHROUGH.md) untuk menelusuri baris demi baris eksekusi program.
