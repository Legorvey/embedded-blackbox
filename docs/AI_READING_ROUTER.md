# AI_READING_ROUTER.md — Peta Bacaan Hemat Konteks (Mandiri Repositori)

Dokumen ini dirancang khusus untuk pengguna dan asisten AI yang mengunduh repositori **`embedded-blackbox-storage-starter`** melalui fitur native GitHub **Code → Download ZIP** (tanpa akses ke *workbench* eksternal lokal).

---

## 1. Peta Routing Pertanyaan → Berkas Minimum

| Topik Pertanyaan | Baca Berkas Ini Saja | Jangan Membaca Semua File |
|---|---|---|
| Orientasi proyek & batas isi ZIP | [`../AI_CONTEXT.md`](../AI_CONTEXT.md), [`../README.md`](../README.md) | Seluruh `docs/00..12` |
| API & kontrak `blackbox_storage` | [`../components/blackbox_storage/include/blackbox_storage.h`](../components/blackbox_storage/include/blackbox_storage.h), [`02-KONTRAK-INTEGRASI.md`](02-KONTRAK-INTEGRASI.md) | — |
| Bedah implementasi `.TMP -> .CSV` & CRC-32 | [`CODE_WALKTHROUGH.md`](CODE_WALKTHROUGH.md), [`../components/blackbox_storage/blackbox_storage.c`](../components/blackbox_storage/blackbox_storage.c) | — |
| Konfigurasi pin, partisi, & memori | [`12-HARDWARE-AND-CONFIGURATION.md`](12-HARDWARE-AND-CONFIGURATION.md), [`07-HARDWARE-BRINGUP-CHECKLIST.md`](07-HARDWARE-BRINGUP-CHECKLIST.md) | — |
| Belajar konsep sistem tertanam dari nol | [`LEARNING_GUIDE.md`](LEARNING_GUIDE.md), [`06-BELAJAR-STORAGE.md`](06-BELAJAR-STORAGE.md), [`GLOSSARY.md`](GLOSSARY.md) | — |
| Bukti uji & status verifikasi | [`03-PENGUJIAN-DAN-BUKTI.md`](03-PENGUJIAN-DAN-BUKTI.md), [`../evidence/phase11-reader-lease-host-test-log.txt`](../evidence/phase11-reader-lease-host-test-log.txt) | — |
| Rangkuman modul eksternal (IMU, Interface) | [`../TEAM_MODULES.md`](../TEAM_MODULES.md), [`09-IMU-DRIVER-INTEGRATION.md`](09-IMU-DRIVER-INTEGRATION.md), [`10-INTERFACE-COMPATIBILITY.md`](10-INTERFACE-COMPATIBILITY.md), [`11-STORAGE-INTERFACE-INTEGRATION.md`](11-STORAGE-INTERFACE-INTEGRATION.md) | Kode IMU/Interface tidak ada di ZIP |
| Prompt belajar & ujian lisan | [`../AI_PROMPTS.md`](../AI_PROMPTS.md) | — |

---

## 2. Taksonomi Kebenaran untuk Pembaca AI

Saat menjawab dari arsip ZIP repositori ini, AI wajib membedakan 4 status berikut:

1. **Kode Aktual di ZIP (`IMPLEMENTED`):** `components/blackbox_storage/`, `main/main.c`, `tests/`, `evidence/`.
2. **Ringkasan *Workbench* Eksternal (`EXTERNAL`):** `blackbox_imu_spi`, `blackbox_imu_i2c`, `blackbox_interface` — dirangkum di `docs/09..11`, **tidak** ada file `.c`/`.h`-nya di dalam ZIP ini.
3. **Rencana (`PLANNED`):** `blackbox_core` belum diterima; jangan mengarang implementasinya.
4. **Status Verifikasi:** `9/9 PASS` host test & build `esp32s3` **tidak** sama dengan uji fisik; status hardware tetap **`UNVERIFIED ON HARDWARE`**.
