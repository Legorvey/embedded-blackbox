# Konversi Analog-ke-Digital (ADC), Teori Sampling & Ketidakpastian Pengukuran

> **Kaitan dengan Proyek:** Menjelaskan mengapa sistem memakai **MCP3008 (10-bit SAR ADC)** pada **500 Hz** dan sumber error apa saja yang memengaruhi akurasi pembacaan `rail_mv`.

---

## 1. Cara Kerja *Successive Approximation Register (SAR) ADC*

Berbeda dari sensor digital (I2C/SPI) yang langsung mengirim angka matang, **ADC** mengukur tegangan analog kontinu dan mengubahnya menjadi bilangan bulat biner:

1. **Sample-and-Hold ($S/H$):** Sakelar internal menghubungkan pin input ke kapasitor kecil internal (~20 pF pada MCP3008) selama *acquisition time* agar tegangan tersimpan stabil.
2. **Successive Approximation (Biner Search):** Komparator internal membandingkan tegangan tersimpan terhadap $V_{\text{REF}}/2$, $V_{\text{REF}}/4$, ..., sebanyak $N$ langkah ($N = 10$ bit untuk MCP3008) untuk menghasilkan kode `0..1023` ($2^{10} - 1$).

$$\text{Kode ADC} = \left\lfloor \frac{V_{\text{in}}}{V_{\text{REF}}} \times (2^N - 1) \right\rfloor$$

- **1 LSB (*Least Significant Bit*):** Langkah tegangan terkecil yang dapat dibedakan ADC:
  $$\Delta V_{\text{ADC}} = \frac{3.3\text{ V}}{1023} \approx 3.226\text{ mV/LSB}$$
  Setelah dikalikan rasio pembagi tegangan `49/10` ($V_{\max} = 16.17\text{ V}$), resolusi pada rel 12V adalah:
  $$\Delta V_{\text{rail}} = \frac{16.17\text{ V}}{1023} \approx \mathbf{15.81\text{ mV/LSB}}$$

---

## 2. Teori Sampling (*Nyquist vs Transient Waveform Resolution*)

1. **Teorema Nyquist–Shannon:** Untuk merekonstruksi sinyal periodik dengan frekuensi maksimum $f_{\max}$ tanpa *aliasing*, diperlukan $f_s > 2 f_{\max}$.
2. **Resolusi Bentuk Gelombang Transien:** Pada *black box* kelistrikan, kita tidak hanya mencari frekuensi sinus, melainkan bentuk *voltage sag* berdurasi $\Delta t \approx 10\text{ ms}$. Untuk memperoleh minimal **5 titik sampel** di dalam *glitch* 10 ms:
   $$f_s \ge \frac{5\text{ sampel}}{0.010\text{ s}} = \mathbf{500\text{ Hz}} \quad (T_s = 2\text{ ms})$$
3. **Aliasing & Filter Anti-Aliasing:** Sinyal noise switching frekuensi tinggi ($> 250\text{ Hz}$) yang masuk ke ADC akan terlipat (*aliased*) ke frekuensi rendah jika tidak diredam oleh filter RC pada *Analog Front-End*.

---

## 3. Kalibrasi ADC & Ketidakpastian Pengukuran (*Measurement Uncertainty*)

Mengapa angka `rail_mv` dari rumus ideal belum tentu sama persis dengan multimeter?

| Sumber Ketidakpastian | Dampak pada Skala 12V | Mitigasi Praktis |
|---|---|---|
| **Toleransi $V_{\text{REF}}$ (Rel 3.3V LDO)** | Jika LDO ESP32-S3 meleset $\pm 3\%$, pembacaan 12V meleset **$\pm 360\text{ mV}$** + *ripple* Wi-Fi/SD. | Ukur tegangan `3.3V` aktual atau gunakan IC referensi presisi; kalibrasi faktor skala. |
| **Toleransi Resistor Pembagi ($\pm 1\%$ / $\pm 5\%$)** | Resistor 5% dapat menggeser rasio `10:49` hingga beberapa ratus mV pada 12V. | Pakai resistor $\le 1\%$ dan lakukan kalibrasi 2-titik terhadap multimeter. |
| **Kuantisasi 10-bit & Noise** | Error kuantisasi dasar $\pm 0.5\text{ LSB} \approx \pm 7.9\text{ mV}$, ditambah *ground bounce*. | Pemisahan *ground return* analog & penggunaan kapasitor bypass 100 nF dekat pin `VREF`/`VDD`. |

---

## Bacaan Lanjutan
- [`mcp3008-spi-adc.md`](./mcp3008-spi-adc.md) — Detail protokol SPI 3-byte MCP3008.
- [`analog-front-end-and-rc-filtering.md`](./analog-front-end-and-rc-filtering.md) — Perhitungan filter RC & impedansi sumber.
