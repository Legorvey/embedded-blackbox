# HTTP Server Tertanam (`esp_http_server`)

## 1. Konsep Dasar & Mekanisme Teknis
`esp_http_server` adalah server HTTP ringan di ESP-IDF yang mendaftarkan *URI handler* (mis. `GET /` dan `GET /download`) pada port 80. Untuk berkas besar di sistem tertanam, server menggunakan **`httpd_resp_send_chunk()`** (*Transfer-Encoding: chunked*) agar berkas dikirim per potongan kecil tanpa menyalin seluruh berkas ke RAM.

## 2. Relevansi Langsung dengan Black Box
- **Kiriman Asli Fakih (`blackbox_interface/`):** `GET /download` masih mengembalikan string statis stub.
- **Workbench Phase 10 (`interface_integration_workbench/`):** `GET /` menampilkan status + daftar `.CSV` dari `bb_storage_list_completed_events()`, dan `GET /download?file=E...CSV` memvalidasi nama file dengan `bb_storage_is_completed_event_filename()` lalu mengirim isi berkas per `1024 B`.
- **Kontrak Phase 11:** `blackbox_storage` menyediakan *reader lease* (`bb_storage_open_completed_event`, `read_event_chunk`, `close_event_reader`) untuk akses paralel yang aman dari mutex.

## 3. Kesalahan Umum & *Trade-Off*
- **Kesalahan:** Tidak memvalidasi parameter query `?file=...` (membuka celah *path traversal* seperti `../../`), atau lupa memanggil `httpd_resp_send_chunk(req, NULL, 0)` di akhir respons chunked.
- **Trade-off:** Membatasi `max_concurrent_downloads` (`1..3`, selalu `<= max_open_files - 1`) membatasi jumlah browser yang mengunduh bersamaan, tetapi menjamin writer SD card tidak pernah kehabisan *file descriptor*.

## 4. Latihan Pemahaman
1. Mengapa query `?file=...` wajib divalidasi dengan `bb_storage_is_completed_event_filename()`?
2. Mengapa `max_concurrent_downloads` tidak boleh sama dengan `max_open_files` Storage?

**Bacaan Terkait:** [`wifi-softap.md`](./wifi-softap.md) · [`../modules/storage/concurrency-and-reader-leases.md`](../modules/storage/concurrency-and-reader-leases.md)
