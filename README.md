<div align="center">

<img src="./docs/assets/hero-banner.svg" alt="DC Power Glitch Blackbox — Electrical Event Data Recorder Banner" width="100%" />

<h1>DC Power Glitch Blackbox</h1>

<p>
  <strong>Electrical Event Data Recorder for 12V DC Transient Sag, Brownout &amp; Load-Surge Capture</strong>
</p>

<p>
  <img src="https://img.shields.io/badge/Target-ESP32--S3-0F172A?style=for-the-badge&amp;logo=espressif&amp;logoColor=22D3EE" alt="ESP32-S3" />
  <img src="https://img.shields.io/badge/Language-C-0F172A?style=for-the-badge&amp;logo=c&amp;logoColor=22D3EE" alt="C" />
  <img src="https://img.shields.io/badge/Framework-ESP--IDF%20v5.4.4-0F172A?style=for-the-badge&amp;logo=espressif&amp;logoColor=F59E0B" alt="ESP-IDF v5.4.4" />
  <img src="https://img.shields.io/badge/RTOS-FreeRTOS-0F172A?style=for-the-badge" alt="FreeRTOS" />
  <img src="https://img.shields.io/badge/Buses-SPI%20%2B%20I2C-0F172A?style=for-the-badge" alt="SPI + I2C" />
</p>

<p>
  <em>Academic Embedded Systems Project — Universitas Padjadjaran (UNPAD)</em><br />
  <strong>Active Architecture Baseline:</strong> DC Power Glitch Blackbox (Phase 12A) &nbsp;|&nbsp;
  <strong>Hardware Status:</strong> <code>UNVERIFIED ON HARDWARE</code>
</p>

<p>
  <a href="#project-overview">Overview</a> &bull;
  <a href="#system-architecture">Architecture</a> &bull;
  <a href="#technical-specifications">Specifications</a> &bull;
  <a href="#hardware--electrical-boundaries">Hardware &amp; Safety</a> &bull;
  <a href="#verification-evidence">Verification</a> &bull;
  <a href="#documentation--learning-hub">Docs &amp; Learning</a> &bull;
  <a href="#roadmap">Roadmap</a>
</p>

</div>

---

> [!IMPORTANT]
> **Architecture Transition & Honest Status (Phase 12A):**
> Following team alignment with Trialdy, this project has transitioned from its earlier *Motion Event Black Box* baseline (`ADXL345` + `MPU6050`) to the **DC Power Glitch Blackbox** architecture.
> - **Implemented & Verified (Host/Build):** [`components/blackbox_storage/`](./components/blackbox_storage/README.md) (`CSV v1` engine, `.TMP` &rarr; `fsync` &rarr; `.CSV`, IEEE 802.3 CRC-32, reader-lease APIs — `9/9` host tests PASS, `205,056` B ESP-IDF `v5.4.4` build PASS).
> - **Planned / In Transition:** `blackbox_adc_spi` (MCP3008), `blackbox_power_i2c` (INA219), `blackbox_core`, `CSV v2` Power schema adaptation, and `blackbox_interface` telemetry adaptation.
> - **Physical Hardware:** All subsystems remain **`UNVERIFIED ON HARDWARE`**. No physical wiring or 12V load testing is approved until the electrical safety audit gates in [`docs/architecture/requirements-and-audit.md`](./docs/architecture/requirements-and-audit.md) are resolved.

---

## Project Overview

**DC Power Glitch Blackbox** is an embedded **Electrical Event Data Recorder** built on the **ESP32-S3** (`ESP-IDF v5.4.4`, C, FreeRTOS). Instead of continuously streaming gigabytes of nominal steady-state readings to flash memory, the system continuously buffers a **12V DC power rail** in RAM and persists only verified **pre-event + post-event** waveform windows when an electrical anomaly occurs.

Unlike standard digital multimeters or 1 Hz loggers that average away brief disturbances, an event-triggered architecture captures both the **pre-fault baseline** (`1.0 s` / 500 samples) and the **post-fault recovery or collapse** (`2.0 s` / 1000 samples) at **500 Hz** (`2 ms` period), while an independent **5V USB &rarr; 3.3V** supply keeps the recorder alive even if the monitored 12V rail collapses to `0 V`.

---

## Problem Statement

Short DC electrical transients—such as motor inrush surges, stall currents, or momentary load shorts—typically last **`5 ms` to `100 ms`**:

