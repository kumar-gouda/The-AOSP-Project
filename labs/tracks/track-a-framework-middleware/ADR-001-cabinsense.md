# ADR-001: CabinSense Reference Architecture & Verification Vocabulary

- **Status:** Accepted (updated after PR #4 Treble/CarService split)
- **Scope:** `labs/core/c02..c06`, `labs/tracks/track-a-framework-middleware/`, `labs/tracks/track-b-hmi-systemui/`, optional `labs/tracks/track-c-bsp-kernel/`

## 1. Context

`CabinSense` is the single living Automotive OS (AAOS) reference subsystem used across the AOSP Mastery Hub-and-Spoke labs. Prior revisions blurred responsibilities between `system_server`, `CarService`, JNI, and VHAL. This ADR locks down the intended boundaries, failure-handling contracts, and honest verification statuses.

## 2. Layer Boundaries (Mandatory vs. Optional)

| Layer | Module | Mandatory? | Responsibility & Contract |
| :--- | :--- | :---: | :--- |
| **AAOS HMI** | `track-b-hmi-systemui/01-hmi-app` | Optional (Track B) | Displays driver alerts via `CarPropertyManager` (`0x21400101`). Marked `distractionOptimized=true` so AAOS permits rendering while driving. |
| **AAOS VHAL** | `track-a-framework-middleware/03-aaos-vhal` (`FakeVehicleHardware`) | Mandatory for E2E AAOS | Vehicle property transport exposed to `CarService` and HMI. |
| **CarService Layer** | `track-a-framework-middleware/04-car-service` (`CabinSenseService.java`) | Mandatory for Track A | Lives in `CarService` (`carservice_app`), **not** `system_server`. Connects to `ICabinSense/default`, handles `linkToDeath` + exponential backoff reconnect, and bridges HAL alerts → VHAL with echo-loop guard and rollback on failure. |
| **Native AIDL HAL** | `track-a-framework-middleware/01-aidl-hal` (`ICabinSense/default`) | Mandatory for Track A | `@VintfStability` AIDL service using `libbinder_ndk`. Owns death-recipient cookie lifetime strictly in `onUnlinked`, retains `std::shared_ptr` across `unlinkToDeath`, serializes callback dispatch (`m_dispatch_mutex -> m_mutex`), exposes `dump()`. |
| **SELinux Split** | `core/c06-selinux-essentials/{public,private,vendor_hal}` | Mandatory | Treble-compliant split: `public/hal_cabinsense.te` (`hal_attribute`, `hal_cabinsense_service`), `public/service.te` (`cabinsense_service`, `service_manager_type` — **not** `system_server_service`), `private/carservice_app.te` (`hal_client_domain`, `add_service`), `private/service_contexts` (`cabinsense`), `vendor_hal/hal_cabinsense_default.te` + `vendor_hal/service_contexts`. |
| **Host C++17 Core** | `core/c02-cpp17-core`, `track-a-framework-middleware/host-core` | Mandatory | Portable `RingBuffer` (atomic `push_overwrite()`) and `CabinSenseEngine`, tested under ASan/UBSan and TSan on the host. |
| **JNI Bridge** | `track-a-framework-middleware/02-jni-bridge` (`libcabinsense_jni`) | **Standalone Lab** | Wraps the host C++17 engine via `cc_library_headers` (no forbidden `..` Soong paths). Not required in the live `ICabinSense → CarService → VHAL → HMI` path. |
| **Kernel Module / Driver** | `track-c-bsp-kernel/` | **Optional (Track C)** | Out-of-tree `.ko` examples (`hello_kmod.c`, `gpio_sensor_driver.c` with `LINUX_VERSION_CODE >= KERNEL_VERSION(6, 11, 0)` guard). |

### Why Both JNI (`02-jni-bridge`) and AIDL (`01-aidl-hal`) Exist

In modern AAOS, Java services (`CarService` / `system_server`) call `@VintfStability` AIDL HALs **directly via generated Java AIDL stubs** — placing a custom JNI shim in front of an AIDL HAL adds redundant FFI boilerplate, lifetime bugs, and zero architectural benefit.

`02-jni-bridge` exists strictly as a **standalone educational lab** to teach the two legitimate cases where engineers still write JNI in Android automotive:
1. Calling an **in-process native C/C++ library** directly (here, `libcabinsense_core` / `CabinSenseEngine`, analogous to DSP, audio, codec, or telemetry-filtering libraries).
2. Delivering **native worker-thread callbacks back into Java** safely (`JavaVM*`, `NewGlobalRef`/`DeleteGlobalRef`, `GetEnv` → `AttachCurrentThread` → `ExceptionCheck` → conditional `DetachCurrentThread`), as encountered in legacy or projection stacks.

## 3. When NOT to Write a Kernel Driver

Write a userspace HAL / native daemon instead of a custom kernel driver whenever hardware is already exposed through standard Linux subsystems (GPIO chardev, IIO, SPI/I2C `spidev`/`i2c-dev`, `hidraw`, V4L2, CAN SocketCAN, or virtual/mock data sources). Custom `.ko` drivers are reserved for kernel-side interrupt/DMA/PM timing, bus binding, or subsystems lacking a userspace interface — and on GKI devices must stay within the target ACK branch's KMI.

## 4. Lifecycle, Death, & Reconnect Rules

1. **Binder death cookies:** When registering `AIBinder_linkToDeath`, `onUnlinked` runs even if `linkToDeath` returns an error. Never manually `delete cookie` after a failed `linkToDeath` call.
2. **Reconnect loop:** `CabinSenseService` unlinks stale death recipients (`unlinkQuietly()`) and retries `ICabinSense/default` discovery with bounded exponential backoff.
3. **Echo-loop guard:** VHAL write-back triggered by a HAL alert marks the source transition and rolls back cached state if VHAL rejects the update.
4. **Callback ordering:** `CabinSense` serializes alert dispatch (`m_dispatch_mutex`) outside the state mutex (`m_mutex`) so concurrent `reportAlertLevel` calls cannot reorder callbacks or deadlock.

## 5. Verification Status Vocabulary

Every lab, doc snippet, and claim in this repository must use honest status labels:

| Label | Meaning |
| :--- | :--- |
| `DOCUMENTED` | Written and reviewed against primary docs (`source.android.com`, upstream kernel/AOSP sources); not compiled or executed here. |
| `STATIC-CHECKED` | Syntax/schema/contract verified without compiling for Android (e.g., `bash -n`, `shellcheck`, XML/JSON parse, Soong `..` path check, YAML validator). |
| `HOST-TESTED` | Compiled and executed on the Linux host (e.g., host C++17 `GTest` with ASan/UBSan/TSan, `gki_abi_checker.py --self-test`, `node --test`). |
| `DEVICE-TESTED` | Built in an AOSP tree (`soong`/`m`) and verified on Cuttlefish or physical hardware (kernel `.ko` build, `vts`, `atest`, SELinux Enforcing checks). |
| `INTEGRATION-TESTED` | End-to-end `ICabinSense → CarService → VHAL → HMI` slice verified live on AAOS (`aosp_cf_x86_64_auto`), including HAL restart/reconnect. |
| `INDEPENDENTLY-REPRODUCED` | Verified by someone other than the original author on a clean checkout/target using verbatim captured logs. |

> **Current CI Reality:** GitHub Actions in this repository verifies `DOCUMENTED`, `STATIC-CHECKED`, and `HOST-TESTED` checks plus strict Docusaurus site builds. It does **not** currently build full AOSP Soong/Java/SELinux targets, compile `.ko` modules against ACK headers, or boot Cuttlefish.
