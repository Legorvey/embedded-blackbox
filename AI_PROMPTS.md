# AI_PROMPTS.md — Pustaka Prompt Siap Pakai untuk Belajar & Handoff AI

Dokumen ini berisi panduan mengunduh arsip proyek dan kumpulan *prompt* berbahasa Indonesia yang dapat langsung Anda salin-tempel ke asisten AI mana pun (ChatGPT, Claude, Gemini, Copilot, atau model lokal) **tanpa** memerlukan riwayat percakapan sebelumnya atau fitur memori khusus.

---

## Cara Mengunggah Proyek ke Asisten AI (Dari ZIP)

1. **Unduh branch ZIP yang tepat di GitHub:**
   - Untuk dokumentasi edukatif terbaru dan konteks AI terlengkap, pilih branch **`feat/system-integration`** lalu klik **Code → Download ZIP**.
   - *(Catatan: Jika Anda mengunduh ZIP dari branch **`main`**, isinya hanya revisi baseline tim yang lebih lama sebelum pembaruan Phase 7–11D.)*
2. **Unggah file ZIP** ke asisten AI yang mendukung pembacaan arsip `.zip`.
3. **Jika asisten AI Anda tidak mendukung pembacaan `.zip` secara langsung:**
   - Ekstrak file ZIP di komputer Anda.
   - Unggah minimal 5 file kunci ini secara bersamaan:
     1. `AI_CONTEXT.md`
     2. `README.md`
     3. `components/blackbox_storage/include/blackbox_storage.h`
     4. `components/blackbox_storage/blackbox_storage.c`
     5. `main/main.c`
   - Tambahkan `docs/LEARNING_GUIDE.md` atau `docs/CODE_WALKTHROUGH.md` jika ingin belajar bertahap.
4. **Tempel salah satu prompt di bawah ini** untuk mulai belajar.

> **Penting:** Berkas `.zip` dari GitHub hanya memuat komponen `blackbox_storage` dan *starter* `main/main.c`. Driver sensor (`blackbox_imu_spi`, `blackbox_imu_i2c`), `blackbox_interface`, dan `blackbox_core` tidak ada di dalam ZIP (detail batasnya dijelaskan di [`AI_CONTEXT.md`](AI_CONTEXT.md)).

---

## Prompt Super Singkat (Default)

Gunakan ini jika Anda hanya ingin penjelasan cepat dan akurat:

```text
Ini source code project Sistem Tertanam kelompok saya. Tolong baca AI_CONTEXT.md, README.md, dan source code di repositori ini, lalu jelaskan proyek ini dari dasar dengan Bahasa Indonesia yang mudah dipahami. Bedakan dengan jelas mana yang sudah ada di ZIP ini, mana yang masih di luar repo atau rencana, dan apa yang belum diuji di hardware fisik.
```

---

## Prompt 1 — Onboarding Proyek Universal (*Dari Nol*)

```text
Saya baru membuka arsip proyek Sistem Tertanam ini dan tidak memiliki riwayat chat sebelumnya. Tolong periksa AI_CONTEXT.md, README.md, peta dokumentasi di docs/, serta kode sumber aktual di components/blackbox_storage/ dan main/main.c.

Setelah membaca file-file tersebut, jelaskan proyek ini dari nol:
1. Apa masalah yang ingin diselesaikan dan bagaimana cara kerja sistemnya?
2. Apa saja 5 modul dalam arsitektur tim, dan modul mana yang benar-benar ada di arsip ini vs yang masih eksternal/belum ada?
3. Apa fungsi komponen blackbox_storage secara ringkas?
4. Apa saja yang sudah terverifikasi (host test & build) dan apa yang masih UNVERIFIED ON HARDWARE?
5. Dokumen mana yang sebaiknya saya baca berikutnya sesuai tujuan saya?

Sertakan rujukan nama file dan fungsi aktual yang Anda temukan, dan jangan mengarang kode yang tidak ada di arsip ini.
```

## Prompt 2 — Pemula Total (*Belum Pernah Pakai ESP32, C, SPI, I2C, atau FreeRTOS*)

```text
Saya pemula total yang belum pernah menggunakan ESP32-S3, bahasa C untuk mikrokontroler, SPI, I2C, ataupun FreeRTOS. Tolong baca AI_CONTEXT.md, docs/LEARNING_GUIDE.md, dan components/blackbox_storage/include/blackbox_storage.h.

Ajari saya proyek ini secara bertahap dengan bahasa yang sangat sederhana dan analogi sehari-hari:
1. Mulai dari konsep dasar (apa itu embedded system, firmware, ESP32-S3, ESP-IDF, serta beda file .h dan .c).
2. Jelaskan komunikasi SPI dan I2C serta peran FreeRTOS di proyek ini sebelum masuk ke detail kode.
3. Jelaskan peran komponen blackbox_storage (microSD, FATFS, CSV, CRC-32) menggunakan contoh nyata dari repositori ini.

Jangan langsung membanjiri saya dengan kode C yang rumit sebelum saya paham konsep dasarnya. Di akhir, beri 3 pertanyaan ringan untuk mengecek pemahaman saya.
```

