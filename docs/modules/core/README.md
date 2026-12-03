# Modul `blackbox_core` & LwRB — Arsitektur Akuisisi Event Gerak

`blackbox_core` (oleh **Trialdy**, `trialdy/main` `3b73454`) adalah mesin inti akuisisi *Motion Event Black Box* pada ESP32-S3. Modul ini mengelola *ring buffer* pra-event, deteksi pemicu (*trigger detection*), *state machine* event, dan *handoff* asinkron ke *storage writer*.

---

## 1. Fundamental LwRB & *Whole-Record Overwrite*

- **LwRB (Lightweight Ring Buffer, lisensi MIT):** Menyimpan rekaman sensor berukuran tetap (`bb_storage_record_t`) secara *lock-free* pada skenario *single-producer / single-consumer* atau dengan proteksi *mutex*/*spinlock* di `blackbox_core`.
- **Ekstensi `lwrb_overwrite_records` (`vendor/lwrb/lwrb_ex.c`):** Saat *ring buffer* penuh dengan data pra-event, rekaman terlama ditimpa secara utuh (*whole-record overwrite*) sehingga tidak pernah terjadi pemotongan rekaman (*partial record corruption*).

## 2. *Combined Sensor Sampling* & Kapasitas Event

- Dua sumber IMU — **ADXL345 (SPI)** dan **MPU6050 (I2C)** — masing-masing menyuplai ~100 rekaman/detik (total ~200 rekaman/detik pada aliran gabungan).
- Konfigurasi bawaan Trialdy: `pre_count = 400` + `1` rekaman pemicu + `post_count = 400` (total **801 rekaman** per event, atau durasi nominal **~2,0 detik pra-event + ~2,0 detik pasca-event** pada 200 rec/s).

## 3. Deteksi Pemicu: *Threshold*, *Hysteresis*, & *Trigger Streak*

- **Threshold Detection:** Sampel baru dibandingkan terhadap ambang akselerasi/gerak yang dikonfigurasi.
- **Hysteresis:** Mencegah *chattering* (pemicuan berulang) saat sinyal berosilasi di sekitar ambang batas.
- **Trigger Streak:** Membutuhkan sejumlah sampel berurutan yang melampaui ambang batas pada aliran gabungan sebelum *state machine* berpindah ke fase perekaman event, sehingga *noise* sesaat tidak memicu perekaman palsu.

## 4. *Event State Machine* & *Frozen Event Ownership*

1. **`IDLE / PRE_EVENT`:** Sampel terus masuk ke LwRB pra-event (menimpa rekaman terlama).
2. **`POST_EVENT`:** Setelah *trigger streak* terpenuhi, `blackbox_core` membekukan (*freeze*) isi pra-event dan mulai mengumpulkan hingga `post_count` (400) rekaman pasca-event (dengan *timeout* jika salah satu sensor gagal menyuplai data).
3. **`FROZEN / WRITER_HANDOFF`:** Buffer event yang telah lengkap diserahkan kepemilikannya (*frozen event ownership*) melalui **Writer Queue** ke *task* penulis SD card, sementara *ring buffer* pra-event dapat kembali aktif tanpa saling menimpa.
4. **Completion Tokens:** *Writer* mengembalikan *completion token* setelah `blackbox_storage_write_event()` selesai menulis atomik (`.TMP` -> `.CSV` dengan CRC32), menandakan slot buffer siap dipakai ulang.

## 5. Penjadwalan FreeRTOS & *Failure Recovery*

- Orkestrasi di `main/main.c` memisahkan *task* akuisisi sensor, *task* penulis penyimpanan, dan *task* antarmuka (`blackbox_interface` Wi-Fi/HTTP/OLED/LED) agar latensi penulisan SD tidak memblokir pembacaan IMU.
- Jika sensor gagal saat fase `POST_EVENT`, mekanisme *post-event timeout* memastikan event tetap dibekukan dan ditulis ke penyimpanan dengan data yang tersedia (*graceful degradation*).
