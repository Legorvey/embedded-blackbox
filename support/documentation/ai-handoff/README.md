# Domain `ai-handoff/` — Lingkungan Kolaborasi AI Netral-Model

Domain ini terinspirasi oleh pola manajemen pengetahuan & *AI handoff* yang memisahkan **router pembacaan hemat token**, **aturan verifikasi epistemik**, dan **alur serah terima eksternal** (`incoming/` → tinjauan → `archive/`).

## Daftar Berkas

- [`READING_ROUTER.md`](./READING_ROUTER.md) — Peta pertanyaan ke berkas minimum yang relevan (anti-boros konteks).
- [`ASK_REPOSITORY.md`](./ASK_REPOSITORY.md) — Cara bertanya ke asisten AI tentang workspace & repositori ini.
- [`AI_ONBOARDING.md`](./AI_ONBOARDING.md) — Checklist 60 detik untuk asisten AI baru tanpa riwayat percakapan.
- [`VERIFICATION_RULES.md`](./VERIFICATION_RULES.md) — Aturan keras pemisahan fakta kode, workbench, kontrak, asumsi, dan bukti uji.
- [`HANDOFF_PROTOCOL.md`](./HANDOFF_PROTOCOL.md) — Alur menerima, memvalidasi, dan mengarsipkan output AI eksternal.
- [`LEARNING_PROMPTS.md`](./LEARNING_PROMPTS.md) — Prompt belajar terstruktur untuk mahasiswa.
- [`DEVELOPMENT_PROMPTS.md`](./DEVELOPMENT_PROMPTS.md) — Prompt audit, integrasi, dan debugging untuk pengembang.
- [`incoming/README.md`](./incoming/README.md) — Zona karantina untuk temuan AI eksternal (`UNVERIFIED`).
- [`archive/README.md`](./archive/README.md) — Arsip handoff yang sudah ditinjau/diproses.
