# Wi-Fi SoftAP (*Software Access Point*)

## 1. Konsep Dasar & Mekanisme Teknis
Dalam mode **SoftAP**, ESP32-S3 bertindak sebagai *router/access point* Wi-Fi sendiri (dengan DHCP server internal dari `esp_netif`), sehingga laptop atau ponsel dapat terhubung langsung tanpa memerlukan jaringan Wi-Fi eksternal atau internet.

## 2. Relevansi Langsung dengan Black Box
- `blackbox_interface` mengonfigurasi SoftAP (`WIFI_MODE_AP`) dengan SSID `BlackBox_ESP32S3` (WPA2-PSK, `WIFI_STORAGE_RAM`, `nvs_enable = false`, maks klien via Kconfig).
- `WIFI_EVENT_AP_STACONNECTED` dan `WIFI_EVENT_AP_STADISCONNECTED` memperbarui `ap_active` dan `connected_clients` pada `bb_interface_status_t`.

## 3. Kesalahan Umum & *Trade-Off*
- **Kesalahan:** Memanggil `esp_event_loop_create_default()` tanpa menangani `ESP_ERR_INVALID_STATE` (sudah diperbaiki di workbench Phase 9), atau menaruh password kosong/terlalu pendek (< 8 karakter untuk WPA2).
- **Trade-off:** `WIFI_STORAGE_RAM` dengan `nvs_enable = false` menghindari penulisan ke flash NVS saat init Wi-Fi, namun kredensial SoftAP selalu kembali ke nilai konfigurasi firmware saat reboot.

## 4. Latihan Pemahaman
1. Mengapa mode SoftAP lebih cocok untuk Black Box lapangan dibanding mode Station (STA)?
2. Apa efek pengaturan `WIFI_STORAGE_RAM` pada `blackbox_interface`?

**Bacaan Terkait:** [`http-servers.md`](./http-servers.md) · [`../modules/interface/README.md`](../modules/interface/README.md)
