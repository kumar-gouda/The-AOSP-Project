# Core c06 — SELinux Essentials (Treble-Compliant Split)

This lab separates **system `coredomain` policy** from **vendor `@VintfStability` AIDL HAL policy** so you never mix system and vendor rules.

| Subdirectory | Domain Type | Binder Node & Manager | Context File |
| :--- | :--- | :--- | :--- |
| `coredomain_daemon/` | `coredomain` (`/system/bin/my_daemon`) | `/dev/binder` (`servicemanager`) | `file_contexts` |
| `public/` | Shared HAL attribute & service types (`hal_cabinsense`, `hal_cabinsense_service`, `cabinsense_service`) | — | `hal_cabinsense.te`, `service.te` |
| `private/` | Platform client & service (`carservice_app` / `com.android.car`) | `/dev/binder` (`servicemanager`) | `carservice_app.te` (`hal_client_domain`, `add_service`), `service_contexts` |
| `vendor_hal/` | Vendor HAL (`/vendor/bin/hw/android.hardware.cabinsense-service`) | `/dev/binder` (`servicemanager`) | `file_contexts` + `service_contexts` (`hal_service_type`) |

## Clarifying `service_contexts` vs. `vendor_service_contexts` vs. `vndservice_contexts`
- **`<BOARD_VENDOR_SEPOLICY_DIRS>/service_contexts` (use for vendor HAL):** Per `source.android.com` ("SEPolicy for AIDL HALs"), `@VintfStability` vendor AIDL HALs map their instance name here using a type carrying `service_manager_type, hal_service_type`, paired with `hal_attribute_service(...)` and `hal_server_domain(...)`.
- **`private/service_contexts` (framework/CarService binder names):** If `CabinSenseService` registers `ICabinSenseManager` directly with `servicemanager` as `"cabinsense"`, map it in `private/service_contexts` using `cabinsense_service` (`service_manager_type`, **not** `system_server_service`, because `CabinSenseService` runs in `carservice_app`, not `system_server`). If exposed through `CarService`'s `ICarImpl`, upstream `carservice_service` (`app_api_service`) already covers it.
- **`vendor_service_contexts`:** AOSP's Treble compatibility doc (from the HIDL/`hwservicemanager` era) explicitly states `/vendor/etc/selinux/vendor_service_contexts` *"MUST NOT exist"* on a fully Treble-compliant device. At build time, `BOARD_VENDOR_SEPOLICY_DIRS/service_contexts` is validated through the AIDL/HAL sepolicy pipeline—never author arbitrary non-HAL vendor services into `vendor_service_contexts`.
- **`vndservice_contexts`:** Applies only to legacy `vndservicemanager` (`/dev/vndbinder`) for vendor-to-vendor services—not `@VintfStability` AIDL HALs crossing the system/vendor boundary.
