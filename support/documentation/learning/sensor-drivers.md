# Perancangan Driver Sensor (*Sensor Drivers*)

## 1. Konsep Dasar & Mekanisme Teknis
**Driver sensor** yang baik membungkus detail register perangkat keras (alamat register, bit konfigurasi, faktor skala) di balik API bersih (`init`, `read_sample`, `self_test`, `deinit`) sehingga modul aplikasi (`blackbox_core`) tidak perlu mengetahui nomor register internal chip.

## 2. Relevansi Langsung dengan Black Box
Pada `imu_integration_workbench/`, *hardening* Phase 8B menunjukkan standar kualitas driver sensor:
- **Identifikasi chip:** Memeriksa `DEVID == 0xE5` (ADXL345) dan `WHO_AM_I == 0x68` (MPU6050) saat `init()` dan `self_test()`.
- **Jeda stabilisasi:** MPU6050 memberi jeda `35 ms` setelah bangun dari sleep dan `10 ms` settle sebelum membaca sampel.
- **Validasi & Rollback:** Menolak rentang/clock tidak valid dan membebaskan handle bus jika langkah `init()` di tengah gagal.

## 3. Kesalahan Umum & *Trade-Off*
- **Kesalahan:** Melakukan *burst read* tanpa memastikan urutan byte (*big-endian* pada MPU6050 vs *little-endian* pada ADXL345), atau mengabaikan error `deinit()`.
- **Trade-off:** Mengembalikan satuan fisik (`mg`, `mdps`) langsung dari driver mempermudah pemanggil, meski menambah sedikit operasi aritmetika integer di driver.

## 4. Latihan Pemahaman
1. Mengapa `bb_mpu6050_init()` memeriksa `WHO_AM_I == 0x68`?
2. Apa yang terjadi jika driver melakukan *malloc* atau *bus init* lalu gagal di langkah terakhir tanpa rollback?

**Bacaan Terkait:** [`imu-measurements.md`](./imu-measurements.md) · [`../modules/imu-spi/README.md`](../modules/imu-spi/README.md)
