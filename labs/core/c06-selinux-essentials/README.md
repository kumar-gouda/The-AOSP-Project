# Core c06 — SELinux Essentials (Treble-Compliant Split)

This lab separates **system `coredomain` policy** from **vendor `@VintfStability` AIDL HAL policy** so you never mix system and vendor rules.

| Subdirectory | Domain Type | Binder Node & Manager | Context File |
| :--- | :--- | :--- | :--- |
| `coredomain_daemon/` | `coredomain` (`/system/bin/my_daemon`) | `/dev/binder` (`servicemanager`) | `file_contexts` |
| `vendor_hal/` | Vendor HAL (`/vendor/bin/hw/android.hardware.cabinsense-service`) | `/dev/binder` (`servicemanager`) | `file_contexts` + `service_contexts` (`hal_service_type`) |

## Why `vendor_service_contexts` and `vndservice_contexts` Are NOT Used Here
- **`vendor_service_contexts`:** Per official Project Treble policy rules (`source.android.com`), `/vendor/etc/selinux/vendor_service_contexts` **must not exist** on a fully Treble-compliant device.
- **`vndservice_contexts`:** Only applies to legacy `vndservicemanager` (`/dev/vndbinder`) for vendor-to-vendor legacy services—not `@VintfStability` AIDL HALs crossing the system/vendor boundary.
- **Modern AIDL HAL standard:** Label the service in `service_contexts` with `service_manager_type, hal_service_type`, attach it with `hal_attribute_service(...)`, and bind the binary domain with `hal_server_domain(...)`.
