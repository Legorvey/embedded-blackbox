# Five-Owner Architecture & Phase 15 Migration Record

> **Epistemic Status:** This document records the provisional Phase 15A integration foundation on `feat/monorepo`. It separates **current canonical code**, **contributor-reported hardware evidence**, **target five-owner design**, and **pending upstream reconciliation**.

---

## 1. Epistemic Separation

| Category | Current Status |
|---|---|
| **Current Canonical Firmware** | Five-owner FreeRTOS execution path active in [`main/main.c`](../../main/main.c) + [`main/bb_core_fsm.c`](../../main/bb_core_fsm.c) (Phase 15E): `core_fsm_task` (Core 1, Prio 10), `bmi_acq_task` (Core 1, Prio 9), `mpu_acq_task` (Core 1, Prio 8), `storage_writer_task` (Core 0, Prio 6), `httpd` (Core 0, Prio 5), and optional `ui_oled_task` (Core 0, Prio 2). Default [`main/board_config.h`](../../main/board_config.h) uses `GPIO_NUM_NC` and `BB_ENABLE_OLED = 0`. |
| **Contributor-Reported Hardware Evidence** | Trialdy reported `test_sd` (`SC16G` 16 GB SDHC on `SPI2_HOST` @ 4 MHz) and `test_hw` (concurrent `SD`, `BMI160`, `MPU6050` with `WHO_AM_I=0x75`, and `SSD1306` 128x32 OLED) passing on physical ESP32-S3 hardware. **These tests were not run on the canonical monorepo firmware and remain `UNVERIFIED ON HARDWARE` for canonical code.** |
| **Target Five-Owner Architecture** | Six-task / five-owner FreeRTOS split (see Section 2). Shared provisional IPC and task config contracts are defined in [`components/blackbox_contracts/`](../../components/blackbox_contracts/include/blackbox_contracts.h); task implementations are scheduled for Phases 15B–15E. |
| **Pending Upstream Reconciliation** | [`UPSTREAM_SYNC.md`](../../UPSTREAM_SYNC.md) remains pinned at `3b734543416dc2e246be2548b594670d9e1427af` until Trialdy pushes his latest hardware-tested source. All Phase 15A shared contracts are **PROVISIONAL**. |

---

## 2. Current vs. Target Task Ownership

While the five-member module ownership remains the academic and technical responsibility structure, the repository maintainer is authorized to implement and integrate across all five components while preserving contributor attribution.

| Task | Current Canonical | Target Owner (Academic / Module) | Core | Prio | Stack (Target) | Cadence / Trigger |
|---|---|---|---|---|---|---|
| `core_fsm_task` | `core_fsm_task` (`main/main.c` + `bb_core_fsm.c`, Phase 15E) | Trialdy (`blackbox_core` + `main`) | 1 | 10 | `4096 B` | Event-driven (`q_samples`, `<= 10 ms` wait) |
| `bmi_acq_task` | `bb_bmi160_acq.c` (spawned on shared epoch, Phase 15E) | Abraham (`blackbox_imu_spi`) | 1 | 9 | `3072 B` | `100 Hz` (`10 ms`, nominal `+5 ms` phase) |
| `mpu_acq_task` | `bb_mpu6050_acq.c` (spawned on shared epoch, Phase 15E) | Dzikra (`blackbox_imu_i2c`) | 1 | 8 | `3072 B` | `100 Hz` (`10 ms`, nominal `0 ms` phase) |
| `storage_writer_task` | `blackbox_storage_writer.c` (component-owned, Phase 15B) | Aditya (`blackbox_storage`) | 0 | 6 | `8192 B` | Event-driven (`q_write_req`, `portMAX_DELAY`) |
| `httpd` | `blackbox_interface` (Core 0, Prio 5, Stack 8192 B, reader-lease, Phase 15D) | Fakih (`blackbox_interface`) | 0 | 5 | `8192 B` | Socket events (1 KiB reader-lease chunks) |
| `ui_oled_task` | `blackbox_interface` (`2 Hz` `xTaskDelayUntil`, 128x32 `I2C_NUM_1`, Phase 15D) | Fakih (`blackbox_interface`) | 0 | 2 | `4096 B` | `2 Hz` (`500 ms`, `I2C_NUM_1` 128x32) |