- **Multimeters fail on transients:** Bench and handheld DMMs integrate readings over `200–500 ms`, hiding `10–50 ms` voltage sags that are already severe enough to trigger a microcontroller Brownout Detector (BOD) reset.
- **Continuous SD logging wears flash and stalls:** Writing every sample to FAT32 microSD causes NAND wear and exposes the acquisition loop to `50–250 ms` internal card erase stalls.
- **Post-mortem requires pre-trigger context:** Knowing that a rail hit `8.5 V` is rarely enough; engineers need the `1.0 s` leading up to the drop and the `2.0 s` recovery curve afterward.

---

## Concept of Operation

> [!NOTE]
> The operational sequence below describes the **intended target behavior** defined in the DC Power Glitch ConOps/SRS baseline (contributed by Trialdy). Firmware implementation of `blackbox_core` and the new sensor drivers is `PLANNED`.

1. **Independent Power-Up (`INIT / SELF-TEST`):** The ESP32-S3 boots from an isolated `5V USB / power bank -> 3.3V` supply (sharing `GND` with the 12V Device Under Test). It initializes `SPI2_HOST` (microSD, `format_if_mount_failed = false`), runs `bb_storage_self_test()`, verifies MCP3008 &amp; INA219 health, starts the SSD1306 status display, and brings up the Wi-Fi SoftAP portal. If microSD mount fails, the recorder enters `DEGRADED (SD_ERROR)` while keeping live OLED/SoftAP telemetry active.
2. **Armed Ring Buffering (`ARMED`):** Core 1 samples the 12V rail via MCP3008 at **500 Hz** (`2 ms`) into a static 500-sample (`1.0 s`) circular RAM buffer, attaching the latest **10 Hz** INA219 steady-state context (`bus_mv`, `current_ma`, `power_mw`). The microSD card remains idle.
3. **Fault Detection & Post-Trigger Window (`TRIGGERED`):** When `rail_mv < 10,500 mV`, `rail_mv > 13,800 mV`, or `current_ma > 1,500 mA`, the trigger timestamp is latched and Core 1 records **1000 additional post-event samples (`2.0 s`)**.
4. **Atomic Persistence (`COMMIT`):** A frozen **1500-sample** snapshot is handed via a FreeRTOS Queue to a lower-priority Writer Task on Core 0, which persists `E<7-hex>.TMP` &rarr; `fflush` + `fsync` + `fclose` &rarr; `rename` to `E<7-hex>.CSV` with an IEEE 802.3 CRC-32 footer.
5. **Operator Inspection:** Field operators check live state on the local OLED (`ARMED` / `TRIG` / `COMMIT` / `SD ERR`) or connect to the Wi-Fi SoftAP (`192.168.4.1`) to inspect live JSON status and download verified `.CSV` event waveforms.

---

## Technical Specifications

| Parameter | Target Specification (SRS) | Verification / Audit Status |
|---|---|---|
| **Monitored Rail** | `12V DC` nominal low-voltage rail (**No AC mains**) | Design target (`UNVERIFIED ON HARDWARE`) |
| **Fast Acquisition Rate** | `500 Hz` (`T_s = 2 ms`) via MCP3008 CH0 (`SPI3_HOST`, &le; 1 MHz) | `PLANNED` (`~24 us` SPI transfer = 1.2% of `2 ms`) |
| **Slow Context Rate** | `10 Hz` (`100 ms`) via INA219 (`I2C_NUM_0`, `0x40`, integer-only) | `PLANNED` (zero-order hold between updates) |
| **Capture Window** | `3.0 s` total: `500` pre-event (`1.0 s`) + `1000` post-event (`2.0 s`) | `1500 <= 2048` (`BB_STORAGE_MAX_SAMPLES`) |
| **Default Trigger Thresholds** | `V_low < 10.5 V`, `V_high > 13.8 V`, `I_max > 1.5 A` | `PLANNED` (hysteresis &amp; cooldown pending lock) |
| **AFE &amp; ADC Resolution** | `10:49` divider (`39 kOhm` / `10 kOhm`), `0–16.17 V`, `15.81 mV/LSB`, `100 nF` RC (`f_c ~ 200 Hz`) | Audited (`V_REF` ripple &amp; clamp topology pending validation) |
| **Timing Jitter Target** | `< +-200 us` on Core 1 under concurrent SD write &amp; HTTP download | **Audit Finding:** Requires `GPTimer`/`esp_timer` evaluation (`1000 Hz` tick `vTaskDelayUntil` insufficient); unmeasured |
| **Bus Allocation** | `SPI2_HOST` (microSD), `SPI3_HOST` (MCP3008), `I2C_NUM_0` (INA219 + SSD1306) | Recommended topology (physical pins `TBD`) |
| **Storage Format** | Proposed `CSV v2` Power (`16 B` `bb_power_sample_t`) + CRC-32; preserves `CSV v1` Motion | `CSV v1` engine **verified (`9/9` host tests)**; `CSV v2` `PLANNED` |
| **Memory &amp; Partitions** | `~48 KB` static sample buffers (`48,000 B`); Writer stack &ge; `6144 B`; App partition &ge; `1.5–2.0 MB` | `sdkconfig.defaults` sets `MAIN_TASK=6144`, `FREERTOS_HZ=1000`; `partitions.csv` pending |
| **Display &amp; Connectivity** | SSD1306 OLED (`0x3C`, &le; `5 Hz`) + Wi-Fi SoftAP + HTTP portal | Workbench baseline (`16/16` mocked tests); Power adaptation pending |
| **Framework &amp; Target** | **ESP-IDF `v5.4.4`**, C, FreeRTOS, `esp32s3` | Verified clean build (`205,056 B` starter) |

