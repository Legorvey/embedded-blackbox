# `docs/INDEX.md` â€” Indeks Utama Basis Pengetahuan Black Box

Basis pengetahuan ini disusun dengan penamaan direktori deskriptif (*lowercase*, tanpa awalan angka) untuk melayani pembelajaran mahasiswa, integrasi tim, verifikasi teknis, persiapan sidang akademik, dan kolaborasi AI.

---

## Peta 13 Domain Dokumentasi

| Domain | Fokus Utama | Berkas Kunci |
|---|---|---|
| [`project/`](./project/README.md) | Gambaran proyek, kebutuhan akademik, status & roadmap | [`overview.md`](./project/overview.md) Â· [`academic-requirements.md`](./project/academic-requirements.md) Â· [`status-and-roadmap.md`](./project/status-and-roadmap.md) |
| [`architecture/`](./architecture/README.md) | Arsitektur sistem, kontrak data, FreeRTOS, bus & memori | [`system-architecture.md`](./architecture/system-architecture.md) Â· [`data-contracts.md`](./architecture/data-contracts.md) Â· [`freertos-and-concurrency.md`](./architecture/freertos-and-concurrency.md) Â· [`bus-topology-and-resources.md`](./architecture/bus-topology-and-resources.md) |
| [`hardware/`](./hardware/README.md) | ESP32-S3, inventaris, pinout `TBD`, sensor, OLED, bring-up | [`esp32-s3-and-inventory.md`](./hardware/esp32-s3-and-inventory.md) Â· [`gpio-and-bus-mapping.md`](./hardware/gpio-and-bus-mapping.md) Â· [`peripherals-and-sensors.md`](./hardware/peripherals-and-sensors.md) Â· [`hardware-bringup.md`](./hardware/hardware-bringup.md) |
| [`modules/`](./modules/README.md) | Bedah teknis 5 modul + OLED opsional | [`storage/`](./modules/storage/README.md) Â· [`imu-spi/`](./modules/imu-spi/README.md) Â· [`imu-i2c/`](./modules/imu-i2c/README.md) Â· [`interface/`](./modules/interface/README.md) Â· [`oled/`](./modules/oled/README.md) Â· [`core/`](./modules/core/README.md) |
| [`learning/`](./learning/README.md) | 27 modul belajar mandiri Bahasa Indonesia | [`embedded-systems.md`](./learning/embedded-systems.md) Â· [`freertos.md`](./learning/freertos.md) Â· [`csv-and-crc32.md`](./learning/csv-and-crc32.md) Â· [`glossary-and-faq.md`](./learning/glossary-and-faq.md) |
| [`development/`](./development/README.md) | Setup ESP-IDF v5.4.4, konvensi, alur Git, debugging | [`environment-and-build.md`](./development/environment-and-build.md) Â· [`coding-conventions-and-git.md`](./development/coding-conventions-and-git.md) Â· [`debugging-and-troubleshooting.md`](./development/debugging-and-troubleshooting.md) |
| [`verification/`](./verification/README.md) | Status uji jujur, kasus uji, matriks bukti, rencana uji HW | [`verification-status.md`](./verification/verification-status.md) Â· [`test-strategy-and-cases.md`](./verification/test-strategy-and-cases.md) Â· [`requirement-traceability-and-evidence.md`](./verification/requirement-traceability-and-evidence.md) Â· [`hardware-test-plan.md`](./verification/hardware-test-plan.md) |
| [`decisions/`](./decisions/README.md) | Log keputusan, ADR, pertanyaan terbuka, risk register | [`decision-log.md`](./decisions/decision-log.md) Â· [`architecture-decision-records.md`](./decisions/architecture-decision-records.md) Â· [`open-questions-and-risks.md`](./decisions/open-questions-and-risks.md) |
| [`team/`](./team/README.md) | Kepemilikan 5 modul, papan tugas, roadmap, serah terima | [`responsibilities-and-ownership.md`](./team/responsibilities-and-ownership.md) Â· [`task-board-and-integration-roadmap.md`](./team/task-board-and-integration-roadmap.md) Â· [`workflow-review-and-handoff.md`](./team/workflow-review-and-handoff.md) |
| [`ai-handoff/`](./ai-handoff/README.md) | Router baca AI, aturan verifikasi, protokol handoff | [`READING_ROUTER.md`](./ai-handoff/READING_ROUTER.md) Â· [`VERIFICATION_RULES.md`](./ai-handoff/VERIFICATION_RULES.md) Â· [`HANDOFF_PROTOCOL.md`](./ai-handoff/HANDOFF_PROTOCOL.md) |
| [`academic/`](./academic/README.md) | Panduan laporan, presentasi, demo, & Q&A sidang | [`report-and-presentation-guide.md`](./academic/report-and-presentation-guide.md) Â· [`oral-exam-and-qa-prep.md`](./academic/oral-exam-and-qa-prep.md) Â· [`study-and-submission-checklist.md`](./academic/study-and-submission-checklist.md) |
| [`templates/`](./templates/README.md) | Template standar proyek & AI handoff | [`decision-template.md`](./templates/decision-template.md) Â· [`task-template.md`](./templates/task-template.md) Â· [`test-evidence-template.md`](./templates/test-evidence-template.md) |
| [`references/`](./references/README.md) | Referensi datasheet, ESP-IDF, dan FreeRTOS terverifikasi | [`datasheets-and-official-docs.md`](./references/datasheets-and-official-docs.md) |

---

## Ringkasan Kebijakan Lokal vs Publik

- Seluruh pohon `docs/` ini berada di workspace lokal (`Black Box/docs/`).
- Repositori publik [``](../README.md) menyimpan dokumentasi mandiri yang aman untuk publikasi (`README.md`, `AI_CONTEXT.md`, `docs/00..12`, `docs/LEARNING_GUIDE.md`, `docs/CODE_WALKTHROUGH.md`, `docs/GLOSSARY.md`, `docs/AI_READING_ROUTER.md`).
- Jangan menyalin dokumen privat atau kode kontributor eksternal ke dalam repositori Git tanpa persetujuan tertulis.