---

## 3. Shared IPC Contracts & Dependency Direction

### Component Dependency DAG (Acyclic)

```text
blackbox_core  (unchanged; LwRB + FSM + bb_sample_t / bb_job_t)
      ^
      |
blackbox_contracts  (header-only: bb_sample_msg_t, bb_write_req_t, bb_write_done_t, task configs)
      ^
      +--- blackbox_imu_i2c
      +--- blackbox_imu_spi
      +--- blackbox_storage
      +--- blackbox_interface
      |
    main/  (board_config.h, queue creation, common scheduling epoch, task wiring)
```

### IPC & Ownership Rules

1. **Sample Message (`bb_sample_msg_t`, `48 B`):** Sent by value on `q_samples` (depth `32`; `48-byte sample message × 32 entries = 1536 bytes`, excluding FreeRTOS queue overhead) using non-blocking `xQueueSend(..., 0)`. Full queue drops the sample and increments `queue_drops`. Carries both `accel_mg[3]` and `gyro_mdps[3]` so 6-axis angular velocity is preserved.
2. **Single Monotonic Clock Authority:** `acq_timestamp_us` is informational only. `core_fsm_task` stamps `esp_timer_get_time()` upon dequeuing from `q_samples` before calling `bb_ingest()` and drains `q_samples` before `bb_tick()`.
3. **Common Scheduling Epoch (`bb_sched_epoch_t`):** `app_main()` captures one baseline tick/timestamp before spawning `mpu_acq_task` (`+0 ms`) and `bmi_acq_task` (`+5 ms`). This coordinates nominal phase offsets without claiming exact hardware-synchronized 5 ms phase alignment.
4. **Write Request & Completion (`q_write_req` depth `1`, `q_write_done` depth `1`):** `bb_write_req_t.job.samples` points to `blackbox_core`'s static `event_buf`, which remains immutable from `bb_take_event()` until `bb_complete()`. If `xQueueSend(q_write_req, &req, 0)` fails, `core_fsm_task` immediately calls `bb_complete(..., BB_COMPLETE_FAIL)`.
5. **No `board_config.h` in Components:** Runtime pins, priorities, periods, and stack sizes are passed from `main/` via [`blackbox_task_contracts.h`](../../components/blackbox_contracts/include/blackbox_task_contracts.h).

---

## 4. Timing, Memory & Safety Boundaries

- **Engineering Targets Until Measured:** WCET budgets (`<= 0.3 ms` BMI, `<= 2.0 ms` MPU, `<= 0.5 ms` Core, `<= 300 ms` Storage, `<= 30 ms` OLED), Core 1 utilization (`33%` estimated vs `69.3%` Liu–Layland bound for `n=3`), and `>= 25%` stack HWM are **engineering targets**, not measured canonical telemetry or a formal hard-real-time schedulability proof.
- **Static Capture Window:** `400` pre + `1` trigger + `400` post (`801` records) retained (`<= 2048` Storage limit).
- **FAT32 Power-Loss Limitation:** Two-phase `.TMP -> fflush/fsync/fclose -> .CSV` prevents HTTP readers from seeing partial writes, but **FAT32 on microSD is NOT power-loss atomic**. `format_if_mount_failed` must remain `false`.
- **Hardware Supply Distinction (`v474` vs `HW-203`):** Contributor hardware notes identify a `v474` microSD module with an onboard `AMS1117-3.3` regulator supplied at `VCC = 5V` (3.3V SPI logic). Do not assume a previously referenced `HW-203` module has identical supply requirements.

---

## 5. Known Discrepancies (Pending Upstream Confirmation)