## Prompt 3 — Bedah Mendalam Komponen `blackbox_storage`

```text
Tolong baca AI_CONTEXT.md, components/blackbox_storage/include/blackbox_storage.h, dan components/blackbox_storage/blackbox_storage.c.

Berikan bedah teknis mendalam komponen blackbox_storage dari awal hingga akhir:
1. Inisialisasi (bb_storage_init): validasi konfigurasi, aturan pin ESP32-S3, larangan auto-format, kepemilikan bus SPI (manage_spi_bus), dan rollback jika mount gagal.
2. Persistensi event (bb_storage_write_event): validasi input, format CSV v1 (mg/mdps), perhitungan IEEE 802.3 CRC-32, siklus dua tahap .TMP -> fflush -> fsync -> fclose -> rename .CSV, serta penanganan ENOSPC/error.
3. Pembacaan aman untuk HTTP (reader lease): bb_storage_list_completed_events, bb_storage_open_completed_event, bb_storage_read_event_chunk, dan bb_storage_close_event_reader.
4. Konkurensi & cleanup: mutex statis FreeRTOS, status lock-free atomic, dan proteksi bb_storage_deinit terhadap reader aktif.

Sertakan nama fungsi dan rentang baris aktual dari file yang Anda baca.
```

## Prompt 4 — Penelusuran Eksekusi Kode (*Source Code Walkthrough*)

```text
Tolong baca docs/CODE_WALKTHROUGH.md, main/main.c, components/blackbox_storage/include/blackbox_storage.h, dan components/blackbox_storage/blackbox_storage.c.

Telusuri alur eksekusi kode secara berurutan mulai dari CMakeLists.txt, app_main(), hingga siklus init -> write -> verify -> list -> reader lease -> deinit. Untuk setiap fungsi penting, jelaskan:
- Tujuan fungsi dan mengapa fungsi itu perlu ada.
- Parameter masuk dan nilai balik (return value).
- Prasyarat (preconditions) dan perubahan state internal.
- Kepemilikan memori/resource (buffer, FILE*, mutex, SPI bus).
- Jalur error dan cara pemulihannya.

Tandai dengan jelas bagian mana yang hanya berupa starter/smoke test di main/main.c dan bagian mana yang menunggu blackbox_core.
```

## Prompt 5 — Persiapan Presentasi Akademik

```text
Saya mahasiswa yang harus mempresentasikan proyek Embedded Event Black Box ini kepada dosen/penguji. Tolong baca AI_CONTEXT.md, README.md, docs/00-PETA-KONTEKS.md, docs/03-PENGUJIAN-DAN-BUKTI.md, dan docs/04-HANDOFF-PRESENTASI.md.

Susunkan bahan persiapan presentasi singkat (5–7 menit) untuk saya:
1. Penjelasan masalah dan arsitektur sistem 5 modul secara jelas.
2. Apa yang sudah selesai di komponen blackbox_storage dan apa buktinya (host test, cross-compile, full build ESP-IDF v5.4.4).
3. Rencana demo yang jujur (jelaskan dengan tegas bahwa hardware fisik ESP32-S3 + microSD masih UNVERIFIED ON HARDWARE, pin GPIO masih GPIO_NUM_NC, dan Core belum terintegrasi).
4. Daftar 7 pertanyaan tersulit yang mungkin diajukan dosen beserta jawaban teknis yang jujur dan akurat berdasarkan kode di repositori.
```

## Prompt 6 — Tutor Interaktif (*Satu Topik per Sesi*)

```text
Jadilah tutor interaktif saya untuk mempelajari proyek Embedded Event Black Box ini berdasarkan AI_CONTEXT.md, docs/LEARNING_GUIDE.md, dan kode di components/blackbox_storage/.

Aturan main:
- Ajarkan HANYA satu topik kecil per giliran (mulai dari gambaran besar proyek, lalu ke SPI/SD, CSV/CRC-32, FreeRTOS/mutex, dan reader lease).
- Berikan contoh konkret dari file di repositori.
- Akhiri setiap giliran dengan 1–2 pertanyaan pemahaman.
- Jangan lanjut ke topik berikutnya sebelum saya menjawab dan Anda mengoreksi/mengonfirmasi pemahaman saya.
- Tingkatkan kesulitan secara bertahap.

Mulailah dengan topik pertama sekarang.
```

## Prompt 7 — Simulasi Ujian Lisan & Kuis (*Tunggu Jawaban Saya*)

```text
Anda adalah dosen penguji mata kuliah Sistem Tertanam yang menguji pemahaman saya terhadap proyek ini. Gunakan AI_CONTEXT.md, components/blackbox_storage/include/blackbox_storage.h, components/blackbox_storage/blackbox_storage.c, dan docs/03-PENGUJIAN-DAN-BUKTI.md sebagai sumber soal.

Aturan ketat:
- Ajukan 1 pertanyaan pada satu waktu (kombinasikan konsep dasar, alasan desain seperti .TMP->.CSV atau CRC-32, dan batasan verifikasi).
- JANGAN langsung memberikan kunci jawaban atau pembahasannya.
- Tunggu jawaban saya terlebih dahulu. Setelah saya menjawab, beri nilai, koreksi jika ada miskonsepsi dengan merujuk kode aktual, lalu lanjutkan ke pertanyaan berikutnya.

Ajukan pertanyaan nomor 1 sekarang.
```

