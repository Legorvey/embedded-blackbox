# Arsitektur Sistem — DC Power Glitch Blackbox

> **Baseline Aktif (Phase 12A):** **DC Power Glitch Blackbox** (menggantikan arsitektur *Motion Event Black Box* yang kini berstatus historis).  
> **Catatan Status:** Hanya `components/blackbox_storage/` yang sudah terimplementasi di repositori kanonis; driver sensor daya, `blackbox_core`, dan adaptasi UI masih berstatus `PLANNED` / `REQUIRES_ADAPTATION`.

---

## 1. Gambaran Arsitektur 5 Tanggung Jawab Sistem

```mermaid
flowchart LR
    RAIL["12V DC DUT Rail\n(10:49 Divider + RC + Clamp)\nUNVERIFIED"] -->|"Analog 0..3.3V"| ADC["blackbox_adc_spi (PLANNED)\nMCP3008 (SPI3_HOST, 1 MHz)\n500 Hz Fast Rail Voltage"]
    RAIL -->|"0.1 Ohm High-Side Shunt"| INA["blackbox_power_i2c (PLANNED)\nINA219 (I2C_NUM_0, 0x40)\n10 Hz Voltage/Current/Power"]

    ADC -->|"rail_mv (500 Hz)"| CORE["blackbox_core (PLANNED)\nCore 1: 500 Hz Sampler + Ring/Snapshot Buffer\nCore 0: 10 Hz Context + Writer Task"]
    INA -->|"bus_mv, current_ma, power_mw (10 Hz)"| CORE

    CORE -.->|"Frozen 1500-sample Event\n(Queue Handoff)"| STOR["blackbox_storage (IMPLEMENTED v1 / Adapt v2)\nSDSPI + FATFS VFS\n.TMP -> fsync -> .CSV + CRC-32\nMutex Statis & Reader Lease"]
    STOR -->|"SPI2_HOST"| SD[("microSD Card (FAT32)\nUNVERIFIED ON HARDWARE")]

    CORE -.->|"System & Power Status"| IFACE["blackbox_interface (Workbench / Adapt)\nCore 0: Wi-Fi SoftAP + HTTP Portal\nStatus LED"]
    SD -->|"Reader Lease (chunk 1024 B)"| IFACE
    IFACE -.->|"I2C_NUM_0 (0x3C, Mutex)"| OLED["SSD1306 OLED (Candidate / Adapt)\n<= 5 Hz Status UI"]
```

---

## 2. State Machine Sistem (Target Desain ConOps)

```mermaid
stateDiagram-v2
    [*] --> INIT_SELF_TEST : Boot ESP32-S3 (3.3V Independent Supply)
    INIT_SELF_TEST --> ARMED : SD Mount + Self-Test + MCP3008 + INA219 OK
    INIT_SELF_TEST --> DEGRADED_SD_ERROR : SD Mount / Self-Test Gagal (SoftAP & OLED Tetap Aktif)
    ARMED --> TRIGGERED : V_rail < V_low (10.5V) OR V_rail > V_high (13.8V) OR I > I_max (1.5A)
    TRIGGERED --> COMMIT : 1000 Sampel Post-Event Lengkap (Total 1500)
    COMMIT --> ARMED : Snapshot Diantrekan ke Writer + Cooldown Selesai
    DEGRADED_SD_ERROR --> ARMED : Recovery / Re-Init Berhasil (Jika Didukung)
```

1. **`INIT / SELF-TEST`:** Inisialisasi bus SPI/I2C, mount microSD (`format_if_mount_failed = false`), jalankan `bb_storage_self_test()`, uji kesehatan MCP3008 & INA219, inisialisasi OLED, dan aktifkan Wi-Fi SoftAP. Kegagalan microSD mengarahkan sistem ke **`DEGRADED (SD_ERROR)`** tanpa mematikan telemetri lokal OLED/HTTP.
2. **`ARMED`:** Core 1 membaca MCP3008 pada **500 Hz** (`2 ms`) ke *ring buffer* 500 sampel (**1.0 s** *pre-event*), menyisipkan telemetri INA219 terbaru (**10 Hz**). microSD tetap idle.
3. **`TRIGGERED`:** Saat ambang batas terlampaui ($V_{\text{low}} = 10.5\text{ V}$, $V_{\text{high}} = 13.8\text{ V}$, atau $I_{\max} = 1.5\text{ A}$), timestamp pemicu dikunci dan Core 1 melanjutkan akuisisi **1000 sampel (2.0 s)** *post-event*.
4. **`COMMIT`:** Snapshot beku **1500 sampel** diserahkan ke Writer Task di Core 0 melalui FreeRTOS Queue untuk ditulis ke microSD via `blackbox_storage` (`.TMP` → `fflush` + `fsync` + `fclose` → `rename` `.CSV` + CRC-32).

---

## 3. Failure Modes & Mitigasi Utama

| Mode Kegagalan | Dampak | Mitigasi Terimplementasi / Direncanakan |
|---|---|---|
| Rel 12V DUT kolaps ke `0 V` | Perekam ikut mati jika tidak terisolasi | Suplai Blackbox independen (5V USB → 3.3V) dengan **GND bersama** menjaga ESP32-S3 tetap menyala untuk menyelesaikan tulis SD. |
| microSD dicabut / gagal mount | Potensi crash atau auto-format | `format_if_mount_failed = false`; status menjadi `MOUNT_FAILED`/`WRITE_ERROR`; SoftAP & OLED tetap hidup (`DEGRADED`). |
| Kartu microSD penuh (`ENOSPC`) | File rusak/parsial | `.TMP` dibersihkan otomatis; status menjadi `FULL`; file `.CSV` sebelumnya tetap utuh dan dapat diunduh. |
| Putus daya saat tulis SD | File `.CSV` setengah jadi terbaca HTTP | Penulisan dua tahap `.TMP` → `fsync` → `.CSV` + filter `bb_storage_is_completed_event_filename()` *(catatan: FAT32 tidak 100% power-loss atomic saat `rename`)*. |
| Hang / putus bus I2C (INA219/OLED) | Memblokir sampling 500 Hz | Isolasi Core 0 + mutex I2C dengan timeout $\le 20\text{ ms}$; sampling 500 Hz MCP3008 di Core 1 tetap berjalan. |
| Unduhan HTTP bersamaan tulis SD | Deadlock mutex atau race VFS | *Reader-lease* APIs (`open_completed_event`, `read_event_chunk`, `close_event_reader`) membaca di luar Storage mutex. |

---

## 4. Catatan Arsitektur Historis (Motion Event Black Box — *Superseded*)

Sebelum Phase 12A, arsitektur proyek menggunakan **ADXL345 (`blackbox_imu_spi`)** dan **MPU6050 (`blackbox_imu_i2c`)** pada 100 Hz (2000 sampel dalam 10 s, unit `mg`/`mdps`). Kode *hardened* untuk kedua sensor tersebut tetap tersimpan aman di direktori lokal (*git-ignored*) `imu_integration_workbench/` sebagai referensi pola driver ESP-IDF v5.4.4.
