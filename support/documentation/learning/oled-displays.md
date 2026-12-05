# Display OLED (SSD1306 I2C)

## 1. Konsep Dasar & Mekanisme Teknis
Layar OLED **SSD1306** (`128x64` piksel monokrom) menyimpan peta piksel dalam *framebuffer* berukuran `128 × 64 / 8 = 1024 byte`, dibagi menjadi 8 *page* horizontal (masing-masing tinggi 8 piksel). Mikrokontroler menggambar karakter ke framebuffer di RAM, lalu mengirimkannya ke layar melalui bus **I2C** (alamat `0x3C` atau `0x3D`).

## 2. Relevansi Langsung dengan Black Box
- Di kiriman asli Fakih (`blackbox_interface/`), tampilan OLED masih disimulasikan lewat `ESP_LOGI("[OLED] ...")`.
- Di `interface_integration_workbench/`, kandidat opsional [`bb_oled_ssd1306`](../modules/oled/README.md) diimplementasikan memakai `driver/i2c_master.h` dan **nonaktif secara default** (`CONFIG_BB_INTERFACE_OLED_ENABLE=n`).
- Jika diaktifkan di `I2C_NUM_0` bersama MPU6050, OLED wajib berbagi `i2c_master_bus_handle_t` melalui `existing_bus`.

## 3. Kesalahan Umum & *Trade-Off*
- **Kesalahan:** Melakukan `bb_oled_ssd1306_flush()` setiap loop cepat (menghabiskan bandwidth I2C 400 kHz dan mengganggu sensor MPU6050).
- **Trade-off:** Menjalankan refresh OLED di `ui_task` setiap `1000 ms` sangat ringan dan cukup untuk status manusia (`STATE`, `AP`, `EVT`).

## 4. Latihan Pemahaman
1. Dari mana datangnya angka `1024 B` pada `BB_OLED_FB_MAX_BYTES`?
2. Mengapa `bb_oled_ssd1306` disetel nonaktif secara default di workbench?

**Bacaan Terkait:** [`i2c.md`](./i2c.md) · [`../modules/oled/README.md`](../modules/oled/README.md)
