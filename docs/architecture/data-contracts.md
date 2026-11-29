# Kontrak Data Antar-Modul (*Data Contracts*)

> **Peringatan Epistemik:** Bagian 1 menjelaskan **usulan kontrak data Power (Phase 12A — Draft/Target)** yang belum diimplementasikan di kode C. Bagian 2 menjelaskan **kontrak `CSV v1` Motion aktual** yang saat ini terkompilasi dan teruji di [`components/blackbox_storage/include/blackbox_storage.h`](../../components/blackbox_storage/include/blackbox_storage.h).

---

## 1. Usulan Kontrak Data DC Power Glitch (`CSV v2` — *Draft Target*)

### 1.1 Struktur Sampel (`bb_power_sample_t`)

```c
/* Usulan struct 16-byte fixed-point untuk Phase 12B/12C (belum ada di kode) */
typedef struct {
    uint64_t timestamp_us;   /* Monotonic esp_timer_get_time() (8 B) */
    uint16_t rail_mv;        /* Tegangan rel 500 Hz dari MCP3008 dalam mV (2 B) */
    uint16_t bus_mv;         /* Tegangan bus 10 Hz terbaru dari INA219 dalam mV (2 B) */
    int16_t  current_ma;     /* Arus beban 10 Hz terbaru dari INA219 dalam mA (2 B, signed) */
    uint16_t power_mw;       /* Daya beban 10 Hz terbaru dari INA219 dalam mW (2 B) */
} bb_power_sample_t;         /* Total = 16 bytes (0 byte padding) */
```

### 1.2 Audit Kontrak & Keputusan yang Harus Dikunci Sebelum Implementasi

| Aspek Kontrak | Analisis Teknis (Phase 12A) | Keputusan Terbuka |
|---|---|---|
| **Ukuran & Alignment** | `sizeof(bb_power_sample_t) == 16` byte (`8 + 2 + 2 + 2 + 2`), alami tanpa padding. `1500 × 16 = 24,000 B`. | Terverifikasi secara layout C standar (perlu `_Static_assert(sizeof(bb_power_sample_t) == 16)` saat implementasi). |
| **Rentang & Saturasi** | `rail_mv` (`0..16,170 mV`) dan `bus_mv` (`0..26,000 mV`) muat di `uint16_t`. Namun `power_mw` (`uint16_t` maks `65,535 mW`) hanya cukup hingga `65.5 W` (aman untuk `12V × 3.2A = 38.4 W`, meluap bila `> 20.5 V @ 3.2 A`). | Tetapkan apakah `power_mw` di-clamp di `65535` atau dinaikkan ke `uint32_t` (mengubah ukuran struct). |
| **Semantik `current_ma` Bertanda** | `int16_t` (`-32,768 .. +32,767 mA`) mendukung pembacaan arus balik/regenerasi motor. | Dokumentasikan arah positif shunt ($V_{\text{IN+}} \to V_{\text{IN-}}$) di driver INA219. |
| **Kesegaran 10 Hz (*Staleness*)** | INA219 disampel pada 10 Hz (`100 ms`), sementara `rail_mv` pada 500 Hz (`2 ms`). Nilai `bus_mv`/`current_ma`/`power_mw` berulang hingga 50 baris berturut-turut. | Putuskan apakah perlu kolom/bitmask `sample_flags` (mis. `INA219_FRESH`, `INA219_ERR`, `ADC_SATURATED`). |
| **Versi Skema CSV** | **Dilarang** mengubah makna `BB_STORAGE_FORMAT_VERSION = 1U` secara diam-diam karena akan merusak kompatibilitas `CSV v1` dan host test yang ada. | Gunakan **`BB_STORAGE_FORMAT_VERSION_POWER = 2U`** dengan header `# format_version=2,schema=power_v1` dan kolom `sample_idx,timestamp_us,offset_ms,rail_mv,bus_mv,current_ma,power_mw`. |
| **Batas Jendela & Trigger** | 500 pre + 1000 post = 1500 sampel ($\le 2048$ `BB_STORAGE_MAX_SAMPLES`). | Kunci indeks trigger (`0..499` pre, `500` trigger `offset_ms=0`, `501..1499` post) dan perilaku jika trigger terjadi $< 1.0\text{ s}$ pasca-boot. |

### 1.3 Kebutuhan Status ke `blackbox_interface`

`bb_interface_status_t` pada workbench saat ini memiliki `imu_i2c_ok` dan `imu_spi_ok` serta belum membawa telemetri listrik langsung. Untuk adaptasi Power Glitch, antarmuka status perlu diperluas (atau dipetakan) agar memuat status kesehatan MCP3008/INA219 serta pembacaan terkini (`rail_mv`, `bus_mv`, `current_ma`, `power_mw`) bagi OLED dan endpoint JSON SoftAP.

---

## 2. Kontrak Aktual Saat Ini di `blackbox_storage.h` (`CSV v1` — Motion Baseline)

Kontrak di bawah ini adalah kode C aktual yang **sudah terkompilasi dan teruji 9/9 host test** pada `components/blackbox_storage/`:

- **`BB_STORAGE_FORMAT_VERSION = 1U`**, **`BB_STORAGE_MAX_SAMPLES = 2048U`**, **`BB_STORAGE_MAX_EVENT_ID = 0x0FFFFFFFUL`**.
- **`bb_storage_sample_t`:** `timestamp_us`, `offset_ms`, `sensor_id`, `accel_x/y/z_mg`, `gyro_x/y/z_mdps`.
- **`bb_event_record_t`:** `format_version`, `sample_rate_hz`, `event_id`, `trigger_timestamp_us`, `flags`, `pre_event_samples`, `post_event_samples`, `sample_count`, `const bb_storage_sample_t *samples`.
- **Mekanisme Persistensi (Dipertahankan 100%):** Penamaan 8.3 `E<7-hex>.TMP` → `fflush`/`fsync`/`fclose` → `rename` ke `.CSV`, footer `# END_EVENT,count=<N>,crc32=0x<8-HEX>` (IEEE 802.3 `0xEDB88320`), dan API *reader-lease* untuk unduhan HTTP.
