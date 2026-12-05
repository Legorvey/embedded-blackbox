# Manajemen Memori (*Heap, Stack & Static Allocation*)

## 1. Konsep Dasar & Mekanisme Teknis
Pada mikrokontroler tanpa *swap memory*:
- **Stack:** Menyimpan variabel lokal dan *call frame* per task FreeRTOS. Jika penuh → *Stack Overflow* (crash langsung).
- **Heap:** Memori dinamis (`malloc`/`free`). Alokasi-dealokasi berulang dengan ukuran berbeda memicu **fragmentasi heap**.
- **Static/BSS:** Dialokasikan sejak waktu kompilasi; ukurannya pasti dan tidak pernah terfragmentasi.

## 2. Relevansi Langsung dengan Black Box
- `blackbox_storage` memakai `StaticSemaphore_t` (`xSemaphoreCreateMutexStatic`), bukan mutex heap.
- `blackbox_interface` di workbench menampung `GET /download` lewat **buffer chunk `1024 B`** (`httpd_resp_send_chunk`), bukan memuat seluruh berkas CSV `~120 KB` ke RAM.
- `sdkconfig.defaults` menaikkan `CONFIG_ESP_MAIN_TASK_STACK_SIZE=6144` agar fungsi FATFS/printf tidak menyebabkan *stack overflow*.

## 3. Kesalahan Umum & *Trade-Off*
- **Kesalahan:** Mendeklarasikan array besar (mis. `char buf[8192]`) sebagai variabel lokal di dalam fungsi (menghabiskan stack task), atau memuat file CSV penuh ke `malloc()`.
- **Trade-off:** *Chunked streaming* (`1024 B`) menambah beberapa panggilan `fread`/`httpd_resp_send_chunk`, namun menjaga margin heap/DIRAM ESP32-S3 saat Wi-Fi aktif.

## 4. Latihan Pemahaman
1. Mengapa `blackbox_interface` di workbench mengirim CSV dalam potongan `1024 B`?
2. Apa risiko meletakkan `bb_storage_sample_t samples[2048]` sebagai variabel lokal di stack `app_main()`?

**Bacaan Terkait:** [`../architecture/bus-topology-and-resources.md`](../architecture/bus-topology-and-resources.md) · [`http-servers.md`](./http-servers.md)
