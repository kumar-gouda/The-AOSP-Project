# Track A — AAOS Framework & Modern C++ Middleware (`CabinSense`)

End-to-end automotive vertical slice built on top of [`../../core/`](../../core/) and targeting the **graphical AAOS Cuttlefish IVI target** (`aosp_cf_x86_64_auto-aosp_current-userdebug`, launched via `cvd create`).

> **Why not `aosp_cf_x86_64_sdv_core`?**  
> `sdv_core` is a **headless** Software-Defined Vehicle Core target that omits the standard IVI/JVM UI stack. Use `aosp_cf_x86_64_auto-aosp_current-userdebug` for `CarService`, `CarPropertyManager`, VHAL, and HMI integration. See [`../../electives/sdv-core-multi-vm/`](../../electives/sdv-core-multi-vm/) for headless multi-VM notes.

## Architecture Stack

```text
[ Track B HMI / RRO ]        -> AAOS Client subscribing via CarPropertyManager (distractionOptimized)
          │
[ 04-car-service ]           -> CabinSenseService.java (CarService layer / carservice_app; HAL <-> VHAL + linkToDeath reconnect)
          │  (Direct Binder via generated Java AIDL stub — NOT JNI)
[ 01-aidl-hal ]              -> @VintfStability NDK AIDL HAL (oneway callback, linkToDeath, ordered dispatch, dump)
[ 03-aaos-vhal ]             -> DefaultVehicleHal + FakeVehicleHardware (0x21400101)
          │
[ 02-jni-bridge ]            -> Standalone libcabinsense_jni example wrapping native C++17 CabinSenseEngine (NOT HAL IPC)
          │
[ host-core ]                -> Host-first C++17 GTest harness reusing Core c02 primitives (exported via cc_library_headers)
          │
[ SELinux (from Core c06) ]  -> public/hal_cabinsense.te + private/carservice_app.te + vendor_hal/
                                (NO vendor_service_contexts; NO vndservice_contexts)
```

## Modules

| Module | Status | Scope |
| :--- | :--- | :--- |
| `host-core/` | Implemented (Step 5) | Host-first `CabinSenseEngine` + `MockVehiclePropertyStore` + GTest (ASan/UBSan & TSan) |
| `01-aidl-hal/` | Implemented (Step 6) | `@VintfStability` NDK AIDL HAL, `.rc`, VINTF XML, `AIBinder_DeathRecipient` + `setOnUnlinked`, ordered dispatch, `dump(fd)` |
| `02-jni-bridge/` | Implemented (Step 6) | Standalone JNI example wrapping native C++17 `CabinSenseEngine` (`AttachCurrentThread`, `NewGlobalRef`, deadlock-free join) |
| `03-aaos-vhal/` | Implemented (Step 6) | `CabinSenseProperties.json` (`0x21400101` / `557842689`) + `FakeVehicleHardware` verification guide |
| `04-car-service/` | Implemented (Step 6) | `CabinSenseService.java` (`CarService` layer, direct Java AIDL stub, HAL→VHAL propagation, `linkToDeath` reconnect) |

## Verification Gate (Linux KVM AOSP Host)

1. `lunch aosp_cf_x86_64_auto-aosp_current-userdebug` builds cleanly and boots via `cvd create`.
2. `getenforce` returns `Enforcing` with zero `avc: denied` logs for `cabinsense` / `hal_cabinsense`.
3. **HAL layer:** `adb shell dumpsys android.hardware.automotive.vehicle.IVehicle/default --help` (`--get 0x21400101` / `--set -p 0x21400101 -i 2`) and `adb shell dumpsys android.hardware.cabinsense.ICabinSense/default`.
4. **Framework layer:** `adb shell cmd car_service inject-vhal-event 0x21400101 3` propagates cleanly to `CabinSenseService` / `CarPropertyManager`.
5. Killing a test client confirms `AIBinder_linkToDeath` cleans up registered callbacks in `dumpsys`.