---

## System Architecture

```mermaid
flowchart LR
    RAIL["12V DC DUT Rail<br/>(10:49 Divider + RC + Clamp)<br/>UNVERIFIED"] -->|"0..3.3V Analog"| ADC["blackbox_adc_spi (PLANNED)<br/>MCP3008 (SPI3_HOST, 1 MHz)<br/>500 Hz Fast Rail Voltage"]
    RAIL -->|"0.1 Ohm Shunt"| INA["blackbox_power_i2c (PLANNED)<br/>INA219 (I2C_NUM_0, 0x40)<br/>10 Hz Bus/Current/Power"]

    ADC -->|"rail_mv (500 Hz)"| CORE["blackbox_core (PLANNED)<br/>Core 1: 500 Hz Sampler + Ring/Snapshot<br/>Core 0: 10 Hz Context + Writer Task"]
    INA -->|"bus_mv, current_ma, power_mw"| CORE

    CORE -.->|"1500-Sample Frozen Snapshot<br/>(FreeRTOS Queue)"| STOR["blackbox_storage (IMPLEMENTED v1)<br/>SDSPI + FATFS VFS<br/>.TMP -> fsync -> .CSV + CRC-32"]
    STOR -->|"SPI2_HOST"| SD[("microSD FAT32<br/>UNVERIFIED ON HW")]

    CORE -.->|"Power &amp; System Status"| IFACE["blackbox_interface (Workbench)<br/>Core 0: Wi-Fi SoftAP + HTTP<br/>Status LED"]
    SD -->|"Reader-Lease (1024 B chunks)"| IFACE
    IFACE -.->|"I2C_NUM_0 (0x3C, Mutex)"| OLED["SSD1306 OLED<br/>(Candidate / <= 5 Hz)"]
```

### Event Lifecycle State Machine

```mermaid
stateDiagram-v2
    [*] --> INIT_SELF_TEST : Boot ESP32-S3 (Independent 3.3V Supply)
    INIT_SELF_TEST --> ARMED : SD Self-Test + MCP3008 + INA219 OK
    INIT_SELF_TEST --> DEGRADED_SD_ERROR : SD Mount Failed (Keep SoftAP &amp; OLED Live)
    ARMED --> TRIGGERED : V_rail < 10.5V OR V_rail > 13.8V OR I > 1.5A
    TRIGGERED --> COMMIT : 1000 Post-Event Samples Complete (1500 Total)
    COMMIT --> ARMED : Snapshot Queued to Writer + Cooldown Elapsed
```

### Five Module Responsibilities

1. **`blackbox_storage` (Aditya — Implemented `v1`):** Mounts FAT32 microSD over `SPI2_HOST` (`format_if_mount_failed = false`), performs two-stage atomic writes (`.TMP` &rarr; `fflush`/`fsync`/`fclose` &rarr; `rename` `.CSV`) with IEEE 802.3 CRC-32, strict readback verification, lock-free status (`__atomic_load_n`), and Phase 11 **reader-lease APIs**.
2. **`blackbox_core` (Trialdy — `PLANNED`, source not yet in workspace):** Owns `app_main()`, Core 1 500 Hz deterministic acquisition, static `~48 KB` ring/snapshot buffers, trigger/cooldown logic, Core 0 10 Hz I2C polling, and the Storage Writer Task.
3. **`blackbox_interface` &amp; OLED (Fakih — Hardened in local workbench):** Hosts Wi-Fi SoftAP, HTTP live status JSON &amp; chunked `.CSV` downloads via Storage reader-leases, status LED, and SSD1306 OLED UI.
4. **`blackbox_adc_spi` (`TBD` — `PLANNED`):** Minimal C driver for MCP3008 10-bit SAR ADC on `SPI3_HOST` (&le; 1 MHz, 500 Hz).
5. **`blackbox_power_i2c` (`TBD` — `PLANNED`):** Minimal integer-only C driver for INA219 on `I2C_NUM_0` (`0x40`, 10 Hz).

