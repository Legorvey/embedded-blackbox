# ESP32-S3, Inventaris Hardware & Batas Kelistrikan

> **Status Fisik:** Seluruh komponen perangkat keras di bawah ini berstatus **`UNVERIFIED ON HARDWARE`**. Tidak ada pengkabelan fisik atau uji beban 12V yang disetujui sebelum audit keselamatan pada [`../architecture/requirements-and-audit.md`](../architecture/requirements-and-audit.md) diselesaikan.

---

## 1. Inventaris Hardware — DC Power Glitch Blackbox (Aktif)

| Komponen | Model / Varian Target | Bus & Peran | Status Ketersediaan / Verifikasi |
|---|---|---|---|
| **Mikrokontroler** | ESP32-S3 (Flash/PSRAM **`TBD`**, butuh Flash $\ge 4\text{ MB}$) | Pemrosesan Dual-Core, Wi-Fi SoftAP, HTTP | `TBD / UNVERIFIED` |
| **Fast SPI ADC** | **MCP3008-I/P** (10-bit SAR ADC, PDIP-16, 3.3V) | `SPI3_HOST` ($\le 1\text{ MHz}$) — 500 Hz rel 12V (CH0) | `PLANNED / UNVERIFIED` |
| **Slow I2C Power Monitor** | **INA219** (CJMCU-219, $0.1\ \Omega$ shunt, $0\text{--}26\text{ V}$ / $3.2\text{ A}$) | `I2C_NUM_0` (`0x40`, **3.3V**) — 10 Hz V/I/P | `PLANNED / UNVERIFIED` |
| **Penyimpanan** | Modul microSD SPI **3.3V** + kartu FAT32 (`8–32 GB`) | `SPI2_HOST` — persistensi `.CSV` via `blackbox_storage` | `UNVERIFIED ON HARDWARE` (driver `IMPLEMENTED`) |
| **Display Lokal** | **OLED SSD1306** 0.96" `128x64` (`0x3C`, 3.3V) | `I2C_NUM_0` — status UI ($\le 5\text{ Hz}$) | `TBD / CANDIDATE` (kandidat di workbench) |
| **Analog Front-End (AFE)** | Pembagi $R_1=39\text{ k}\Omega, R_2=10\text{ k}\Omega$, C $100\text{ nF}$, clamp 3.3V | Pengkondisian 12V DC → `0..3.3V` CH0 | `DESIGN AUDIT PENDING` |
| **Demo Test Rig 12V** | Adaptor 12V DC + beban terkontrol + resistor seri + 1N4007 | Simulasi *voltage sag* terkontrol | **BLOCKED SAFETY AUDIT** (lihat catatan 5 W di bawah) |

---

## 2. Batas Kelistrikan & Keselamatan Wajib

1. **Daya Perekam Independen + Ground Bersama (*Shared GND*):**
   - Perekam (ESP32-S3, MCP3008, INA219, OLED, microSD) dicatu terpisah dari sumber `5V USB / power bank → 3.3V` agar tetap hidup saat rel 12V DUT turun ke `0 V`.
   - `GND` sistem 3.3V dan `GND` rel 12V DUT **wajib terhubung bersama** sebagai referensi tegangan.
2. **Domain Logika 3.3V Ketat:**
   - GPIO ESP32-S3 **tidak** *5V-tolerant*. Seluruh IC (`MCP3008`, `INA219`, `SSD1306`, `microSD`) wajib disuplai **`3.3V`** (jangan pernah menghubungkan `INA219 VCC` ke `5V`).
3. **Larangan Tegangan Jala-Jala (*Mains*):**
   - **Dilarang keras** melakukan eksperimen pada tegangan AC jala-jala. Proyek ini dibatasi ketat pada rel DC tegangan rendah (nominal `12V DC`).
4. **Peringatan Kritis Resistor Uji 5 W:**
   - Resistor seri $1\text{--}2.2\ \Omega$ **5 W** yang diusulkan pada ConOps akan mendisipasikan hingga **$19.8\text{ W}$** pada arus $3.0\text{ A}$ ($I^2 R$) atau **$65.5\text{ W}$** saat hubung singkat 12V. **Jangan merakit atau menguji beban** sebelum menggunakan *current-limited bench supply* atau resistor daya $\ge 25\text{ W}$.

---

## 3. Inventaris Historis (Motion Event Black Box — *Superseded*)

- **ADXL345 (`SPI3_HOST`)** & **MPU6050 (`I2C_NUM_0`, `0x68`)**: driver *hardened* tersimpan di `imu_integration_workbench/` (*local-only, git-ignored*) sebagai referensi historis arsitektur Motion.
