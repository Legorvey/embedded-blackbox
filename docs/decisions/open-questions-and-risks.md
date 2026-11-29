# Pertanyaan Terbuka & Register Risiko

## 1. Pertanyaan Terbuka Tim (Wajib Dijawab Sebelum Phase 12B/Hardware)

1. **Penugasan Driver Baru (`TBD`):** Siapa yang mengimplementasikan `blackbox_adc_spi` (MCP3008) dan `blackbox_power_i2c` (INA219)? *(Kiriman `blackbox_imu/` dari Dzikra telah diaudit pada Phase 12B.1 sebagai driver MPU6050 `LEGACY_MOTION_ONLY` yang identik dengan salinan di `blackbox_imu_sensors/`; penugasan driver Power tetap menunggu konfirmasi tim).*
2. **Keselamatan Resistor Uji & Beban 12V (`NFR-04`):** Bagaimana rancangan final *test-rig* 12V agar disipasi resistor seri tidak melampaui rating 5 W (mis. memakai resistor $\ge 25\text{ W}$ atau pembatasan arus *bench supply* $\le 1.5\text{ A}$)?
3. **Topologi Clamp & Referensi ADC:** Apakah `CH0` MCP3008 memakai clamp Schottky ke rel 3.3V (dengan analisis *back-powering*) atau dioda lain, dan apakah rel 3.3V LDO cukup akurat sebagai $V_{\text{REF}}$?
4. **Mekanisme Pemicu 500 Hz (`NFR-01`):** Apakah tim menyetujui penggunaan `GPTimer` / `esp_timer` + `xTaskNotifyFromISR()` untuk memenuhi target jitter $< \pm 200\ \mu\text{s}$?
5. **Kontrak `bb_power_sample_t` & Buffer:** Persetujuan tim atas rekomendasi struct **24-byte** (`int32_t power_mw`, `ina_age_ms`, `sample_flags`), `trigger_reason`, `trigger_index` (`< 1.0 s` pasca-boot), serta kebijakan *drop* vs *buffer* kedua saat Writer sibuk (lihat tabel keputusan di [`docs/architecture/data-contracts.md`](../architecture/data-contracts.md)).
6. **Driver OLED (`FR-05`):** Apakah memakai kembali `bb_oled_ssd1306` (framebuffer 1 KB di workbench) atau menulis varian *page-mode text-only*?
7. **Klasifikasi Brief Dosen:** Apakah dosen mewajibkan *dua perangkat per protokol* atau *dua bus terpisah per protokol*?
8. **Hardware Fisik & Izin Publikasi:** Varian board ESP32-S3 (Flash $\ge 4\text{ MB}$?), ketersediaan MCP3008/INA219/SSD1306, pinout GPIO final, serta persetujuan lisensi publikasi kode kontributor.

---

## 2. Register Risiko (*Risk Register*)

| Risiko | Dampak | Tingkat | Mitigasi |
|---|---|---|---|
| Disipasi resistor $1\text{--}2.2\ \Omega$ 5 W terlampaui ($19.8\text{ W}$ @ $3\text{ A}$) | Overheat, komponen terbakar saat *stall*/short | **Kritis** | Larangan uji fisik sebelum resistor $\ge 25\text{ W}$ atau pembatas arus aktif dipasang. |
| Jitter `vTaskDelayUntil()` pada tick 1 ms melanggar target $\pm 200\ \mu\text{s}$ | Distorsi sumbu waktu transien 500 Hz | **Tinggi** | Gunakan `GPTimer` + `xTaskNotifyFromISR()` di Core 1 dan ukur dengan *logic analyzer*. |
| *Back-powering* melalui clamp AFE saat 12V ON & perekam OFF | Kerusakan pin/LDO 3.3V ESP32-S3 | **Tinggi** | Verifikasi jalur arus bocor dioda clamp dan pastikan urutan penyalaan aman. |
| Keterlambatan `blackbox_core` & driver baru (`MCP3008`, `INA219`) | Integrasi *end-to-end* tertunda | **Tinggi** | Kunci kontrak `CSV v2` & API driver lebih dulu sebelum integrasi Core. |
| INA219 `10 Hz` basi hingga `100 ms` saat *glitch* singkat | Interpretasi arus/daya keliru pada plot CSV | **Sedang** | Dokumentasikan semantik *zero-order hold* 10 Hz & tambahkan flag kesegaran jika disepakati. |
| Partisi app 1 MiB tidak cukup (`920,076` B sudah terpakai) | Gagal *flash* saat Core + Wi-Fi digabung | **Tinggi** | Gunakan Flash $\ge 4\text{ MiB}$ dan `partitions.csv` app $\ge 1.5\text{--}2.0\text{ MB}$. |
