# Domain `architecture/` — Arsitektur Sistem & Kontrak Teknis

Domain ini mendokumentasikan desain arsitektur **Embedded Event Black Box**, memisahkan secara tegas antara **implementasi aktual** (di repositori dan *workbench*) dan **komponen yang masih direncanakan (`PLANNED`)**.

## Daftar Dokumen

- [`system-architecture.md`](./system-architecture.md) — Diagram blok 5 modul, alur *state machine*, alur data *end-to-end*, dan *failure modes*.
- [`data-contracts.md`](./data-contracts.md) — Struktur data aktual (`bb_adxl345_sample_t`, `bb_mpu6050_sample_t`, `bb_storage_sample_t`, `bb_event_record_t`, `bb_interface_status_t`), skema CSV v1, dan aturan CRC-32.
- [`freertos-and-concurrency.md`](./freertos-and-concurrency.md) — Pembagian task FreeRTOS (rencana Core + task UI aktual), mutex statis Storage, `__atomic_load_n`, dan *reader lease*.
- [`bus-topology-and-resources.md`](./bus-topology-and-resources.md) — Topologi SPI/I2C, kepemilikan bus (`manage_spi_bus`, `existing_bus`), anggaran memori/partisi, dan aturan `vfs_fat.c`.
