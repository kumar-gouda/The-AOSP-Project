# Track A / 04 — Framework & `CarService` Integration (`CabinSenseService`)

Bridges the `@VintfStability` AIDL HAL (`android.hardware.cabinsense.ICabinSense/default`) and AAOS `CarPropertyManager` (`VENDOR_DRIVER_ALERT_LEVEL = 0x21400101`).

## Package Boundary Note (Standard AOSP Convention)
- Public/hidden Binder contract: `android.os.ICabinSenseManager` (under `aidl/android/os/`)
- Server implementation: `com.android.server.cabinsense.CabinSenseService` (under `java/com/android/server/cabinsense/`)
- Matches upstream AOSP conventions (e.g., `android.os.IPowerManager` implemented by `com.android.server.power.PowerManagerService`).

## Build & Integration Notes (AOSP Tree)
- `Android.bp` defines `java_library { name: "cabinsense-service" }` linking `android.car`, `android.hardware.cabinsense-V1-java` (generated once `m android.hardware.cabinsense-freeze-api` is run), and `services.core`.
- To expose it from `system_server`, register the service in `SystemServer.java` with `ServiceManager.addService("cabinsense_manager", new CabinSenseService(context));` (or wrap it in a `SystemService` subclass) and add its `service_contexts` entry in private sepolicy.
- Uses **direct Java AIDL stubs** for HAL IPC — never JNI.
