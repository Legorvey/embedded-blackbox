# Status Proyek, Sejarah Fase & Roadmap

## 1. Riwayat Pengembangan (Phase S0–12A)

| Fase | Pencapaian Utama | Lokasi |
|---|---|---|
| **S0–S4** | Implementasi & *hardening* `blackbox_storage` (`.TMP`→`.CSV`, CRC-32, parser ketat, mutex statis, rollback `spi_bus_free`). | Repo Git |
| **T0–T10** | Suite uji host `8/8 PASS` (MinGW GCC 4.9.2 & MATLAB `lcc64`) + full build `embedded_blackbox.bin` (`205,056` B). | Repo Git |
| **Phase 7–10** | Organisasi repo `feat/system-integration`, *hardening* workbench IMU (`9/9` host test) & Interface+OLED (`16/16` host test, build `920,076` B). | Repo Git + Workbenches lokal |
| **Phase 11** | Penambahan 5 API *reader lease* & runtime info di `blackbox_storage`, test ke-9 (`9/9 PASS`), analisis partisi/DIRAM. | Repo Git |
| **Phase 11B–11G** | Evaluasi awal pivot Power Glitch, pembangunan *Knowledge Base* 13 domain, & verifikasi clean build ESP-IDF v5.4.4 (`205,056` B). | Repo Git |
| **Phase 12A (Saat Ini)** | **Transisi resmi ke arsitektur DC Power Glitch Blackbox**, audit lengkap `FR-01`..`FR-08` & `NFR-01`..`NFR-07`, modul belajar kelistrikan DC/ADC/AFE, & redesain README. | Repo Git |

## 2. Roadmap Menuju Sistem Lengkap (Phase 12B–12E)

| Fase | Pekerjaan Utama | Prasyarat / Kriteria Sukses Terukur |
|---|---|---|
| **Phase 12B — Safety, Contracts & New Drivers** | Kunci PIC `blackbox_adc_spi` (MCP3008) & `blackbox_power_i2c` (INA219); selesaikan temuan resistor 5 W & topologi clamp; tambah skema `CSV v2` Power pada `blackbox_storage`. | Skema `CSV v2` lolos host test tanpa merusak `CSV v1` (`9/9` tetap PASS); driver MCP3008 & INA219 lolos mocked host test & kompilasi ESP-IDF v5.4.4. |
| **Phase 12C — Core & Interface Adaptation** | Integrasi `blackbox_core` (`GPTimer`/500 Hz Core 1, 10 Hz INA219 Core 0, kepemilikan buffer 48 KB, Writer Task) + adaptasi `blackbox_interface` (Power JSON, OLED, *reader-lease*) + `partitions.csv` ($\ge 1.5\text{--}2.0\text{ MB}$). | Build gabungan ESP-IDF v5.4.4 `0 warnings`, uji simulasi event *end-to-end* lolos `bb_storage_verify_event_file()`. |
| **Phase 12D — Hardware Bring-Up & Timing Verification** | Uji bangku AFE (`HW-01`), bring-up microSD/MCP3008/INA219/OLED (`HW-02..HW-03`), & pengukuran jitter 500 Hz (`HW-04`) memakai `esp_timer` + *logic analyzer*. | Jitter $< \pm 200\ \mu\text{s}$ terukur di hardware; kalibrasi multimeter terverifikasi. |
| **Phase 12E — Safe Sag Demo & Final QA** | Uji *voltage sag* terkontrol dengan resistor $\ge 25\text{ W}$ / *current-limit* (`HW-05..HW-06`), unduhan SoftAP, & finalisasi bukti sidang. | File `E*.CSV` 1500 sampel lolos verifikasi fisik & CRC-32 tanpa *brownout reset*. |
