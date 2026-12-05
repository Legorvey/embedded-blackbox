# MCP3008 — 10-Bit SAR ADC via Antarmuka SPI

> **Kaitan dengan Proyek:** `blackbox_adc_spi` (`PLANNED`) akan menggunakan **MCP3008-I/P** pada **`SPI3_HOST`** ($\le 1\text{ MHz}$) untuk membaca tegangan rel 12V (melalui pembagi) pada **500 Hz**.

---

## 1. Mengapa Memakai ADC Eksternal MCP3008, Bukan ADC Internal ESP32-S3?

1. **Linearitas & Kalibrasi:** ADC internal ESP32 terkenal non-linear di ujung rentang dan rentan terhadap noise internal Wi-Fi/CPU, sedangkan MCP3008 memiliki *INL/DNL* $\le \pm 1\text{ LSB}$ yang deterministik.
2. **Isolasi Pin & Kesederhanaan:** MCP3008 berjalan native pada **`3.3V`**, cukup dikendalikan lewat transaksi SPI 3 byte, dan memenuhi pola komponen driver SPI terisolasi (`blackbox_adc_spi`).

---

## 2. Protokol Transaksi SPI 3-Byte (Single-Ended Channel 0)

MCP3008 berkomunikasi penuh dalam mode **SPI Mode 0 (`CPOL=0, CPHA=0`)** atau Mode 3 (`CPOL=1, CPHA=1`) dengan urutan bit *MSB-first*:

| Byte | TX (ESP32-S3 → MCP3008) | RX (MCP3008 → ESP32-S3) | Penjelasan |
|---|---|---|---|
| **Byte 0** | `0x01` (`0000 0001`) | *Don't care* | Bit `1` terakhir adalah **Start Bit**. |
| **Byte 1** | `0x80` (`1000 0000`) | `xxxx x0 B9 B8` | Bit 7 (`1`) = *Single-Ended*; Bit 6..4 (`000`) = **CH0**. Saat `SGL/DIFF` & `D2..D0` dikirim, MCP3008 melakukan *sampling* selama 1.5 clock lalu mengirim *Null Bit* (`0`) + 2 bit tertinggi (`B9..B8`). |
| **Byte 2** | `0x00` (`0000 0000`) | `B7 B6 B5 B4 B3 B2 B1 B0` | 8 bit terendah hasil konversi 10-bit. |

Ekstraksi hasil 10-bit (`0..1023`) di bahasa C tanpa *floating-point*:
```c
uint16_t raw = ((uint16_t)(rx[1] & 0x03U) << 8) | (uint16_t)rx[2];
```

---

## 3. Batasan Clock SPI & Waktu *Settling* pada 3.3V

- **Batas Datasheet:** Pada $V_{DD} = 2.7\text{ V}$, clock maksimum MCP3008 adalah **$1.35\text{ MHz}$** (dan $3.6\text{ MHz}$ pada $5\text{ V}$).
- **Pilihan Aman Proyek (`1 MHz`):** Pada $V_{DD} = 3.3\text{ V}$, memakai **$1\text{ MHz}$** memberi margin keandalan yang lebar dan durasi transfer sangat singkat:
  $$t_{\text{spi}} = \frac{24\text{ bit}}{1\text{ MHz}} = 24\ \mu\text{s}$$
  Ini hanya memakan **$1.2\%$** dari periode sampling `2000 us` (`500 Hz`).
- **Kebutuhan *Sample Time*:** Kapasitor *S/H* MCP3008 hanya punya waktu $1.5\ T_{\text{CLK}} = 1.5\ \mu\text{s}$ pada 1 MHz untuk mengisi muatan. Karena pembagi `10:49` memiliki impedansi Thevenin $\approx 7.96\text{ k}\Omega$, keberadaan kapasitor eksternal **`100 nF`** di pin `CH0` sangat membantu menyediakan reservoir muatan instan agar tegangan tidak turun (*droop*) saat sakelar *S/H* menutup.
