# Pengukuran IMU (*Accelerometer* & *Gyroscope*)

> **Catatan Historis (*Superseded Architecture*):** Materi ini berasal dari arsitektur sebelumnya (*Motion Event Black Box* dengan MPU6050 & ADXL345). Untuk arsitektur aktif **DC Power Glitch Blackbox**, lihat [`dc-power-and-glitches.md`](./dc-power-and-glitches.md) dan [`mcp3008-spi-adc.md`](./mcp3008-spi-adc.md).

## 1. Konsep Dasar & Mekanisme Teknis
- **Accelerometer** mengukur percepatan linear termasuk gravitasi (`1 g ≈ 9.81 m/s²`) pada sumbu X, Y, Z. Saat diam mendatar, sumbu Z membaca sekitar `±1000 mg`.
- **Gyroscope** mengukur kecepatan sudut rotasi (dalam `deg/s` atau `mdps` = milli-degree per second).
- **DLPF & Sample Rate:** *Digital Low-Pass Filter* meredam getaran frekuensi tinggi agar tidak terjadi *aliasing* pada laju sampling 100 Hz.

## 2. Relevansi Langsung dengan Black Box
- **MPU6050:** 6-DOF (akselerometer `±8g` + giroskop `±500 dps`) pada `100 Hz` (`DLPF=3`, `SMPLRT_DIV=9`).
- **ADXL345:** 3-DOF akselerometer (`FULL_RES ±16g`, `256 LSB/g`) pada `100 Hz` — jangkauan `±16g` lebih tahan saturasi saat benturan keras dibanding `±8g`.
- Kedua sensor menghasilkan unit seragam `mg` dan `mdps` (`0` untuk giroskop ADXL345) di `bb_storage_sample_t`.

## 3. Kesalahan Umum & *Trade-Off*
- **Kesalahan:** Mencampur skala sensor yang salah saat konversi LSB ke `mg` (bug yang telah diperbaiki di Phase 8B workbench), atau lupa memperhitungkan gravitasi `1000 mg` saat membuat algoritma pemicu guncangan.
- **Trade-off:** Rentang `±16g` mencegah *clipping* saat benturan besar, tetapi resolusi per LSB sedikit lebih kasar dibanding `±2g`.

## 4. Latihan Pemahaman
1. Mengapa Black Box memakai dua sensor akselerometer (MPU6050 `±8g` dan ADXL345 `±16g`)?
2. Berapa nilai `gx_mdps` pada `bb_storage_sample_t` untuk sampel yang berasal dari ADXL345?

**Bacaan Terkait:** [`sensor-drivers.md`](./sensor-drivers.md) · [`../architecture/data-contracts.md`](../architecture/data-contracts.md)
