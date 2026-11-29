# Prosedur Hardware Bring-Up (Bertahap & Aman)

> **PERINGATAN KESELAMATAN:** Jangan menyambungkan rel 12V, beban motor, atau mem-flash firmware integrasi sebelum seluruh checklist keselamatan di bawah ini dan temuan audit pada [`../architecture/requirements-and-audit.md`](../architecture/requirements-and-audit.md#32-keselamatan-listrik--analog-front-end-afe) dipenuhi.

---

## Tahap 0 — Inspeksi Visual, Keselamatan Listrik & Multimeter (Sebelum Daya Masuk)

1. **Konfirmasi Board ESP32-S3:** Cek ukuran Flash ($\ge 4\text{ MB}$), keberadaan Octal PSRAM (mengunci GPIO `33..37`), dan susunan pin board fisik.
2. **Validasi Domain 3.3V:** Pastikan `MCP3008`, `INA219` (`Vcc`), `SSD1306`, dan modul `microSD` semuanya terhubung ke suplai logika **`3.3V`** (bukan `5V`).
3. **Verifikasi Ground Bersama & Isolasi Perekam:** Pastikan catu daya perekam (5V USB → 3.3V) terpisah dari rel 12V DUT, namun `GND` keduanya terhubung bersama dengan aman.
4. **Validasi AFE & Beban 12V (WAJIB):**
   - **Dilarang** memakai tegangan AC jala-jala (*mains*).
   - Ukur rasio pembagi $R_1=39\text{ k}\Omega, R_2=10\text{ k}\Omega$ dengan sumber DC uji $\le 12\text{ V}$ **sebelum** dihubungkan ke pin `CH0` MCP3008 (pastikan $V_{\text{CH0}} \le 2.5\text{ V}$).
   - Pastikan resistor pembatas/seri memiliki rating daya memadai ($\ge 25\text{ W}$ atau suplai dibatasi arus $\le 1.5\text{ A}$ — **jangan** menguji beban $3\text{ A}$ dengan resistor `5 W`).

## Tahap 1 — Bring-Up ESP32-S3 Kosong & USB Serial

1. Hubungkan ESP32-S3 via USB tanpa periferal eksternal.
2. Verifikasi port serial dan keluaran `idf.py monitor` terbaca bersih (starter `main/main.c` keluar dini dengan aman saat pin masih `GPIO_NUM_NC`).

## Tahap 2 — Bring-Up Periferal Terisolasi

1. **microSD (`blackbox_storage`):** Pasang pin `SPI2_HOST` + pull-up eksternal `SD_CS`, turunkan `max_freq_khz` ke `4000–10000` kHz untuk kabel jumper awal, jalankan `bb_storage_init()` + `bb_storage_self_test()`.
2. **MCP3008 (`blackbox_adc_spi`):** Uji pada `SPI3_HOST` ($\le 1\text{ MHz}$) dengan tegangan uji DC terkontrol; bandingkan hasil konversi `rail_mv` terhadap multimeter.
3. **INA219 (`blackbox_power_i2c`):** Uji I2C `0x40` dengan `bus_mv` dan beban resistif kecil yang diketahui ($0\text{ A}, 0.5\text{ A}, 1.0\text{ A}$), verifikasi terhadap multimeter.
4. **OLED & Wi-Fi SoftAP (`blackbox_interface`):** Uji I2C `0x3C` bersama INA219 (via mutex) dan verifikasi koneksi Wi-Fi SoftAP tanpa *brownout reset*.

## Tahap 3 — Uji Gabungan & Pengukuran Jitter

- Jalankan sampling 500 Hz + tulis event SD + unduh HTTP secara paralel sambil merekam log interval `esp_timer_get_time()` dan gelombang *logic analyzer* sebelum menyetujui demonstrasi beban 12V penuh.
