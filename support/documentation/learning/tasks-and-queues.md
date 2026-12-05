# Task & Queue di FreeRTOS

## 1. Konsep Dasar & Mekanisme Teknis
- **Task:** Unit eksekusi independen dengan stack sendiri (`xTaskCreate`).
- **Queue (`xQueueCreate`, `xQueueSend`, `xQueueReceive`):** Saluran antrean *thread-safe* (FIFO) untuk mengirim data antar-task tanpa variabel global yang rawan *race condition*. Untuk struct besar, biasanya yang dikirim melalui Queue adalah **pointer** ke buffer yang kepemilikannya dikelola ketat.

## 2. Relevansi Langsung dengan Black Box
- `blackbox_core` *(PLANNED)* akan memakai **Queue** untuk menghubungkan `sensor_task` (produsen event) ke `storage_writer_task` (konsumen yang memanggil `bb_storage_write_event()`).
- Karena `sizeof(bb_event_record_t)` + 2048 sampel berukuran besar (~96 KiB), Queue sebaiknya mengirim pointer ke slot buffer statis/terkelola, bukan menyalin 96 KiB per item Queue.

## 3. Kesalahan Umum & *Trade-Off*
- **Kesalahan:** Mengalokasikan stack task terlalu kecil (memicu *Stack Overflow* saat memanggil `printf`/`fprintf` atau `httpd`), atau mengirim pointer ke variabel lokal (*stack*) yang sudah keluar dari scope.
- **Trade-off:** Queue *by-value* aman dari *use-after-free* untuk struct kecil, sedangkan Queue *by-pointer* wajib untuk buffer besar seperti snapshot 2048 sampel.

## 4. Latihan Pemahaman
1. Mengapa `storage_writer_task` membutuhkan stack minimal `4096–6144 B`?
2. Apa risiko jika `sensor_task` menimpa buffer event sebelum `storage_writer_task` selesai menulisnya?

**Bacaan Terkait:** [`freertos.md`](./freertos.md) · [`ring-buffers.md`](./ring-buffers.md)
