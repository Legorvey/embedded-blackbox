# Git & GitHub dalam Proyek Tim

## 1. Konsep Dasar & Mekanisme Teknis
**Git** adalah sistem kontrol versi terdistribusi yang mencatat riwayat perubahan kode dalam *commit* dan mengisolasi pekerjaan di *branch*. **GitHub** menjadi tempat sinkronisasi jarak jauh (*remote*), tinjauan *Pull Request*, dan distribusi kode (termasuk fitur **Code â†’ Download ZIP**).

## 2. Relevansi Langsung dengan Black Box
- **Batas Git Workspace:** Hanya `` yang merupakan repositori Git (branch aktif `feat/system-integration`). Folder induk `Black Box/` dan workbench lain **bukan** repositori Git.
- **Konvensi Commit:** Menggunakan *Conventional Commits* (`docs(...)`, `feat(...)`, `fix(...)`, `test(...)`).
- **Kebersihan Repo Publik:** Dilarang men-commit `build/`, `sdkconfig` lokal, `.pio/`, file biner sementara, atau kode kontributor lain sebelum ada izin tertulis & lisensi.

## 3. Kesalahan Umum & *Trade-Off*
- **Kesalahan:** Menjalankan `git init` di folder induk sehingga membuat *nested Git repo*, atau menaruh link relatif `../` yang keluar dari repositori sehingga rusak saat diunduh via `Download ZIP`.
- **Trade-off:** Menahan kode workbench di luar repositori publik sementara menunggu izin kontributor menjaga kepatuhan lisensi, meski menuntut sinkronisasi dokumentasi yang disiplin.

## 4. Latihan Pemahaman
1. Mengapa `Black Box/` tidak boleh diinisialisasi sebagai repositori Git kedua?
2. Mengapa dokumen di dalam `` dilarang memakai link `../` yang mengarah ke folder luar repo?

**Bacaan Terkait:** [`../development/coding-conventions-and-git.md`](../development/coding-conventions-and-git.md) Â· [`../../AGENTS.md`](../../AGENTS.md)
