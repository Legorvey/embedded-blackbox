# Konvensi Kode, Kontribusi & Alur Git

## 1. Konvensi Kode C

- Bahasa **Embedded C** murni dengan `#ifdef __cplusplus extern "C"` di semua header publik.
- Prefix simbol publik konsisten per modul: `bb_storage_*`, `bb_adxl345_*`, `bb_mpu6050_*`, `bb_interface_*`, `bb_oled_ssd1306_*`.
- Gunakan `int32_t`/`uint64_t` fixed-width dan satuan deterministik (`mg`, `mdps`, `us`).
- Periksa seluruh return `esp_err_t` dan bersihkan resource (*rollback*) saat `init()` gagal di tengah jalan.
- Jangan memakai `sscanf()` atau `format_if_mount_failed = true`.

## 2. Aturan Git & Batas Publikasi

- **Satu-satunya repositori Git:** `` (branch aktif `feat/system-integration`).
- Jangan menjalankan `git init` di folder induk `Black Box/`, dan jangan menyentuh `main` atau `feat/blackbox-storage-hardening`.
- Gunakan **Conventional Commits** (`docs(...)`, `feat(...)`, `fix(...)`, `test(...)`).
- Jangan men-commit `build/`, `sdkconfig` lokal, `.pio/`, kredensial, proposal internal, atau kode kontributor lain tanpa izin tertulis.
