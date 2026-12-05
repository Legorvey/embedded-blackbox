# Sistem Tertanam (*Embedded Systems*)

## 1. Konsep Dasar & Mekanisme Teknis
**Sistem tertanam (*embedded system*)** adalah sistem komputer khusus yang dirancang untuk menjalankan tugas spesifik di dalam perangkat yang lebih besar, biasanya dengan batasan ketat pada **daya**, **memori (RAM/Flash)**, dan **waktu respons (*real-time*)**. Berbeda dengan PC yang menjalankan banyak aplikasi bebas, mikrokontroler pada sistem tertanam langsung berinteraksi dengan sensor dan aktuator fisik melalui sinyal listrik.

## 2. Relevansi Langsung dengan Black Box
Proyek **Embedded Event Black Box** adalah contoh klasik sistem tertanam *real-time* lunak (*soft real-time*):
- **Input fisik:** Akselerasi dan kecepatan sudut dari ADXL345 dan MPU6050 (100 Hz).
- **Pemrosesan terbatas RAM:** Menyimpan sampel sementara di *ring buffer* tanpa membocorkan heap.
- **Output persisten:** Menulis hanya saat ada kejadian (*event-based*) ke microSD (`blackbox_storage`) dan melayani status via Wi-Fi (`blackbox_interface`).

## 3. Kesalahan Umum & *Trade-Off*
- **Kesalahan:** Menganggap RAM mikrokontroler sebesar RAM laptop (menampung seluruh log di RAM) atau menaruh operasi lambat (tulis SD card) di jalur sampling 100 Hz.
- **Trade-off:** Perekaman kontinu lebih sederhana kodenya, tetapi memboroskan flash microSD; perekaman berbasis event jauh lebih hemat, tetapi menuntut *ring buffer* dan *state machine* di `blackbox_core`.

## 4. Latihan Pemahaman
1. Mengapa penulisan ke microSD harus dipisahkan dari loop pembacaan sensor 100 Hz?
2. Apa perbedaan utama sistem tertanam berbasis RTOS vs *superloop* (`while(1)`)?

**Bacaan Terkait:** [`microcontrollers-and-esp32-s3.md`](./microcontrollers-and-esp32-s3.md) · [`../project/overview.md`](../project/overview.md)