---

## Hardware & Electrical Boundaries

| Component | Function | Interface &amp; Domain | Key Specifications | Status |
|---|---|---|---|---|
| **ESP32-S3** | Dual-core MCU, SoftAP, HTTP, RTOS | `3.3V` logic (non-5V-tolerant) | Dual-core, 512 KB SRAM, Flash &ge; 4 MB required | `TBD / UNVERIFIED` |
| **MCP3008-I/P** | Fast 12V rail voltage ADC | `SPI3_HOST` (&le; 1 MHz, `3.3V`) | 10-bit SAR, `0–16.17 V` via `10:49` divider (`15.81 mV/LSB`) | `PLANNED / UNVERIFIED` |
| **INA219 (CJMCU-219)** | Steady-state V/I/P monitor | `I2C_NUM_0` (`0x40`, **`3.3V`** Vcc) | `0–26 V` bus, `0.1 Ohm` shunt (`3.2 A` max), 12-bit | `PLANNED / UNVERIFIED` |
| **microSD SPI Module** | Non-volatile `.CSV` event storage | `SPI2_HOST` (`3.3V`) | FAT32 `8–32 GB`, DMA enabled, `SD_CS` pull-up | `UNVERIFIED ON HARDWARE` |
| **OLED 0.96" SSD1306** | Local field status display | `I2C_NUM_0` (`0x3C`, `3.3V`) | `128x64`, &le; `5 Hz` refresh, shared bus mutex | `CANDIDATE / UNVERIFIED` |
| **12V Demo Test Rig** | Controlled voltage-sag load | `12V DC` DUT rail + **Shared GND** | Switched load + series source resistor + flyback diode | **BLOCKED SAFETY AUDIT** |

> [!CAUTION]
> **Critical Electrical Safety Findings (Pre-Wiring Gate):**
> 1. **No Mains Voltage:** Strictly for isolated, low-voltage `12V DC` rails. Never connect to AC mains.
> 2. **5 W Series Resistor Over-Dissipation:** The ConOps-proposed `1–2.2 Ohm` **5 W** source-impedance resistor dissipates **$P = I^2 R = 3.0^2 \times 2.2 = 19.8\text{ W}$** at the `3.0 A` NFR-04 ceiling (nearly $4\times$ its 5 W rating) and up to **$65.5\text{ W}$** under a dead 12V short. **Do not wire or run load tests** until replaced with a $\ge 25\text{ W}$ derated resistor and/or a current-limited bench power supply.
> 3. **Independent Power + Shared GND:** Power the ESP32-S3 recorder from an isolated `5V USB -> 3.3V` source so SD writes complete if the 12V rail collapses, while maintaining a single safe **shared `GND`** reference. Validate clamp topology against *back-powering* when the recorder is off and 12V is on.

---

## Firmware Architecture

- **Tracked Canonical Source (`components/blackbox_storage/`, `main/main.c`):** Contains the verified `blackbox_storage` engine and a safe `GPIO_NUM_NC` starter entrypoint.
- **Local Integration Workbenches (*Git-Ignored*, Not Yet Published):**
  - `interface_integration_workbench/` holds Fakih's native ESP-IDF `v5.4.4` SoftAP/HTTP + `bb_oled_ssd1306` candidate (awaiting Power telemetry adaptation &amp; publication consent).
  - `imu_integration_workbench/` &amp; `blackbox_imu_sensors/` preserve the superseded Motion IMU drivers (`ADXL345`, `MPU6050`) as local-only historical references.
- **Planned Components (`blackbox_core`, `blackbox_adc_spi`, `blackbox_power_i2c`):** Scheduled for Phases 12B–12C.

### FreeRTOS Tasking, Buffer Ownership &amp; Bus Arbitration

