# VERIFICATION_RULES.md â€” Aturan Verifikasi & Kejujuran Epistemik AI

Setiap klaim teknis yang dihasilkan asisten AI **wajib** diberi label tingkat kepastian yang jujur:

1. **`[CODE]` â€” Fakta Kode Sumber Aktual:** Terlihat langsung di `.c`/`.h` di `` atau `*_integration_workbench/`.
2. **`[CONTRACT]` â€” Kontrak Terdokumentasi:** Spesifikasi integrasi yang tercatat di `docs/architecture/`.
3. **`[PLANNED]` â€” Rencana Belum Terimplementasi:** Seperti `blackbox_core` atau fitur yang belum ada di kode.
4. **`[PROPOSAL / ASSUMPTION]` â€” Usulan atau Belum Dikonfirmasi:** Seperti pivot *DC Power Glitch*, pembagian Abraham vs Dzikra, atau pinout `TBD`.
5. **`[VERIFIED: HOST/BUILD]` vs `[UNVERIFIED ON HARDWARE]`:** Lulus *mocked host test* (`9/9`, `16/16`) dan build ELF (`205 KB`, `920 KB`) **tidak boleh** disajikan sebagai bukti perangkat keras fisik berfungsi.
6. **`[UNVERIFIED AI OUTPUT]`:** Output AI eksternal yang masuk ke `incoming/` tidak boleh dianggap fakta sebelum diverifikasi ke kode sumber.
