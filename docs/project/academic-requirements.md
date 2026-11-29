# Kebutuhan Akademik & Tujuan Pembelajaran

## 1. Pemisahan Sumber Kebutuhan (Mandat Kuliah vs Desain Internal)

1. **Acuan Materi Kuliah (`tugas sister.pptx`):**
   - Menampilkan blok sistem berbasis **ESP32-S3** dengan **display**, sensor **I2C**, sensor **SPI**, **SD card**, **SoftAP**, dan **scheduler (FreeRTOS)**.
   - Menekankan mahasiswa mempelajari library/driver resmi dan menyederhanakan (*reduce*) kode menjadi berkas `.h` dan `.c`/`.cpp` yang terstruktur.
   - *(Pertanyaan terbuka ke dosen: apakah wajib 2 perangkat per protokol atau 2 bus terpisah per protokol).*
2. **Rancangan Internal Tim (ConOps & SRS DC Power Glitch Blackbox):**
   - Spesifikasi pemantauan rel `12V DC`, laju sampling `500 Hz` (MCP3008 SPI) + `10 Hz` (INA219 I2C), jendela `1.0 s` *pre-event* + `2.0 s` *post-event* (`1500` sampel), dan tampilan OLED SSD1306 berasal dari kesepakatan desain internal tim.

> **Aturan Integritas Akademik:** Jangan menyajikan target internal tim seolah-olah merupakan mandat tertulis dosen, dan jangan mengklaim fitur `PLANNED` atau `UNVERIFIED ON HARDWARE` sudah diuji fisik.

## 2. Tujuan Pembelajaran Rekayasa

- Pemisahan antarmuka publik (`.h`) dan implementasi (`.c`) dalam **Embedded C** pada **ESP-IDF v5.4.4**.
- Akuisisi sinyal analog & daya (*Analog Front-End* `10:49`, SAR ADC **MCP3008** via **SPI**, shunt monitor **INA219** via **I2C**).
- Penyimpanan aman di **FATFS/VFS** (`.TMP` → `fsync` → `.CSV`) dengan integritas **IEEE 802.3 CRC-32**.
- Sinkronisasi tugas **FreeRTOS** dual-core (Core 1 akuisisi cepat vs Core 0 I2C/Writer/Wi-Fi/HTTP).
