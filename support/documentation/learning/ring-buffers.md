# Ring Buffer (*Circular Buffer*)

## 1. Konsep Dasar & Mekanisme Teknis
**Ring buffer** adalah array berukuran tetap di RAM dengan dua penunjuk (indeks `head` dan `tail` atau `count`) yang melingkar kembali ke indeks `0` menggunakan operasi modulo (`(idx + 1) % capacity`). Data terbaru otomatis menimpa data terlama ketika penuh, dengan kompleksitas waktu $O(1)$ dan tanpa alokasi heap baru.

## 2. Relevansi Langsung dengan Black Box
- Untuk merekam **5 detik *pre-event*** pada `100 Hz` dengan 2 sensor (`1,000` sampel pre-event), `blackbox_core` *(PLANNED)* harus terus menyimpan 5 detik terakhir di RAM.
- Saat pemicu guncangan terjadi, jendela *pre-event* diambil dari ring buffer secara kronologis (dari indeks terlama ke terbaru), digabungkan dengan 5 detik *post-event* (`1,000` sampel berikutnya), sehingga total `2,000` sampel (`<= BB_STORAGE_MAX_SAMPLES = 2048U`).

## 3. Kesalahan Umum & *Trade-Off*
- **Kesalahan:** Lupa membekukan/menyalin *pre-event* sebelum tertimpa sampel baru, atau salah mengurutkan sampel saat `head` sudah melingkar (*wrap-around*).
- **Trade-off:** Memakai dua buffer (*double buffering*: 1 ring buffer aktif + 1 snapshot buffer untuk Writer) memakan RAM dua kali lipat (~192 KiB untuk 2×2048 sampel), tetapi menjamin sampling 100 Hz tidak pernah berhenti saat SD menulis.

## 4. Latihan Pemahaman
1. Berapa kapasitas minimum ring buffer untuk menampung 5 detik *pre-event* dari 2 sensor pada 100 Hz?
2. Mengapa ring buffer cocok untuk rekaman *pre-event* dibanding array dinamis (`realloc`)?

**Bacaan Terkait:** [`tasks-and-queues.md`](./tasks-and-queues.md) · [`memory-management.md`](./memory-management.md)
