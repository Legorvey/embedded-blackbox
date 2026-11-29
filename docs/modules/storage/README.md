# Modul `blackbox_storage` â€” Penyimpanan Event microSD

- **Pemilik:** Aditya (Terkonfirmasi)
- **Lokasi Kanonis:** [`components/blackbox_storage/`](../../../components/blackbox_storage/README.md)
- **Peringatan Provenance:** Jangan gunakan salinan lama di `blackbox_imu_sensors/components/blackbox_storage/`.
- **Status Verifikasi:** `9/9 PASS` host tests (MinGW GCC 4.9.2 & MATLAB lcc64), cross-compile `162,760` B `0 warnings`, historical full IDF v5.4.4 build `205,056` B, **`UNVERIFIED ON HARDWARE`**.

## Peta Dokumen Storage

1. [`api-reference.md`](./api-reference.md) â€” Daftar lengkap seluruh fungsi publik, struct konfigurasi, struct event/sampel, dan *test hooks*.
2. [`implementation-and-csv-crc32.md`](./implementation-and-csv-crc32.md) â€” Mekanisme mount SDSPI/FATFS, penulisan atomik `.TMP`â†’`.CSV`, skema CSV `v1`, dan kalkulasi IEEE 802.3 CRC-32.
3. [`concurrency-and-reader-leases.md`](./concurrency-and-reader-leases.md) â€” Mutex statis FreeRTOS, status atomik *lock-free*, dan pola *reader lease* Phase 11 untuk HTTP download aman.
4. [`integration-and-troubleshooting.md`](./integration-and-troubleshooting.md) â€” Contoh pemanggilan untuk `blackbox_core` & `blackbox_interface`, error codes, dan solusi masalah umum.

## Urutan Belajar yang Disarankan

1. Baca [`api-reference.md`](./api-reference.md) untuk mengenal batas kontrak publik.
2. Pelajari [`implementation-and-csv-crc32.md`](./implementation-and-csv-crc32.md) sambil membaca [`docs/CODE_WALKTHROUGH.md`](./code-walkthrough.md).
3. Pahami [`concurrency-and-reader-leases.md`](./concurrency-and-reader-leases.md) sebelum menghubungkan `blackbox_interface` atau `blackbox_core`.
