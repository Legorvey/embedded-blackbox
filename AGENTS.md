# AGENTS.md â€” Aturan Operasional & Epistemik Repositori Black Box

Dokumen ini adalah panduan permanen bagi seluruh *coding agent* dan asisten AI yang beroperasi di repositori proyek `Black Box/`.

---

## 1. Peta Routing Tugas (*Task Routing Table*)

Sebelum bertindak, baca gerbang dokumen sesuai jenis tugas:

| Jenis Tugas | Dokumen Wajib Baca Pertama |
|---|---|
| Pertanyaan umum / orientasi | [`AI Context.md`](./support/development/AI%20Context.md), [`READING_ROUTER.md`](./support/documentation/ai-handoff/READING_ROUTER.md) |
| Kebutuhan SRS, audit rekayasa, & keselamatan 12V | [`requirements-and-audit.md`](./support/documentation/architecture/requirements-and-audit.md), [`open-questions-and-risks.md`](./support/documentation/decisions/open-questions-and-risks.md) |
| Penjelasan & edukasi mahasiswa | [`learning/README.md`](./support/documentation/learning/README.md), modul terkait di [`modules/README.md`](./support/documentation/modules/README.md) |
| Pekerjaan pada `blackbox_storage` | [`blackbox_storage/README.md`](./blackbox_storage/README.md), [`modules/storage/README.md`](./support/documentation/modules/storage/README.md) |
| Pekerjaan pada driver Power (`MCP3008` / `INA219`) | [`modules/adc-spi/README.md`](./support/documentation/modules/adc-spi/README.md), [`modules/power-i2c/README.md`](./support/documentation/modules/power-i2c/README.md) |
| Pekerjaan pada Interface / OLED workbench lokal | [`modules/interface/README.md`](./support/documentation/modules/interface/README.md), [`modules/oled/README.md`](./support/documentation/modules/oled/README.md) |
| Persiapan integrasi `blackbox_core` | [`modules/core/README.md`](./support/documentation/modules/core/README.md), [`data-contracts.md`](./support/documentation/architecture/data-contracts.md) |
| Verifikasi, audit, atau klaim uji | [`Verification Status.md`](./support/documentation/verification/Verification%20Status.md), [`VERIFICATION_RULES.md`](./support/documentation/ai-handoff/VERIFICATION_RULES.md) |
| Memproses output AI eksternal | [`HANDOFF_PROTOCOL.md`](./support/documentation/ai-handoff/HANDOFF_PROTOCOL.md) |

---

## 2. Batas Repositori Git & Kepemilikan Komponen

1. **Satu-satunya Git Repo:** Akar `Black Box/` adalah satu-satunya repositori Git dengan tiga branch pengembangan (`main`, `feat/blackbox-storage`, `feat/monorepo`). **Dilarang** membuat repositori bersarang baru, menulis ulang riwayat Git, atau menambah branch tanpa instruksi eksplisit.
2. **Dilarang Operasi Remote Git:** Jangan menjalankan `git push`, `pull`, `fetch`, `reset`, `rebase`, `amend`, atau `force-push` kecuali diminta eksplisit oleh pemilik repo.
3. **Pelestarian Sumber Asli (Lokal Only):** Direktori `blackbox_imu/`, `blackbox_imu_sensors/`, dan `blackbox_interface/` adalah kiriman asli anggota tim yang harus dipertahankan utuh (*read-only*, *git-ignored*). Gunakan `imu_integration_workbench/` (arsip historis Motion) dan `interface_integration_workbench/` untuk pekerjaan *hardening* lokal.
4. **Larangan Impor Tanpa Izin:** Jangan menyalin, `git add`, atau men-commit kode kontributor eksternal (Abraham/Dzikra/Fakih/Trialdy) ke dalam `components/` atau indeks Git sebelum ada persetujuan publikasi tertulis dan kesepakatan lisensi.
5. **Storage Kanonis:** Satu-satunya kode `blackbox_storage` yang sah ada di `components/blackbox_storage/`. Abaikan salinan usang di `blackbox_imu_sensors/components/blackbox_storage/`.

---

## 3. Kejujuran Epistemik & Aturan Verifikasi

Setiap AI wajib memisahkan enam kategori informasi ini secara eksplisit:
1. **Kode Sumber Aktual** (terlihat di `.c`/`.h` di `components/`, `main/`, `tests/`).
2. **Implementasi Workbench Eksternal** (ada di `*_integration_workbench/` lokal yang *git-ignored*, belum dipublikasikan ke repo).
3. **Kontrak & Audit Terdokumentasi** (disepakati di `docs/architecture/`).
4. **Rencana (`PLANNED`)** (mis. `blackbox_core`, `blackbox_adc_spi`, `blackbox_power_i2c`, dan adaptasi `CSV v2` yang kodenya belum ada).
5. **Asumsi / Keputusan Terbuka (`TBD`)** (mis. PIC driver Power baru, pilihan mode OLED, klasifikasi brief dosen, atau pinout `TBD`).
6. **Hasil Terverifikasi** (dibedakan tegas antara *host mock test* baseline Storage/workbench, *cross-compile*, *ELF link*, dan *hardware fisik*).

- **Aturan Keras:** Jangan pernah mengarang kode `blackbox_core` atau driver baru tanpa instruksi fase implementasi, jangan mengarang kepemilikan PIC untuk driver Power baru, jangan mengarang pin GPIO, jangan menyetujui uji beban 12V dengan resistor 5 W atau tegangan jala-jala, dan jangan mengklaim `UNVERIFIED ON HARDWARE` sebagai sudah diuji fisik.
- Temuan AI eksternal yang masuk ke [`docs/ai-handoff/incoming/`](./docs/ai-handoff/incoming/README.md) berstatus **`UNVERIFIED`** hingga ditinjau terhadap kode sumber.

---

## 4. Batas Dokumentasi Lokal vs Publikasi GitHub

- **Repositori Publik (`Black Box/` yang ter-track Git):** Harus tetap **100% mandiri (*self-contained*)** agar fitur native GitHub `Code â†’ Download ZIP` berfungsi tanpa link rusak (`../` keluar repo dilarang).
- **Larangan Publikasi Privat:** Jangan pernah men-commit, menimpa, atau menautkan dokumen proposal/SRS mentah lokal (`ConOps and SRS - DC Power Glitch Blackbox.md`, `PIVOT_IMPACT_ANALYSIS.md`), kredensial, arsip `.zip`, folder *workbench*/kiriman kontributor yang *git-ignored*, atau path absolut mesin lokal ke dalam file yang ter-track Git. Gunakan hanya dokumen turunan aman publikasi di `docs/`.
- **Satu Sumber Otoritatif:** Pertahankan satu penjelasan publik otoritatif per topik di [`docs/`](./docs/INDEX.md).

---

## 5. Efisiensi Token & Keselamatan Hardware

- Cari simbol/judul terlebih dahulu sebelum membaca file penuh; gunakan [`docs/ai-handoff/READING_ROUTER.md`](./docs/ai-handoff/READING_ROUTER.md).
- Jangan memindai direktori `build/`, `.pio/`, `.git/`, atau mengekstrak arsip `.zip` besar tanpa kebutuhan spesifik.
- `format_if_mount_failed` wajib selalu `false`. Jangan pernah men-generate atau menyarankan perintah *flash* hardware sebelum checklist bring-up & keselamatan listrik di [`docs/hardware/hardware-bringup.md`](./docs/hardware/hardware-bringup.md) terpenuhi.
