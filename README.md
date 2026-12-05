<div align="center">

<img src="support/documentation/assets/project-mark.svg" alt="Motion Event Black Box" width="84" height="84" />

# Motion Event Black Box

**Dual-IMU Event Recorder for ESP32-S3**

Continuous pre-trigger ring buffering, threshold-streak motion capture, microSD CSV persistence with CRC-32 footers, and local Wi-Fi/OLED telemetry.

[![Target](https://img.shields.io/badge/MCU-ESP32--S3-0F172A?style=flat-square)](#technical-specifications)
[![Framework](https://img.shields.io/badge/ESP--IDF-v5.4.4-1E293B?style=flat-square)](#build-and-run)
[![Language](https://img.shields.io/badge/Language-C11-334155?style=flat-square)](#repository-structure)
[![RTOS](https://img.shields.io/badge/RTOS-FreeRTOS-0284C7?style=flat-square)](#freertos-scheduling)
[![Sensors](https://img.shields.io/badge/Sensors-Dual%20IMU-0369A1?style=flat-square)](#hardware-and-wiring)
[![Host Tests](https://img.shields.io/badge/Host%20Tests-PASS%20(Core%2FLwRB%2FStorage)-B45309?style=flat-square)](#engineering-results)

[Specifications](#technical-specifications) · [Hardware](#hardware-and-wiring) · [Architecture](#system-architecture) · [Build](#build-and-run) · [Testing](#testing-and-reproducibility) · [Results](#engineering-results)

</div>

---

## What This Project Does

When a mechanical shock, collision, or sudden vibration occurs, the measurements immediately preceding the trigger are often as important as the impact itself. A naive threshold logger that only starts recording after a shock misses the lead-up, while continuous raw logging wastes storage and risks corrupting files if power is lost mid-write.

The **Motion Event Black Box** addresses this by:

1. **Continuous monitoring** of two 6-axis inertial measurement units (MPU6050 on I2C0 and BMI160 on SPI3) at a nominal 100 Hz per sensor (200 combined records/s).
2. **Rolling pre-event history** in an allocation-free LwRB ring buffer placed in Octal PSRAM, retaining up to 1000 records (~5.0 s nominal) before any trigger.
3. **Motion detection** using acceleration magnitude, a 2000 mg high threshold, a 1200 mg rearm hysteresis threshold, and a three-sample consecutive streak on the selected trigger source.
4. **Frozen event capture** that locks the pre-event window, appends 1000 post-trigger records (~5.0 s nominal, bounded by a 6.5 s timeout), and hands immutable ownership of the 2001-record buffer to a dedicated storage writer.
5. **Persistent CSV storage** on microSD (`.TMP` to `.CSV` rename after `fflush()` and `fsync()`, with an IEEE 802.3 CRC-32 footer).
6. **Local Wi-Fi and OLED access** via an ESP32-S3 SoftAP HTTP portal (`http://192.168.4.1/`) with reader-lease download protection and a 128x32 SSD1306 status display.

> This is an academic embedded systems prototype developed for university coursework. It is not a certified automotive, aviation, or safety-critical event data recorder.

---

## Prototype

The hardware prototype is built around an **ESP32-S3-WROOM-1-N16R8** development board wired on a breadboard/jumper harness to four peripherals:

- **Bosch BMI160** 6-axis IMU module on `SPI3_HOST` (3.3 V).
- **GY-521 MPU6050** 6-axis IMU module on `I2C_NUM_0` (3.3 V, `AD0 = GND`, address `0x68`).
- **v474 microSD** module on `SPI2_HOST` (5 V `VCC` supply with 3.3 V SPI logic).
- **SSD1306 0.91" 128x32 OLED** display on `I2C_NUM_1` (3.3 V, address `0x3C`).

Prototype photographs and final verified wiring schematics are not yet tracked in this repository. Earlier breadboard photos taken before the v474 microSD module replacement and older schematic drafts are omitted to avoid presenting superseded wiring as final.

---

## Technical Specifications

All parameters below are verified against [`main/board_config.h`](main/board_config.h), [`sdkconfig.defaults`](sdkconfig.defaults), [`blackbox_core/include/blackbox_core.h`](blackbox_core/include/blackbox_core.h), [`blackbox_storage/include/blackbox_storage.h`](blackbox_storage/include/blackbox_storage.h), and [`blackbox_interface/blackbox_interface.c`](blackbox_interface/blackbox_interface.c).

| Parameter | Value / Configuration | Source |
|---|---|---|
| **Target MCU** | ESP32-S3-WROOM-1-N16R8 (dual-core Xtensa LX7) | [`sdkconfig.defaults`](sdkconfig.defaults) |
| **Flash** | 16 MB Quad Flash, custom 2 MB factory app partition | [`sdkconfig.defaults`](sdkconfig.defaults), [`partitions.csv`](partitions.csv) |
| **PSRAM** | 8 MB Octal PSRAM @ 80 MHz (`CONFIG_SPIRAM_ALLOW_BSS_SEG_EXTERNAL_MEMORY=y`) | [`sdkconfig.defaults`](sdkconfig.defaults) |
| **IMU 1 (SPI)** | Bosch BMI160, 4-wire SPI Mode 0, 2 MHz (`SPI3_HOST`) | [`main/board_config.h`](main/board_config.h) |
| **IMU 2 (I2C)** | GY-521 MPU6050, 100 kHz (`I2C_NUM_0`, addr `0x68`, `WHO_AM_I` `0x68` or `0x70..0x75`) | [`main/board_config.h`](main/board_config.h) |
| **Storage** | microSD v474, `SPI2_HOST` @ 4 MHz, FATFS 8.3 (`CONFIG_FATFS_LFN_NONE=y`), `format_if_mount_failed=false` | [`main/board_config.h`](main/board_config.h), [`sdkconfig.defaults`](sdkconfig.defaults) |
| **Display** | SSD1306 128x32 OLED, `I2C_NUM_1` @ addr `0x3C`, 2 Hz refresh | [`main/board_config.h`](main/board_config.h) |
| **Acquisition Rate** | 100 Hz per IMU (10 ms period, +5 ms BMI160 phase offset), 200 combined records/s nominal | [`main/board_config.h`](main/board_config.h) |
| **Capture Window** | 1000 pre + 1 trigger + 1000 post = 2001 records (~5 s + 5 s); halved to 500 + 1 + 500 in single-IMU mode | [`main/main.c`](main/main.c) |
| **Trigger Policy** | `high_mg = 2000`, `low_mg = 1200`, `streak = 3`, `max_post_us = 6500000` (6.5 s) | [`main/board_config.h`](main/board_config.h) |
| **Data Units & Format** | Accel in `mg`, gyro in `mdps`, timestamps in `us`, offsets in `ms`; CSV v1 (`E0000001.CSV`) + CRC-32 | [`blackbox_storage/include/blackbox_storage.h`](blackbox_storage/include/blackbox_storage.h) |
| **SoftAP & HTTP** | SSID `BlackBox_ESP32S3`, default pass `blackbox123`, IP `192.168.4.1`, routes `/` and `/download` | [`blackbox_interface/blackbox_interface.c`](blackbox_interface/blackbox_interface.c) |

---

## Hardware and Wiring

Each peripheral is assigned to its own dedicated hardware controller to avoid bus contention between high-rate IMU polling, microSD block writes, and OLED updates.

| Peripheral | Controller | Pins (GPIO) | Clock / Address | Supply |
|---|---|---|---|---|
| **microSD (v474)** | `SPI2_HOST` | CS `10`, MOSI `11`, SCK `12`, MISO `13` | 4 MHz | 5 V `VCC`, 3.3 V SPI logic |
| **BMI160 IMU** | `SPI3_HOST` | CS `4`, MOSI `5`, SCK `6`, MISO `7` | 2 MHz, Mode 0 | 3.3 V |
| **MPU6050 IMU** | `I2C_NUM_0` | SDA `17`, SCL `18` | 100 kHz, `0x68` | 3.3 V |
| **SSD1306 OLED** | `I2C_NUM_1` | SDA `1`, SCL `2` | `0x3C` | 3.3 V |

### Power Considerations for the v474 microSD Module

The active hardware configuration uses a **v474** microSD breakout module, which is reported in [`main/board_config.h`](main/board_config.h) to take `VCC = 5 V` while presenting 3.3 V-compatible SPI logic levels. This differs from older **HW-203** microSD modules, which have different regulator/level-shifter behavior. Do not generalize the v474 5 V `VCC` wiring to other microSD breakout boards without checking their onboard regulator and level-shifter schematic.

---

## System Architecture

The firmware is orchestrated by [`main/main.c`](main/main.c) and split across two ESP32-S3 cores: real-time sensor acquisition and FSM processing run on **Core 1**, while blocking FATFS SD writes, Wi-Fi SoftAP, HTTP serving, and OLED updates run on **Core 0**.

```mermaid
flowchart LR
    BMI["app_bmi_task (Core 1, Prio 9)<br/>BMI160 SPI3 @ 100 Hz (+5 ms)"] --> Q_SAMP["q_samples<br/>(32 x 40 B)"]
    MPU["app_mpu_task (Core 1, Prio 8)<br/>MPU6050 I2C0 @ 100 Hz"] --> Q_SAMP
    Q_SAMP --> CORE["core_fsm_task (Core 1, Prio 10)<br/>LwRB History + Trigger FSM + Frozen Buffer"]
    CORE -->|"q_write_req (bb_write_req_t)"| WRITER["app_storage_task (Core 0, Prio 6)<br/>Atomic .TMP -> .CSV + CRC32"]
    WRITER -->|"q_write_done (bb_write_done_t)"| CORE
    WRITER <-->|"SPI2 @ 4 MHz"| SD["microSD v474 (FAT32)"]
    SD <-->|"Reader-Lease (max 15)"| IFACE["blackbox_interface (Core 0)<br/>SoftAP + HTTP + SSD1306 OLED (I2C1)"]
```

---

## FreeRTOS Scheduling

All queues (`q_samples`, `q_write_req`, `q_write_done`) and large capture buffers (`s_history_mem`, `s_event_buf`) are statically allocated (`StaticQueue_t` and `EXT_RAM_BSS_ATTR` in Octal PSRAM).

| Task | Core | Priority | Stack (B) | Execution Model / Period | Responsibility |
|---|---|---|---|---|---|
| `core_fsm_task` | 1 | 10 | 4096 | Event-driven (`q_samples`, 10 ms tick wait) | Sole monotonic clock authority, LwRB ingest, FSM, event freeze |
| `app_bmi_task` | 1 | 9 | 3072 | Periodic, 10 ms (100 Hz, +5 ms offset) | Read BMI160 over SPI3, push `bb_sample_t` to `q_samples` |
| `app_mpu_task` | 1 | 8 | 3072 | Periodic, 10 ms (100 Hz) | Read MPU6050 over I2C0, push `bb_sample_t` to `q_samples` |
| `app_storage_task` | 0 | 6 | 8192 | Blocking wait on `q_write_req` | Write `.TMP`, `fflush`, `fsync`, rename `.CSV`, return token |
| `ui_oled_task` | 0 | 2 | 4096 | Periodic, 500 ms (2 Hz) | Render system state, IMU/SD status, event count on OLED |
| `httpd` (ESP-IDF) | 0 | — | 8192 | Event-driven (HTTP requests) | Serve `/` dashboard and `/download` with reader-lease |

- **Phase Offset:** `app_bmi_task` delays by `BB_BMI_PHASE_OFFSET_MS` (5 ms) relative to `app_mpu_task` so the two 100 Hz streams interleave at ~5 ms intervals (200 combined records/s nominal).
- **Immutable Event Ownership:** Once `core_fsm_task` freezes an event and calls `bb_take_event()`, the core enters `BB_STATE_EVENT_LEASED`. `app_storage_task` reads the frozen `const bb_sample_t*` buffer without locks until it sends `bb_write_done_t` back, allowing `core_fsm_task` to call `bb_complete(token)`.
- **Configured vs. Measured:** The periods and priorities above are configured scheduling targets in [`main/board_config.h`](main/board_config.h). Measured runtime jitter, worst-case execution time (WCET), and physical bus timing have not been characterized on hardware; no formal hard-real-time guarantees are claimed.

---

## Event Detection and Capture

![Event Detection and Capture Timeline](support/documentation/assets/event-timeline.svg)

1. **Acceleration Magnitude:** For each valid sample from the selected `trigger_sensor`, `blackbox_core` computes squared acceleration magnitude from `accel_mg[0..2]` and compares it against `high_mg^2` (`2000 mg`) and `low_mg^2` (`1200 mg`) without floating-point `sqrt()`.
2. **Trigger Source & Streak:** Only the single configured `trigger_sensor` advances the trigger streak (the two IMUs do not independently trigger events). Three consecutive samples at or above `2000 mg` (`BB_TRIG_STREAK = 3`) qualify a trigger.
3. **Rolling Pre-Event History:** While in `BB_STATE_MONITORING`, all accepted samples from both IMUs are written to LwRB using `lwrb_overwrite_records()`, evicting whole 40-byte records when full.
4. **Post-Trigger Acquisition & Timeout:** On trigger, `core_fsm_task` copies up to `pre_count` (1000) records into `s_event_buf`, appends the trigger record, and enters `BB_STATE_POST_CAPTURE` to collect `post_count` (1000) records—or expires early if `BB_MAX_POST_US` (6.5 s) elapses. In single-IMU mode (100 rec/s), `main.c` halves `pre_count` and `post_count` to `500 + 1 + 500` so the ~5 s + 5 s window fits within the 6.5 s deadline.
5. **Completion & Rearming:** After `app_storage_task` finishes writing and returns the completion token, `bb_complete()` transitions the FSM back to `BB_STATE_MONITORING`. A new trigger is suppressed until the selected `trigger_sensor` drops below `1200 mg` (`BB_TRIG_LOW_MG`).

---

## Storage and CSV Format

`blackbox_storage` manages FAT32 persistence on microSD (`format_if_mount_failed` is hardcoded `false` to prevent accidental card formatting):

- **Temporary-File Finalization:** Events are written to `E0000001.TMP` (8.3 filename, `CONFIG_FATFS_LFN_NONE=y`), flushed with `fflush()` and `fsync()`, and renamed to `E0000001.CSV`.
- **CRC-32 Integrity:** Each file ends with `# END_EVENT,count=<N>,crc32=0x<HEX>` computed with IEEE 802.3 CRC-32 (`0xEDB88320`) over the little-endian binary sample fields.
- **Reader-Lease:** `blackbox_interface` acquires a reader-lease slot (up to `BB_STORAGE_MAX_READER_SLOTS = 15`) before streaming a `.CSV` file over HTTP, preventing concurrent deletion or modification.
- **Event ID Discovery:** At boot, `bb_storage_find_max_event_id()` scans `/sdcard` for existing `E*.CSV` files and resumes at `max_id + 1` (up to `0x0FFFFFFF`).
- **Sensor IDs:** `1` = MPU6050 (`BB_SENSOR_MPU6050_I2C`), `2` = BMI160 (`BB_SENSOR_BMI160_SPI`; `BB_SENSOR_ADXL345_SPI` is kept as a compatibility alias for ID `2`).

Illustrative CSV v1 snippet (values are illustrative, matching [`support/testing/evidence/example-event-simulated.csv`](support/testing/evidence/example-event-simulated.csv)):

```csv
# BLACKBOX_EVENT_FORMAT,v1
# event_id,1
# trigger_timestamp_us,5020000
# sample_rate_hz,100
# flags,0x00000087
# pre_event_samples,2
# post_event_samples,1
# sample_count,4
sample_idx,timestamp_us,offset_ms,sensor,ax_mg,ay_mg,az_mg,gx_mdps,gy_mdps,gz_mdps
0,5000000,-20,1,10,-15,998,100,-30,10
1,5010000,-10,2,18,-22,1004,0,0,0
2,5020000,0,1,2940,-510,1250,1450,320,-90
3,5030000,10,2,410,-95,1015,0,0,0
# END_EVENT,count=4,crc32=0x10BF5ABE
```

> FAT32 with `.TMP` to `.CSV` rename reduces partial-file exposure, but FAT32 does not guarantee power-loss atomicity or lossless recording if power is cut during a write.

---

## Local Web Interface and OLED

1. **Install SD Media:** Insert a FAT32-formatted microSD card into the v474 slot before powering the board.
2. **Power & Boot:** Power the ESP32-S3 over USB. `main.c` waits `BB_BOOT_LOG_DELAY_MS` (5000 ms) so USB-Serial/JTAG enumerates, then initializes the IMUs, microSD, SoftAP, HTTP server, and OLED.
3. **Connect to SoftAP:** Join Wi-Fi SSID `BlackBox_ESP32S3` using the project default password `blackbox123` (configured in [`blackbox_interface/blackbox_interface.c`](blackbox_interface/blackbox_interface.c), max 2 clients).
4. **Open Local Portal:** Navigate to `http://192.168.4.1/` (local device AP only, not a public demo):
   - `GET /` displays system state (`BOOT`, `IDLE`, `RECORDING`, `FAULT`), `imu_i2c_ok`, `imu_spi_ok`, `sd_ok`, stored `event_count`, and links to finalized `.CSV` files.
   - `GET /download?file=E0000001.CSV` streams the selected event file in 1024-byte chunks under a reader-lease.
5. **Trigger an Event:** Apply a sharp acceleration (>= 2000 mg for 3 consecutive samples on the active trigger sensor) and wait ~5–6.5 s for post-capture and SD finalization.
6. **Degraded Operation:** If no SD card is mounted (`sd_ok = false`), the system reports `FAULT` on the OLED and web portal; IMU acquisition continues, but events cannot be persisted to SD.

---

## Repository Structure

```text
Black Box/
├── blackbox_core/          # Allocation-free C11 FSM, LwRB ring buffer, completion tokens
├── blackbox_storage/       # FAT32 SDSPI .TMP -> .CSV writer, CRC-32, reader-lease
├── blackbox_imu_spi/       # BMI160 SPI3 driver (+ legacy ADXL345 support)
├── blackbox_imu_i2c/       # MPU6050 I2C0 driver
├── blackbox_interface/     # Wi-Fi SoftAP, HTTP server, SSD1306 128x32 OLED
├── main/                   # app_main, FreeRTOS tasks, board_config.h
├── support/                # Documentation, host/hw tests, evidence, dev notes
├── CMakeLists.txt          # Root ESP-IDF project (EXTRA_COMPONENT_DIRS)
├── partitions.csv          # Custom 2 MB factory app partition table
└── sdkconfig.defaults      # ESP32-S3 16 MB Flash + 8 MB Octal PSRAM defaults
```

---

## Build and Run

Requires **ESP-IDF v5.4.4** with the `esp32s3` target.

### Windows (ESP-IDF v5.4.4 PowerShell)

```powershell
# Activate your ESP-IDF v5.4.4 environment, then from the repository root:
idf.py set-target esp32s3
idf.py build
```

### Linux / macOS

```bash
. $HOME/esp/esp-idf/export.sh
idf.py set-target esp32s3
idf.py build
```

### Stale `sdkconfig` Safeguard

`sdkconfig` is git-ignored. If `sdkconfig` was generated before Octal PSRAM or 16 MB Flash settings were added, static D/IRAM will nearly overflow. To regenerate safely from [`sdkconfig.defaults`](sdkconfig.defaults):

```powershell
Remove-Item sdkconfig -ErrorAction SilentlyContinue
idf.py reconfigure
idf.py build
```

Verify that `CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y`, `CONFIG_SPIRAM_MODE_OCT=y`, and `CONFIG_SPIRAM_ALLOW_BSS_SEG_EXTERNAL_MEMORY=y` are active in `sdkconfig`.

### Flash and Monitor (User Operation)

```powershell
idf.py -p <PORT> flash monitor
```

---

## Testing and Reproducibility

- **Relocated Host Regression Suite** (MinGW GCC, `-Wall -Wextra -Werror -D__USE_MINGW_ANSI_STDIO=1`):
  ```powershell
  powershell -ExecutionPolicy Bypass -File support\testing\host\run_tests.ps1
  ```
  Runs the active host tests for `blackbox_core` (`test_core_fsm_host.c`), `LwRB` (`blackbox_core/tests/test_lwrb.c`), `blackbox_storage` (`test_blackbox_storage_host.c`), `blackbox_imu_spi`, `blackbox_imu_i2c`, and `blackbox_interface`.
- **Independent Hardware Diagnostics:**
  - [`support/testing/test_sd/`](support/testing/test_sd/CMakeLists.txt): standalone microSD mount/write/read diagnostic.
  - [`support/testing/test_hw/`](support/testing/test_hw/CMakeLists.txt): standalone IMU + OLED + SD hardware smoke test.
- **Retired Tests:** Earlier Phase 15 worker-contract tests were retired when `main/` adopted direct task orchestration and are not part of active coverage.

---

## Engineering Results

| Verification Item | Scope | Result | Notes |
|---|---|---|---|
| **Core Host Suite** | FSM, streak, hysteresis, timeout, frozen ownership | **PASS** | Relocated host runner |
| **LwRB Host Suite** | Whole-record overwrite semantics | **PASS** | Relocated host runner |
| **Storage Host Suite** | `.TMP`→`.CSV`, CRC-32, fault injection, reader-lease | **11/11 PASS** | Relocated host runner |
| **Native `esp32s3` Build** | Firmware image & static D/IRAM (`df9e848`) | **939,460 B** | Static D/IRAM: `121,307 / 341,760 B` (~35.5%) |
| **Post-Relocation Native Build** | `idf.py -B C:\tmp\bb_release build` on `feat/monorepo` | **PASS** | `0xe5650` B (939,600 B); 16 MB Flash, Octal PSRAM, `.ext_ram.bss` |
| **Physical Hardware** | Integrated dual-IMU, SD, SoftAP, OLED runtime | **UNVERIFIED** | Contributor `test_hw` diagnostics reported separately |

Enabling `CONFIG_SPIRAM_ALLOW_BSS_SEG_EXTERNAL_MEMORY=y` in [`sdkconfig.defaults`](sdkconfig.defaults) moved the 120 KiB capture buffers (`s_history_mem`, `s_event_buf`) into `.ext_ram.bss`, reducing static D/IRAM usage from **95.18%** to **~35.5%** (`121,307 / 341,760` bytes). Static D/IRAM usage reflects compile-time link layout, not runtime free heap.

---

## Scope and Limitations

- **Integrated Hardware Acceptance:** The combined firmware has not yet completed end-to-end physical hardware acceptance (`UNVERIFIED ON HARDWARE`).
- **SD Media Dependence:** Event persistence requires a working FAT32 microSD card; without it, the system enters `FAULT` and cannot save events.
- **Nominal vs. Measured Timing:** The 100 Hz / 200 rec/s rates and +5 ms phase offset are configured FreeRTOS targets, not hardware-measured timing.
- **Runtime Memory & Stacks:** Task stack high-water marks and runtime free heap are logged every 10 s in `main.c`, but have not been captured from physical hardware.
- **Host-Test Coverage:** Host tests use mocked ESP-IDF/FreeRTOS/VFS layers and do not exercise physical SPI/I2C/SD electrical timing or Wi-Fi RF behavior.
- **Sensor Identity Compatibility:** `blackbox_storage.h` retains `BB_SENSOR_ADXL345_SPI = 2` as a legacy alias alongside `BB_SENSOR_BMI160_SPI = 2`.
- **Recovery:** FAT32 does not guarantee power-loss atomicity; a power cut during `.TMP` write leaves an orphaned `.TMP` file rather than a corrupt `.CSV`.

---

## Documentation

| Category | Document |
|---|---|
| **Architecture** | [System Architecture](support/documentation/architecture/system-architecture.md), [Data Contracts](support/documentation/architecture/data-contracts.md), [FreeRTOS & Concurrency](support/documentation/architecture/freertos-and-concurrency.md) |
| **Hardware** | [ESP32-S3 & Inventory](support/documentation/hardware/esp32-s3-and-inventory.md), [GPIO & Bus Mapping](support/documentation/hardware/gpio-and-bus-mapping.md), [Hardware Bring-up](support/documentation/hardware/hardware-bringup.md) |
| **Component Guides** | [Core](blackbox_core/README.md), [Storage](blackbox_storage/README.md), [IMU SPI](blackbox_imu_spi/README.md), [IMU I2C](blackbox_imu_i2c/README.md), [Interface](blackbox_interface/README.md) |
| **Testing** | [Verification Status](support/documentation/verification/Verification%20Status.md), [Hardware Test Plan](support/documentation/verification/hardware-test-plan.md) |
| **Learning** | [Learning Index](support/documentation/learning/README.md), [Ring Buffers](support/documentation/learning/ring-buffers.md), [CSV & CRC-32](support/documentation/learning/csv-and-crc32.md) |
| **Academic** | [Academic Evidence](support/documentation/academic/academic-evidence.md), [Study & Submission Checklist](support/documentation/academic/study-and-submission-checklist.md) |

---

## Team and Credits

**Group 3 — Embedded Systems, 2026**
S1 Electrical Engineering, Faculty of Mathematics and Natural Sciences, Universitas Padjadjaran
Lecturer: **Muhamad Yerri Suyud Hasim Masdoeki, S.T., M.Sc.**

| Member | Component Responsibility & Original Authorship |
|---|---|
| **Trialdy Yudis Putra** | `blackbox_core`, firmware architecture, `main/` FreeRTOS orchestration, `test_sd`/`test_hw`, hardware integration |
| **Aditya Cakti Chandrasa** | `blackbox_storage` (atomic `.TMP`→`.CSV`, CRC-32, reader-lease), repository maintenance & integration |
| **Abraham Ketaren** | `blackbox_imu_spi` (BMI160 SPI3 driver) |
| **Dzikra Zaidan Zahran** | `blackbox_imu_i2c` (MPU6050 I2C0 driver) |
| **Ahmad Fakih Fajri** | `blackbox_interface` (Wi-Fi SoftAP, HTTP portal, SSD1306 OLED) |

- **LwRB** (Lightweight Ring Buffer) by Tilen Majerle — MIT License, vendored in `blackbox_core/`.
- **ESP-IDF v5.4.4** & **FreeRTOS** — Espressif Systems / FreeRTOS.

---

## References

- [ESP-IDF Programming Guide (v5.4)](https://docs.espressif.com/projects/esp-idf/en/v5.4/esp32s3/index.html)
- [ESP32-S3 Technical Reference Manual & Datasheet](https://www.espressif.com/en/support/documents/technical-documents)
- [FreeRTOS Kernel Documentation](https://www.freertos.org/Documentation/RTOS_book.html)
- [LwRB — Lightweight Ring Buffer (GitHub)](https://github.com/MaJerle/lwrb)
- [Bosch BMI160 6-Axis Inertial Measurement Unit Datasheet](https://www.bosch-sensortec.com/products/motion-sensors/imus/bmi160/)
- [TDK InvenSense MPU-6050 Datasheet](https://invensense.tdk.com/products/motion-tracking/6-axis/mpu-6050/)
- [Solomon Systech SSD1306 128x64/128x32 OLED Controller](https://cdn-shop.adafruit.com/datasheets/SSD1306.pdf)
