# Pointer, Struct, Enum & Fixed-Width Integers

## 1. Konsep Dasar & Mekanisme Teknis
- **Fixed-width integers (`<stdint.h>`):** `uint8_t`, `int16_t`, `int32_t`, `uint64_t` menjamin ukuran bit yang pasti di semua arsitektur (PC 64-bit maupun ESP32-S3 32-bit).
- **Enum (`typedef enum`):** Memberi nama bermakna pada nilai diskrit (mis. `bb_sys_state_t`, `bb_storage_status_t`).
- **Struct (`typedef struct`):** Mengelompokkan data terkait (mis. `bb_storage_sample_t`, `bb_event_record_t`).
- **Pointer (`*`):** Mengirim alamat memori struct besar tanpa menyalin seluruh isi struct di stack (*pass-by-reference*), serta mengembalikan hasil lewat *output parameter* (mis. `*out_sample`).

## 2. Relevansi Langsung dengan Black Box
- `bb_storage_write_event(const bb_event_record_t *event, ...)` menerima `const` pointer agar tidak menyalin ribuan byte sampel dan menjamin Storage tidak mengubah data milik `Core`.
- `bb_storage_compute_samples_crc32()` menserialisasi 9 field `bb_storage_sample_t` menjadi tepat 37 byte *little-endian* agar CRC-32 identik antara PC host test dan ESP32-S3.

## 3. Kesalahan Umum & *Trade-Off*
- **Kesalahan:** Melakukan `memcpy` atau CRC langsung atas `sizeof(bb_storage_sample_t)` mentah—berbahaya karena *struct padding* antar-compiler bisa berbeda!
- **Trade-off:** Menggunakan `int` biasa lebih singkat diketik, tetapi berisiko overflow atau beda ukuran antar platform dibanding `int32_t`/`uint64_t`.

## 4. Latihan Pemahaman
1. Mengapa CRC-32 di `blackbox_storage.c` memproses field satu per satu alih-alih `crc32(samples, sizeof(*samples))`?
2. Apa arti kata kunci `const` pada parameter `const bb_event_record_t *event`?

**Bacaan Terkait:** [`../architecture/data-contracts.md`](../architecture/data-contracts.md) · [`csv-and-crc32.md`](./csv-and-crc32.md)
