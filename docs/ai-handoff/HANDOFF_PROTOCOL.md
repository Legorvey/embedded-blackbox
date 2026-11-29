# HANDOFF_PROTOCOL.md — Protokol Serah Terima AI Eksternal

Gunakan alur ini saat memindahkan hasil kerja dari AI eksternal (mis. sesi ChatGPT/web) ke workspace:

1. **Simpan ke `incoming/`:** Letakkan catatan atau ringkasan mentah di `docs/ai-handoff/incoming/` dengan status awal **`UNVERIFIED`** menggunakan [`ai-handoff-template.md`](../templates/ai-handoff-template.md).
2. **Audit terhadap Kode Aktual:** Agen atau anggota tim memeriksa setiap nama fungsi, path, dan klaim uji terhadap file `.h`/`.c` dan `evidence/` aktual.
3. **Promosi Selektif:** Hanya fakta yang lolos verifikasi yang dipindahkan ke `docs/modules/`, `docs/architecture/`, atau `docs/decisions/`.
4. **Arsipkan:** Setelah diproses, pindahkan catatan handoff ke `docs/ai-handoff/archive/` sebagai jejak historis.
