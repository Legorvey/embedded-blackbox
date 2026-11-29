# AI_CONTEXT.md — Konteks Teknis Proyek Menyeluruh (Model-Agnostic)

> **Cakupan Dokumen:** Seluruh proyek **DC Power Glitch Blackbox** (repositori Git tunggal di akar `Black Box/`, 13 domain `docs/`).  
> **Tujuan:** Memberikan konteks akurat dan netral-model kepada asisten AI mana pun tanpa memerlukan riwayat percakapan sebelumnya.

---

## 1. Hierarki Sumber Kebenaran (*Source of Truth*)

Jika terjadi perbedaan antar-dokumen, ikuti urutan otoritas berikut (tertinggi ke terendah):

1. **Kode Sumber & Header C Aktual (Ter-track di Repositori):**
   - Storage kanonis: `components/blackbox_storage/include/blackbox_storage.h` & `components/blackbox_storage/blackbox_storage.c`
   - Entrypoint starter: `main/main.c`
   - Konfigurasi proyek: `CMakeLists.txt`, `sdkconfig.defaults`
2. **Baseline Arsitektur & Audit Rekayasa Aktif (Phase 12A–12B.1):**
   - `docs/architecture/requirements-and-audit.md` (audit `FR-01`..`FR-08` & `NFR-01`..`NFR-07`, keselamatan 12V, determinisme 500 Hz, kontrak `CSV v2`)
   - `docs/architecture/system-architecture.md`, `docs/architecture/data-contracts.md` (rekonsiliasi `CSV v2` Phase 12B.1), `docs/decisions/architecture-decision-records.md`
3. **Workbench Lokal (*Git-Ignored*, Belum Dipublikasikan ke Git):**
   - Interface & OLED hardened (lokal): `interface_integration_workbench/` (`blackbox_interface`, `bb_oled_ssd1306`; kiriman asli PlatformIO di `blackbox_interface/`)
   - IMU hardened historis (lokal, *superseded*): `imu_integration_workbench/` (`blackbox_imu_spi`, `blackbox_imu_i2c`; kiriman asli di `blackbox_imu_sensors/` dan `blackbox_imu/`)
4. **Suite Uji & Log Bukti Terukur:**
   - Storage `v1` (tracked): `tests/test_blackbox_storage_host.c`, `evidence/phase11-reader-lease-host-test-log.txt` (`9/9` host test PASS), `evidence/build-and-test-log.txt` (clean build `205,056` B)
   - Interface workbench (lokal): `16/16` *mocked* host test PASS, build gabungan historis `920,076` B
   - IMU workbench historis (lokal): `9/9` *mocked* host test PASS, ELF link ESP-IDF `v5.4.4` PASS

---

## 2. Matriks Ketersediaan Modul & Kepemilikan Tim (Phase 12A)

| Modul | Pemilik / Provenance | Lokasi Sumber Terbaru | Status Kode | Verifikasi Terukur |
|---|---|---|---|---|
| `blackbox_storage` | **Aditya** (Terkonfirmasi) | `components/blackbox_storage/` (tracked) | `IMPLEMENTED (v1)` / `REQUIRES_ADAPTATION (v2 Power)` | `9/9` host test PASS (`v1`), cross-compile `162,760` B `0 warnings`, clean build `205,056` B |
| `blackbox_adc_spi` (MCP3008) | **`TBD`** | *Belum ada direktori* | `PLANNED / NOT IMPLEMENTED` | Tidak ada |
| `blackbox_power_i2c` (INA219) | **`TBD`** | *Belum ada direktori* | `PLANNED / NOT IMPLEMENTED` | Tidak ada |
| `blackbox_interface` & `bb_oled_ssd1306` | **Fakih** (Terkonfirmasi) | `interface_integration_workbench/` (*local-only, git-ignored*) | `HARDENED (Workbench)` — butuh adaptasi JSON/OLED Power | `16/16` *mocked* host test PASS, build gabungan historis `920,076` B |
| `blackbox_core` | **Trialdy** (Terkonfirmasi, sumber belum tersedia di workspace) | *Belum ada direktori* | `PLANNED / NOT IMPLEMENTED` | Tidak ada |
| `blackbox_imu_spi` & `blackbox_imu_i2c` | **Abraham** & **Dzikra** *(kepenulisan personal & lisensi pending)* | `imu_integration_workbench/` (*hardened*); asli di `blackbox_imu_sensors/` & `blackbox_imu/` (*local-only, git-ignored*) | `LEGACY_MOTION_ONLY` / `REQUIRES_AUTHORIZATION` (arsitektur Motion) | `9/9` *mocked* host test PASS (workbench) |

> **Peringatan Kritis:** Salinan `blackbox_storage` lama di `blackbox_imu_sensors/components/blackbox_storage/` adalah salinan usang dan **dilarang** dipakai. Selalu gunakan `components/blackbox_storage/`.

---

## 3. Ringkasan Kontrak Teknis Kritis

- **Target & Framework:** `esp32s3`, **ESP-IDF v5.4.4**, bahasa **C**, `CONFIG_FREERTOS_HZ=1000`, `CONFIG_FATFS_FS_LOCK=16`, `CONFIG_ESP_MAIN_TASK_STACK_SIZE=6144`.
- **Arsitektur Aktif (DC Power Glitch Blackbox):**
  - **MCP3008 (SPI3_HOST, $\le 1\text{ MHz}$, 500 Hz / 2 ms)** membaca rel `12V DC` via pembagi `10:49` ($R_1=39\text{ k}\Omega, R_2=10\text{ k}\Omega$, `100 nF`, clamp `3.3V`) di Core 1.
  - **INA219 (`I2C_NUM_0`, `0x40`, 3.3V, 10 Hz / 100 ms)** membaca `bus_mv`, `current_ma`, `power_mw` (integer-only) di Core 0 bersama **SSD1306 (`0x3C`)** di bawah Mutex I2C ($\le 20\text{ ms}$).
  - **Capture Window:** `500` pre-event (`1.0 s`) + `1000` post-event (`2.0 s`) = `1500` sampel (`~24,000 B` per buffer, `~48 KB` untuk ring + snapshot).
  - **Skema Storage:** `CSV v1` (`mg`/`mdps`) tetap dipertahankan di `components/blackbox_storage/`; usulan skema Power memakai **`CSV v2`** (`BB_STORAGE_FORMAT_VERSION_POWER = 2U`, struct 16-byte `bb_power_sample_t`).
- **Gerbang Keselamatan & Audit Phase 12A:**
  - `format_if_mount_failed` wajib `false`.
  - **Dilarang** menguji beban $3.0\text{ A}$ pada resistor seri `1–2.2 ohm 5 W` ($P = 19.8\text{ W} \gg 5\text{ W}$); wajib *current-limited bench supply* atau resistor $\ge 25\text{ W}$. **Dilarang** eksperimen tegangan jala-jala AC.
  - **Bus & Pinout:** Seluruh pin fisik masih `TBD` / `UNVERIFIED ON HARDWARE`. `SPI2_HOST` untuk microSD, `SPI3_HOST` untuk MCP3008, `I2C_NUM_0` untuk INA219 + SSD1306.
