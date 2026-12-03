# `docs/INDEX.md` — Indeks Utama Basis Pengetahuan Black Box

Basis pengetahuan ini disusun dengan penamaan direktori deskriptif (*lowercase*, tanpa awalan angka) untuk **DC Power Glitch Blackbox** (baseline aktif Phase 12A) serta pelestarian arsip historis *Motion Event Black Box*.

---

## Peta 13 Domain Dokumentasi

| Domain | Fokus Utama | Berkas Kunci |
|---|---|---|
| [`project/`](./project/README.md) | Gambaran proyek, kebutuhan akademik, status & roadmap | [`overview.md`](./project/overview.md) · [`academic-requirements.md`](./project/academic-requirements.md) · [`status-and-roadmap.md`](./project/status-and-roadmap.md) |
| [`architecture/`](./architecture/README.md) | **Audit SRS**, arsitektur sistem, kontrak data `CSV v2`/`v1`, FreeRTOS, bus & memori | [`requirements-and-audit.md`](./architecture/requirements-and-audit.md) · [`system-architecture.md`](./architecture/system-architecture.md) · [`data-contracts.md`](./architecture/data-contracts.md) · [`freertos-and-concurrency.md`](./architecture/freertos-and-concurrency.md) · [`bus-topology-and-resources.md`](./architecture/bus-topology-and-resources.md) |
| [`hardware/`](./hardware/README.md) | ESP32-S3, inventaris Power/AFE, pinout `TBD`, keselamatan 12V, bring-up | [`esp32-s3-and-inventory.md`](./hardware/esp32-s3-and-inventory.md) · [`gpio-and-bus-mapping.md`](./hardware/gpio-and-bus-mapping.md) · [`peripherals-and-sensors.md`](./hardware/peripherals-and-sensors.md) · [`hardware-bringup.md`](./hardware/hardware-bringup.md) |
| [`modules/`](./modules/README.md) | Bedah teknis modul aktif (`storage`, `adc-spi`, `power-i2c`, `interface`, `oled`, `core`) & historis IMU | [`storage/`](./modules/storage/README.md) · [`adc-spi/`](./modules/adc-spi/README.md) · [`power-i2c/`](./modules/power-i2c/README.md) · [`interface/`](./modules/interface/README.md) · [`oled/`](./modules/oled/README.md) · [`core/`](./modules/core/README.md) |
| [`learning/`](./learning/README.md) | Perpustakaan belajar mandiri Bahasa Indonesia (DC Power, AFE, ADC, MCP3008, INA219, RTOS, Storage) | [`dc-power-and-glitches.md`](./learning/dc-power-and-glitches.md) · [`mcp3008-spi-adc.md`](./learning/mcp3008-spi-adc.md) · [`ina219-and-current-shunts.md`](./learning/ina219-and-current-shunts.md) · [`freertos.md`](./learning/freertos.md) · [`csv-and-crc32.md`](./learning/csv-and-crc32.md) |
| [`development/`](./development/README.md) | Setup ESP-IDF v5.4.4, konvensi, alur Git, debugging | [`environment-and-build.md`](./development/environment-and-build.md) · [`coding-conventions-and-git.md`](./development/coding-conventions-and-git.md) · [`debugging-and-troubleshooting.md`](./development/debugging-and-troubleshooting.md) |
| [`verification/`](./verification/README.md) | Status uji jujur, traceability `FR`/`NFR`, rencana uji hardware aman | [`verification-status.md`](./verification/verification-status.md) · [`test-strategy-and-cases.md`](./verification/test-strategy-and-cases.md) · [`requirement-traceability-and-evidence.md`](./verification/requirement-traceability-and-evidence.md) · [`hardware-test-plan.md`](./verification/hardware-test-plan.md) |
| [`decisions/`](./decisions/README.md) | Log keputusan, ADR-001..005, pertanyaan terbuka, risk register | [`decision-log.md`](./decisions/decision-log.md) · [`architecture-decision-records.md`](./decisions/architecture-decision-records.md) · [`open-questions-and-risks.md`](./decisions/open-questions-and-risks.md) |
| [`team/`](./team/README.md) | Kepemilikan modul, papan tugas Phase 12A–12E, serah terima | [`responsibilities-and-ownership.md`](./team/responsibilities-and-ownership.md) · [`task-board-and-integration-roadmap.md`](./team/task-board-and-integration-roadmap.md) · [`workflow-review-and-handoff.md`](./team/workflow-review-and-handoff.md) |
| [`ai-handoff/`](./ai-handoff/README.md) | Router baca AI, aturan verifikasi, protokol handoff | [`READING_ROUTER.md`](./ai-handoff/READING_ROUTER.md) · [`VERIFICATION_RULES.md`](./ai-handoff/VERIFICATION_RULES.md) · [`HANDOFF_PROTOCOL.md`](./ai-handoff/HANDOFF_PROTOCOL.md) |
| [`academic/`](./academic/README.md) | Panduan laporan, presentasi, demo aman, & Q&A sidang | [`report-and-presentation-guide.md`](./academic/report-and-presentation-guide.md) · [`oral-exam-and-qa-prep.md`](./academic/oral-exam-and-qa-prep.md) · [`study-and-submission-checklist.md`](./academic/study-and-submission-checklist.md) |
| [`templates/`](./templates/README.md) | Template standar proyek & AI handoff | [`decision-template.md`](./templates/decision-template.md) · [`task-template.md`](./templates/task-template.md) · [`test-evidence-template.md`](./templates/test-evidence-template.md) |
| [`references/`](./references/README.md) | Referensi datasheet (MCP3008, INA219, SSD1306, ESP32-S3) & atribusi | [`datasheets-and-official-docs.md`](./references/datasheets-and-official-docs.md) |

---

## Kebijakan Lokal vs Publik

- Seluruh pohon `docs/` ini ter-track di repositori publik dan bersifat **100% mandiri (*self-contained*)**.
- Dokumen proposal/SRS mentah dan kode kontributor lokal (*git-ignored*) tidak disalin atau ditautkan secara langsung ke indeks Git publik.
