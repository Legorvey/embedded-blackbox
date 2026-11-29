# AGENTS.md — Aturan Operasional & Epistemik Repositori Black Box

Dokumen ini adalah panduan permanen bagi seluruh *coding agent* dan asisten AI yang beroperasi di repositori proyek `Black Box/`.

---

## 1. Peta Routing Tugas (*Task Routing Table*)

Sebelum bertindak, baca gerbang dokumen sesuai jenis tugas:

| Jenis Tugas | Dokumen Wajib Baca Pertama |
|---|---|
| Pertanyaan umum / orientasi | [`AI_CONTEXT.md`](./AI_CONTEXT.md), [`docs/ai-handoff/READING_ROUTER.md`](./docs/ai-handoff/READING_ROUTER.md) |
| Penjelasan & edukasi mahasiswa | [`docs/learning/README.md`](./docs/learning/README.md), modul terkait di [`docs/modules/README.md`](./docs/modules/README.md) |
| Pekerjaan pada `blackbox_storage` | [`components/blackbox_storage/README.md`](./components/blackbox_storage/README.md), [`docs/modules/storage/README.md`](./docs/modules/storage/README.md) |
| Pekerjaan pada IMU / Interface workbench lokal | [`docs/modules/imu-spi/README.md`](./docs/modules/imu-spi/README.md), [`docs/modules/interface/README.md`](./docs/modules/interface/README.md) |
| Persiapan integrasi `blackbox_core` | [`docs/modules/core/README.md`](./docs/modules/core/README.md), [`docs/architecture/data-contracts.md`](./docs/architecture/data-contracts.md) |
| Verifikasi, audit, atau klaim uji | [`docs/verification/verification-status.md`](./docs/verification/verification-status.md), [`docs/ai-handoff/VERIFICATION_RULES.md`](./docs/ai-handoff/VERIFICATION_RULES.md) |
| Memproses output AI eksternal | [`docs/ai-handoff/HANDOFF_PROTOCOL.md`](./docs/ai-handoff/HANDOFF_PROTOCOL.md) |

---

## 2. Batas Repositori Git & Kepemilikan Komponen

1. **Satu-satunya Git Repo:** Akar `Black Box/` adalah satu-satunya repositori Git dengan tiga branch pengembangan (`main`, `feat/blackbox-storage-hardening`, `feat/system-integration`). **Dilarang** membuat repositori bersarang baru, menulis ulang riwayat Git, atau menambah branch tanpa instruksi eksplisit.
2. **Dilarang Operasi Remote Git:** Jangan menjalankan `git push`, `pull`, `fetch`, `reset`, `rebase`, `amend`, atau `force-push` kecuali diminta eksplisit oleh pemilik repo.
3. **Pelestarian Sumber Asli (Lokal Only):** Direktori `blackbox_imu_sensors/` dan `blackbox_interface/` adalah kiriman asli anggota tim yang harus dipertahankan utuh (*read-only*, *git-ignored*). Gunakan `imu_integration_workbench/` dan `interface_integration_workbench/` untuk pekerjaan *hardening* lokal.
4. **Larangan Impor Tanpa Izin:** Jangan menyalin, `git add`, atau men-commit kode kontributor eksternal (Abraham/Dzikra/Fakih/Trialdy) ke dalam `components/` atau indeks Git sebelum ada persetujuan publikasi tertulis dan kesepakatan lisensi.
5. **Storage Kanonis:** Satu-satunya kode `blackbox_storage` yang sah ada di `components/blackbox_storage/`. Abaikan salinan usang di `blackbox_imu_sensors/components/blackbox_storage/`.

---

## 3. Kejujuran Epistemik & Aturan Verifikasi

Setiap AI wajib memisahkan enam kategori informasi ini secara eksplisit:
1. **Kode Sumber Aktual** (terlihat di `.c`/`.h` di `components/`, `main/`, `tests/`).
2. **Implementasi Workbench Eksternal** (ada di `*_integration_workbench/` lokal yang *git-ignored*, belum dipublikasikan ke repo).
3. **Kontrak Terdokumentasi** (disepakati di `docs/architecture/`).
4. **Rencana (`PLANNED`)** (mis. `blackbox_core` yang kodenya belum ada).
5. **Proposal / Asumsi** (mis. *DC Power Glitch Blackbox*, pembagian detail Abraham vs Dzikra, atau pinout `TBD`).
6. **Hasil Terverifikasi** (dibedakan tegas antara *host mock test*, *cross-compile*, *ELF link*, dan *hardware fisik*).

- **Aturan Keras:** Jangan pernah mengarang kode `blackbox_core`, menyetujui/mengimplementasikan pivot arsitektur, mengarang pin GPIO, atau mengklaim `UNVERIFIED ON HARDWARE` sebagai sudah diuji fisik.
- Temuan AI eksternal yang masuk ke [`docs/ai-handoff/incoming/`](./docs/ai-handoff/incoming/README.md) berstatus **`UNVERIFIED`** hingga ditinjau terhadap kode sumber.

---

## 4. Batas Dokumentasi Lokal vs Publikasi GitHub

- **Repositori Publik (`Black Box/` yang ter-track Git):** Harus tetap **100% mandiri (*self-contained*)** agar fitur native GitHub `Code → Download ZIP` berfungsi tanpa link rusak (`../` keluar repo dilarang).
- **Larangan Publikasi Privat:** Jangan pernah men-commit atau menautkan `ConOps and SRS - DC Power Glitch Blackbox.md`, `PIVOT_IMPACT_ANALYSIS.md`, kredensial, arsip `.zip`, folder *workbench*/kiriman kontributor yang *git-ignored*, atau path absolut mesin lokal ke dalam file yang ter-track Git.
- **Satu Sumber Otoritatif:** Pertahankan satu penjelasan publik otoritatif per topik di [`docs/`](./docs/INDEX.md).

---

## 5. Efisiensi Token & Keselamatan Hardware

- Cari simbol/judul terlebih dahulu sebelum membaca file penuh; gunakan [`docs/ai-handoff/READING_ROUTER.md`](./docs/ai-handoff/READING_ROUTER.md).
- Jangan memindai direktori `build/`, `.pio/`, `.git/`, atau mengekstrak arsip `.zip` besar tanpa kebutuhan spesifik.
- `format_if_mount_failed` wajib selalu `false`. Jangan pernah men-generate atau menyarankan perintah *flash* hardware sebelum checklist bring-up di [`docs/hardware/hardware-bringup.md`](./docs/hardware/hardware-bringup.md) terpenuhi.
