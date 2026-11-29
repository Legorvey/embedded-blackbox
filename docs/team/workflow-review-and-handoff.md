# Alur Kerja Review & Serah Terima Modul

## Checklist Review Sebelum Modul Diimpor ke Repo Kanonis

1. **Kompatibilitas ESP-IDF v5.4.4:** Komponen mengkompilasi bersih pada target `esp32s3` tanpa API usang (`driver/i2c.h`).
2. **Satu `app_main()`:** Tidak membawa `main/main.c` atau `src/main.c` duplikat ke komponen.
3. **Konflik Nama Komponen:** Tidak menyertakan salinan lama `blackbox_storage` dari `blackbox_imu_sensors/`.
4. **Izin & Lisensi:** Kontributor asli menyetujui publikasi kode ke repositori GitHub publik.
5. **Dokumentasi & Bukti:** Menggunakan [`module-handoff-template.md`](../templates/module-handoff-template.md) dan [`test-evidence-template.md`](../templates/test-evidence-template.md) dengan pemisahan tegas antara *host test* dan *hardware test*.
