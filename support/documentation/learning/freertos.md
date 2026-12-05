# FreeRTOS (*Real-Time Operating System*)

## 1. Konsep Dasar & Mekanisme Teknis
**FreeRTOS** adalah sistem operasi *real-time* kecil yang menjadwalkan beberapa **task** secara *preemptive* berdasarkan prioritas dan *system tick* (`CONFIG_FREERTOS_HZ`). Task berprioritas lebih tinggi akan langsung mengambil alih CPU saat siap berjalan, sementara task yang sedang menunggu (`vTaskDelay`, `xQueueReceive`, `xSemaphoreTake`) tidak memakan CPU.

## 2. Relevansi Langsung dengan Black Box
- `sdkconfig.defaults` menetapkan **`CONFIG_FREERTOS_HZ=1000`** (1 tick = `1 ms`), jauh lebih presisi untuk periode 10 ms (100 Hz) dibanding default `100 Hz` (1 tick = 10 ms).
- `blackbox_interface` menjalankan `ui_task` (prioritas 2, periode 1000 ms) dan task internal `httpd`/Wi-Fi.
- `blackbox_core` *(PLANNED)* akan memisahkan `sensor_task` (100 Hz) dari `storage_writer_task` agar latensi tulis SD tidak memblokir sampling.

## 3. Kesalahan Umum & *Trade-Off*
- **Kesalahan:** Menggunakan `vTaskDelay(pdMS_TO_TICKS(10))` untuk sampling periodik (menyebabkan *drift* karena waktu baca sensor ikut menambah periode); seharusnya memakai **`vTaskDelayUntil()`**.
- **Trade-off:** Menambah banyak task meningkatkan kebutuhan RAM untuk stack setiap task (`4096–6144 B` per task), sehingga jumlah task harus efisien.

## 4. Latihan Pemahaman
1. Mengapa `vTaskDelayUntil()` lebih tepat daripada `vTaskDelay()` untuk sampling 100 Hz?
2. Apa dampak jika `CONFIG_FREERTOS_HZ` disetel `100` alih-alih `1000`?

**Bacaan Terkait:** [`tasks-and-queues.md`](./tasks-and-queues.md) · [`mutexes-and-concurrency.md`](./mutexes-and-concurrency.md)