1. **Sensor IDs (`GOALS.md` vs `blackbox_storage.h`):** Contributor `GOALS.md` Goal 4 mentions `sensor=1` and `sensor=2` rows. Canonical [`blackbox_storage.h`](../../components/blackbox_storage/include/blackbox_storage.h) preserves `BB_SENSOR_MPU6050_I2C = 1`, `BB_SENSOR_ADXL345_SPI = 2`, and `BB_SENSOR_BMI160_SPI = 3` for CSV v1 backward compatibility. BMI160 records are NOT silently mapped to ID `2`.
2. **Gyroscope Retention in `blackbox_core` (Resolved in Phase 15E):** `bb_sample_t` in [`blackbox_core.h`](../../components/blackbox_core/include/blackbox_core.h) is extended from `32 B` to `40 B` (`gyro_valid` + `gyro_mdps[3]`), preserving signed 6-axis angular velocity end-to-end through `bb_sample_msg_t -> bb_sample_t -> LwRB -> event_buf -> bb_storage_writer_convert_request() -> CSV` (accel-only `gyro_valid == 0` zero-fills gyro). Storage writer static staging is right-sized to `801` samples (`32,040 B`), offsetting Core's `+9,616 B` buffer growth.
3. **Trigger Fallback & Event ID Continuity (Phase 15E):** Boot-time trigger fallback selects `BB_SENSOR_1` (`BB_EVENT_FLAG_TRIG_SPI`) when MPU6050 is unavailable and SPI IMU is healthy; runtime trigger failover is deferred to avoid mid-event trigger ownership switching. `bb_storage_get_event_id_state()` scans all finalized `E<7HEX>.CSV` files without a 128-file cap.
4. **MPU6050 `WHO_AM_I`:** Contributor `test_hw` reported `WHO_AM_I = 0x75`, whereas canonical [`blackbox_imu_i2c.h`](../../components/blackbox_imu_i2c/include/blackbox_imu_i2c.h) expects `0x68`. Confirm silicon variant / clone behavior before physical bring-up.

---

## 6. Phased Implementation Sequence

1. **Phase 15A (Complete):** Preserve inputs, add `blackbox_contracts`, reconcile `main/board_config.h` & `main/main.c`, verify host tests + ESP-IDF v5.4.4 build.
2. **Phase 15B (Complete):** Encapsulate `storage_writer_task` and write-duration telemetry (`last_write_duration_ms`, `max_write_duration_ms`) in `blackbox_storage` (`blackbox_storage_writer.c`) + host fault-injection tests (`12/12 PASS`) + ESP-IDF v5.4.4 `esp32s3` build (`0` project warnings).
3. **Phase 15C (Complete):** Implement `mpu_acq_task` (`blackbox_imu_i2c` + bounded `io_timeout_ms <= 10 ms`) and `bmi_acq_task` (`blackbox_imu_spi` + `>= 12 ms` ODR settle + bounded `STATUS` `DRDY` polling), plus shared epoch scheduling helpers (`bb_sched_*`) and deterministic host tests (`7/7` MPU + `12/12` BMI + contracts + E2E PASS); tasks remain unspawned in `main/main.c` until Phase 15E.
4. **Phase 15D (Complete):** Upgrade `ui_oled_task` (`blackbox_interface`, Core 0, Prio 2, Stack `4096 B`, `2 Hz` via `xTaskDelayUntil()` + overrun guard, 128x32 `512 B` active FB on `I2C_NUM_1`), `httpd` (`Core 0`, Prio 5, `8192 B`), `portMUX_TYPE` status snapshots with `bb_sensor_health_t`, Storage reader-lease `/download`, lightweight industrial dashboard, host tests (`12/12` Interface + `7/7` OLED), and ESP-IDF v5.4.4 `esp32s3` build (`0` warnings); default safe profile keeps `BB_ENABLE_OLED = 0`.
5. **Phase 15E (Complete):** Replaced `capture_core_task` with `core_fsm_task` (`main/bb_core_fsm.c`) + `q_samples` (depth `32`, `1536 B`) + shared-epoch `mpu_acq_task` / `bmi_acq_task`, extended `bb_sample_t` (`40 B`) for 6-axis gyro end-to-end, right-sized Storage staging to `801` samples (`32,040 B`), added unbounded `bb_storage_get_event_id_state()`, boot-time trigger fallback, and 10 s periodic diagnostics; verified all 10 host suites + ESP-IDF v5.4.4 safe & proposed builds (`0` project warnings). Hardware bring-up and upstream reconciliation remain pending.
