# Format CSV & Checksum CRC-32

## 1. Konsep Dasar & Mekanisme Teknis
- **CSV (*Comma-Separated Values*):** Format teks sederhana berbasis baris yang mudah dibaca manusia dan dibuka di Excel, Python, atau MATLAB.
- **CRC-32 (*Cyclic Redundancy Check 32-bit*):** Algoritma polinomial (**IEEE 802.3**, polinomial terbalik `0xEDB88320`) yang menghasilkan *checksum* 32-bit deterministik untuk mendeteksi korupsi bit tidak sengaja atau berkas terpotong (*truncation*).

## 2. Relevansi Langsung dengan Black Box
- `blackbox_storage` menulis skema `CSV v1`: 8 baris komentar `# `, 1 baris nama kolom, baris data (`mg`, `mdps`), dan footer `# END_EVENT,count=<N>,crc32=0x<8-HEX>`.
- `bb_storage_compute_samples_crc32()` menghitung CRC-32 atas representasi biner *little-endian* 37 byte per sampel (9 field `bb_storage_sample_t`) agar hasilnya identik antara PC host test dan ESP32-S3.
- `bb_storage_verify_event_file()` memvalidasi ulang baris demi baris (tanpa `sscanf`) dan membandingkan CRC-32 footer.

## 3. Kesalahan Umum & *Trade-Off*
- **Kesalahan:** Mengira CRC-32 adalah pengaman kriptografis (CRC-32 hanya mendeteksi korupsi acak, bukan pemalsuan data), atau memakai `float` di CSV yang bisa menghasilkan `NaN`/`Inf`.
- **Trade-off:** Format CSV teks (~120 KB untuk 2048 sampel) lebih besar daripada format biner mentah (~75 KB), namun jauh lebih mudah diaudit saat praktikum dan debugging.

## 4. Latihan Pemahaman
1. Apa yang dideteksi oleh footer `# END_EVENT,count=<N>,crc32=0x...`?
2. Mengapa CRC-32 dihitung secara eksplisit per byte *little-endian*?

**Bacaan Terkait:** [`../modules/storage/implementation-and-csv-crc32.md`](../modules/storage/implementation-and-csv-crc32.md) · [`pointers-structs-enums-and-fixed-width-integers.md`](./pointers-structs-enums-and-fixed-width-integers.md)
