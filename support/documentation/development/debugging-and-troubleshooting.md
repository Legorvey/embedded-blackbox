# Debugging & Troubleshooting Proyek

| Masalah | Konteks | Akar Masalah & Penanganan |
|---|---|---|
| **Duplicate `app_main()` saat link** | Penggabungan modul | Ada 3 `app_main()` terpisah (`storage-starter`, `imu_sensors`, `interface`). Hanya `blackbox_core` yang boleh memiliki `app_main()`. |
| **Konflik komponen `blackbox_storage`** | Menambahkan `blackbox_imu_sensors/` | `blackbox_imu_sensors/components/blackbox_storage/` adalah salinan lama (`6f490bd`). Hapus/abaikan dari `EXTRA_COMPONENT_DIRS` dan pakai hanya repo kanonis. |
| **App partition overflow** | Build gabungan | Ukuran build gabungan workbench `920,076` B mendekati batas partisi 1 MiB (`1,048,576` B). Gunakan partisi factory `>= 2 MiB` pada Flash `>= 4 MiB`. |
| **I2C driver conflict** | Menambah OLED ke `I2C_NUM_0` | Jangan campur `driver/i2c.h` dengan `driver/i2c_master.h`; pakai `existing_bus`. |
| **`ESP_ERR_INVALID_STATE` saat `deinit()`** | Storage + HTTP aktif | Masih ada `active_readers > 0`. Jalankan `bb_interface_quiesce_storage()` lebih dulu. |
