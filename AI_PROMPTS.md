# AI_PROMPTS.md — Kumpulan Prompt Siap Pakai untuk Belajar & Pengembangan

Gunakan prompt di bawah ini saat bekerja dengan asisten AI (ChatGPT, Claude, Gemini, atau agent IDE) pada proyek **Embedded Event Black Box** (baik di workspace lokal maupun dari arsip ZIP GitHub). Untuk prompt tambahan, lihat [`docs/ai-handoff/LEARNING_PROMPTS.md`](./docs/ai-handoff/LEARNING_PROMPTS.md) dan [`docs/ai-handoff/DEVELOPMENT_PROMPTS.md`](./docs/ai-handoff/DEVELOPMENT_PROMPTS.md).

---

## 1. Memahami Seluruh Proyek dari Nol

> "Baca `AI_CONTEXT.md`, `TEAM_MODULES.md`, dan `docs/project/overview.md`. Jelaskan proyek Embedded Event Black Box ini kepada saya seperti ke mahasiswa semester awal Sistem Tertanam: masalah apa yang diselesaikan, peran masing-masing dari 5 modul, mana yang sudah ada di repositori (`components/blackbox_storage/`), mana yang masih di workbench lokal, dan mana yang masih `PLANNED`."

## 2. Belajar Topik Teknis Spesifik dengan Konteks Proyek

> "Saya ingin belajar topik **[pilih: SPI / I2C / FATFS & VFS / FreeRTOS Mutex / CRC-32 / Wi-Fi SoftAP]**. Baca `docs/learning/<nama-file>.md` dan file kode terkait di repositori ini. Jelaskan konsep dasarnya dengan analogi sederhana, lalu tunjukkan bagaimana konsep itu diterapkan langsung di fungsi nyata proyek Black Box."

## 3. Bedah Kode Komponen `blackbox_storage`

> "Baca `docs/modules/storage/code-walkthrough.md`, `components/blackbox_storage/include/blackbox_storage.h`, dan `components/blackbox_storage/blackbox_storage.c`. Jelaskan alur penulisan atomik `.TMP` → `fsync` → `.CSV` dan mekanisme *reader-lease* langkah demi langkah."

## 4. Menelusuri Alur Data End-to-End

> "Berdasarkan `docs/architecture/system-architecture.md` dan `docs/architecture/data-contracts.md`, telusuri perjalanan 1 sampel gerak dari sensor ADXL345 (`blackbox_imu_spi`) dan MPU6050 (`blackbox_imu_i2c`), melewati rencana `blackbox_core`, hingga tersimpan menjadi baris CSV ber-CRC-32 di `blackbox_storage` dan diunduh lewat `blackbox_interface`."

## 5. Memeriksa Kesiapan Integrasi Modul

> "Baca `docs/modules/core/README.md`, `docs/modules/storage/api-reference.md`, dan `docs/architecture/bus-topology-and-resources.md`. Buat daftar cek kontrak teknis yang wajib dipenuhi oleh `blackbox_core` agar bisa memanggil driver IMU, `bb_storage_write_event()`, dan `bb_interface_update_status()` tanpa konflik bus SPI/I2C atau kebocoran memori."

## 6. Audit Bukti Verifikasi (Anti-Overclaiming)

> "Baca `docs/verification/verification-status.md` dan `docs/ai-handoff/VERIFICATION_RULES.md`. Ringkas apa saja yang sudah benar-benar terbukti lewat *host test* dan build ESP-IDF v5.4.4, serta hal-hal apa yang masih `UNVERIFIED ON HARDWARE` atau belum bisa diklaim saat presentasi ke dosen."

## 7. Simulasi Sidang / Tanya-Jawab Dosen

> "Bertindaklah sebagai dosen penguji mata kuliah Sistem Tertanam UNPAD berdasarkan `docs/academic/oral-exam-and-qa-prep.md`. Ajukan 5 pertanyaan lisan bertahap tentang arsitektur Black Box, pemilihan SPI vs I2C, alasan `.TMP -> fsync -> .CSV`, dan sinkronisasi FreeRTOS. Tunggu jawaban saya satu per satu lalu beri koreksi teknis."
