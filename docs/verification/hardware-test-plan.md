# Rencana Uji Perangkat Keras Fisik (*Hardware Test Plan*)

> **Prasyarat Mutlak:** Pengujian di bawah ini **dilarang dijalankan** sebelum checklist keselamatan AFE & beban 12V di [`../hardware/hardware-bringup.md`](../hardware/hardware-bringup.md) dan [`../architecture/requirements-and-audit.md`](../architecture/requirements-and-audit.md#32-keselamatan-listrik--analog-front-end-afe) terpenuhi.

| ID Uji | Skenario Uji Fisik | Kriteria Lulus |
|---|---|---|
| **HW-01** | **Bench Safety & AFE Check:** Uji pembagi `10:49` + clamp pada suplai DC terbatas arus (`0..15 V`) tanpa ESP32-S3 terhubung. | Tegangan `CH0` $\le 3.3\text{ V}$ di seluruh rentang, tidak ada *back-powering* saat rel 3.3V mati, suhu komponen normal. |
| **HW-02** | **Storage Bring-Up:** Mount microSD FAT32 & `bb_storage_self_test()` pada `SPI2_HOST`. | `ESP_OK`, `BBTEST00` tertulis & terhapus bersih tanpa error FATFS atau auto-format. |
| **HW-03** | **Kalibrasi MCP3008 & INA219:** Cross-check pembacaan `rail_mv`, `bus_mv`, `current_ma`, `power_mw` terhadap multimeter presisi pada `0 A`, `0.5 A`, `1.0 A`. | Pembacaan stabil dalam batas toleransi kalibrasi yang disepakati; 0 timeout I2C/SPI selama 60 detik. |
| **HW-04** | **Determinisme 500 Hz (`NFR-01`):** Ukur interval sampling via `esp_timer_get_time()` + toggle GPIO pada *logic analyzer* saat microSD menulis & HTTP mengunduh bersamaan. | Jitter periodik **$< \pm 200\ \mu\text{s}$** ($N \ge 10.000$ sampel) tanpa sampel hilang. |
| **HW-05** | **Capture Sag Terkendali & CRC-32:** Picu *voltage sag* 12V aman ($1.5\text{--}2.5\text{ V}$ drop dengan resistor $\ge 25\text{ W}$ / *current limit*) dan periksa file `E*.CSV` di PC. | Terhitung 1500 baris (500 pre + 1000 post), `offset_ms` konsisten, dan lolos verifikasi CRC-32. |
| **HW-06** | **SoftAP & OLED Konkuren:** Unduh file `.CSV` melalui Wi-Fi SoftAP sambil OLED `0x3C` aktif dan rel 12V disimulasikan turun ke `0 V`. | Perekam tetap menyala (suplai independen), tidak terjadi *brownout reset*, dan unduhan `.CSV` utuh. |