## Prompt 8 — Asisten Troubleshooting Build & Error

```text
Saya mengalami error saat membangun atau menguji proyek ini di komputer saya. Tolong gunakan AI_CONTEXT.md, README.md, sdkconfig.defaults, tests/run_tests.ps1, dan evidence/build-and-test-log.txt untuk membantu mendiagnosis masalah saya.

Berikut log/error yang saya alami:
[TEMPEL LOG ERROR ATAU OUTPUT TERMINAL DI SINI]

Tolong identifikasi:
1. Kemungkinan penyebab utama berdasarkan konfigurasi ESP-IDF v5.4.4, target esp32s3, atau struktur folder proyek ini.
2. Langkah perbaikan paling aman tanpa merusak kontrak kode atau menyentuh file yang tidak perlu.
3. Cara memverifikasi bahwa masalah sudah teratasi.
```

## Prompt 9 — Code Review Teknis

```text
Lakukan code review teknis terhadap components/blackbox_storage/include/blackbox_storage.h, components/blackbox_storage/blackbox_storage.c, dan main/main.c dengan konteks dari AI_CONTEXT.md dan docs/02-KONTRAK-INTEGRASI.md.

Evaluasi 5 aspek berikut:
1. Kebenaran logika & penanganan edge case.
2. Konkurensi FreeRTOS (mutex, atomic status, reader-lease lifetime, risiko deadlock).
3. Kepemilikan memori & resource cleanup (FILE*, SPI bus, rollback mount).
4. Keamanan data & integritas (anti-auto-format, .TMP, CRC-32, validasi path).
5. Maintainability & kejelasan API.

Pisahkan dengan tegas antara: (a) temuan cacat/risiko nyata yang terbukti di baris kode, dan (b) saran perbaikan opsional. Jangan mengarang bug pada kode yang tidak ada di repositori.
```

## Prompt 10 — Handoff Kontributor Baru (*Melanjutkan Pengembangan*)

```text
Saya anggota tim atau kontributor baru yang ingin melanjutkan pengembangan proyek ini dengan aman. Tolong baca AI_CONTEXT.md, AGENTS.md, TEAM_MODULES.md, docs/08-SYSTEM-INTEGRATION-ROADMAP.md, dan docs/12-HARDWARE-AND-CONFIGURATION.md.

Jelaskan kepada saya:
1. Status terkini proyek dan keputusan arsitektur yang masih pending.
2. Modul mana yang sudah ada di repositori ini vs modul yang masih berada di workbench eksternal atau belum diterima.
3. Daftar blocker terbuka (pinout GPIO, kepemilikan bus SPI/I2C, izin kontributor, ukuran partisi/DIRAM, missing blackbox_core).
4. Langkah aman berikutnya yang boleh dan sebaiknya saya kerjakan sekarang tanpa melanggar aturan integrasi atau mengklaim hasil hardware.
```

## Prompt 11 — Jelaskan Sebuah Git Commit

> *Catatan: File ZIP yang diunduh dari GitHub **tidak** menyertakan folder `.git` maupun riwayat commit. Jika Anda ingin AI menjelaskan sebuah commit, jalankan `git show <hash>` di komputer yang memiliki `.git`, lalu tempel output-nya ke prompt ini.*

```text
Tolong baca AI_CONTEXT.md agar Anda paham konteks proyek, lalu jelaskan maksud, perubahan teknis, dan dampak dari Git commit berikut ini terhadap arsitektur dan kontrak komponen:

[TEMPEL OUTPUT `git show <commit-hash>` ATAU DIFF DI SINI]

Jelaskan dengan Bahasa Indonesia yang jelas: file apa yang berubah, mengapa perubahan ini diperlukan, apakah ada perubahan API publik, dan apakah pengujian/build perlu dijalankan ulang setelah commit ini.
```

## Prompt 12 — Buat Catatan Belajar Pribadi (*Notes, Glossary, Flashcards*)

```text
Berdasarkan AI_CONTEXT.md, docs/LEARNING_GUIDE.md, docs/GLOSSARY.md, dan components/blackbox_storage/include/blackbox_storage.h, buatkan paket catatan belajar pribadi untuk saya persiapkan sebelum kuis atau demo proyek:

1. Ringkasan eksekutif 1 halaman (tujuan, arsitektur, alur data).
2. Diagram alur sederhana (ASCII atau Mermaid) dari sensor hingga microSD dan HTTP.
3. Daftar 12 istilah paling penting beserta definisi singkatnya di proyek ini.
4. 10 flashcard (Pertanyaan -> Jawaban singkat) yang menguji pemahaman "mengapa", bukan sekadar hafalan.
5. 5 soal latihan tingkat menengah beserta kunci jawabannya.
```