- **Core 1 (`adc_sampler_task`, 500 Hz):** Highest priority on Core 1; reads MCP3008 (`SPI3_HOST`) without calling I2C, FATFS, or `malloc()`. Audit recommends **`GPTimer` / `esp_timer` + `xTaskNotifyFromISR()`** to meet the `< +-200 us` jitter target.
- **Core 0 (`power_ctx_task` 10 Hz, `storage_writer_task`, `ui_task`, `wifi`/`httpd`):** Shares `I2C_NUM_0` (`INA219` + `SSD1306`) under a priority-inheritance FreeRTOS Mutex (&le; `20 ms` timeout).
- **Explicit Buffer Ownership:** `1500` samples &times; `16 B` = `24,000 B` per buffer (`~48 KB` static SRAM for active ring + frozen snapshot). Core 1 never queues an active ring pointer; it freezes a snapshot and transfers ownership via Queue until `bb_storage_write_event()` returns. Backpressure/drop policy during concurrent SD writes (`50–250 ms`) must be locked before Phase 12C.

---

## Data Acquisition & Event Recording

<div align="center">
  <img src="./docs/assets/glitch-waveform-concept.svg" alt="Conceptual 500 Hz Pre/Post-Trigger Capture Window" width="100%" />
</div>

- **Multi-Rate Coupling:** `rail_mv` updates every **`2 ms` (`500 Hz`)** from MCP3008, while `bus_mv`, `current_ma`, and `power_mw` update every **`100 ms` (`10 Hz`)** from INA219 (held via zero-order hold across up to 50 fast samples).
- **Capture Window:** `500` pre-event samples (`-1000 ms .. -2 ms`) + trigger + `1000` post-event samples (`0 ms .. +1998 ms`) = `1500` samples total, fitting comfortably inside `BB_STORAGE_MAX_SAMPLES` (`2048`).

---

## Storage & Data Integrity

[`components/blackbox_storage/`](./components/blackbox_storage/README.md) provides the deterministic persistence backbone:

- **No Auto-Format:** `bb_storage_init()` rejects `format_if_mount_failed = true` with `ESP_ERR_INVALID_ARG`.
- **Two-Stage Atomic File Lifecycle:** Writes to `E<7-hex>.TMP`, executes `fflush()` + `fsync()` + `fclose()`, then `rename()`s to `E<7-hex>.CSV` so HTTP clients never observe partial files. *(Note: FAT32 on microSD is not 100% power-loss atomic during directory `rename()`, which is why independent recorder power is mandatory.)*
- **CRC-32 Integrity &amp; Reader Leases:** Appends `# END_EVENT,count=<N>,crc32=0x<8-HEX>` (IEEE 802.3 `0xEDB88320`) and provides Phase 11 **reader-lease APIs** (`bb_storage_open_completed_event()`, `bb_storage_read_event_chunk()`, `bb_storage_close_event_reader()`) that stream files outside the Storage mutex while reserving at least 1 open-file slot for the writer.
- **Versioned Schema Plan (`CSV v2`):** Existing `BB_STORAGE_FORMAT_VERSION = 1U` (`mg`/`mdps`) and its `9/9` host tests remain intact. Power events will use an explicitly versioned **`CSV v2` (`BB_STORAGE_FORMAT_VERSION_POWER = 2U`)** schema (not yet implemented).

<details>
<summary><strong>Draft Power CSV v2 Schema &amp; Synthetic Example (Not Yet Implemented)</strong></summary>

```csv
# format_version=2,schema=power_v1
# event_id=1,sample_rate_hz=500,trigger_timestamp_us=12500000,flags=0x00000001
# pre_event_samples=500,post_event_samples=1000,sample_count=1500
sample_idx,timestamp_us,offset_ms,rail_mv,bus_mv,current_ma,power_mw
499,12498000,-2,11980,11960,420,5023
500,12500000,0,10420,11960,420,5023
501,12502000,2,9640,10120,1850,18722
# END_EVENT,count=1500,crc32=0x00000000
```
*Synthetic illustrative example only — the Power serializer and `CSV v2` CRC-32 layout are planned for Phase 12B.*

</details>

---

## User Interface

- **Local OLED (`SSD1306`, `0x3C`):** Displays operational state (`ARMED` / `TRIG` / `COMMIT` / `SD ERR`), live `rail_mv`, `current_ma`, `power_mw`, and total event count at &le; `5 Hz` over shared `I2C_NUM_0` mutex. *(Decision pending between workbench 1 KB framebuffer `bb_oled_ssd1306` vs SRS page-mode text-only).*
- **Wi-Fi SoftAP &amp; HTTP Portal (`192.168.4.1`):** Exposes live status JSON, completed `.CSV` listing via `bb_storage_list_completed_events()`, and chunked `.CSV` downloads validated with `bb_storage_is_completed_event_filename()` and reader-leases (`<= 3` concurrent streams).

