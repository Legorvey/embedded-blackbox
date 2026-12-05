# Akuisisi Multi-Rate & Desain Demonstrasi Tegangan Rendah yang Aman

> **Kaitan dengan Proyek:** Menjelaskan bagaimana dua laju sampling berbeda (**500 Hz** MCP3008 + **10 Hz** INA219) digabungkan ke dalam satu rekaman event, serta aturan keselamatan merancang *test-rig* 12V.

---

## 1. Akuisisi Multi-Rate (500 Hz + 10 Hz) & *Zero-Order Hold*

Menggabungkan sensor cepat dan sensor lambat dalam satu baris CSV menciptakan pola **multi-rate**:
- **`rail_mv` (500 Hz / `2 ms`):** Segar di setiap baris sampel. Menangkap bentuk kurva *voltage sag* secara detail.
- **`bus_mv`, `current_ma`, `power_mw` (10 Hz / `100 ms`):** Diperbarui setiap 50 sampel MCP3008. Selama `98 ms` di antara dua pembacaan INA219, nilai terakhir dipertahankan (*zero-order hold*).

**Implikasi Analisis Data:** Jika sebuah *voltage sag* berlangsung `15 ms` dan pulih sebelum siklus `100 ms` INA219 berikutnya tiba, kolom `rail_mv` akan menunjukkan penurunan tajam, sementara `current_ma` pada baris tersebut masih mencerminkan nilai sebelum atau sesudah *glitch*. Memahami sifat *telemetry freshness* ini penting saat presentasi dan evaluasi grafik.

---

## 2. Jendela Pre-Event & Post-Event

Dengan `500` sampel *pre-event* (`1.0 s`) + `1000` sampel *post-event* (`2.0 s`):
- **Pre-event (`1.0 s`):** Memperlihatkan kondisi rel `12V` yang stabil sebelum gangguan terjadi (*baseline* pra-insiden).
- **Post-event (`2.0 s`):** Memperlihatkan apakah rel berhasil pulih (*recovery*), mengalami osilasi, atau jatuh ke *brownout* permanen.
- **Total (`1500` sampel):** Membutuhkan `1500 × 16 B = 24,000 B` RAM untuk *snapshot* dan tetap berada di bawah batas aman `BB_STORAGE_MAX_SAMPLES = 2048`.

---

## 3. Desain *Test-Rig* Demonstrasi Tegangan Rendah yang Aman

Untuk mendemonstrasikan *voltage sag* di depan dosen tanpa merusak komponen atau membahayakan pengguna:

1. **Dilarang Keras Tegangan Jala-Jala AC (*Mains*):** Gunakan hanya adaptor/catu daya DC terisolasi **$\le 12\text{ V}$** (lebih aman lagi jika memakai *bench power supply* dengan fitur *current limit*).
2. **Perhitungan Rating Daya Resistor Seri ($P = I^2 R$):**
   - Jangan berasumsi resistor **`5 W`** aman pada arus puncak **`3.0 A`**. Pada $R_{\text{src}} = 2.2\ \Omega$ dan $I = 3.0\text{ A}$, disipasi mencapai **$19.8\text{ W}$** ($\approx 4\times$ batas 5 W), dan saat hubung singkat penuh 12V mencapai **$65.5\text{ W}$**.
   - **Solusi Aman:** Gunakan resistor daya **$\ge 25\text{ W}$** (*wirewound* dengan heatsink), batasi arus sumber pada **$\le 1.0\text{--}1.5\text{ A}$**, dan picu beban uji hanya secara sesaat (*momentary push-button*).
3. **Proteksi Beban Induktif (*Flyback Diode*):** Jika beban berupa motor DC kecil, pasang dioda *flyback* paralel terbalik melintasi terminal motor untuk meredam lonjakan tegangan induktif ($V = L \cdot dI/dt$) saat tombol dilepas. Pastikan rating arus dioda sesuai dengan arus *stall* motor (1N4007 hanya untuk $\le 1\text{ A}$ kontinu).
4. **Daya Perekam Independen + Ground Bersama:** Catu ESP32-S3 dari `5V USB / power bank` terpisah, sambungkan `GND` bersama dengan hati-hati, dan verifikasi pembagi tegangan dengan multimeter sebelum menyambungkan pin ADC.
