# Kontrak Data Antar-Modul (*Data Contracts*)

> **Peringatan Epistemik:** Bagian 1 menjelaskan **kontrak data Power (`CSV v2` — Target Rekonsiliasi Phase 12B.1)** yang disiapkan untuk persetujuan tim sebelum implementasi di `blackbox_storage` (Phase 12B.2). Bagian 2 menjelaskan **kontrak `CSV v1` Motion aktual** yang saat ini terkompilasi dan teruji di [`components/blackbox_storage/include/blackbox_storage.h`](../../components/blackbox_storage/include/blackbox_storage.h).

---

## 1. Kontrak Data DC Power Glitch (`CSV v2` — Rekonsiliasi Phase 12B.1)

### 1.1 Perbandingan `bb_power_sample_t`: Draft 16-Byte vs Rekomendasi 24-Byte

Draft SRS Phase 12A mengusulkan struct **16-byte** (`timestamp_us`, `rail_mv`, `bus_mv`, `current_ma`, `power_mw`), yang menyisakan **0 bit** untuk validitas sensor, kesegaran/usia data INA219 10 Hz, saturasi ADC, maupun *overflow* daya di atas `65.535 W`. Karena `uint64_t` menuntut *alignment* 8-byte, penambahan 1 byte flag saja pada C standar sudah memaksa `sizeof(bb_power_sample_t)` naik dari `16 B` menjadi `24 B`. Oleh karena itu, Phase 12B.1 merekomendasikan struct **24-byte** ber-alignment alami (`0` padding implisit):

```c
/* Rekomendasi struct 24-byte Phase 12B.1 (belum diimplementasikan di kode C) */
typedef enum {
    BB_POWER_FLAG_NONE          = 0U,
    BB_POWER_FLAG_ADC_VALID     = (1U << 0), /* MCP3008 berhasil dibaca */
    BB_POWER_FLAG_ADC_SATURATED = (1U << 1), /* Raw ADC == 1023 (rail >= 16.17 V) */
    BB_POWER_FLAG_ADC_ERR       = (1U << 2), /* Kegagalan baca SPI MCP3008 */
    BB_POWER_FLAG_INA_VALID     = (1U << 3), /* Pernah ada pembacaan INA219 valid */
    BB_POWER_FLAG_INA_FRESH     = (1U << 4), /* INA219 baru diperbarui pada sampel ini */
    BB_POWER_FLAG_INA_STALE     = (1U << 5), /* Usia INA219 > 200 ms (> 2 siklus 10 Hz) */
    BB_POWER_FLAG_INA_ERR       = (1U << 6), /* Kegagalan I2C INA219 pada siklus terakhir */
    BB_POWER_FLAG_POWER_CLAMPED = (1U << 7)  /* Daya di-clamp (jika melebihi batas) */
} bb_power_sample_flags_t;

typedef struct {
    uint64_t timestamp_us;   /* Monotonic esp_timer_get_time() (8 B, offset 0) */
    int32_t  power_mw;       /* Daya beban 10 Hz dari INA219 dalam mW (4 B, offset 8) */
    uint16_t rail_mv;        /* Tegangan rel 500 Hz dari MCP3008 dalam mV (2 B, offset 12) */
    uint16_t bus_mv;         /* Tegangan bus 10 Hz dari INA219 dalam mV (2 B, offset 14) */
    int16_t  current_ma;     /* Arus beban 10 Hz INA219 mA, signed (+ = V_IN+ -> V_IN-) (2 B, offset 16) */
    uint16_t ina_age_ms;     /* Usia pembacaan INA219 valid terakhir (ms); 0xFFFF = tidak tersedia (2 B, offset 18) */
    uint16_t sample_flags;   /* Bitmask bb_power_sample_flags_t (2 B, offset 20) */
    uint16_t reserved;       /* Diisi 0 (2 B, offset 22) */
} bb_power_sample_t;         /* Total = 24 bytes (_Static_assert == 24) */
```

### 1.2 Perhitungan Memori Eksak (*Static SRAM Budget*)

