# Architecture Decision Records (ADR)

## ADR-001: Penahanan Arsitektur Baseline *Motion Event Black Box* (Phase 11B)
- **Status:** Rekomendasi Teknis (*Pending Persetujuan Final Tim*).
- **Konteks:** Trialdy mengusulkan alternatif *DC Power Glitch Blackbox* (MCP3008 + INA219, proposal internal lokal *(local-only, git-ignored)*).
- **Analisis (proposal internal lokal *(local-only, git-ignored)*):** Pivot menggugurkan 100% driver IMU yang sudah lulus 9/9 host test, membutuhkan 2 driver baru, *test-rig* 12V, dan perbaikan SRS kritis (jitter 500 Hz vs tick 1 ms `vTaskDelayUntil`, serta disipasi resistor uji 19.8 W > 5 W).
- **Rekomendasi:** Pertahankan **Motion Event Black Box**. Jangan mengimplementasikan pivot tanpa persetujuan resmi seluruh tim.

## ADR-002: Isolasi Kode Kontributor di *Integration Workbenches*
- **Status:** Aktif.
- **Keputusan:** Kode *hardened* IMU dan Interface disimpan di `imu_integration_workbench/` dan `interface_integration_workbench/` dan **tidak** di-commit ke repositori publik `` hingga ada persetujuan publikasi tertulis & kesepakatan lisensi dari Abraham, Dzikra, dan Fakih.
