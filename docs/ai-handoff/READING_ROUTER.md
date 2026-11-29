# READING_ROUTER.md â€” Peta Bacaan Hemat Konteks untuk AI

Gunakan tabel ini untuk membaca **hanya berkas minimum yang diperlukan** sesuai pertanyaan pengguna.

| Topik Pertanyaan Pengguna | Baca Berkas Ini Saja | Jangan Memuat Ini |
|---|---|---|
| Gambaran umum proyek & status tim | `AI_CONTEXT.md`, `TEAM_MODULES.md`, `docs/project/overview.md` | Seluruh folder `docs/learning/` |
| API & implementasi `blackbox_storage` | `components/blackbox_storage/include/blackbox_storage.h`, `docs/modules/storage/README.md` | `blackbox_imu_sensors/components/blackbox_storage/` (usang!) |
| Driver ADXL345 (`blackbox_imu_spi`) | `imu_integration_workbench/components/blackbox_imu_spi/include/blackbox_imu_spi.h`, `docs/modules/imu-spi/README.md` | `blackbox_interface/` |
| Driver MPU6050 (`blackbox_imu_i2c`) | `imu_integration_workbench/components/blackbox_imu_i2c/include/blackbox_imu_i2c.h`, `docs/modules/imu-i2c/README.md` | `strokerehab-research.zip` |
| SoftAP, HTTP & OLED (`blackbox_interface`) | `interface_integration_workbench/components/blackbox_interface/include/blackbox_interface.h`, `docs/modules/interface/README.md` | File `.pio/build/` |
| Kontrak & tugas `blackbox_core` | `docs/modules/core/README.md`, `docs/architecture/data-contracts.md`, `docs/architecture/freertos-and-concurrency.md` | Mengarang kode C untuk Core |
| Pinout GPIO, hardware, bring-up | `docs/hardware/gpio-and-bus-mapping.md`, `docs/hardware/hardware-bringup.md` | Mengarang pin fisik |
| Bukti uji & status verifikasi | `docs/verification/verification-status.md`, `evidence/phase11-reader-lease-host-test-log.txt` | Mengklaim `UNVERIFIED` sebagai lulus |
| Proposal pivot *DC Power Glitch* | analisis dampak proposal internal *(local-only)*, `docs/decisions/architecture-decision-records.md` | Mengimplementasikan pivot |
| Edukasi mahasiswa topik tertentu | `docs/learning/<topik>.md` yang spesifik diminta | Membaca semua 27 file sekaligus |
