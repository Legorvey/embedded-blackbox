# Arsitektur Sistem — Motion Event Black Box

## 1. Gambaran 5 Modul & Status Aktual

```mermaid
flowchart LR
    subgraph WB_IMU["Workbench Eksternal (Hardened)"]
        MPU["blackbox_imu_i2c\nMPU6050 (I2C_NUM_0, 0x68)"]
        ADXL["blackbox_imu_spi\nADXL345 (SPI3_HOST, Mode 3)"]
    end

    CORE["blackbox_core — PLANNED\n(Kode Belum Diterima dari Trialdy)\n100 Hz Acquisition, Rolling Buffer,\nTrigger Detector, Writer Queue, app_main()"]

    subgraph REPO["Repositori Git Kanonis (Implemented)"]
        STOR["blackbox_storage\nSDSPI + FATFS VFS\n.TMP -> fsync -> .CSV + CRC-32\nMutex Statis & Reader Lease"]
    end

    SD[("microSD Card (FAT32)\nUNVERIFIED ON HARDWARE")]

    subgraph WB_UI["Workbench Eksternal (Hardened)"]
        IFACE["blackbox_interface\nWi-Fi SoftAP + HTTP Chunked\nLED Indicator"]
        OLED["bb_oled_ssd1306\n(Opsional, Nonaktif Default)"]
    end

    MPU -->|"bb_mpu6050_sample_t (mg, mdps)"| CORE
    ADXL -->|"bb_adxl345_sample_t (mg)"| CORE
    CORE -.->|"bb_event_record_t (Queue)"| STOR
    STOR -->|"SPI2_HOST"| SD
    SD -->|"Reader Lease (chunk 1024 B)"| IFACE
    CORE -.->|"bb_interface_status_t"| IFACE
    IFACE -.->|"I2C_NUM_0 (existing_bus)"| OLED
```

## 2. State Machine Sistem (`bb_sys_state_t`)

Didefinisikan di `blackbox_interface.h`:
- `BB_STATE_INIT` — Inisialisasi periferal (IMU, Storage, Interface).
- `BB_STATE_IDLE` — Sampling 100 Hz ke *rolling buffer* RAM (ketika `blackbox_core` sudah ada), menunggu pemicu.
- `BB_STATE_RECORDING` — Pemicu terdeteksi; pengisian jendela *post-event* dan penulisan ke microSD.
- `BB_STATE_FAULT` — Terjadi kegagalan kritis (mis. microSD gagal mount atau penuh).

## 3. Alur Data End-to-End (Rencana Integrasi)

1. **Akuisisi (100 Hz):** `blackbox_core` memanggil `bb_adxl345_read_sample()` dan `bb_mpu6050_read_sample()` setiap 10 ms (`vTaskDelayUntil`, memerlukan `CONFIG_FREERTOS_HZ=1000`).
2. **Normalisasi & Buffering:** Sampel dikonversi menjadi `bb_storage_sample_t` (`timestamp_us`, `sensor_id`, `offset_ms`, `accel_*_mg`, `gyro_*_mdps`) dan dimasukkan ke *rolling buffer* RAM.
3. **Trigger & Snapshot:** Saat guncangan terdeteksi, sampel *pre-event* + *post-event* (maks `BB_STORAGE_MAX_SAMPLES = 2048U`) dikemas menjadi `bb_event_record_t` dan dikirim lewat FreeRTOS Queue ke Writer Task.
4. **Persistensi:** Writer Task memanggil `bb_storage_write_event()` (sinkron/blocking) yang menulis `E<7-hex>.TMP`, menghitung CRC-32, `fflush` + `fsync`, lalu `rename` ke `.CSV`.
5. **Akses Pengguna:** `blackbox_interface` menampilkan status lewat LED/OLED dan melayani daftar & unduhan file `.CSV` melalui `bb_storage_list_completed_events()` dan *reader lease* API.

## 4. Failure Modes Utama & Mitigasi

| Mode Kegagalan | Dampak | Mitigasi Terimplementasi / Direncanakan |
|---|---|---|
| Daya hilang saat menulis CSV | File parsial terbaca oleh HTTP | Penulisan ke `.TMP` lalu `rename()` ke `.CSV` setelah `fsync()` *(catatan: FAT32 tidak 100% power-loss atomic pada tabel cluster)*. |
| HTTP download memblokir penulisan event | Event baru tertunda/hilang | `bb_storage_open_completed_event()` & `read_event_chunk()` membaca di luar Storage mutex. |
| `bb_storage_deinit()` saat HTTP aktif | *Use-after-free* pada `FILE *` | `deinit()` menolak dengan `ESP_ERR_INVALID_STATE` bila `active_readers > 0`. |
| SD card gagal mount pada `init()` | Sumber daya SPI bocor | `bb_storage_init()` memanggil `spi_bus_free()` jika `manage_spi_bus == true`. |
| UI membaca status saat SD menulis | UI macet menunggu mutex | `bb_storage_get_status()` memakai `__atomic_load_n` (*lock-free*). |