| Opsi Struktur | Ukuran per Sampel | Ring 500 Sampel (`1.0 s` pre) | Snapshot 1500 Sampel (`3.0 s`) | Ring (500) + Snapshot (1500) | 2× Buffer Penuh (`1500 + 1500`) |
|---|---|---|---|---|---|
| **Draft 16-Byte** | `16 B` | `8,000 B` (`7.81 KiB`) | `24,000 B` (`23.44 KiB`) | `32,000 B` (`31.25 KiB`) | `48,000 B` (`46.88 KiB`) |
| **Rekomendasi 24-Byte** | `24 B` | `12,000 B` (`11.72 KiB`) | `36,000 B` (`35.16 KiB`) | **`48,000 B` (`46.88 KiB`)** | **`72,000 B` (`70.31 KiB`)** |

- Mengalokasikan `500`-slot ring + `1500`-slot snapshot pada struct `24 B` menghabiskan **`48,000 B` (`46.88 KiB`)**, tepat sesuai anggaran `~48 KB` pada SRS. Bahkan jika memakai 2 buffer penuh `1500` slot (`72,000 B`), selisihnya hanya `+24,000 B` (~4.6% dari 512 KB SRAM ESP32-S3).

### 1.3 Aturan Semantik, Validitas, Kesegaran, & Kepemilikan Buffer

1. **Rentang, Polaritas, & Saturasi:**
   - `rail_mv` (`uint16_t`, `0..16,170 mV`): jika nilai mentah MCP3008 `== 1023`, tandai `BB_POWER_FLAG_ADC_SATURATED`; jika SPI gagal, kosongkan `ADC_VALID`, set `ADC_ERR`, dan isi `rail_mv = 0`.
   - `bus_mv` (`uint16_t`, `0..26,000 mV`), `current_ma` (`int16_t`, `-32,768..+32,767 mA`, arah positif $V_{\text{IN+}} \to V_{\text{IN-}}$), dan `power_mw` (`int32_t`, bebas *overflow* `65.535 W`).
2. **Kesegaran & Kegagalan INA219 (Larangan Anggap Valid Diam-Diam):**
   - Data INA219 yang belum pernah berhasil dibaca, gagal I2C, atau timeout **dilarang** dianggap valid: kosongkan `INA_VALID`, set `ina_age_ms = 0xFFFFU`, dan set `INA_ERR` saat error.
   - Pada mode *zero-order hold* 10 Hz (`100 ms`), `INA_FRESH` hanya aktif pada sampel pertama setelah pembacaan INA219 baru (`ina_age_ms = 0`); `ina_age_ms` bertambah setiap `2 ms` dan menandai `INA_STALE` bila `ina_age_ms > 200 ms`.
3. **Monotonisitas Timestamp & Konteks Trigger:**
   - `samples[i].timestamp_us >= samples[i - 1].timestamp_us` wajib dijaga pada seluruh jendela snapshot.
   - Header event menyertakan `trigger_reason` (`UNDERVOLT`, `OVERVOLT`, `OVERCURRENT`, `MANUAL`, `SIMULATED`) dan `trigger_index` (`0..499` jika event terjadi $< 1.0\text{ s}$ pasca-boot; nominal `500`; `offset_ms == 0` tepat pada `trigger_index`).
4. **Kepemilikan Buffer Pre/Post-Trigger:**
   - Core 1 menulis ke *active ring buffer* (`500` sampel) tanpa pernah mengirim pointernya ke Queue. Saat `TRIGGERED`, Core 1 melinierkan isi ring ke *frozen snapshot buffer*, mengisi `1000` sampel *post-event*, lalu mentransfer kepemilikan snapshot ke Writer Task Core 0 hingga `bb_storage_write_power_event()` selesai (`return`).

### 1.4 Skema `CSV v2` Eksplisit (Menjaga Kompatibilitas `CSV v1`)

- Pertahankan **`BB_STORAGE_FORMAT_VERSION = 1U`** (Motion `mg`/`mdps`) agar `9/9` host test `v1` tetap 100% utuh.
- Tambahkan **`BB_STORAGE_FORMAT_VERSION_POWER = 2U`** dengan header:
  - `# format_version=2,schema=power_v1`
  - `# event_id=<id>,sample_rate_hz=500,trigger_timestamp_us=<ts>,trigger_index=<idx>,trigger_reason=0x<hex>,flags=0x<hex>`
  - `# pre_event_samples=<pre>,post_event_samples=<post>,sample_count=<n>`
  - Kolom: `sample_idx,timestamp_us,offset_ms,rail_mv,bus_mv,current_ma,power_mw,ina_age_ms,sample_flags`
  - Footer tetap menggunakan `# END_EVENT,count=<N>,crc32=0x<8-HEX>` (IEEE 802.3).

