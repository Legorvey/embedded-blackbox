# AI_PROMPTS.md — Kumpulan Prompt Siap Pakai untuk Belajar & Pengembangan

Gunakan prompt di bawah ini saat bekerja dengan asisten AI pada proyek **DC Power Glitch Blackbox** (baik di workspace lokal maupun dari arsip ZIP GitHub). Untuk prompt tambahan, lihat [`docs/ai-handoff/LEARNING_PROMPTS.md`](./docs/ai-handoff/LEARNING_PROMPTS.md) dan [`docs/ai-handoff/DEVELOPMENT_PROMPTS.md`](./docs/ai-handoff/DEVELOPMENT_PROMPTS.md).

---

## 1. Memahami Seluruh Proyek dari Nol

> "Baca `AI_CONTEXT.md`, `TEAM_MODULES.md`, dan `docs/project/overview.md`. Jelaskan proyek DC Power Glitch Blackbox ini kepada saya seperti ke mahasiswa semester awal Sistem Tertanam: masalah kelistrikan apa yang diselesaikan, peran 5 modulnya, mana yang sudah ada di `components/blackbox_storage/`, mana yang masih `PLANNED`, dan mana aset historis Motion."

## 2. Belajar Topik Teknis Spesifik dengan Konteks Proyek

> "Saya ingin belajar topik **[pilih: Voltage Sag & Brownout / Pembagi 10:49 & Filter RC / MCP3008 SPI ADC / INA219 Shunt / FreeRTOS / FATFS & Reader Lease]**. Baca file terkait di `docs/learning/` dan jelaskan konsep dasarnya dari prinsip pertama, lalu tunjukkan penerapannya di proyek Black Box."

## 3. Audit Keselamatan Listrik & Timing 500 Hz

> "Baca `docs/architecture/requirements-and-audit.md`. Jelaskan mengapa `vTaskDelayUntil()` pada `CONFIG_FREERTOS_HZ=1000` tidak otomatis menjamin jitter `< ±200 us` dan mengapa resistor seri `1–2.2 ohm 5 W` bermasalah jika diuji pada arus `3.0 A`."

## 4. Bedah Kode Komponen `blackbox_storage`

> "Baca `docs/modules/storage/code-walkthrough.md`, `components/blackbox_storage/include/blackbox_storage.h`, dan `components/blackbox_storage/blackbox_storage.c`. Jelaskan alur penulisan atomik `.TMP` → `fsync` → `.CSV` dan mekanisme *reader-lease* langkah demi langkah."

## 5. Memeriksa Kesiapan Integrasi Modul

> "Baca `docs/modules/core/README.md`, `docs/architecture/data-contracts.md`, dan `docs/architecture/bus-topology-and-resources.md`. Buat daftar cek kontrak teknis yang wajib dipenuhi `blackbox_core` sebelum Phase 12B/12C dimulai."

## 6. Simulasi Sidang / Tanya-Jawab Dosen

> "Bertindaklah sebagai dosen penguji mata kuliah Sistem Tertanam UNPAD berdasarkan `docs/academic/oral-exam-and-qa-prep.md`. Ajukan 5 pertanyaan lisan bertahap tentang pemantauan rel 12V, pemisahan `SPI2`/`SPI3`, `.TMP -> fsync -> .CSV`, dan keselamatan rangkaian uji. Tunggu jawaban saya satu per satu."
