<div align="center">

# ESP32-S3 Motion Event Black Box

**Deterministic Pre/Post-Event Motion Data Recorder with Atomic SD Storage, Dual-IMU Acquisition, and Wi-Fi/OLED Telemetry**

[![Target](https://img.shields.io/badge/MCU-ESP32--S3-0F172A?style=flat-square)](https://www.espressif.com/)
[![Framework](https://img.shields.io/badge/ESP--IDF-v5.4.4-1E293B?style=flat-square)](https://docs.espressif.com/projects/esp-idf/)
[![Architecture](https://img.shields.io/badge/Architecture-Motion%20Event%20Black%20Box-0369A1?style=flat-square)](#system-architecture)
[![Hardware](https://img.shields.io/badge/Hardware-Unverified%20(GPIO__NUM__NC)-B45309?style=flat-square)](#verification--limitations)

</div>

---

## Overview

The **ESP32-S3 Motion Event Black Box** continuously buffers dual-IMU motion telemetry in RAM and atomically persists pre-trigger, trigger, and post-trigger event windows to microSD storage when a configurable motion threshold streak is detected.

> **Historical Note:** Earlier repository phases explored a *DC Power Glitch Blackbox* architecture. That design is preserved in `docs/` as a historical engineering reference; **Motion Event Black Box** is the active, canonical firmware architecture.

---

## System Architecture

```mermaid
flowchart LR
    SPI["BMI160 (SPI3)<br/>~100 rec/s"] --> CORE["blackbox_core<br/>LwRB Pre-Event Ring + Trigger FSM"]
    I2C["MPU6050 (I2C)<br/>~100 rec/s"] --> CORE
    CORE -->|"Frozen Event Ownership<br/>Writer Queue + Completion Token"| STOR["blackbox_storage<br/>Atomic .TMP -> .CSV + CRC32"]
    STOR <-->|"Reader Lease"| IFACE["blackbox_interface<br/>Wi-Fi AP + HTTP + SSD1306 OLED + LED"]
```

### Core Execution Model (`blackbox_core` + LwRB)
- **Pre-Event Ring Buffer:** Uses **LwRB** (MIT License) with `lwrb_overwrite_records` whole-record overwrite semantics (`vendor/lwrb/lwrb_ex.c`) so the oldest complete sensor record is evicted without partial-record corruption.
- **Trigger Detection:** Evaluates threshold, hysteresis, and consecutive **trigger streak** across the combined dual-IMU stream (~200 records/s nominal).
- **Capture Window:** `400` pre-event + `1` trigger + `400` post-event = **801 records** (~2.0 s pre-event + ~2.0 s post-event at 200 rec/s), with post-event timeout protection if a sensor stalls.
- **Async Writer Handoff:** Transfers frozen event ownership via FreeRTOS queue to the storage writer task and reclaims buffer slots via completion tokens.

---

## Module Ownership & Provenance

| Component | Path | Primary Author / Submitter | Role |
|---|---|---|---|
| **Core & LwRB** | `components/blackbox_core/` | **Trialdy** (`trialdy/main` `7b51c38`) | Ring buffer, trigger FSM, FreeRTOS orchestration |
| **Storage** | `components/blackbox_storage/` | **Aditya** (`e8e99b2`) | Atomic SD `.TMP`→`.CSV`, CRC32, reader-lease, `format_if_mount_failed=false` |
| **IMU SPI (BMI160 / ADXL345 legacy)** | `components/blackbox_imu_spi/` | **Abraham** *(boundaries pending)* | Native BMI160 SPI3 driver + hardened ADXL345 legacy |
| **IMU I2C (MPU6050)** | `components/blackbox_imu_i2c/` | **Dzikra** / **Abraham** | Hardened I2C driver adapted to Core |
| **Interface & OLED** | `components/blackbox_interface/` | **Fakih** | Wi-Fi AP, bounded HTTP download, SSD1306 OLED, `bb_interface_set_led_gpio()` |
| **Main & Board Config** | `main/` | **Trialdy** (`7b51c38`) | `app_main`, `app_tasks.h`, `app_mpu_task.c`, `app_bmi_task.c`, `app_storage_task.c`, `board_config.h` |
| **Diagnostics (Independent)** | `test_sd/`, `test_hw/` | **Trialdy** (`7b51c38`) | Standalone SD & hardware bring-up projects (excluded from root build) |

---

## Build Instructions (ESP-IDF v5.4.4)

```powershell
# Reconciled ESP32-S3-WROOM-1-N16R8 Build (16 MB Flash, 8 MB Octal PSRAM @ 80 MHz)
idf.py build
```

> [!IMPORTANT]
> **Stale `sdkconfig` Safeguard:** `sdkconfig` is git-ignored. If a local `sdkconfig` exists with `4MB` Flash or `CONFIG_SPIRAM` unset, static D/IRAM will nearly overflow (`~325 KB`) instead of placing capture buffers in `.ext_ram.bss` (`121,307 B` D/IRAM, `939,460 B` image). Detect with `Select-String -Path sdkconfig -Pattern "CONFIG_SPIRAM_ALLOW_BSS_SEG_EXTERNAL_MEMORY|CONFIG_ESPTOOLPY_FLASHSIZE_16MB"`; if missing, back up any custom overrides, remove `sdkconfig`, and run `idf.py reconfigure` (or `idf.py build`) to regenerate from `sdkconfig.defaults`. Physical hardware remains **UNVERIFIED ON HARDWARE**.

---

## Verification & Limitations

| Suite | Scope | Result |
|---|---|---|
| `tests/test_blackbox_storage_host.c` | Canonical Storage (CSV, CRC32, fault injection, reader-lease) | **9/9 PASS** |
| `components/blackbox_core/tests/test_lwrb.c` | LwRB whole-record overwrite | **PASS** |
| `components/blackbox_core/tests/test_core.c` | Core FSM, streak, frozen ownership, timeout | **PASS** |
| `tests/test_bmi160_spi_host.c` & `tests/test_bmi160_e2e_host.c` | BMI160 SPI + Core->Storage E2E host suite | **7/7 + E2E PASS** |
| `interface_integration_workbench/tests/run_interface_tests.ps1` | Interface HTTP, SSD1306 OLED, Reader-Lease | **16/16 PASS** |
| Physical ESP32-S3 Hardware | Sensor bus timing, SD card, Wi-Fi/OLED runtime | **UNVERIFIED ON HARDWARE** |

---

## Documentation & Upstream Sync

- **Upstream Provenance & Sync:** [UPSTREAM_SYNC.md](./UPSTREAM_SYNC.md) & [prompts/upstream_sync.md](./prompts/upstream_sync.md)
- **Core & LwRB Deep Dive:** [docs/modules/core/README.md](./docs/modules/core/README.md)
- **AI Onboarding:** [AI_CONTEXT.md](./AI_CONTEXT.md) & [AGENTS.md](./AGENTS.md)
