# Pertanyaan Terbuka & Register Risiko

## 1. Pertanyaan Terbuka Tim (Wajib Dijawab)

1. **Arsitektur Final:** Apakah tim secara resmi menyetujui rekomendasi Phase 11B untuk melanjutkan **Motion Event Black Box**?
2. **Kepemilikan Dzikra vs Abraham:** Bagaimana pembagian kontribusi aktual antara Abraham dan Dzikra pada `blackbox_imu_spi` dan `blackbox_imu_i2c`?
3. **Status `blackbox_core`:** Kapan Trialdy menyerahkan implementasi awal `blackbox_core`?
4. **Izin Publikasi & Lisensi:** Apakah Abraham, Dzikra, Fakih, dan Trialdy menyetujui publikasi kode ke repo GitHub publik dengan lisensi terbuka?
5. **Hardware Fisik:** Board ESP32-S3 apa yang tersedia (Flash/PSRAM?), apa pinout finalnya, dan apakah OLED SSD1306 dipasang?

## 2. Register Risiko (*Risk Register*)

| Risiko | Dampak | Tingkat | Mitigasi |
|---|---|---|---|
| Keterlambatan `blackbox_core` dari Trialdy | Sistem tidak dapat diintegrasikan *end-to-end* | **Tinggi** | Kontrak data & API sudah dikunci di `docs/architecture/data-contracts.md`. |
| Partisi app 1 MiB tidak cukup (`920,076` B sudah terpakai) | Gagal *flash* saat Core ditambahkan | **Tinggi** | Gunakan Flash `>= 4 MiB` dan partisi factory `>= 2 MiB`. |
| Brownout 3.3V saat Wi-Fi + tulis SD bersamaan | Reset spontan & risiko korupsi FAT32 | **Sedang–Tinggi** | Catu daya 3.3V memadai + `hw-test` bertahap sebelum demo. |
| Tidak ada konfirmasi hardware fisik tepat waktu | Demo bergantung pada simulasi | **Sedang** | Jalankan `docs/hardware/hardware-bringup.md` sedini mungkin. |
