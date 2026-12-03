# Domain `learning/` — Perpustakaan Belajar Mandiri Sistem Tertanam

Seluruh materi di sini ditulis dalam **Bahasa Indonesia** dengan istilah teknis Inggris yang presisi, dan langsung ditautkan ke konteks proyek **DC Power Glitch Blackbox** (serta materi referensi historis Motion).

## Urutan Belajar yang Disarankan

### 1. Fondasi Bahasa C & Mikrokontroler
1. [`embedded-systems.md`](./embedded-systems.md) · [`microcontrollers-and-esp32-s3.md`](./microcontrollers-and-esp32-s3.md)
2. [`embedded-c.md`](./embedded-c.md) · [`headers-and-source-files.md`](./headers-and-source-files.md) · [`pointers-structs-enums-and-fixed-width-integers.md`](./pointers-structs-enums-and-fixed-width-integers.md)

### 2. Kelistrikan DC, AFE, ADC & Akuisisi Transien *(Baru — Phase 12A)*
3. [`dc-power-and-glitches.md`](./dc-power-and-glitches.md) — Sistem DC, daya ($P=VI, I^2R$), *voltage sag*, *swell*, & *brownout*.
4. [`analog-front-end-and-rc-filtering.md`](./analog-front-end-and-rc-filtering.md) — Pembagi tegangan `10:49`, impedansi Thevenin, filter RC, & clamp `3.3V`.
5. [`adc-and-sampling-theory.md`](./adc-and-sampling-theory.md) — SAR ADC, resolusi LSB, teori sampling 500 Hz, & ketidakpastian ukur.
6. [`mcp3008-spi-adc.md`](./mcp3008-spi-adc.md) — MCP3008 10-bit SAR ADC, transaksi SPI 3-byte, & *settling*.
7. [`ina219-and-current-shunts.md`](./ina219-and-current-shunts.md) — *Current shunt*, *high-side sensing*, register INA219, & kalibrasi *integer-only*.
8. [`multi-rate-acquisition-and-safe-demo.md`](./multi-rate-acquisition-and-safe-demo.md) — Akuisisi multi-rate (500 Hz + 10 Hz), *zero-order hold*, & keselamatan *test-rig* 12V.

### 3. Framework, Build & Periferal Dasar
9. [`esp-idf.md`](./esp-idf.md) · [`cmake.md`](./cmake.md) · [`gpio.md`](./gpio.md)
10. [`spi.md`](./spi.md) · [`i2c.md`](./i2c.md) · [`sensor-drivers.md`](./sensor-drivers.md)

### 4. Penyimpanan, RTOS & Konkurensi
11. [`microsd.md`](./microsd.md) · [`fatfs-and-vfs.md`](./fatfs-and-vfs.md) · [`csv-and-crc32.md`](./csv-and-crc32.md)
12. [`freertos.md`](./freertos.md) · [`tasks-and-queues.md`](./tasks-and-queues.md) · [`mutexes-and-concurrency.md`](./mutexes-and-concurrency.md) · [`ring-buffers.md`](./ring-buffers.md)
13. [`memory-management.md`](./memory-management.md) · [`dma.md`](./dma.md)

### 5. Konektivitas, Display, Uji & Git
14. [`wifi-softap.md`](./wifi-softap.md) · [`http-servers.md`](./http-servers.md) · [`oled-displays.md`](./oled-displays.md)
15. [`testing-and-debugging.md`](./testing-and-debugging.md) · [`git-and-github.md`](./git-and-github.md) · [`glossary-and-faq.md`](./glossary-and-faq.md)

### 6. Referensi Historis (Arsitektur Motion Sebelumnya)
- [`imu-measurements.md`](./imu-measurements.md) — Referensi konversi unit `mg`/`mdps` dari fase Motion Event Black Box (*superseded*).
