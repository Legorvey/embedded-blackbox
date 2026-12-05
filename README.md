<div align="center">

# ESP32-S3 Motion Event Black Box

**Deterministic Pre/Post-Event Motion Data Recorder with Atomic SD Storage, Dual-IMU Acquisition, and Wi-Fi/OLED Telemetry**

[![Target](https://img.shields.io/badge/MCU-ESP32--S3-0F172A?style=flat-square)](https://www.espressif.com/)
[![Framework](https://img.shields.io/badge/ESP--IDF-v5.4.4-1E293B?style=flat-square)](https://docs.espressif.com/projects/esp-idf/)
[![Architecture](https://img.shields.io/badge/Architecture-Motion%20Event%20Black%20Box-0369A1?style=flat-square)](#system-architecture)
[![Hardware](https://img.shields.io/badge/Hardware-Unverified-B45309?style=flat-square)](#verification-status)

</div>

---

## Overview

The **ESP32-S3 Motion Event Black Box** continuously buffers dual-IMU motion telemetry in RAM and atomically persists pre-trigger, trigger, and post-trigger event windows to microSD storage when a configurable motion threshold streak is detected.

> **Historical Note:** Earlier repository explorations evaluated a *DC Power Glitch Blackbox* architecture. Those historical references are preserved under [support/documentation/](./support/documentation/); **Motion Event Black Box** is the active, canonical firmware architecture.

---

## System Architecture

```mermaid
flowchart LR
    SPI["BMI160 (SPI3)<br/>~100 rec/s"] --> CORE["blackbox_core<br/>LwRB Pre-Event Ring + Trigger FSM"]
    I2C["MPU6050 (I2C0)<br/>~100 rec/s"] --> CORE
    CORE -->|"Frozen Event Ownership<br/>Writer Queue + Completion Token"| STOR["blackbox_storage<br/>Atomic .TMP -> .CSV + CRC32"]
    STOR <-->|"Reader Lease"| IFACE["blackbox_interface<br/>Wi-Fi AP + HTTP + SSD1306 OLED + LED"]
```

### Core Execution Model & FreeRTOS Tasks

- **Pre-Event Ring Buffer (`blackbox_core` + LwRB):** Uses **LwRB** (MIT License) with `lwrb_overwrite_records` whole-record overwrite semantics so the oldest complete sensor record is evicted without partial-record corruption.
- **Trigger Detection:** Evaluates threshold, hysteresis, and consecutive **trigger streak** across the combined dual-IMU stream (~200 records/s nominal).
- **Capture Window:** `BB_PRE_COUNT=1000` + `1` trigger + `BB_POST_COUNT=1000` = **2001 records** (~5 s pre-event + ~5 s post-event at 200 rec/s), allocated in `EXT_RAM_BSS_ATTR` Octal PSRAM.
- **Dual-Core FreeRTOS Schedule (`main/`):**
  - **Core 1:** `core_fsm_task` (Priority 10), `app_bmi_task` (Priority 9, +5 ms phase offset), `app_mpu_task` (Priority 8).
  - **Core 0:** `app_storage_task` (Priority 6), `blackbox_interface` HTTP/SoftAP/OLED tasks.

---

## Hardware Specifications

| Subsystem | Configuration |
|---|---|
| **MCU** | ESP32-S3-WROOM-1-N16R8 (16 MB Flash, 8 MB Octal PSRAM @ 80 MHz) |
| **IMU (SPI3)** | BMI160 (2 MHz, CS GPIO 4) |
| **IMU (I2C0)** | GY-521 MPU6050 (100 kHz, SDA GPIO 17, SCL GPIO 18, `0x68` / `0x70..0x75`) |
| **Storage (SPI2)** | microSD v474, FATFS 8.3 filenames (`CONFIG_FATFS_LFN_NONE=y`), `format_if_mount_failed=false` |
| **Display (I2C1)** | SSD1306 128x32 OLED (SDA GPIO 1, SCL GPIO 2) |

---

## Repository Structure

```text
Black Box/
├── blackbox_core/          # Core FSM, LwRB ring buffer, completion tokens (Trialdy)
├── blackbox_storage/       # Atomic SD .TMP->.CSV, CRC32, reader-lease (Aditya)
├── blackbox_imu_spi/       # BMI160 SPI3 driver (Abraham)
├── blackbox_imu_i2c/       # MPU6050 I2C0 driver (Dzikra)
├── blackbox_interface/     # Wi-Fi SoftAP, HTTP server, SSD1306 OLED, LED (Fakih)
├── main/                   # System orchestration, FreeRTOS tasks, board_config.h (Trialdy)
└── support/
    ├── documentation/      # Architecture, modules, hardware, academic & handoff docs
    ├── testing/            # Host regression runner, test_hw/, test_sd/, evidence/
    ├── development/        # AI context, prompts, and upstream sync prompt
    └── references/         # Reference notes
```

---

## Component Ownership & Attribution

| Component | Path | Primary Owner | Role |
|---|---|---|---|
| **Core & LwRB** | [`blackbox_core/`](./blackbox_core/README.md) | **Trialdy** | Ring buffer, trigger FSM, FreeRTOS orchestration |
| **Storage** | [`blackbox_storage/`](./blackbox_storage/README.md) | **Aditya** | Atomic SD `.TMP`→`.CSV`, CRC32, reader-lease |
| **IMU SPI (BMI160)** | [`blackbox_imu_spi/`](./blackbox_imu_spi/README.md) | **Abraham** | Native BMI160 SPI3 driver |
| **IMU I2C (MPU6050)** | [`blackbox_imu_i2c/`](./blackbox_imu_i2c/README.md) | **Dzikra** | MPU6050 I2C0 driver |
| **Interface & OLED** | [`blackbox_interface/`](./blackbox_interface/README.md) | **Fakih** | Wi-Fi AP, bounded HTTP download, SSD1306 OLED, LED |
| **Main & Diagnostics** | [`main/`](./main/), [`support/testing/`](./support/testing/) | **Trialdy** | `app_main`, FreeRTOS tasks, `test_hw/`, `test_sd/` |

---

## Build & Operation (ESP-IDF v5.4.4)

```powershell
# ESP32-S3-WROOM-1-N16R8 Build (16 MB Flash, 8 MB Octal PSRAM @ 80 MHz)
idf.py build
```

> [!IMPORTANT]
> **Stale `sdkconfig` Safeguard:** `sdkconfig` is git-ignored. Ensure `CONFIG_SPIRAM_ALLOW_BSS_SEG_EXTERNAL_MEMORY=y` and `CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y` are active; otherwise static D/IRAM will nearly overflow instead of placing capture buffers in `.ext_ram.bss`.

---

## Host Testing

Run the canonical host regression suite (MinGW GCC with `-Wall -Wextra -Werror` and `-D__USE_MINGW_ANSI_STDIO=1`):

```powershell
powershell -ExecutionPolicy Bypass -File support\testing\host\run_tests.ps1
```

---

## Verification Status

| Suite | Scope | Result |
|---|---|---|
| `blackbox_core/tests/test_lwrb.c` | LwRB whole-record overwrite | **PASS** |
| `blackbox_core/tests/test_core.c` | Core FSM, streak, frozen ownership, timeout | **PASS** |
| `blackbox_storage/tests/test_blackbox_storage_host.c` | Storage persistence, CRC32, fault injection, reader-lease | **11/11 PASS** |
| Native ESP-IDF v5.4.4 `esp32s3` Build | `idf.py build` (16 MB Flash / Octal PSRAM / `.ext_ram.bss`) | **PASS** |
| Physical ESP32-S3 Hardware | Sensor bus timing, SD card, Wi-Fi/OLED runtime | **UNVERIFIED ON HARDWARE** |

---

## Supporting Documentation

- **Start Here:** [Start Here.md](<./support/documentation/Start Here.md>)
- **Upstream Synchronization:** [Upstream Sync.md](<./support/documentation/Upstream Sync.md>) & [Upstream Sync Prompt.md](<./support/development/Upstream Sync Prompt.md>)
- **Verification Status:** [Verification Status.md](<./support/documentation/verification/Verification Status.md>)
- **AI Context & Rules:** [AI Context.md](<./support/development/AI Context.md>) & [AGENTS.md](./AGENTS.md)
