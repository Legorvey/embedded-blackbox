# Setup Lingkungan & Perintah Build / Uji

## 1. Standar Toolchain

- **Target:** `esp32s3`
- **Framework:** **ESP-IDF v5.4.4** (Windows PowerShell profile: `C:\Espressif\tools\Microsoft.v5.4.4.PowerShell_profile.ps1`)
- **Host Compilers (untuk unit test tanpa hardware):** MinGW GCC (`4.9.2`) / MATLAB `lcc64` (pada Storage).

## 2. Perintah Uji & Build per Lokasi

### A. Storage Kanonis (``)
- **Host tests + cross-compile:**
  ```powershell
  powershell -NoProfile -ExecutionPolicy Bypass -File .\tests\run_tests.ps1
  ```
- **Full firmware build (dari dalam `` pada ESP-IDF v5.4.4 PowerShell):**
  ```powershell
  idf.py set-target esp32s3
  idf.py build
  ```

### B. Workbench IMU (`imu_integration_workbench/`)
- **Mocked host tests (`9/9`):** `.\imu_integration_workbench\tests\run_imu_tests.ps1`
- **ESP-IDF verify:** `idf.py -C .\imu_integration_workbench\esp_idf_verify -B "$env:TEMP\bb_imu8b_build" build`

### C. Workbench Interface & OLED (`interface_integration_workbench/`)
- **Mocked host tests (`16/16`):** `.\interface_integration_workbench\tests\run_interface_tests.ps1`
- **ESP-IDF combined build:** `idf.py -C .\interface_integration_workbench\esp_idf_verify -B "$env:TEMP\bb_iface10_build" build`

> **Catatan:** Pada fase dokumentasi ini, tidak ada software yang diinstal dan tidak ada firmware yang di-flash ke hardware.
