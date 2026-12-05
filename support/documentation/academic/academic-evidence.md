# Academic Submission Evidence — ESP32-S3 Motion Event Black Box

> **Document Purpose:** Consolidated, factually verified academic evidence extracted from the reconciled `feat/monorepo` baseline (`df9e848`, integrated Trialdy upstream `7b51c3857a89079f9fefc0751bccc0f972038fef`).  
> **Epistemic Policy:** Every specification and result is tagged as **Hardware-Confirmed**, **Build Configuration**, **Host-Verified**, or **Design Target**. Physical integrated runtime on ESP32-S3 hardware remains **`UNVERIFIED ON HARDWARE`**.

---

## 1. Academic Project Identity

- **Official Project Title:** ESP32-S3 Motion Event Black Box (*Deterministic Pre/Post-Event Motion Data Recorder with Atomic SD Storage, Dual-IMU Acquisition, and Wi-Fi/OLED Telemetry*).
- **Problem Statement:** Standard data loggers either poll continuously at low rates (wasting storage and missing transient events) or drop data during flash/SD write latency. Conversely, naive event loggers lose the pre-trigger context needed to diagnose the root cause of a mechanical shock or motion anomaly, and risk filesystem corruption if power fails mid-write.
- **Project Objectives:**
  1. Acquire synchronized dual-IMU 6-axis motion telemetry (acceleration in $\text{mg}$ and angular rate in $\text{mdps}$) at a combined nominal rate of $200\text{ records/s}$ ($100\text{ Hz}$ per IMU).
  2. Maintain a deterministic, allocation-free pre-event ring buffer in Octal PSRAM capable of retaining $5.0\text{ s}$ pre-event + trigger + $5.0\text{ s}$ post-event ($2001$ records) without partial-record corruption.
  3. Detect motion anomalies using configurable threshold, hysteresis, and consecutive trigger streak logic, then atomically persist event windows to microSD (`.TMP` $\rightarrow$ `.CSV`) with IEEE 802.3 CRC-32 integrity footers.
  4. Provide local OLED status telemetry and a Wi-Fi SoftAP HTTP portal with reader-lease concurrency protection so CSV downloads never collide with active SD writes.
- **Practical Application:** Post-incident motion/impact forensics for robotics, autonomous vehicles, industrial machinery, and portable equipment diagnostics.
- **Team Members & Actual Contribution Responsibilities:**
  - **Trialdy** (`trialdy/main` `7b51c38`): Core architect, upstream hardware integrator, `blackbox_core` & LwRB integration, FreeRTOS dual-core orchestration (`main/`), `test_sd/` & `test_hw/` diagnostics.
  - **Aditya** (`e8e99b2`): `blackbox_storage` (atomic `.TMP` $\rightarrow$ `.CSV` writer, IEEE 802.3 CRC-32, reader-lease, `format_if_mount_failed=false`).
  - **Abraham**: `blackbox_imu_spi` (native BMI160 SPI3 driver + hardened ADXL345 legacy) and `blackbox_imu_i2c` adaptation.
  - **Dzikra**: `blackbox_imu_i2c` (hardened MPU6050 I2C driver adapted to Core).
  - **Fakih**: `blackbox_interface` (Wi-Fi SoftAP, bounded HTTP download portal, SSD1306 128x32 OLED telemetry).
- **Documented Course / Institution Identity:**
  - **Institution:** Universitas Padjadjaran (UNPAD) — documented in `components/blackbox_storage/include/blackbox_storage.h` (`Embedded Event Black Box Team (UNPAD)`) and workspace path (`Sistem Tertanam`).
  - **Course:** *Sistem Tertanam* (Embedded Systems).
  - *Note:* Student IDs, lecturer names, and formal grading rubrics are **not** documented in the repository and are omitted.

---

## 2. Technical Specifications

