# Konkurensi, Mutex Statis & *Reader Lease* Phase 11

## 1. Mengapa Ada Dua Pola Sinkronisasi?

- **Operasi Penulisan & Administrasi (`bb_storage_write_event`, `list_completed_events`, `self_test`, `deinit`):** Dilindungi mutex statis FreeRTOS (`xSemaphoreCreateMutexStatic`) agar tidak terjadi *race condition* pada FATFS atau state internal.
- **Pembacaan Status (`bb_storage_get_status`):** Memakai `__atomic_load_n` agar task UI tidak pernah macet saat penulisan SD card memakan waktu puluhan/ratusan milidetik.
- **Pembacaan File HTTP (`bb_storage_open_completed_event`, `read_event_chunk`, `close_event_reader`):** Memakai pola *reader lease* agar klien Wi-Fi lambat yang mengunduh berkas ~120 KB tidak menahan mutex Storage.

## 2. Alur *Reader Lease*

1. `bb_storage_open_completed_event(filename, &reader, &size)`:
   - Validasi `bb_storage_is_completed_event_filename(filename)` (menolak path traversal atau `.TMP`).
   - Di bawah mutex: cek tidak sedang `unmounting`, cek `active_readers < max_readers` (`max_readers = min(max_open_files - 1, 15)` sehingga 1 slot selalu tersisa untuk writer), lalu naikkan `active_readers`.
   - Di luar mutex: alokasikan struct reader dan `fopen(..., "rb")`. Jika `fopen` gagal, kurangi kembali `active_readers` di bawah mutex.
2. `bb_storage_read_event_chunk(reader, buf, size, &bytes_read)`: Memanggil `fread()` **tanpa mutex**.
3. `bb_storage_close_event_reader(reader)`: Menutup `FILE *`, membebaskan reader, dan mengurangi `active_readers` di bawah mutex.
4. `bb_storage_deinit()`: Jika `active_readers > 0`, mengembalikan `ESP_ERR_INVALID_STATE` agar HTTP handler tidak mengalami *use-after-free*.
