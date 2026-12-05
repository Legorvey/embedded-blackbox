# Pengujian & Debugging Bertingkat

## 1. Konsep Dasar & Mekanisme Teknis
Dalam rekayasa sistem tertanam, bug tidak seharusnya langsung dicari di atas chip fisik karena siklus *compileâ€“flashâ€“debug* lambat. Pengujian dibagi bertingkat:
1. **Host Unit & Fault-Injection Tests:** Mengkompilasi kode C di PC dengan *stub/mock* driver hardware agar logika parser, CRC-32, state machine, dan konkurensi dapat diuji dalam hitungan detik.
2. **Cross-Compilation & ELF Linking:** Memastikan kode bersih tanpa warning pada compiler target (`xtensa-esp32s3-elf-gcc -Wall -Wextra -Werror`) dan seluruh simbol tertaut.
3. **Hardware-in-the-Loop / Bring-Up:** Menguji sinyal fisik, tegangan, dan timing nyata di board ESP32-S3.

## 2. Relevansi Langsung dengan Black Box
- `tests/run_tests.ps1` menjalankan cross-compile + **9/9 host test** pada GCC 4.9.2 dan MATLAB lcc64 (termasuk 11 titik *fault injection* & konkurensi 4 thread).
- `imu_integration_workbench/tests/run_imu_tests.ps1` menjalankan **9/9** *mocked* host test.
- `interface_integration_workbench/tests/run_interface_tests.ps1` menjalankan **16/16** *mocked* host test.

## 3. Kesalahan Umum & *Trade-Off*
- **Kesalahan:** Mengklaim *mocked host test* yang lulus berarti sistem pasti berjalan di perangkat keras fisik (*false confidence*).
- **Trade-off:** Menulis *mock* membutuhkan usaha awal, tetapi membuat regresi logika langsung terdeteksi sebelum menyentuh hardware.

## 4. Latihan Pemahaman
1. Apa perbedaan utama antara *host test* (`BB_STORAGE_HOST_TEST`) dan uji *ELF link* ESP-IDF?
2. Apa kegunaan *fault injection* (simulasi kegagalan `fopen`/`fsync`/`ENOSPC`) pada suite uji Storage?

**Bacaan Terkait:** [`../verification/verification-status.md`](../verification/verification-status.md) Â· [`../development/debugging-and-troubleshooting.md`](../development/debugging-and-troubleshooting.md)