---

## Repository Structure

### Current Tracked Repository (`Black Box/`)

```text
Black Box/
├── AGENTS.md                       # Permanent operational & epistemic rules for AI agents
├── AI_CONTEXT.md                   # Model-agnostic project context & source-of-truth hierarchy
├── AI_PROMPTS.md                   # Ready-to-use prompts for learning & integration
├── START_HERE.md                   # Role-based quick-start guide
├── TEAM_MODULES.md                 # Team module inventory & ownership matrix
├── TEAM_HANDOFF.md                 # Storage component handoff & integration rules
├── CMakeLists.txt                  # Root ESP-IDF project(embedded_blackbox)
├── sdkconfig.defaults              # esp32s3, FATFS_FS_LOCK=16, FREERTOS_HZ=1000, STACK=6144
├── components/blackbox_storage/    # Canonical Storage engine (CSV v1, CRC-32, reader-lease)
├── main/                           # Safe starter app_main() (GPIO_NUM_NC early exit)
├── tests/                          # Host unit, fault-injection & concurrency tests (9/9 PASS)
├── evidence/                       # Reproducible build & host test logs
└── docs/
    ├── assets/                     # Original SVG banners & waveform diagrams
    ├── architecture/               # SRS audit (FR/NFR), system architecture, contracts, RTOS, buses
    ├── hardware/                   # ESP32-S3 inventory, GPIO TBD rules, AFE & safe bring-up
    ├── modules/                    # Module deep-dives (storage, core, adc-spi, power-i2c, interface, oled, historical IMU)
    ├── learning/                   # 30+ Indonesian first-principles embedded & DC power modules
    ├── verification/               # Honest verification matrix, traceability & hardware test plan
    ├── decisions/                  # ADR-001..005, decision log & risk register
    ├── team/, academic/, ai-handoff/, development/, templates/, references/
```

### Planned Future Component Paths (Not Yet Created)

- `components/blackbox_adc_spi/` — MCP3008 SPI driver (Phase 12B)
- `components/blackbox_power_i2c/` — INA219 I2C driver (Phase 12B)
- `components/blackbox_core/` — 500 Hz sampler, ring/snapshot buffers, glitch detector, Writer Task (Phase 12C)
- `partitions.csv` — Custom partition table with &ge; `1.5–2.0 MB` app partition (Phase 12C)

---

## Development Environment

- **Verified Toolchain:** **ESP-IDF `v5.4.4`**, Target **`esp32s3`**, CMake `3.30.2`, Ninja `1.12.1` (Windows PowerShell / ESP-IDF Terminal).
- **Host Test Compilers:** MinGW GCC `4.9.2` or MATLAB `lcc64` (used by [`tests/run_tests.ps1`](./tests/run_tests.ps1)).

```powershell
# 1. Run isolated host unit, fault-injection & reader-lease tests (9/9 PASS, no hardware needed)
powershell -NoProfile -ExecutionPolicy Bypass -File .\tests\run_tests.ps1

# 2. Build the ESP-IDF v5.4.4 starter firmware (from ESP-IDF v5.4.4 PowerShell)
idf.py set-target esp32s3
idf.py build
```

> [!NOTE]
> **Starter Firmware Behavior:** In [`main/main.c`](./main/main.c), all SPI pins default to `GPIO_NUM_NC` (`-1`), so the starter firmware intentionally logs a safe notice and exits early without touching unverified hardware. Do not flash hardware until [`docs/hardware/hardware-bringup.md`](./docs/hardware/hardware-bringup.md) is satisfied.

---

## Verification Evidence