### 1.5 Tabel Keputusan Kontrak untuk Persetujuan Tim (*Sign-Off*)

| Kategori | Item Keputusan | Posisi / Opsi Terpilih | Status |
|---|---|---|---|
| **Ditetapkan SRS** | Laju akuisisi `500 Hz` MCP3008 (`SPI3_HOST`) + `10 Hz` INA219 (`I2C_NUM_0`) | Wajib (`FR-01`, `FR-02`, `NFR-02`) | Terkunci |
| **Ditetapkan SRS** | Jendela `500` pre (`1.0 s`) + `1000` post (`2.0 s`), `format_if_mount_failed = false`, 12V AFE | Wajib (`FR-03`, `FR-04`, `NFR-04`) | Terkunci |
| **Disetujui Tim** | Transisi ke DC Power Glitch Blackbox, Storage reader-lease (`NFR-05`), & pertahankan `CSV v1` | Disetujui Phase 12A | Disetujui |
| **Usulan Phase 12B.1** | Struct `bb_power_sample_t` **24-byte** (`int32_t power_mw`, `ina_age_ms`, `sample_flags`) + `CSV v2` | Direkomendasikan (mengatasi *overflow* & *staleness*; `48,000 B` ring+snapshot) | **Menunggu Sign-Off** |
| **Usulan Phase 12B.1** | Kontrak `trigger_reason`, `trigger_index` (`< 1.0 s` boot), & kolom CSV `ina_age_ms,sample_flags` | Direkomendasikan sebelum coding `blackbox_storage` `v2` | **Menunggu Sign-Off** |
| **Pertanyaan Terbuka** | Kebijakan *double-trigger* saat Writer sibuk (*Drop + counter* vs *2nd snapshot* `+36 KB`) | Disarankan *Drop + `dropped_events`* untuk determinisme Core 1 | **Terbuka (`Core`)** |
| **Pertanyaan Terbuka** | PIC implementasi `blackbox_adc_spi` & `blackbox_power_i2c`, serta persistensi `event_id` (NVS vs SD scan) | Wajib diputuskan sebelum Phase 12B.2 / 12C | **Terbuka (`Tim`)** |

### 1.6 Kebutuhan Status ke `blackbox_interface`

`bb_interface_status_t` pada workbench saat ini memiliki `imu_i2c_ok` dan `imu_spi_ok` serta belum membawa telemetri listrik langsung. Untuk adaptasi Power Glitch, antarmuka status perlu diperluas (atau dipetakan) agar memuat status kesehatan MCP3008/INA219 serta pembacaan terkini (`rail_mv`, `bus_mv`, `current_ma`, `power_mw`, `sample_flags`) bagi OLED dan endpoint JSON SoftAP.

---

## 2. Kontrak Aktual Saat Ini di `blackbox_storage.h` (`CSV v1` — Motion Baseline)

Kontrak di bawah ini adalah kode C aktual yang **sudah terkompilasi dan teruji 9/9 host test** pada `components/blackbox_storage/`:

- **`BB_STORAGE_FORMAT_VERSION = 1U`**, **`BB_STORAGE_MAX_SAMPLES = 2048U`**, **`BB_STORAGE_MAX_EVENT_ID = 0x0FFFFFFFUL`**.
- **`bb_storage_sample_t`:** `timestamp_us`, `offset_ms`, `sensor_id`, `accel_x/y/z_mg`, `gyro_x/y/z_mdps`.
- **`bb_event_record_t`:** `format_version`, `sample_rate_hz`, `event_id`, `trigger_timestamp_us`, `flags`, `pre_event_samples`, `post_event_samples`, `sample_count`, `const bb_storage_sample_t *samples`.
- **Mekanisme Persistensi (Dipertahankan 100%):** Penamaan 8.3 `E<7-hex>.TMP` → `fflush`/`fsync`/`fclose` → `rename` ke `.CSV`, footer `# END_EVENT,count=<N>,crc32=0x<8-HEX>` (IEEE 802.3 `0xEDB88320`), dan API *reader-lease* untuk unduhan HTTP.
