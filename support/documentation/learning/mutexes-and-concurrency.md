# Mutex & Konkurensi (*Concurrency*)

## 1. Konsep Dasar & Mekanisme Teknis
Ketika dua task mengakses sumber daya yang sama secara bersamaan (mis. FATFS microSD atau struct status), dapat terjadi *race condition* atau korupsi data.
- **Mutex (`xSemaphoreCreateMutexStatic`):** Mengunci akses sehingga hanya 1 task yang boleh masuk pada satu waktu; mendukung *priority inheritance* untuk mencegah *priority inversion*.
- **Spinlock (`portMUX_TYPE`):** Penguncian singkat untuk data kecil di memori (dipakai di `blackbox_interface.c`).
- **Atomic (`__atomic_load_n`):** Pembacaan 1 kata memori tanpa kunci (*lock-free*), dipakai di `bb_storage_get_status()`.

## 2. Relevansi Langsung dengan Black Box
- `blackbox_storage.c` melindungi seluruh operasi I/O FATFS dengan mutex statis, tetapi **sengaja melepas mutex** saat `bb_storage_read_event_chunk()` membaca file lewat *reader lease* agar unduhan Wi-Fi lambat tidak memblokir penulisan event baru.
- `bb_storage_deinit()` mengecek `active_readers > 0` agar SD tidak di-unmount saat HTTP handler masih membaca.

## 3. Kesalahan Umum & *Trade-Off*
- **Kesalahan:** Menahan mutex selama operasi jaringan lambat (membuat sistem tampak macet), atau lupa melepas mutex pada jalur *early return* error (**deadlock**).
- **Trade-off:** *Reader lease* menambah sedikit kompleksitas penghitung `active_readers`, tetapi krusial agar HTTP download dan penulisan event berjalan paralel dengan aman.

## 4. Latihan Pemahaman
1. Mengapa `bb_storage_get_status()` memakai `__atomic_load_n` alih-alih mengambil mutex Storage?
2. Apa yang terjadi jika `bb_storage_read_event_chunk()` memegang mutex Storage selama transfer HTTP?

**Bacaan Terkait:** [`../modules/storage/concurrency-and-reader-leases.md`](../modules/storage/concurrency-and-reader-leases.md) · [`../architecture/freertos-and-concurrency.md`](../architecture/freertos-and-concurrency.md)
