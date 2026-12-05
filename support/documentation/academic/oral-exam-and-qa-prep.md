# Persiapan Tanya-Jawab & Ujian Lisan (*Oral Exam Prep*)

## 10 Pertanyaan Teknis yang Sering Ditanyakan Penguji

1. **Mengapa tidak cukup memakai multimeter atau data logger 1 Hz untuk memantau gangguan daya 12V?**  
   *Kunci:* *Voltage sag* akibat *inrush* atau *brownout* hanya berlangsung `5–100 ms`; multimeter merata-rata `200–500 ms` sehingga *glitch* tidak terlihat. Sampling `500 Hz` (`2 ms`) menangkap $\ge 5$ titik dalam *glitch* `10 ms`.
2. **Mengapa catu daya ESP32-S3 harus terpisah dari rel 12V yang dipantau?**  
   *Kunci:* Jika rel 12V kolaps ke `0 V`, perekam tetap menyala untuk menyelesaikan penulisan file `.TMP` → `.CSV` ke microSD (dengan syarat `GND` keduanya terhubung bersama).
3. **Mengapa `SPI2_HOST` (microSD) dan `SPI3_HOST` (MCP3008) dipisah?**  
   *Kunci:* Operasi tulis/hapus internal microSD dapat menahan bus selama `50–250 ms`, yang akan merusak determinisme sampling `500 Hz` (`2 ms`) jika berbagi bus yang sama.
4. **Mengapa `vTaskDelayUntil()` pada tick 1000 Hz tidak otomatis menjamin jitter $< \pm 200\ \mu\text{s}$?**  
   *Kunci:* Resolusi tick 1 ms (`1000 us`) terlalu kasar untuk menjamin batas $\pm 200\ \mu\text{s}$; dibutuhkan pemicuan *hardware timer* (`GPTimer` / `esp_timer` + `xTaskNotifyFromISR`) dan pengukuran fisik dengan *logic analyzer*.
5. **Mengapa menggunakan MCP3008 (500 Hz) sekaligus INA219 (10 Hz)?**  
   *Kunci:* MCP3008 sangat cepat (`~24 us` transaksi SPI) untuk menangkap profil tegangan sesaat, sedangkan INA219 via I2C memberi konteks `bus_mv`, `current_ma`, dan `power_mw` terkalibrasi tanpa membebani bus cepat.
6. **Apa batasan penting dari gabungan data 500 Hz dan 10 Hz dalam satu baris CSV?**  
   *Kunci:* Nilai INA219 diperbarui setiap `100 ms` (50 sampel MCP3008), sehingga di antara pembaruan nilainya bersifat *zero-order hold* (bisa basi hingga `100 ms`).
7. **Mengapa resistor seri `1–2.2 ohm 5 W` bermasalah jika diuji pada `3.0 A`?**  
   *Kunci:* Disipasi $P = I^2 R = 3^2 \times 2.2 = 19.8\text{ W}$ ($\sim 4\times$ batas 5 W) dan mencapai $65.5\text{ W}$ saat hubung singkat 12V; dibutuhkan resistor $\ge 25\text{ W}$ atau suplai ber-*current-limit*.
8. **Mengapa `blackbox_storage` menulis ke `.TMP` lalu `rename()` ke `.CSV`, dan apakah itu 100% kebal mati listrik?**  
   *Kunci:* Mencegah portal HTTP mengunduh file setengah jadi. Tidak 100% kebal korupsi cluster FAT32 saat `rename()` bila daya perekam sendiri padam, itulah sebabnya suplai perekam diisolasi dari rel 12V.
9. **Mengapa `bb_storage_get_status()` memakai `__atomic_load_n` dan HTTP memakai *reader-lease*?**  
   *Kunci:* Agar tampilan OLED dan unduhan Wi-Fi yang lambat tidak memblokir mutex penulisan SD dan tidak menyebabkan *use-after-free* saat unmount.
10. **Mengapa `format_if_mount_failed` dipaksa `false` dan skema Power memakai `CSV v2`?**  
    *Kunci:* Mencegah data kartu SD terhapus otomatis akibat gangguan kontak sesaat, dan menjaga kompatibilitas penuh dengan format `CSV v1` serta 9/9 host test yang sudah ada.
