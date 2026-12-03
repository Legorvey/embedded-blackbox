# Papan Tugas & Peta Jalan Integrasi (Phase 12A–12E)

| Item Tugas | PIC | Status Saat Ini | Syarat Selesai (*Definition of Done*) |
|---|---|---|---|
| **T-01:** Transisi arsitektur ke **DC Power Glitch Blackbox** & audit SRS | Aditya / Tim | `DONE (Phase 12A)` | Baseline, audit `FR`/`NFR`, ADR-003..005, dan README terdokumentasi. |
| **T-01B:** Audit kiriman Dzikra (`blackbox_imu/`) & rekonsiliasi kontrak `CSV v2` | Aditya / Tim | `DONE (Phase 12B.1)` | `blackbox_imu/` dilindungi *ignore*, diaudit (`LEGACY_MOTION_ONLY`), & tabel keputusan `CSV v2` siap *sign-off*. |
| **T-02:** Tetapkan PIC driver baru (`blackbox_adc_spi` & `blackbox_power_i2c`) | Seluruh Tim | **`TBD / PENDING`** | Pemilik masing-masing driver disepakati dan dicatat di `docs/team/`. |
| **T-03:** Selesaikan gerbang keselamatan listrik (resistor $\ge 25\text{ W}$ / *current-limit*, clamp AFE) | Tim Hardware | **`BLOCKED / OPEN`** | Skematik AFE & *test-rig* 12V divalidasi aman sebelum perakitan kabel. |
| **T-04:** Implementasi `CSV v2` Power (`bb_power_sample_t`) di `blackbox_storage` | Aditya | `READY FOR SIGN-OFF (Phase 12B.2)` | Kontrak `24 B` / `CSV v2` disetujui tim & teruji host tanpa merusak `CSV v1` (`9/9` tetap PASS). |
| **T-05:** Implementasi driver `blackbox_adc_spi` (MCP3008) & `blackbox_power_i2c` (INA219) | `TBD` | `PLANNED (Phase 12B)` | Lolos mocked host test & kompilasi ESP-IDF `v5.4.4`. |
| **T-06:** Penyerahan & integrasi `blackbox_core` (500 Hz `GPTimer`, buffer 48 KB, Writer Task) | Trialdy | `PENDING (Belum ada kode)` | `app_main()` tunggal terkompilasi bersama Storage, Drivers, & Interface. |
| **T-07:** Adaptasi `blackbox_interface` (JSON Power, *reader-lease*, OLED mutex) & izin publikasi | Fakih | `PENDING` | Portal HTTP & OLED menampilkan `rail_mv`/`bus_mv`/`current_ma`/`power_mw`. |
| **T-08:** Hardware bring-up & uji fisik `HW-01..HW-06` | Seluruh Tim | `NOT RUN` | Jitter $< \pm 200\ \mu\text{s}$ & uji *sag* 12V aman terdokumentasi. |
