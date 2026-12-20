# Track A / 01 — `CabinSense` `@VintfStability` NDK AIDL HAL

Upgraded from the legacy `ICustomDevice` skeleton to a full thread-safe `libbinder_ndk` HAL with:
- `ICabinSense.aidl` + `oneway ICabinSenseCallback.aidl`
- Actual `android.hardware.cabinsense-service.rc` and VINTF fragment `android.hardware.cabinsense-service.xml`
- `AIBinder_DeathRecipient` with `AIBinder_DeathRecipient_setOnUnlinked` (zero cookie leaks, `std::weak_ptr<CabinSense>` prevents dangling `this`)
- `m_mutex` guarding mutable state; `oneway` callbacks invoked **outside** the mutex
- `dump(fd)` exposed via `adb shell dumpsys android.hardware.cabinsense.ICabinSense/default`
- `ABinderProcess_setThreadPoolMaxThreadCount(4)` + `ABinderProcess_startThreadPool()`
- VTS-style native GTest client in `tests/cabinsense_hal_test.cpp` (`cc_test { name: "cabinsense_hal_test" }`) verifying Binder IPC, invalid-input rejection, `oneway ICabinSenseCallback` delivery, and `unregisterCallback`

## Verifying `AIBinder_linkToDeath` Cleanup
1. Register a long-lived test callback client and check `adb shell dumpsys android.hardware.cabinsense.ICabinSense/default` (`active_callbacks: 1`).
2. `kill -9 <client_pid>`.
3. Re-run `dumpsys` and confirm `active_callbacks: 0` with the HAL log line `pruned dead client callback`.

## Freezing the VINTF API Snapshot (Inside AOSP Tree)
No fake `aidl_api/` hashes are committed in this repo. After placing this folder under `hardware/interfaces/cabinsense/` (or `vendor/...`) inside AOSP:
```bash
m android.hardware.cabinsense-freeze-api
```
Then add the generated `versions_with_info` block to `Android.bp` and verify with `dumpsys` and VTS.
