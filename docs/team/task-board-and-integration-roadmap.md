# Papan Tugas & Peta Jalan Integrasi

| Item Tugas | PIC | Status Saat Ini | Syarat Selesai (*Definition of Done*) |
|---|---|---|---|
| **T-01:** Konfirmasi arsitektur (Motion vs Glitch) | Seluruh Tim | `PENDING` | Keputusan disahkan dan dicatat di `docs/decisions/`. |
| **T-02:** Konfirmasi atribusi Abraham vs Dzikra & izin publikasi IMU + Interface | Abraham, Dzikra, Fakih | `PENDING` | Konfirmasi tertulis + kesepakatan lisensi sebelum impor ke repo publik. |
| **T-03:** Penyerahan & audit awal `blackbox_core` | Trialdy | `PENDING (Belum ada kode)` | Komponen `blackbox_core` + `app_main()` tunggal sesuai `docs/modules/core/README.md`. |
| **T-04:** Konfirmasi board ESP32-S3, pinout GPIO, Flash/PSRAM, OLED | Seluruh Tim | `TBD` | Tabel pin terisi tanpa konflik di `docs/hardware/gpio-and-bus-mapping.md`. |
| **T-05:** Penggabungan monorepo di `` | Integrator | `BLOCKED (menunggu T-02 & T-03)` | `idf.py build` gabungan sukses tanpa warning fatal. |
| **T-06:** Hardware bring-up & uji fisik `HW-01..HW-05` | Seluruh Tim | `NOT RUN` | Log uji fisik terdokumentasi memakai template `test-evidence-template.md`. |
