# Analog Front-End (AFE): Pembagi Tegangan, Filter RC & Proteksi Clamp

> **Kaitan dengan Proyek:** Sebelum rel **12V DC** masuk ke pin `CH0` **MCP3008** (`3.3V` max), sinyal harus diturunkan skalanya, disaring dari noise frekuensi tinggi, dan dilindungi dari lonjakan tegangan.

---

## 1. Pembagi Tegangan (*Voltage Divider*) `10:49`

Dengan $R_1 = 39\text{ k}\Omega$ (sisi atas, ke rel `12V`) dan $R_2 = 10\text{ k}\Omega$ (sisi bawah, ke `GND`):

$$V_{\text{adc}} = V_{\text{rail}} \times \frac{R_2}{R_1 + R_2} = V_{\text{rail}} \times \frac{10}{49} \approx 0.20408 \times V_{\text{rail}}$$

- Pada $V_{\text{rail}} = 12.0\text{ V}$: $V_{\text{adc}} = 2.449\text{ V}$ (aman di dalam rentang `0..3.3V`).
- Pada $V_{\text{adc}} = 3.3\text{ V}$ (skala penuh): $V_{\text{rail,max}} = 3.3 \times 4.9 = \mathbf{16.17\text{ V}}$ ($\sim 35\%$ *headroom* di atas 12V untuk menangkap *swell/spike*).

---

## 2. Impedansi Sumber Thevenin & Filter *Low-Pass* RC

Dari sudut pandang pin `CH0` MCP3008, kedua resistor pembagi terlihat paralel (*Thevenin equivalent resistance*):

$$R_{\text{th}} = R_1 \parallel R_2 = \frac{39\text{ k}\Omega \times 10\text{ k}\Omega}{39\text{ k}\Omega + 10\text{ k}\Omega} \approx \mathbf{7.96\text{ k}\Omega}$$

Ketika kapasitor $C = 100\text{ nF}$ dipasang paralel dengan $R_2$ (antara `CH0` dan `GND`), terbentuk **filter RC low-pass orde-1**:

$$\tau = R_{\text{th}} \cdot C \approx 7.96\text{ k}\Omega \times 100\text{ nF} = \mathbf{796\ \mu\text{s}}$$
$$f_c = \frac{1}{2\pi \tau} \approx \mathbf{200\text{ Hz}}$$

**Dua efek penting yang wajib dipahami:**
1. **Positif:** Meredam *switching noise* frekuensi tinggi (anti-aliasing untuk sampling 500 Hz) dan bertindak sebagai reservoir muatan bagi kapasitor *S/H* MCP3008.
2. **Trade-off:** Sinyal lonjakan sangat singkat ($< 1\text{ ms}$) akan sedikit dihaluskan oleh konstanta waktu $\tau \approx 0.8\text{ ms}$, sementara *voltage sag* target (`5–100 ms`) tetap tertangkap dengan baik.

---

## 3. Proteksi Clamp `3.3V` & Risiko *Back-Powering*

Jika rel 12V melonjak melebihi $16.17\text{ V}$, tegangan di `CH0` bisa melewati `VDD + 0.3V` MCP3008 dan merusak dioda ESD internal chip. Oleh karena itu dipasang rangkaian **clamp**:
- **Dioda Schottky ke Rel `3.3V`:** Menjepit tegangan berlebih ke rel `3.3V` (arus dibatasi oleh $R_1 = 39\text{ k}\Omega$). **Waspada *Back-Powering*:** jika suplai `3.3V` perekam **mati** sementara rel `12V` menyala, arus dari `12V` mengalir melalui $R_1$ dan dioda clamp masuk ke rel `3.3V` yang mati!
- **Dioda Zener `3.3V` ke `GND`:** Tidak menyebabkan *back-powering* ke rel `3.3V`, **tetapi** dioda Zener tegangan rendah memiliki lengkungan (*soft knee*) yang mulai bocor arus sejak ~2.5V–3.0V sehingga membuat pembacaan ADC di atas ~12V menjadi tidak linear.

> Pemilihan topologi clamp final harus divalidasi di bangku uji (*bench test*) dengan multimeter sebelum dihubungkan ke MCP3008/ESP32-S3.
