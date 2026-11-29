# CMake & Sistem Komponen ESP-IDF

## 1. Konsep Dasar & Mekanisme Teknis
ESP-IDF memakai **CMake** (dengan generator Ninja) untuk menyusun proyek menjadi komponen-komponen modular di dalam folder `components/`. Setiap komponen memiliki `CMakeLists.txt` yang memanggil `idf_component_register(...)` dengan:
- `SRCS`: daftar file `.c`
- `INCLUDE_DIRS`: folder header publik (`"include"`)
- `REQUIRES`: dependensi yang tipe datanya muncul di header publik komponen ini
- `PRIV_REQUIRES`: dependensi yang hanya dipakai di file `.c`

## 2. Relevansi Langsung dengan Black Box
- `blackbox_storage/CMakeLists.txt` mendeklarasikan `REQUIRES esp_driver_sdspi esp_driver_spi esp_driver_gpio` dan `PRIV_REQUIRES fatfs sdmmc vfs log freertos`.
- `blackbox_interface` di workbench membersihkan dependensi legacy `driver` dan menambahkan `blackbox_storage` ke `PRIV_REQUIRES`.
- Hanya boleh ada **satu** komponen `main` (`app_main()`) dalam satu proyek ESP-IDF gabungan.

## 3. Kesalahan Umum & *Trade-Off*
- **Kesalahan:** Memakai `FILE(GLOB_RECURSE ...)` secara sembarangan atau memasukkan folder `components/` yang berisi dua salinan komponen bernama sama (`blackbox_storage` lama di `blackbox_imu_sensors/`).
- **Trade-off:** Menuliskan daftar `SRCS` secara eksplisit sedikit lebih manual, tetapi mencegah file uji atau file lama ikut terkompilasi tanpa sengaja.

## 4. Latihan Pemahaman
1. Apa perbedaan `REQUIRES` dan `PRIV_REQUIRES` di `idf_component_register()`?
2. Mengapa proyek gabungan akan gagal *linking* jika `main.c` dari Storage, IMU, dan Interface digabung langsung?

**Bacaan Terkait:** [`esp-idf.md`](./esp-idf.md) · [`../development/environment-and-build.md`](../development/environment-and-build.md)
