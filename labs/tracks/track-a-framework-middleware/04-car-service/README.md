# Track A / 04 — `CarService`-Layer Integration (`CabinSenseService`)

Bridges the `@VintfStability` AIDL HAL (`android.hardware.cabinsense.ICabinSense/default`) and AAOS `CarPropertyManager` (`VENDOR_DRIVER_ALERT_LEVEL = 0x21400101`) end to end.

## Layering & Lifecycle (Why `CarService`, Not `system_server`)
- `CabinSenseService` consumes `android.car` APIs (`CarPropertyManager`), so it belongs in the **`CarService` layer** (`com.android.car` / SELinux domain `carservice_app`), **not** inside `system_server`.
- Pass an existing `CarPropertyManager` directly when hosted inside `CarService`, or use the async `Car.createCar(..., CAR_WAIT_TIMEOUT_DO_NOT_WAIT, listener)` path outside `system_server`.
- **Resilience:** Calls `binder.linkToDeath(...)` on the HAL `IBinder` and automatically reconnects with exponential backoff (500 ms → 10 s) if the HAL restarts.
- **End-to-end flow:** `HAL onAlertChanged` → `CarPropertyManager.setIntProperty(0x21400101)` → `CabinSenseActivity` HMI (and `VHAL onChangeEvent` → `HAL reportAlertLevel`), guarded against echo loops.

## Build & Integration Notes (AOSP Tree)
- `Android.bp` defines `java_library { name: "cabinsense-service" }` linking `android.car` and `android.hardware.cabinsense-V1-java` (generated once `m android.hardware.cabinsense-freeze-api` is run).
- Pair with [`../../../core/c06-selinux-essentials/private/carservice_app.te`](../../../core/c06-selinux-essentials/private/carservice_app.te) (`hal_client_domain(carservice_app, hal_cabinsense)`). If registering `ICabinSenseManager` directly with `servicemanager` as `"cabinsense"` (rather than exposing it through `ICarImpl` / `carservice_service`), also include `public/service.te` (`cabinsense_service`, **not** `system_server_service`), `private/service_contexts`, and `add_service(carservice_app, cabinsense_service)`.
- Call `service.start()` after construction and `service.release()` on shutdown.
- Uses **direct Java AIDL stubs** for HAL IPC — never JNI.
