# Track A — AAOS Framework & Modern C++ Middleware (`CabinSense`)

End-to-end automotive vertical slice built on top of [`../../core/`](../../core/) and targeting the **graphical AAOS Cuttlefish IVI target** (`aosp_cf_x86_64_auto-aosp_current-userdebug`, launched via `cvd create`).

> **Why not `aosp_cf_x86_64_sdv_core`?**  
> `sdv_core` is a **headless** Software-Defined Vehicle Core target that omits the standard IVI/JVM UI stack. Use `aosp_cf_x86_64_auto-aosp_current-userdebug` for `CarService`, `CarPropertyManager`, VHAL, and HMI integration. See [`../../electives/sdv-core-multi-vm/`](../../electives/sdv-core-multi-vm/) for headless multi-VM notes.

## Planned Architecture Stack

```text
[ Track B HMI / RRO ]        -> AAOS Client subscribing via CarPropertyManager
          │
[ 04-car-service ]           -> System / CarService layer (Java AIDL stub + CarPropertyManager)
          │  (Direct Binder via generated Java AIDL stub — NOT JNI)
[ 01-aidl-hal ]              -> @VintfStability NDK AIDL HAL (oneway callback, linkToDeath, dump)
[ 03-aaos-vhal ]             -> DefaultVehicleHal + FakeVehicleHardware (VENDOR_DRIVER_ALERT_LEVEL)
          │
[ 02-jni-bridge ]            -> JNI wrapper ONLY for native C++17 libcabinsense_core (not HAL IPC)
          │
[ SELinux (from Core c06) ]  -> service_contexts + hal_service_type + hal_server_domain
                                (NO vendor_service_contexts; NO vndservice_contexts)
```

## Modules

| Module | Status | Scope |
| :--- | :--- | :--- |
| `01-aidl-hal/` | Migrated (to be upgraded in Step 6) | `@VintfStability` NDK AIDL HAL, `.rc`, VINTF XML, `aidl_api/`, callbacks, `dump(fd)` |
| `02-jni-bridge/` | Planned (Step 6) | JNI wrapper around native C++17 `libcabinsense_core` (`AttachCurrentThread`, `NewGlobalRef`) |
| `03-aaos-vhal/` | Planned (Step 6) | Custom vendor VHAL property on `DefaultVehicleHal` + `FakeVehicleHardware` |
| `04-car-service/` | Migrated (to be upgraded in Step 6) | Framework service using direct Java AIDL stub + `CarPropertyManager` permissions |

## Verification Gate (Linux KVM AOSP Host)

1. `lunch aosp_cf_x86_64_auto-aosp_current-userdebug` builds cleanly and boots via `cvd create`.
2. `getenforce` returns `Enforcing` with zero `avc: denied` logs for `cabinsense` / `hal_cabinsense`.
3. **HAL layer:** `adb shell dumpsys android.hardware.automotive.vehicle.IVehicle/default --help` (`--get` / `--set`) verifies `VENDOR_DRIVER_ALERT_LEVEL`.
4. **Framework layer:** `adb shell cmd car_service inject-vhal-event <PROP_ID> <VALUE>` propagates cleanly to `CarPropertyManager`.
5. Killing a test client confirms `AIBinder_linkToDeath` cleans up registered callbacks.
