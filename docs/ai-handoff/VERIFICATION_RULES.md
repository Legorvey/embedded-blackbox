# VERIFICATION_RULES.md — Aturan Verifikasi & Kejujuran Epistemik AI

Setiap klaim teknis yang dihasilkan asisten AI **wajib** diberi label tingkat kepastian yang jujur:

1. **`[CODE]` — Fakta Kode Sumber Aktual:** Terlihat langsung di `.c`/`.h` di `components/`, `main/`, `tests/`, atau `*_integration_workbench/`.
2. **`[CONTRACT]` — Kontrak Terdokumentasi:** Spesifikasi integrasi & hasil audit SRS yang tercatat di `docs/architecture/`.
3. **`[PLANNED]` — Rencana Belum Terimplementasi:** Seperti `blackbox_core`, `blackbox_adc_spi` (MCP3008), `blackbox_power_i2c` (INA219), dan adaptasi `CSV v2` Power.
4. **`[ASSUMPTION / OPEN]` — Hal yang Belum Dikonfirmasi:** Seperti PIC driver sensor Power (`TBD`), pilihan mode OLED, klasifikasi brief dosen, atau pinout GPIO (`TBD`).
5. **`[VERIFIED: HOST/BUILD]` vs `[UNVERIFIED ON HARDWARE]`:** Lulus *host test* (`9/9` Storage, `16/16` Interface workbench) dan build ELF (`205,056` B / `920,076` B) memvalidasi baseline Storage/workbench sebelumnya dan **tidak boleh** disajikan sebagai bukti perangkat keras DC Power Glitch berfungsi.
6. **`[UNVERIFIED AI OUTPUT]`:** Output AI eksternal yang masuk ke `incoming/` tidak boleh dianggap fakta sebelum diverifikasi ke kode sumber.