| Subsystem / Parameter | Exact Value | Epistemic Status | Source Reference |
|---|---|---|---|
| **MCU** | ESP32-S3-WROOM-1-N16R8 | **Build Configuration** / **Hardware-Confirmed** | [`sdkconfig.defaults`](../../sdkconfig.defaults), [`main/board_config.h`](../../main/board_config.h) |
| **Flash** | 16 MB Quad Flash (`CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y`), custom 2 MB factory app partition (`partitions.csv`) | **Build Configuration** | [`sdkconfig.defaults`](../../sdkconfig.defaults) |
| **PSRAM** | 8 MB Octal PSRAM @ 80 MHz (`CONFIG_SPIRAM_MODE_OCT=y`, `CONFIG_SPIRAM_SPEED_80M=y`, `CONFIG_SPIRAM_ALLOW_BSS_SEG_EXTERNAL_MEMORY=y`) | **Build Configuration** | [`sdkconfig.defaults`](../../sdkconfig.defaults) |
| **IMU 1 (SPI3)** | Bosch BMI160 4-wire SPI (3.3 V, Mode 0, `SPI3_HOST`, 2 MHz) | **Hardware-Confirmed** (pinout) / **Build Configuration** | [`main/board_config.h`](../../main/board_config.h) |
| **IMU 2 (I2C0)** | GY-521 MPU6050 (3.3 V, `I2C_NUM_0`, 100 kHz, addr `0x68`, `AD0=GND`; accepts `WHO_AM_I` `0x68` and `0x70..0x75`) | **Build Configuration** (`test_hw` noted I2C bus issues in `47daa58`) | [`main/board_config.h`](../../main/board_config.h), [`components/blackbox_imu_i2c/blackbox_imu_i2c.c`](../../components/blackbox_imu_i2c/blackbox_imu_i2c.c) |
| **microSD Storage** | v474 microSD module (VCC = 5 V, 3.3 V SPI logic, `SPI2_HOST`, 4 MHz breadboard-safe clock, FATFS strict 8.3 `CONFIG_FATFS_LFN_NONE=y`, `format_if_mount_failed=false`) | **Build Configuration** (`UNVERIFIED ON HARDWARE` for physical card) | [`main/board_config.h`](../../main/board_config.h), [`sdkconfig.defaults`](../../sdkconfig.defaults) |
| **OLED Display** | SSD1306 0.91" 128x32 OLED (3.3 V, `I2C_NUM_1`, addr `0x3C`, `BB_ENABLE_OLED=1`) | **Build Configuration** | [`main/board_config.h`](../../main/board_config.h) |
| **GPIO Mapping (SPI2 SD)** | `MOSI=GPIO11`, `MISO=GPIO13`, `SCLK=GPIO12`, `CS=GPIO10` | **Build Configuration** | [`main/board_config.h`](../../main/board_config.h#L21-L26) |
| **GPIO Mapping (SPI3 BMI160)** | `MOSI=GPIO5`, `MISO=GPIO7`, `SCLK=GPIO6`, `CS=GPIO4` | **Build Configuration** | [`main/board_config.h`](../../main/board_config.h#L30-L35) |
| **GPIO Mapping (I2C0 MPU6050)** | `SDA=GPIO17`, `SCL=GPIO18` | **Build Configuration** | [`main/board_config.h`](../../main/board_config.h#L38-L42) |
| **GPIO Mapping (I2C1 OLED)** | `SDA=GPIO1`, `SCL=GPIO2` | **Build Configuration** | [`main/board_config.h`](../../main/board_config.h#L45-L49) |
| **Sample Rates** | `100 Hz` per IMU (`10 ms` period); BMI160 task offset `+5 ms` from MPU6050; combined nominal `200 records/s` | **Design Target** / **Build Configuration** | [`main/board_config.h`](../../main/board_config.h#L55-L83) |
| **Trigger Thresholds** | `BB_TRIG_HIGH_MG = 2000` ($2.0\text{ g}$), `BB_TRIG_LOW_MG = 1200` ($1.2\text{ g}$ rearm hysteresis), `BB_TRIG_STREAK = 3` consecutive samples | **Build Configuration** | [`main/board_config.h`](../../main/board_config.h#L60-L62) |
| **Capture Window & Capacity** | `BB_PRE_COUNT = 1000`, `1` trigger, `BB_POST_COUNT = 1000` $\rightarrow$ `BB_EVENT_CAPACITY = 2001` records ($5.0\text{ s} + 5.0\text{ s}$ at $200\text{ rec/s}$; halved to `500+1+500` in single-IMU mode); `BB_MAX_POST_US = 6500000ULL` ($6.5\text{ s}$ deadline); `BB_STORAGE_MAX_SAMPLES = 2048` | **Build Configuration** / **Host-Verified** | [`main/board_config.h`](../../main/board_config.h#L56-L63), [`main/main.c`](../../main/main.c#L83-L88) |
| **CSV Schema & Units** | CSV v1 (`BB_STORAGE_FORMAT_VERSION = 1`), 8.3 filename `E0000001.CSV` (`BB_STORAGE_MAX_EVENT_ID = 0x0FFFFFFF`). Columns: `timestamp_us` ($\mu\text{s}$), `offset_ms` ($\text{ms}$), `sensor_id` (`1`=MPU6050, `2`=BMI160/ADXL345), `accel_x_mg`, `accel_y_mg`, `accel_z_mg` ($\text{mg}$), `gyro_x_mdps`, `gyro_y_mdps`, `gyro_z_mdps` ($\text{mdps}$) | **Host-Verified** | [`components/blackbox_storage/include/blackbox_storage.h`](../../components/blackbox_storage/include/blackbox_storage.h#L50-L120) |
| **CRC-32** | IEEE 802.3 polynomial `0xEDB88320`, computed over little-endian binary sample fields (`timestamp_us`, `offset_ms`, `sensor_id`, `accel_*_mg`, `gyro_*_mdps`) | **Host-Verified** | [`components/blackbox_storage/blackbox_storage.c`](../../components/blackbox_storage/blackbox_storage.c#L417-L465) |
| **Wi-Fi & HTTP** | SoftAP SSID `"BlackBox_ESP32S3"`, Password `"blackbox123"`, IP `192.168.4.1`; HTTP endpoints `/` (dashboard) and `/download` (bounded CSV download with reader-lease) | **Build Configuration** (`UNVERIFIED ON HARDWARE`) | [`components/blackbox_interface/blackbox_interface.c`](../../components/blackbox_interface/blackbox_interface.c#L17-L240) |

---

## 3. System Architecture

### 3.1 Complete System Block Diagram

```mermaid
flowchart LR
    BMI["BMI160 (SPI3, GPIO 4/5/6/7, 2 MHz)"] -->|"100 Hz (+5 ms offset)"| Q_SAMP["q_samples (32 x 40B)"]
    MPU["MPU6050 (I2C0, GPIO 17/18, 100 kHz)"] -->|"100 Hz"| Q_SAMP
    Q_SAMP --> CORE["Core 1: core_fsm_task (Prio 10)<br/>LwRB History + Trigger FSM"]
    CORE -->|"q_write_req (Frozen Event)"| WRITER["Core 0: app_storage_task (Prio 6)<br/>Atomic .TMP -> .CSV + CRC32"]
    WRITER -->|"q_write_done (Completion Token)"| CORE
    WRITER <-->|"SPI2 (GPIO 10/11/12/13, 4 MHz)"| SD["microSD v474 (FAT32)"]
    SD <-->|"Reader-Lease"| IFACE["Core 0: blackbox_interface<br/>Wi-Fi SoftAP + HTTP + SSD1306 OLED (I2C1)"]
```

### 3.2 FreeRTOS Dual-Core Scheduling & Task Table

| Task | Core | Priority | Period / Trigger | Stack Size | Responsibility |
|---|---|---|---|---|---|
| `core_fsm_task` | Core 1 | 10 | Event-driven (`q_samples`, `10 ms` tick wait) | `4096 B` | Sole monotonic clock authority, LwRB history, trigger FSM, event freeze |
| `app_bmi_task` | Core 1 | 9 | `10 ms` (`100 Hz`, `+5 ms` phase offset) | `3072 B` | Read BMI160 over SPI3, push to `q_samples` |
| `app_mpu_task` | Core 1 | 8 | `10 ms` (`100 Hz`) | `3072 B` | Read MPU6050 over I2C0, push to `q_samples` |
| `app_storage_task` | Core 0 | 6 | Blocking wait on `q_write_req` | `8192 B` | Write frozen event to `.TMP`, `fsync`, rename to `.CSV`, return token |
| `blackbox_interface` (HTTP/OLED) | Core 0 | System / `2 Hz` OLED | Wi-Fi SoftAP + HTTP server + `500 ms` UI push | `6144 B` main | Serve `/` and `/download` with reader-lease; update SSD1306 OLED |

### 3.3 Core FSM & Event Capture Sequence

```mermaid
stateDiagram-v2
    [*] --> BB_STATE_MONITORING
    BB_STATE_MONITORING --> BB_STATE_POST_CAPTURE : "Streak >= 3 samples >= 2000 mg"
    BB_STATE_POST_CAPTURE --> BB_STATE_EVENT_READY : "post_filled == post_count OR max_post_us (6.5s) timeout"
    BB_STATE_EVENT_READY --> BB_STATE_EVENT_LEASED : "bb_take_event() -> q_write_req"
    BB_STATE_EVENT_LEASED --> BB_STATE_MONITORING : "bb_complete(token) via q_write_done"
```

```mermaid
sequenceDiagram
    participant IMU as "app_bmi_task / app_mpu_task (Core 1)"
    participant FSM as "core_fsm_task (Core 1)"
    participant WR as "app_storage_task (Core 0)"
    participant SD as "microSD FATFS"

    IMU->>FSM: "bb_sample_t via q_samples"
    FSM->>FSM: "lwrb_overwrite_records() in PSRAM"
    Note over FSM: "3 consecutive samples >= 2000 mg"
    FSM->>FSM: "Freeze pre-event + collect 1000 post samples"
    FSM->>WR: "bb_write_req_t (job + event_id) via q_write_req"
    WR->>SD: "Write E0000001.TMP + CRC32 footer"
    WR->>SD: "fflush() + fsync() + rename(.TMP -> .CSV)"
    WR->>FSM: "bb_write_done_t (token + result) via q_write_done"
    FSM->>FSM: "bb_complete() -> return to MONITORING"
```

### 3.4 HTTP Download Sequence & Fault/Degraded Behavior

```mermaid
sequenceDiagram
    participant Client as "Wi-Fi Client (192.168.4.1)"
    participant HTTP as "blackbox_interface (Core 0)"
    participant STOR as "blackbox_storage"

    Client->>HTTP: "GET /download?file=E0000001.CSV"
    HTTP->>STOR: "Acquire Reader-Lease (max 15 slots)"
    STOR-->>HTTP: "Lease granted"
    HTTP->>Client: "Stream CSV chunks"
    HTTP->>STOR: "Release Reader-Lease"
```

- **Degraded / Fault Behavior:**
  - **No-SD / Mount Failure:** `format_if_mount_failed` is strictly `false`. If microSD is absent or mount fails, `s_sd_ok = false`, interface state transitions to `BB_STATE_FAULT`, and acquisition continues in RAM without corrupting media.
  - **Single-IMU Failure:** If one IMU stops producing samples for `500 ms` (`BB_IMU_FAULT_TIMEOUT_US`), it is marked offline; in single-IMU mode, `init_core_for_topology()` halves `pre_count`/`post_count` to `500`/`500` so the window remains ~`5s + 5s`.
  - **Post-Capture Timeout:** If a sensor stalls during `BB_STATE_POST_CAPTURE`, `BB_MAX_POST_US` (`6.5 s`) forces event freeze and persistence with available data.

---

## 4. Implementation Methodology

- **`blackbox_core` (`components/blackbox_core/`):** Allocation-free C11 state machine. Uses **LwRB** (`vendor/lwrb/lwrb_ex.c`) with `lwrb_overwrite_records()` so full-ring overwrites evict whole `40 B` `bb_sample_t` records. `s_history_mem` (`40,041 B`) and `s_event_buf` (`80,040 B`) are placed in Octal PSRAM via `EXT_RAM_BSS_ATTR`.
- **`blackbox_storage` (`components/blackbox_storage/`):** Uses ESP-IDF `esp_vfs_fat_sdspi_mount()` with `SPI2_HOST`. Writes to `E<7-hex>.TMP`, computes IEEE 802.3 CRC-32 (`0xEDB88320`) over binary sample fields, calls `fflush()` + `fsync()`, and atomically renames `.TMP` to `.CSV`. Implements a bounded reader-lease (`BB_STORAGE_MAX_READER_SLOTS = 15`) and boot-time event ID continuity scan (`bb_storage_find_max_event_id()`).
- **`blackbox_imu_spi` (`components/blackbox_imu_spi/`):** Native BMI160 driver on `SPI3_HOST` (`2 MHz`, Mode 0) using ESP-IDF `spi_master`.
- **`blackbox_imu_i2c` (`components/blackbox_imu_i2c/`):** Hardened MPU6050 driver on `I2C_NUM_0` (`100 kHz`) using ESP-IDF `driver/i2c_master.h`. Performs `PWR_MGMT_1 = 0x80` reset before wake and accepts `WHO_AM_I` `0x68` and compatible `0x70..0x75`.
- **`blackbox_interface` (`components/blackbox_interface/`):** Uses `esp_wifi` SoftAP (`BlackBox_ESP32S3`), `esp_http_server` (`/` and `/download`), and `I2C_NUM_1` SSD1306 128x32 OLED refreshed at `2 Hz` (`BB_UI_PUSH_PERIOD_US = 500000LL`) under an internal spinlock.
- **Synchronization:** Static FreeRTOS queues (`StaticQueue_t` for `q_samples`, `q_write_req`, `q_write_done`) eliminate heap fragmentation.

---

## 5. Verified Results

| Verification Target | Scope & Command | Result | Status / Notes |
|---|---|---|---|
| **Core LwRB Host** | `components/blackbox_core/tests/test_lwrb.c` (via `tests/run_tests.ps1`) | **PASS** | Whole-record overwrite verified |
| **Core FSM Host** | `components/blackbox_core/tests/test_core.c` (via `tests/run_tests.ps1`) | **PASS** | Trigger streak, hysteresis, frozen ownership, timeout |
| **Storage Host** | `components/blackbox_storage/tests/test_blackbox_storage_host.c` (via `tests/run_tests.ps1` with `-D__USE_MINGW_ANSI_STDIO=1`) | **11/11 PASS** | CSV v1, CRC-32, fault injection, reader-lease, event ID continuity |
| **Retired Phase 15 Host Suites** | `test_contracts_host.c`, `test_core_fsm_host.c`, `test_bmi160_e2e_host.c`, `test_blackbox_interface_host.c`, `test_oled_ssd1306_host.c`, `test_mpu6050_i2c_host.c`, `test_bmi160_spi_host.c` | **EXCLUDED / RETIRED** | Not applicable to reconciled `7b51c38` baseline |
| **ESP-IDF v5.4.4 Native Build (Before PSRAM Fix)** | `idf.py build` with stale `4MB` `sdkconfig` | **PASS** | Image `931,140 B`; D/IRAM `325,287 / 341,760 B` (`95.18%` used); IRAM `16,383 / 16,384 B` |
| **ESP-IDF v5.4.4 Native Build (After PSRAM Fix)** | `idf.py build` from `sdkconfig.defaults` (`16MB` Flash, `8MB` Octal PSRAM) | **PASS** | Image `939,460 B` (`55%` app partition free); D/IRAM `121,307 / 341,760 B` (`35.5%` used, `220,453 B` free); `200,121 B` (`s_event_buf`, `s_writer_samples`, `s_history_mem`) in `.ext_ram.bss` |
| **Trialdy `test_sd/` & `test_hw/`** | Standalone diagnostic projects | **Pre-reconciliation only** | Reported against Trialdy's pre-migration baseline; physical SD card was reported unavailable during latest team test, and I2C transaction failure was noted in `47daa58` |
| **Integrated ESP32-S3 Hardware Runtime** | Full dual-IMU + SD + OLED + SoftAP + HTTP download | **`UNVERIFIED ON HARDWARE`** | Physical bring-up, WCET, free heap, and stack HWM not yet measured |

---

## 6. User Operation

Verified against [`main/main.c`](../../main/main.c), [`main/board_config.h`](../../main/board_config.h), [`components/blackbox_interface/blackbox_interface.c`](../../components/blackbox_interface/blackbox_interface.c), and [`README.md`](../../README.md):

1. **SD Card Installation:** Insert a FAT32-formatted microSD card into the v474 module (`SPI2_HOST`) **before** powering on. (`format_if_mount_failed` is `false`; unformatted cards will not be auto-formatted).
2. **Powering On:** Connect power to the ESP32-S3-WROOM-1-N16R8. The firmware waits `5000 ms` (`BB_BOOT_LOG_DELAY_MS`) for USB-Serial/JTAG enumeration, initializes I2C/SPI buses, mounts `/sdcard`, scans existing `E*.CSV` files for event ID continuity, and starts FreeRTOS tasks + Wi-Fi SoftAP.
3. **Reading OLED Status:** The 128x32 SSD1306 OLED (`0x3C` on `I2C_NUM_1`) updates at `2 Hz` showing system state (`BOOT`, `IDLE`, `RECORDING`, `FAULT`), sensor/SD health, event count, and SoftAP IP (`AP:192.168.4.1`).
4. **Wi-Fi Connection & HTTP Dashboard:** Connect a client to SSID **`BlackBox_ESP32S3`** using password **`blackbox123`**. Open a browser to **`http://192.168.4.1/`**.
5. **Triggering an Event:** Apply a mechanical shock/acceleration $\ge 2000\text{ mg}$ ($2.0\text{ g}$) sustained for at least `3` consecutive samples (`BB_TRIG_STREAK = 3`). The OLED/dashboard transitions to `RECORDING` while `1000` post-event samples are captured and written atomically to `/sdcard/E0000001.CSV`.
6. **Downloading CSV:** On `http://192.168.4.1/`, select `/download` for the target `E*.CSV` file. The reader-lease mechanism safely streams the file without colliding with background writes.
7. **Operation Without SD Media:** If no microSD card is present or mount fails, `sd_ok` is `false` and the system enters `BB_STATE_FAULT` on OLED/HTTP while continuing RAM-only ring buffering.
8. **Troubleshooting:**
   - *Stale `sdkconfig` D/IRAM overflow:* Verify `CONFIG_SPIRAM_ALLOW_BSS_SEG_EXTERNAL_MEMORY=y` and `CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y` in `sdkconfig`; if missing, delete `sdkconfig` and run `idf.py reconfigure`.
   - *SD Mount Failed:* Verify FAT32 format, 5 V VCC on v474, and `SPI2_HOST` wiring (`MOSI=11, MISO=13, SCLK=12, CS=10`).

---

## 7. Academic Discussion

- **Engineering Significance:** Demonstrates deterministic, allocation-free pre/post-event black-box recording on a dual-core microcontroller by decoupling real-time sensor acquisition (Core 1) from high-latency FATFS/Wi-Fi I/O (Core 0).
- **Key Design Decisions:**
  - *Octal PSRAM `.ext_ram.bss` Placement:* Moving `200,121 B` of capture/staging buffers to 8 MB Octal PSRAM reduced internal D/IRAM usage from `95.18%` to `35.5%`, preventing stack/heap starvation.
  - *Whole-Record LwRB Overwrite:* `lwrb_overwrite_records()` guarantees atomic 40-byte record boundaries in the rolling history buffer.
  - *Atomic `.TMP` $\rightarrow$ `.CSV` + CRC-32:* Prevents half-written CSV files on power loss and enables offline integrity verification.
- **Real-Time Scheduling Targets vs. Observed Measurements:** `100 Hz` per IMU (`10 ms` period, `+5 ms` phase offset) and `6.5 s` post-capture deadline are **design targets**; actual physical jitter, WCET, and stack high-water marks remain **`UNVERIFIED ON HARDWARE`**.
- **Advantages & Limitations:** Strong memory safety (static queues, no runtime heap churn) and fault isolation (separate SPI2/SPI3 and I2C0/I2C1 buses). Limitations include unverified physical hardware integration and retired Phase 15 peripheral host mocks.
- **Future Improvements:** Physical hardware acceptance testing (`test_sd`, `test_hw`, full E2E), runtime trigger-sensor failover, and hardware FIFO timestamping.

---

## 8. Assets and References

### Repository Paths for Academic Deliverables
- **Architecture & Concept Diagrams:** [`docs/assets/hero-banner.svg`](../assets/hero-banner.svg), [`docs/assets/glitch-waveform-concept.svg`](../assets/glitch-waveform-concept.svg) *(historical concept)*
- **Verification & Build Logs:** [`UPSTREAM_SYNC.md`](../../UPSTREAM_SYNC.md), [`docs/verification/verification-status.md`](../verification/verification-status.md)
- **Key Source Files for Academic Excerpts:**
  - [`main/board_config.h`](../../main/board_config.h), [`main/app_tasks.h`](../../main/app_tasks.h), [`main/main.c`](../../main/main.c)
  - [`components/blackbox_core/include/blackbox_core.h`](../../components/blackbox_core/include/blackbox_core.h)
  - [`components/blackbox_storage/include/blackbox_storage.h`](../../components/blackbox_storage/include/blackbox_storage.h), [`components/blackbox_storage/blackbox_storage.c`](../../components/blackbox_storage/blackbox_storage.c)
  - [`components/blackbox_interface/include/blackbox_interface.h`](../../components/blackbox_interface/include/blackbox_interface.h), [`components/blackbox_interface/blackbox_interface.c`](../../components/blackbox_interface/blackbox_interface.c)
  - [`sdkconfig.defaults`](../../sdkconfig.defaults)
- **Component Datasheets / Official Docs Index:** [`docs/references/datasheets-and-official-docs.md`](../references/datasheets-and-official-docs.md)

### Scientific Research Keywords (for Journal Search)
- `"ESP32-S3" "FreeRTOS" "dual-core" "real-time" "data logger"`
- `"IMU" "BMI160" "MPU6050" "ring buffer" "pre-trigger" "post-trigger"`
- `"embedded black box" "event data recorder" "FAT32" "atomic write" "CRC32"`
- `"Wi-Fi SoftAP" "embedded HTTP server" "PSRAM" "deterministic"`

*(No journal citations or DOIs are fabricated here.)*

---

## 9. Missing Information

The following items are genuinely missing from the repository and are required to finalize the academic deliverables:

1. **Academic Metadata:** Student IDs (NIM), lecturer/supervisor names, exact course code, and faculty/department name.
2. **Visual Assets:** Physical prototype photographs, wiring/schematic diagrams (KiCad/Fritzing/EasyEDA) for the ESP32-S3 + BMI160 + MPU6050 + v474 SD + SSD1306 assembly.
3. **Physical Hardware Evidence (`UNVERIFIED ON HARDWARE`):**
   - Physical microSD v474 mount and `E*.CSV` write/CRC-32 verification.
   - Physical shock-trigger E2E capture, OLED display photos, and SoftAP `192.168.4.1` HTTP download verification.
   - Runtime measurements: actual IMU sampling rates, drop counts, SD write latency, minimum free heap, and FreeRTOS task stack high-water marks.
4. **Demo Video URL:** Recorded prototype demonstration video link for the PDF deliverable.
5. **Journal References:** Peer-reviewed national/international journal papers selected using the keywords in Section 8.
