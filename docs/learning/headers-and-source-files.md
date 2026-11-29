# Header (`.h`) vs Source File (`.c`)

## 1. Konsep Dasar & Mekanisme Teknis
Dalam C, **berkas header (`.h`)** berfungsi sebagai *kontrak publik* (deklarasi struct, enum, konstanta, dan prototipe fungsi), sedangkan **berkas sumber (`.c`)** berisi *implementasi tersembunyi* (variabel `static`, helper internal, dan isi fungsi). Pemisahan ini mencegah ketergantungan sirkular dan menjaga modularitas tim.

## 2. Relevansi Langsung dengan Black Box
- Setiap komponen di `components/<nama>/` menaruh API publik di `include/*.h` dan menyembunyikan detail di `*.c`:
  - `blackbox_storage.h` mendeklarasikan `bb_storage_write_event()`, sedangkan `s_storage` (state internal, mutex, `active_readers`) disembunyikan sebagai `static` di `blackbox_storage.c`.
  - Semua header memakai `#ifndef ... #define ... #endif` (*include guard*) dan `#ifdef __cplusplus extern "C"`.

## 3. Kesalahan Umum & *Trade-Off*
- **Kesalahan:** Menaruh definisi variabel global atau isi fungsi non-inline di file `.h` (menyebabkan error *multiple definition* saat linking), atau lupa *include guard*.
- **Trade-off:** Menyembunyikan struct internal (seperti `struct bb_storage_event_reader` yang *opaque* di `blackbox_storage.h`) mencegah modul lain merusak pointer `FILE *`, meski menambah sedikit fungsi accessor.

## 4. Latihan Pemahaman
1. Mengapa `bb_storage_event_reader_t` dideklarasikan sebagai *opaque struct* di `blackbox_storage.h`?
2. Apa fungsi `#ifdef __cplusplus extern "C"` pada header C?

**Bacaan Terkait:** [`embedded-c.md`](./embedded-c.md) · [`cmake.md`](./cmake.md)
