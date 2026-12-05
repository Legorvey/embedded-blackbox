# Gambaran Umum Proyek — DC Power Glitch Blackbox

## 1. Masalah yang Diselesaikan

Anomali daya DC singkat seperti **voltage sag** (penurunan tegangan sesaat akibat *motor inrush*, *stall*, atau lonjakan beban) dan **brownout** sering berlangsung hanya **`5–100 ms`**. Instrumen standar seperti multimeter (rata-rata $200\text{--}500\text{ ms}$) atau *data logger* lambat (`1 Hz`) gagal menangkap bentuk gelombang gangguan tersebut, sementara penulisan terus-menerus ke kartu microSD memicu keausan NAND flash dan latensi tulis tinggi (`50–250 ms`).

## 2. Solusi: *Electrical Event-Based Recording*

**DC Power Glitch Blackbox** bekerja sebagai perekam kejadian kelistrikan (*Electrical Event Data Recorder*) berbasis **ESP32-S3** (ESP-IDF v5.4.4 + FreeRTOS):
1. **Daya Perekam Independen + Ground Bersama:** Sistem perekam dicatu dari sumber `5V USB / power bank → 3.3V` terpisah dari rel **12V DC** yang dipantau (dengan `GND` bersama), sehingga tetap beroperasi dan menulis ke SD meskipun rel 12V kolaps ke `0 V`.
2. **Akuisisi Multi-Rate (`PLANNED`):**
   - **MCP3008 (SPI3, 500 Hz / 2 ms)** di Core 1 merekam tegangan rel 12V melalui pembagi `10:49` + filter RC + clamp ke *ring buffer* **500 sampel (`1.0 s`) *pre-event***.
   - **INA219 (I2C, 10 Hz / 100 ms)** di Core 0 menyediakan konteks `bus_mv`, `current_ma`, dan `power_mw`.
3. **Deteksi Pemicu & Capture Post-Event:** Saat ambang batas terlampaui ($V_{\text{low}} = 10.5\text{ V}$, $V_{\text{high}} = 13.8\text{ V}$, atau $I_{\max} = 1.5\text{ A}$), sistem membekukan *pre-event* dan merekam **1000 sampel (`2.0 s`) *post-event*** = **1500 sampel total**.
4. **Persistensi Atomik & Integritas (`blackbox_storage`):** Paket event ditulis ke microSD melalui `E<7-hex>.TMP` → `fflush`/`fsync`/`fclose` → `rename` ke `.CSV` dengan checksum **IEEE 802.3 CRC-32**.
5. **Pemantauan & Unduhan (`blackbox_interface`):** Status sistem ditampilkan pada **OLED SSD1306** dan portal **Wi-Fi SoftAP + HTTP** untuk mengunduh berkas `.CSV` secara aman via *reader-lease*.

## 3. Ruang Lingkup & Batasan Jujur

- **Prototipe Akademik:** Dirancang untuk mata kuliah **Sistem Tertanam (UNPAD)** pada rel **DC tegangan rendah (12V)** — **dilarang keras** digunakan pada tegangan AC jala-jala (*mains*).
- **Transisi Arsitektur (Phase 12A):** Menggantikan arsitektur sebelumnya (*Motion Event Black Box*: ADXL345 + MPU6050) setelah konfirmasi bersama Trialdy. Driver baru (`MCP3008`, `INA219`), `blackbox_core`, dan skema `CSV v2` belum diimplementasikan (`PLANNED`).
- **Status Fisik:** Seluruh subsistem saat ini masih **`UNVERIFIED ON HARDWARE`**.
