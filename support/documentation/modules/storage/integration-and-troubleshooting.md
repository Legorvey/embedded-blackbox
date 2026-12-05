# Integrasi & Troubleshooting `blackbox_storage`

## 1. Pola Pemanggilan dari `blackbox_core`

1. Konfigurasi pin SPI nyata pada `bb_storage_config_t cfg = BB_STORAGE_CONFIG_DEFAULT();` (jangan biarkan `GPIO_NUM_NC`).
2. Panggil `bb_storage_init(&cfg)` sekali saat startup.
3. Dari *writer task* (bukan dari ISR atau task sampling 100 Hz), panggil `bb_storage_write_event(&event, path, sizeof(path))`.
4. Untuk menghentikan sistem secara aman, panggil `bb_interface_quiesce_storage()` (di Interface) sebelum `bb_storage_deinit()`.

## 2. Troubleshooting Umum

| Gejala / Error | Penyebab Paling Mungkin | Solusi |
|---|---|---|
| `ESP_ERR_INVALID_ARG` pada `init()` | Pin masih `GPIO_NUM_NC`, pin duplikat, `SPI1_HOST`, atau `format_if_mount_failed == true` | Isi pin GPIO ESP32-S3 yang valid & pastikan `format_if_mount_failed = false`. |
| `ESP_ERR_INVALID_STATE` pada `write_event()` | `event_id` sudah ada sebagai `.CSV` di kartu SD | Naikkan `event_id` atau pindai daftar event saat boot. |
| `ESP_ERR_INVALID_STATE` pada `deinit()` | Masih ada HTTP reader aktif (`active_readers > 0`) | Panggil `bb_interface_quiesce_storage()` atau tunggu unduhan selesai. |
| `ESP_ERR_NO_MEM` pada `write_event()` | Kartu microSD penuh (`ENOSPC`) | Hapus berkas lama atau ganti kartu microSD. |