| Scope | Test / Build Evidence | Result | Applicability |
|---|---|---|---|
| **Storage Host Suite (Historical `v1`)** | [`tests/run_tests.ps1`](./tests/run_tests.ps1) (MinGW GCC &amp; MATLAB `lcc64`) | **`8/8 PASS`** | `blackbox_storage` `CSV v1` logic, CRC `0x10BF5ABE`, 11 fault points |
| **Storage Host Suite (Latest Phase 11)** | [`evidence/phase11-reader-lease-host-test-log.txt`](./evidence/phase11-reader-lease-host-test-log.txt) | **`9/9 PASS`** | Adds reader-lease concurrency &amp; `deinit()` guard verification |
| **Storage Cross-Compile &amp; Clean Build** | [`evidence/build-and-test-log.txt`](./evidence/build-and-test-log.txt) (Phase 11G, `2026-11-29`) | **`205,056` B (`0 warnings`)** | `esp32s3` ELF/bin build of canonical `blackbox_storage` + starter `main` |
| **Interface + OLED Workbench (Local)** | `interface_integration_workbench/evidence/phase10-build-and-test-log.txt` | **`16/16 PASS` / `920,076` B** | Prior Motion+Storage+Interface baseline (`git-ignored` workbench) |
| **IMU Drivers Workbench (Historical)** | `imu_integration_workbench/tests/run_imu_tests.ps1` | **`9/9 PASS` / ELF PASS** | Superseded Motion architecture (`git-ignored` workbench) |
| **DC Power Glitch System &amp; Hardware** | `MCP3008`, `INA219`, `blackbox_core`, `CSV v2`, 12V AFE | **`NOT RUN / UNVERIFIED`** | Pending Phase 12B–12E implementation &amp; physical bring-up |

---

## Current Development Status

| Module | Category | Status | Notes |
|---|---|---|---|
| `blackbox_storage` | **Existing Reusable Implementation** | `IMPLEMENTED (v1)` / `ADAPT (v2)` | Ready for `CSV v2` Power schema addition |
| `blackbox_interface` &amp; `bb_oled_ssd1306` | **External Workbench Implementation** | `HARDENED (Local)` / `ADAPT` | Needs Power JSON/OLED fields &amp; publication consent |
| `blackbox_adc_spi` (MCP3008) | **Planned Migration** | `PLANNED` (`PIC: TBD`) | Specs &amp; audit documented in `docs/modules/adc-spi/` |
| `blackbox_power_i2c` (INA219) | **Planned Migration** | `PLANNED` (`PIC: TBD`) | Specs &amp; audit documented in `docs/modules/power-i2c/` |
| `blackbox_core` | **Awaiting Source** | `PLANNED` (Trialdy) | Source not yet in workspace |
| `blackbox_imu_spi` / `blackbox_imu_i2c` | **Historical Motion Baseline** | `LEGACY_MOTION_ONLY (Local)` | Preserved untouched in `imu_integration_workbench/`, `blackbox_imu_sensors/` &amp; `blackbox_imu/` |
| **All Physical Hardware** | **Hardware Verification** | **`UNVERIFIED ON HARDWARE`** | Blocked pending electrical safety &amp; pinout lock |

---

## Documentation & Learning Hub

- **Start Here:** [`START_HERE.md`](./START_HERE.md) &bull; [`docs/INDEX.md`](./docs/INDEX.md)
- **SRS Audit &amp; Architecture:** [`docs/architecture/requirements-and-audit.md`](./docs/architecture/requirements-and-audit.md) &bull; [`docs/architecture/system-architecture.md`](./docs/architecture/system-architecture.md) &bull; [`docs/architecture/data-contracts.md`](./docs/architecture/data-contracts.md)
- **Hardware &amp; Safety:** [`docs/hardware/esp32-s3-and-inventory.md`](./docs/hardware/esp32-s3-and-inventory.md) &bull; [`docs/hardware/hardware-bringup.md`](./docs/hardware/hardware-bringup.md)
- **Indonesian Learning Library (30+ Modules):** [`docs/learning/README.md`](./docs/learning/README.md) — covering DC power &amp; glitches, AFE &amp; RC filters, SAR ADC &amp; sampling theory, MCP3008, INA219, multi-rate acquisition, FreeRTOS, SPI/I2C, FATFS/VFS, CRC-32, and Wi-Fi SoftAP.
- **Verification &amp; Academic Prep:** [`docs/verification/verification-status.md`](./docs/verification/verification-status.md) &bull; [`docs/academic/oral-exam-and-qa-prep.md`](./docs/academic/oral-exam-and-qa-prep.md)

---

## AI-Assisted Learning & GitHub Download ZIP

This repository is structured to be **100% self-contained** when downloaded via GitHub's native **Code &rarr; Download ZIP** button. Any AI assistant can onboard without prior conversation history using:
- [`AGENTS.md`](./AGENTS.md) — Operational &amp; epistemic rules
- [`AI_CONTEXT.md`](./AI_CONTEXT.md) — Technical context &amp; source-of-truth hierarchy
- [`docs/ai-handoff/READING_ROUTER.md`](./docs/ai-handoff/READING_ROUTER.md) — Context-efficient reading map
- [`AI_PROMPTS.md`](./AI_PROMPTS.md) &amp; [`docs/ai-handoff/ASK_REPOSITORY.md`](./docs/ai-handoff/ASK_REPOSITORY.md) — Ready-to-use study &amp; engineering prompts

