# Embedded C dalam Proyek ESP-IDF

## 1. Konsep Dasar & Mekanisme Teknis
**Embedded C** adalah bahasa C standar (C99/C11) yang digunakan dengan disiplin ketat: menghindari alokasi memori dinamis berulang (`malloc`/`free`) di jalur kritis, memeriksa setiap nilai kembalian fungsi error (`esp_err_t`), dan tidak bergantung pada *floating-point* yang tidak deterministik untuk format data.

## 2. Relevansi Langsung dengan Black Box
Seluruh 4 komponen yang tersedia (`blackbox_storage`, `blackbox_imu_spi`, `blackbox_imu_i2c`, `blackbox_interface`) ditulis dalam **bahasa C murni**:
- **Fixed-point integer:** Semua percepatan memakai `int32_t` dalam `mg` (`1000 mg = 1.0 g`) dan giroskop dalam `mdps` (`1000 mdps = 1.0 deg/s`), bebas bug format `NaN`/`Inf`.
- **Error propagation:** Hampir semua fungsi mengembalikan `esp_err_t` (`ESP_OK`, `ESP_ERR_INVALID_ARG`, `ESP_ERR_INVALID_STATE`, `ESP_FAIL`).
- **Static allocation:** `blackbox_storage.c` memakai `StaticSemaphore_t` untuk mutex dan `blackbox_imu_spi.c` memakai `DMA_ATTR` static buffer.

## 3. Kesalahan Umum & *Trade-Off*
- **Kesalahan:** Mengabaikan nilai kembalian `esp_err_t`, atau memakai `sscanf()`/`float` untuk parsing yang rentan *buffer overflow* dan variasi locale.
- **Trade-off:** Parser integer manual di `blackbox_storage.c` lebih panjang kodenya daripada `sscanf()`, tetapi jauh lebih aman dan deterministik.

## 4. Latihan Pemahaman
1. Apa keuntungan menyimpan akselerasi dalam `int32_t mg` dibanding `float g` di CSV?
2. Mengapa `blackbox_storage` memilih `xSemaphoreCreateMutexStatic()`?

**Bacaan Terkait:** [`headers-and-source-files.md`](./headers-and-source-files.md) · [`pointers-structs-enums-and-fixed-width-integers.md`](./pointers-structs-enums-and-fixed-width-integers.md)
