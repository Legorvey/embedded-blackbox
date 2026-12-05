# Sistem Daya DC, Daya Listrik & Anomali Transien (*Voltage Sag, Swell, Brownout*)

> **Kaitan dengan Proyek:** Dokumen ini menjelaskan fisika kelistrikan dasar di balik arsitektur **DC Power Glitch Blackbox** — mengapa rel **12V DC** mengalami penurunan tegangan mendadak dan mengapa multimeter biasa gagal menangkapnya.

---

## 1. Besaran Dasar Sistem DC (*Voltage, Current, Power, Energy*)

Pada rangkaian arus searah (*Direct Current / DC*):
1. **Tegangan ($V$, Volt):** Beda potensial listrik antara rel positif dan ground (`GND`). Pada proyek ini, rel yang dipantau adalah **12V DC nominal**.
2. **Arus ($I$, Ampere):** Laju aliran muatan listrik ($I = V / R$ pada beban resistif).
3. **Daya Sesaat ($P$, Watt):** Laju transfer energi ke beban atau disipasi panas pada komponen:
   $$P = V \times I = I^2 R = \frac{V^2}{R}$$
   Rumus $P = I^2 R$ sangat krusial pada desain *test-rig*: jika arus naik $2\times$, panas pada resistor seri/shunt naik **$4\times$** (*kuadratik*).

---

## 2. Sumber Tegangan Nyata & Impedansi Sumber ($R_{\text{src}}$)

Sumber tegangan ideal selalu menjaga $V_{\text{rail}} = 12.0\text{ V}$ berapapun arusnya. Sumber nyata (adaptor, baterai, konverter DC-DC) memiliki **impedansi sumber internal** $R_{\text{src}}$ (atau resistor pembatas seri yang sengaja dipasang pada *test-rig*):

$$V_{\text{rail}} = V_{\text{src}} - (I_{\text{load}} \times R_{\text{src}})$$

Ketika beban tiba-tiba menarik arus besar ($I_{\text{load}}$ melonjak), jatuh tegangan $I_{\text{load}} \cdot R_{\text{src}}$ langsung menurunkan tegangan rel $V_{\text{rail}}$ yang dilihat oleh perangkat (*Device Under Test / DUT*).

---

## 3. Jenis Anomali Tegangan DC

| Istilah (*English*) | Arti Fisik | Penyebab Umum pada Sistem DC 12V | Dampak ke Perangkat |
|---|---|---|---|
| **Voltage Sag / Dip** | Penurunan tegangan sesaat (mis. $12\text{ V} \to 9.5\text{ V}$) lalu pulih | Arus *inrush* motor DC saat start, *motor stall*, switching beban berat | Reset mikrokontroler, relai bergetar, korupsi data |
| **Brownout** | Tegangan turun cukup lama/dalam di bawah ambang operasi aman ($< V_{\text{low}}$) | Beban berlebih berkepanjangan, suplai lemah, kabel panjang | *Brownout Detector (BOD)* me-reset MCU; tulis Flash gagal |
| **Voltage Swell / Spike** | Kenaikan tegangan sementara di atas nominal ($> V_{\text{high}}$) | Pelepasan beban induktif (*inductive kickback*), regulasi adaptor buruk | Kerusakan isolator/IC bila melampaui rating tegangan |
| **Short-Circuit Collapse** | Rel jatuh mendekati $0\text{ V}$ akibat hubung singkat | Korsleting kabel/beban sebelum sekring putus | Suplai *shutdown* atau komponen terbakar |

---

## 4. Mengapa Multimeter Tidak Cukup? (*Transient Acquisition*)

- **Multimeter Digital (DMM):** Umumnya melakukan integrasi/rata-rata selama $200\text{--}500\text{ ms}$ (update layar ~2–5 Hz). Sebuah *voltage sag* berdurasi **$10\text{--}50\text{ ms}$** nyaris tidak terlihat di layar DMM, padahal sudah cukup untuk me-reset mikrokontroler.
- **Data Logger Lambat (1–10 Hz):** Hanya mengambil 1 sampel setiap $100\text{--}1000\ \text{ms}$; seluruh kejadian *glitch* bisa terjadi di antara dua titik sampel.
- **Event Recorder (500 Hz + Pre/Post Trigger):** Mengambil sampel setiap **$2\text{ ms}$** ke *ring buffer* RAM sehingga bentuk gelombang sebelum pemicu (*pre-event*) dan pemulihan sesudah pemicu (*post-event*) terekam utuh tanpa memenuhi kartu SD saat kondisi normal.

---

## Bacaan Lanjutan
- [`analog-front-end-and-rc-filtering.md`](./analog-front-end-and-rc-filtering.md) — Cara menurunkan rel 12V ke domain `0..3.3V` dengan aman.
- [`adc-and-sampling-theory.md`](./adc-and-sampling-theory.md) — Mengapa `500 Hz` dipilih untuk *glitch* `10 ms`.