---

## Team & Contribution

| Member | Confirmed Responsibility | Status |
|---|---|---|
| **Aditya** | `blackbox_storage` (microSD, SDSPI, FATFS, CRC-32, reader-lease) | `IMPLEMENTED (v1)` |
| **Trialdy** | `blackbox_core` (500 Hz acquisition, buffers, Writer Task) + ConOps/SRS | `PLANNED` (source pending) |
| **Fakih** | `blackbox_interface` (SoftAP, HTTP, LED, OLED adaptation) | `HARDENED (Workbench)` |
| **Abraham** | Historical dual-IMU contributor; Power driver assignment `TBD` | `TBD` |
| **Dzikra** | Legacy MPU6050 I2C submission (`blackbox_imu/`) audited; Power driver (`MCP3008` / `INA219`) `TBD` | `LEGACY_MOTION_ONLY` / `TBD` |

Development follows a three-branch Git workflow (`main`, `feat/blackbox-storage-hardening`, `feat/system-integration`) with PR review via [`.github/pull_request_template.md`](./.github/pull_request_template.md).

---

## Roadmap

1. **Phase 12B — Safety Gate, Driver PICs &amp; `CSV v2`:** Dzikra's `blackbox_imu/` audit &amp; `CSV v2` contract prep complete (Phase 12B.1); next resolve the 5 W resistor thermal hazard (&ge; `25 W` / current-limited supply), lock clamp topology &amp; driver owners, implement `CSV v2` Power in `blackbox_storage` (Phase 12B.2), and build/host-test `blackbox_adc_spi` &amp; `blackbox_power_i2c`.
2. **Phase 12C — Core &amp; Interface Integration:** Integrate `blackbox_core` (`GPTimer` 500 Hz, static 48 KB buffers, Writer Task), adapt `blackbox_interface` JSON/OLED, and add `partitions.csv` (&ge; `1.5–2.0 MB` app).
3. **Phase 12D — Hardware Bring-Up &amp; Jitter Measurement:** Execute `HW-01..HW-04` (bench AFE check, SD self-test, multimeter cross-check, logic-analyzer jitter verification).
4. **Phase 12E — Safe Sag Demo &amp; Final QA:** Execute `HW-05..HW-06` and verify physical 1500-sample `.CSV` captures with CRC-32.

---

## Limitations & Engineering Trade-Offs

- **Sampling &amp; AFE Uncertainty:** Relying on the ESP32-S3 3.3V LDO as MCP3008 $V_{\text{REF}}$ introduces $\pm 2\text{--}5\%$ reference error plus Wi-Fi ripple ($\pm 240\text{--}600\text{ mV}$ at 12V), and the `100 nF` RC filter ($f_c \approx 200\text{ Hz}$) attenuates sub-millisecond spikes.
- **10 Hz Telemetry Freshness:** INA219 readings can lag fast transients by up to `100 ms` (`50` ADC samples).
- **FAT32 Power-Loss Boundary:** `.TMP` &rarr; `fsync` &rarr; `rename` protects committed `.CSV` files from partial reads, but FAT32 cluster chains remain vulnerable if the recorder itself loses power during `rename()`.
- **Unfinished Modules &amp; Hardware:** `blackbox_adc_spi`, `blackbox_power_i2c`, `blackbox_core`, and all physical hardware tests remain pending.

---

## References & Attribution

- **Official Documentation:** Espressif ESP-IDF `v5.4.4` (`esp32s3` SDSPI, FATFS VFS, `driver/i2c_master.h`, `driver/gptimer.h`, `esp_http_server.h`), FreeRTOS Kernel, Microchip **MCP3008**, Texas Instruments **INA219**, Solomon Systech **SSD1306**, and IEEE 802.3 CRC-32 (`0xEDB88320`).
- **Attribution:** Storage engine &amp; knowledge base architecture by **Aditya**; DC Power Glitch ConOps/SRS baseline by **Trialdy**; SoftAP/HTTP interface &amp; workbench by **Fakih**; historical Motion IMU drivers by **Abraham** (with **Dzikra** assignment pending). Contributor local workbenches remain unpublished pending explicit licensing consent.
