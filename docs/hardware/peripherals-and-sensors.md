# Periferal, Sensor & Catatan Kompatibilitas

## 1. Periferal Utama — DC Power Glitch Blackbox (Aktif)

### 1.1 Kartu microSD (SDSPI)
- **Antarmuka:** SPI Mode 0 melalui `sdspi_host` (`SPI2_HOST`), kecepatan default `20 MHz` (`SDMMC_FREQ_DEFAULT = 20000` kHz; turunkan ke `4000–10000` kHz saat memakai kabel jumper breadboard).
- **Format:** FAT32. `format_if_mount_failed` **wajib `false`** untuk mencegah penghapusan data tak sengaja.

### 1.2 MCP3008-I/P (`blackbox_adc_spi` — `PLANNED`)
- **Jenis:** 10-bit SAR ADC 8-channel, antarmuka SPI (Mode 0,0 / 1,1).
- **Konfigurasi Target:** `SPI3_HOST`, clock $\le 1\text{ MHz}$ pada `3.3V` ($V_{DD} = V_{REF} = 3.3\text{ V}$), transaksi 3-byte single-ended CH0 ($\approx 24\ \mu\text{s}$), sampling `500 Hz`.
- **Analog Front-End:** Pembagi tegangan `10:49` ($R_1 = 39\text{ k}\Omega, R_2 = 10\text{ k}\Omega$), filter RC `100 nF` ($f_c \approx 200\text{ Hz}$), dan clamp proteksi 3.3V (*topologi clamp menunggu validasi akhir*). Skala penuh `0..16.17 V` ($\approx 15.81\text{ mV/LSB}$).

### 1.3 INA219 / CJMCU-219 (`blackbox_power_i2c` — `PLANNED`)
- **Jenis:** High-side DC current/bus-voltage/power monitor 12-bit dengan resistor shunt onboard $0.1\ \Omega$.
- **Konfigurasi Target:** `I2C_NUM_0` (`driver/i2c_master.h`), alamat `0x40`, suplai **`3.3V`**, pembacaan konteks `10 Hz` (`bus_mv`, `current_ma`, `power_mw`) memakai aritmetika integer.
- **Batas Hardware:** Rating arus teoritis $3.2\text{ A}$ ($320\text{ mV}$ shunt drop), disipasi shunt $0.1\ \Omega$ mencapai $1.024\text{ W}$ pada $3.2\text{ A}$ — wajib verifikasi rating daya resistor shunt pada modul fisik.

### 1.4 OLED SSD1306 (`0x3C` — `TBD / CANDIDATE`)
- **Antarmuka:** `I2C_NUM_0` berbagi bus (`existing_bus`) dengan INA219 di bawah proteksi mutex I2C ($\le 20\text{ ms}$ timeout).
- **Catatan Desain:** Workbench Interface memiliki `bb_oled_ssd1306` (framebuffer 1 KB, nonaktif default), sedangkan SRS mengusulkan driver *page-mode text-only* tanpa framebuffer. Keputusan final masih terbuka.

---

## 2. Periferal Historis (Motion Event Black Box — *Superseded*)

> Bagian ini dipertahankan sebagai referensi rekayasa dari fase sebelumnya (`imu_integration_workbench/`):
- **ADXL345 (`blackbox_imu_spi`):** Akselerometer 3-sumbu SPI Mode 3 (`2 MHz`, `DEVID=0xE5`, `100 Hz`, `±16g`, unit `mg`).
- **MPU6050 (`blackbox_imu_i2c`):** IMU 6-DOF I2C (`400 kHz`, alamat `0x68`, `WHO_AM_I=0x68`, `100 Hz`, unit `mg`/`mdps`).
- **Catatan MPU9250:** Jika modul fisik ternyata MPU9250 (`WHO_AM_I = 0x71`), driver MPU6050 (`0x68`) akan menolak inisialisasi kecuali disesuaikan.
