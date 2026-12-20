# Track A / 01 — `CabinSense` `@VintfStability` NDK AIDL HAL

Upgraded from the legacy `ICustomDevice` skeleton to a full thread-safe `libbinder_ndk` HAL with:
- `ICabinSense.aidl` + `oneway ICabinSenseCallback.aidl`
- Actual `android.hardware.cabinsense-service.rc` and VINTF fragment `android.hardware.cabinsense-service.xml`
- `AIBinder_DeathRecipient` with `AIBinder_DeathRecipient_setOnUnlinked` (zero cookie leaks, `std::weak_ptr<CabinSense>` prevents dangling `this`)
- `m_mutex` guarding mutable state; `oneway` callbacks invoked **outside** the mutex
- `dump(fd)` exposed via `adb shell dumpsys android.hardware.cabinsense.ICabinSense/default`
- `ABinderProcess_setThreadPoolMaxThreadCount(4)` + `ABinderProcess_startThreadPool()`

## Freezing the VINTF API Snapshot (Inside AOSP Tree)
No fake `aidl_api/` hashes are committed in this repo. After placing this folder under `hardware/interfaces/cabinsense/` (or `vendor/...`) inside AOSP:
```bash
m android.hardware.cabinsense-freeze-api
```
Then add the generated `versions_with_info` block to `Android.bp` and verify with `dumpsys` and VTS.
