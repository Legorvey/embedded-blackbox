# DEVELOPMENT_PROMPTS.md — Prompt Pengembangan & Integrasi

- **Cek Kontrak Core:** *"Berdasarkan `docs/modules/core/README.md` dan `docs/architecture/data-contracts.md`, buat daftar parameter yang harus diisi `blackbox_core` saat memanggil `bb_storage_write_event()`."*
- **Review Konkurensi:** *"Periksa `docs/modules/storage/concurrency-and-reader-leases.md` dan `docs/modules/interface/README.md`. Bagaimana mencegah error saat `bb_storage_deinit()` dipanggil?"*
- **Cek Risiko Hardware:** *"Baca `docs/hardware/gpio-and-bus-mapping.md` dan `docs/hardware/hardware-bringup.md`. Evaluasi apakah usulan pin GPIO berikut aman untuk ESP32-S3: ..."*
