# The-AOSP-Project: Complete Transformation & Reinvention Plan (v5 — Verified)

**Target Profile:** Automotive Android Engineer (Aptiv / Android Auto / HMI background) transitioning into **AAOS Framework & Modern C++ Middleware** while keeping the repository modular for all major AOSP/AAOS career tracks.  
**Core Objective:** Transform `The-AOSP-Project` from a linear 18-phase documentation-heavy pipeline into a **Hub-and-Spoke (Core-First → Branch-by-Track)** engineering platform that teaches **Modern C++ en-route**, unifies labs around one automotive subsystem (**`CabinSense`**), and culminates in an interview-grade, verified AAOS architecture.  
**Baseline Alignment:** Android 17 / API 37 · ACK `android17-6.18` · Manifest `-b android-latest-release` · Release config `aosp_current` · Cuttlefish AAOS IVI target `aosp_cf_x86_64_auto-aosp_current-userdebug` · Unified `cvd` CLI (`cvd create`).

> **What changed from the original draft plan to v5:**  
> Every file path, size, reference count, existing bug, and `source.android.com` technical claim was audited directly against this repository. Key fixes include:
> 1. Switched the primary Track A/B target from `aosp_cf_x86_64_sdv_core` (**headless, no standard IVI UI/JVM stack**) to **`aosp_cf_x86_64_auto-aosp_current-userdebug`**.
> 2. Removed `vendor_service_contexts` from the `@VintfStability` AIDL HAL SELinux plan (on a compliant Project Treble device, `/vendor/etc/selinux/vendor_service_contexts` **must not exist**; `vndservice_contexts` is for deprecated `vndbinder`).
> 3. Updated the 2026 alignment scope to match the repo (`android-latest-release` and `aosp_current` are **already present**, and `trunk_staging` has **0 occurrences**; only `launch_cvd` → `cvd create` and version-drift strings need updating).
> 4. Re-scoped `02-jni-bridge` so it wraps the native C++17 `CabinSense` core library rather than sitting awkwardly between Java and an AIDL HAL (Java talks to AIDL HALs directly via generated stubs).
> 5. Documented the full **23-file rename coupling matrix**, **12 pre-existing bugs** to fix during migration, **separate ASan/UBSan vs. TSan CI jobs**, **`localStorage` progress migration**, and **host-first Track A milestones**.

---

## 1. Strategic Diagnosis (Verified Against Repository)

Based on direct inspection of `aosp-mastery-site/`, `spine-starter/`, and `.github/workflows/`:

1. **The "Learn All of AOSP" Trap:** The repo currently forces one linear 18-phase path (`phase-minus-1` through `phase-15`) through Linux kernel modules (`10-kmod`), platform drivers (`10.5-driver`), GKI ABI checks (`04-gki`), Rust (`05-ndk-daemon/rust_daemon`), and board bring-up (`12-pixel`). Nobody in industry works across all of these simultaneously.
2. **Zero AAOS (Automotive) Coverage:** `AAOS`, `VHAL`, `CarService`, `CarProperty`, `GBL`, and `Scalable UI` have **0 matches** across `aosp-mastery-site/docs/`. Despite your Android Auto / HMI production background, there is currently no `IVehicle` HAL, no `CarService` / `CarPropertyService`, no AAOS Cuttlefish target, and no automotive HMI integration.
3. **Documentation-Heavy, Implementation-Light:** Excluding `node_modules/`, `.docusaurus/`, and `build/`, `aosp-mastery-site/` is **1,412.8 KB** (**691.4 KB** excluding `package-lock.json`), whereas `spine-starter/` (excluding `__pycache__/`) is **48.6 KB**. Core files are small skeletons:
   - `spine-starter/06-aidl-hal/src/CustomDevice.cpp`: **944 bytes**
   - `spine-starter/07-systemservice/java/com/android/server/CustomManagerService.java`: **1,464 bytes**
   - `spine-starter/05-ndk-daemon/cpp_daemon/main.cpp`: **496 bytes**
   - `spine-starter/15-full/README.md`: **1,564 bytes**
4. **Disconnected Toy Labs:** `ring_buffer`, `shm_producer`, `my_daemon`, `CustomDevice`, and `uaf_target` are isolated exercises rather than layers of one coherent automotive system.
5. **Broken/Incomplete Verification & Version Drift:** `spine-starter/verify_all.sh` never compiles C++/CMake/GTest or runs `bash -n`. Meanwhile, badges/`changelog.mdx`/`competency-map.yaml` target **Android 17 / API 37 / ACK 6.18**, while `README.md`, `intro.md`, `terminal.js`, and `TerminalSandbox/index.js` still reference **Android 15 / Linux 6.1**.

---

## 2. The New Architecture: Hub-and-Spoke (T-Shaped Learning)

In India's AOSP/AAOS job market (Harman, Bosch, Aptiv, Mercedes-Benz R&D, BMW TechWorks, Volvo, Qualcomm, NVIDIA), hiring is divided into specialized tracks. A **Hub-and-Spoke** layout lets every learner master the universal AOSP survival kit (**Core**) first, and then branch into **one** specialization.

```text
The-AOSP-Project/
├── archive/                                 # Historical planning docs moved out of root
│   ├── AOSP_Mastery_Platform_Plan_v3.docx
│   └── AOSP_Mastery_Platform_Plan_v4.md
│
├── labs/                                    # Renamed from spine-starter/
│   ├── core/                                # Mandatory for ALL tracks (C++ Gates 1–3 built in)
│   │   ├── README.md                        # Core index + starter vs. reference conventions
│   │   ├── c01-env-and-cuttlefish/          # Repurposed from 00-cli/ (+ disk space check)
│   │   ├── c02-cpp17-core/                  # Upgraded from 00-cpp17-lib/ (CabinSense ring buffer + registry)
│   │   ├── c03-ipc-and-binder/              # Upgraded from 01-ipc/
│   │   ├── c04-soong-and-build/             # Upgraded from 02-instrumentation/
│   │   ├── c05-init-native-daemon/          # Merged from 03-init-service/ + 05-ndk-daemon/cpp_daemon/
│   │   ├── c06-selinux-essentials/          # From 08-selinux/ (split coredomain vs. vendor HAL policy)
│   │   └── c07-native-debugging/            # Upgraded from 09-seeded-bug/ (UAF + deadlock + weak_ptr crash)
│   │
│   ├── tracks/                              # Learner picks ONE track after finishing core/
│   │   ├── track-a-framework-middleware/    # Java + C++ AIDL NDK + CabinSense JNI lib + VHAL + CarService
│   │   ├── track-b-hmi-systemui/            # Kotlin/Java + CarSystemUI + RRO + Scalable UI + Car APIs
│   │   ├── track-c-bsp-kernel/              # C + ABI + GKI + GBL + kmod + drivers + bring-up
│   │   ├── track-d-multimedia-audio/        # C++ + AudioFlinger + CarAudioService + Mock EVS
│   │   └── track-e-build-hardening/         # Hardening + sanitizers + CTS/VTS + Gerrit patches
│   │
│   ├── electives/                           # Optional modules (keeps Core uncluttered)
│   │   ├── rust-in-aosp/                    # Moved from 05-ndk-daemon/rust_daemon/
│   │   └── sdv-core-multi-vm/               # Optional headless note (aosp_cf_x86_64_sdv_core)
│   │
│   └── verify.sh                            # Reconfigured verify_all.sh (--scope core | track-a | ...)
│
├── aosp-mastery-site/                       # Updated to mirror Core + Track selection (after freeze)
├── AOSP_Mastery_Platform_Plan_v5.md         # Current active plan (moved to archive/ once executed)
└── README.md
```

### Lab Structure Convention (Fixes Mixed TODOs vs. Solutions)
Currently `ring_buffer.hpp` contains `// TODO:` comments right above completed code. Pick **one** clean pattern per lab:
- Either a **working, CI-verified reference implementation** (best for portfolio reviewers), with clearly documented "Break It / Extend It" exercises in each lab's `README.md`;
- Or explicit `starter/` and `solution/` subdirectories, where CI verifies `solution/` compiles and passes all tests cleanly.

---

## 3. Exact Module Mapping: Repurpose, Reconfigure, Transform, Add

| Action | Current Files / Folders | New Location / Change | Why |
| :--- | :--- | :--- | :--- |
| **Repurpose → Core** | `00-cli/`, `00-cpp17-lib/`, `01-ipc/`, `02-instrumentation/`, `03-init-service/`, `05-ndk-daemon/cpp_daemon/`, `08-selinux/`, `09-seeded-bug/` | Move into `labs/core/` (`c01`–`c07`) and corresponding docs into `docs/core/`. | Every AOSP/AAOS engineer needs Linux CLI, C++17 essentials, Soong (`Android.bp`), init daemons, IPC fundamentals, SELinux literacy, and tombstone debugging. |
| **Repurpose → Track A (Framework & Middleware)** | `06-aidl-hal/`, `07-systemservice/` + `phase-6`, `phase-7` | Move into `labs/tracks/track-a-framework-middleware/` and expand into the `CabinSense` vertical slice. | Highest-volume hiring track in India and cleanest step up from Android Auto / HMI. |
| **Repurpose → Track C (BSP & Kernel)** | `00-abi-probe/`, `04-gki/`, `10-kmod/`, `10.5-driver/`, `11-image-analysis/`, `12-pixel/` + `phase-4`, `phase-10`, `phase-10-5`, `phase-11`, `phase-12` | Move out of the mandatory path into `labs/tracks/track-c-bsp-kernel/`. | Keeps BSP/Kernel intact without blocking Framework or HMI learners. |
| **Repurpose → Track E (Build & Hardening)** | `13-hardening/`, `14-patch-series/` + `phase-13`, `phase-14` | Move into `labs/tracks/track-e-build-hardening/`. | Separates hardening, release engineering, and Gerrit workflow into a focused track. |
| **Repurpose → Electives** | `05-ndk-daemon/rust_daemon/` | Move to `labs/electives/rust-in-aosp/`. | Avoids splitting focus between Rust and closing the C++ gap. |
| **Clean Up Root** | `AOSP_Mastery_Platform_Plan_v3.docx`, `AOSP_Mastery_Platform_Plan_v4.md` | Move to `archive/`. | Keeps repo root focused on `README.md`, `labs/`, and architecture. |
| **Reconfigure Site & Single Source of Truth** | `data/competency-map.yaml`, `data/load-competency-map.mjs`, `sidebars.js`, `src/components/Roadmap/index.js`, `src/components/Progress/index.js` | Add `track`, `xp`, `hours`, and `docId` to `competency-map.yaml`; update validator from `spine/` → `labs/`; **derive `Roadmap` from `customFields.competencyMap`** (removing hardcoded `ROADMAP_PHASES` and `totalXP = 10500`); migrate/version `localStorage` key (`aosp-mastery:progress:v1` → `v2` or map old IDs). | Prevents progress math drift, broken links, and silent loss of saved learner progress. |
| **Reconfigure CI & Scripts** | `spine-starter/verify_all.sh`, `.github/workflows/ci.yml` | Rename to `labs/verify.sh` with `--scope` flags; update `ci.yml` `paths:` to `labs/**`; install `cmake`, `ninja-build`, and `g++`/`clang++` explicitly; run **separate `asan-ubsan` and `tsan` jobs** (they cannot be linked together) plus `bash -n` on all `.sh` files. | Ensures zero warnings, memory errors, data races, or shell syntax errors on every commit. |
| **Transform (2026 AOSP/AAOS Alignment)** | `phase-0`, `phase-2`, `phase-4`, `phase-5`, `README.md`, `intro.md`, `terminal.js`, `TerminalSandbox/index.js` | Keep existing `android-latest-release` & `aosp_current`; replace remaining **11 `launch_cvd` references** with `cvd create` (and update `phase-4` kernel flags); add AAOS IVI target **`aosp_cf_x86_64_auto-aosp_current-userdebug`**; align all Android 15 / Linux 6.1 strings to Android 17 / ACK 6.18 (or label mock terminal explicitly); add GBL (Track C) and Scalable UI (Track B). | Eliminates deprecated commands and internal version contradictions. |
| **Add Missing Modules** | `track-a/`, `track-b/`, `track-d/`, `electives/` | Add **native-library JNI bridge**, **AAOS AIDL VHAL** (`DefaultVehicleHal` + `FakeVehicleHardware`), **`CarService`/`CarPropertyManager` integration**, **Track B HMI/RRO/Scalable UI**, **Track D AudioFlinger/`CarAudioService`/Mock EVS**, and optional **`sdv-core-multi-vm`** reference note. | Fills the exact gaps tested by Indian automotive Tier-1s and OEMs. |

---

## 4. Exact Rename Coupling Checklist (23 Files)

Renaming `spine-starter/` → `labs/` and `spine/` → `labs/` affects **23 existing files** (verified by full repo scan). Update all of these together in the migration PR so CI stays green:

- **CI & READMEs (3 files):**
  - `.github/workflows/ci.yml` (4 refs — `paths:` filter and `bash spine-starter/verify_all.sh`)
  - `README.md` (7 refs)
  - `aosp-mastery-site/README.md` (1 ref)
- **Site Data & UI (3 files):**
  - `aosp-mastery-site/data/load-competency-map.mjs` (2 refs — line 54 hard-fails build unless `c.artifact.startsWith('spine/')`)
  - `aosp-mastery-site/data/competency-map.yaml` (22 refs)
  - `aosp-mastery-site/src/components/Roadmap/index.js` (18 refs + hardcoded `const totalXP = 10500;` on line 242)
- **Site Docs (14 files):**
  - `aosp-mastery-site/docs/intro.md` (1 ref)
  - `aosp-mastery-site/docs/phase-minus-1-foundation.mdx` (2), `phase-0-basecamp.mdx` (1), `phase-6-hal-binder.mdx` (1), `phase-7-framework-layer.mdx` (1), `phase-8-security-model.mdx` (1), `phase-9-debugging-performance.mdx` (1), `phase-10-kernel-mastery.mdx` (1), `phase-10-5-drivers.mdx` (1), `phase-11-real-device.mdx` (1), `phase-12-pixel-bringup.mdx` (1), `phase-13-production-readiness.mdx` (2), `phase-14-contribution.mdx` (1), `phase-15-capstone.mdx` (2)
- **Workspace (3 files):**
  - `spine-starter/README.md` (20 refs)
  - `spine-starter/verify_all.sh` (1 ref)
  - `spine-starter/15-full/README.md` (1 ref)

*(Note: `deploy.yml` only watches `aosp-mastery-site/**` and `.github/workflows/deploy.yml`, so it needs no path change unless you move `docs/` routes.)*

---

## 5. Pre-Existing Bugs to Fix During Migration

Every item below was found directly in the current codebase and must be fixed as its folder moves into `labs/`:

| Current File | Issue Found | Exact Fix |
| :--- | :--- | :--- |
| `00-cpp17-lib/include/ring_buffer.hpp` | Move ctor (L32–40) and move assign (L42–53) zero `other.m_count` but **do not reset `other.m_capacity`, `other.m_head`, or `other.m_tail`** while `other.m_storage` is moved-from (empty) → OOB crash on `other.push()`. `// TODO:` bodies are already filled in; `std::vector<T>(capacity)` requires default-constructible `T`. | Reset `other.m_capacity = 0; other.m_head = 0; other.m_tail = 0;` on move (or use `std::exchange`); consider `std::vector<std::optional<T>>` storage; follow the chosen starter/reference convention. |
| `00-cpp17-lib/CMakeLists.txt` & `tests/test_ring_buffer.cpp` | Comment mentions sanitizers, but neither `-Werror` nor `-fsanitize=...` is configured. `test_ring_buffer.cpp` (L65–80) mixes `int` and `size_t` under `-Wsign-conversion`. | Add CMake options/presets for `-Werror`, `asan-ubsan`, and `tsan` (separate builds); fix `size_t` / `int` types in tests. |
| `00-cli/verify_env.sh` | Checks `>= 32 GB` RAM (conflicts with `phase-0`/`competency-map.yaml`'s `64 GB` / `400 GB` disk guidance) and does not check free disk space or `g++`/`clang++`. | Add `df -h` free-disk check, compiler check (`clang++`/`g++`), and reconcile 32 GB vs. 64 GB messaging. |
| `05-ndk-daemon/Android.bp` | Uses `vendor_available: true` on `cc_binary` (L13) and `rust_binary` (L24) — invalid Soong property for binaries. | Remove `vendor_available: true`; use `vendor: true` only for vendor-partition binaries, or omit for `/system/bin/`. |
| `06-aidl-hal/Android.bp` | References **missing files** `android.hardware.custom-service.rc` (L32) and `android.hardware.custom-service.xml` (L33), and declares `versions_with_info: [{ version: "1", imports: [] }]` without a frozen `aidl_api/` snapshot. | Create the actual `.rc` init script and VINTF fragment `.xml`; either generate and commit the frozen `aidl_api/` snapshot (`m <name>-freeze-api`) or remove `versions_with_info` while developing unversioned. |
| `06-aidl-hal/src/CustomDevice.cpp` | `++m_sensor_counter` (L13) is unprotected by a mutex (currently masked only because `main.cpp` sets `ABinderProcess_setThreadPoolMaxThreadCount(0)`). | Guard mutable state with `std::mutex` (or `std::atomic`) and document thread-pool sizing when enabling callbacks/death recipients. |
| `08-selinux/my_daemon.te` | Only covers `coredomain` (`my_daemon`). Missing vendor HAL `.te`, `hal_server_domain`, `hal_service_type`, and `service_contexts` for the HAL binary already listed in `file_contexts`. | Split cleanly into `coredomain` daemon policy vs. vendor HAL policy (`hal_cabinsense_default.te` + `service_contexts` + `hal_attribute_service`). **Do not** add `vendor_service_contexts`. |
| `09-seeded-bug/src/uaf_target.cpp` | Relies on `sleep_for(20ms)` vs. `sleep_for(50ms)` (timing race + TSan data race) and prints compile hint omitting `-std=c++17` / `-pthread`. | Keep the intentional bug clearly isolated (and deterministically triggered via `--trigger` using a latch/condition variable for reproducibility), add fixed reference version, and fix compile instructions. |
| `10.5-driver/gpio_sensor_driver.c` | `static int sensor_remove(struct platform_device *pdev)` (L71) — Linux 6.11+ (including ACK `android17-6.18`) requires `void`. | Change signature to `static void sensor_remove(struct platform_device *pdev)` and remove `return 0;` (Track C). |
| `11-image-analysis/unpack_images.sh` | L36: `[[ -f "$IMAGE_DIR/boot.img" && command -v avbtool >/dev/null 2>&1 ]]` is a **bash syntax error**. | Change to `if [[ -f "$IMAGE_DIR/boot.img" ]] && command -v avbtool >/dev/null 2>&1; then` (Track C). |
| `12-pixel/BoardConfig.mk` | Labeled "Pixel Bring-Up", but uses Qualcomm flags (`ttyMSM0`, `androidboot.hardware=qcom`, `qti_dynamic_partitions`). | Either relabel as a generic QTI/SoC bring-up template or replace with Tensor/Pixel-accurate notes (`gs*` / `ttySAC*`) clearly marked illustrative (Track C). |
| `14-patch-series/setup-git-hooks.sh` | Fallback hook hashes `git log -1` (not unique across commits) and uses `shasum` (not guaranteed on minimal Ubuntu). | Use `sha256sum` with `date +%s%N` + message content fallback, or recommend installing the official Gerrit hook cleanly (Track E). |

### Version Drift Across Site Files (Align in Week 1 or Week 8)
- **Currently Android 17 / API 37 / ACK 6.18:** `README.md` (badges), `aosp-mastery-site/docs/changelog.mdx`, `aosp-mastery-site/data/competency-map.yaml`.
- **Currently Android 15 / Linux 6.1:** `README.md` (L162), `aosp-mastery-site/docs/intro.md` (L50), `aosp-mastery-site/src/pages/terminal.js` (L15, L27), `aosp-mastery-site/src/components/TerminalSandbox/index.js` (L11–L31, L205).
- **Action:** Update the simulated terminal/docs to Android 17 / ACK 6.18, or explicitly label the browser sandbox as a simulated Android 15 environment.

---

## 6. Learning Modern C++ En-Route (5 Progressive Gates)

Embed **only the Modern C++17/20 subset used in AOSP** (`-fno-exceptions` aware, zero competitive-programming fluff) directly into the labs:

| C++ Gate | Repository Location | C++ Concepts Learned | Verification Criteria (Must Pass) |
| :--- | :--- | :--- | :--- |
| **Gate 1: Ownership & RAII** | `labs/core/c02-cpp17-core/` (Part A) | Stack vs. heap, `const&`, `std::unique_ptr`, `std::optional`, `std::string_view`, `std::move` (valid moved-from invariants), virtual destructors, `.hpp`/`.cpp` separation. | Host CMake + GoogleTest passes under `-Wall -Wextra -Werror -Wconversion -Wsign-conversion` with **ASan + UBSan** build preset. |
| **Gate 2: Concurrency & Lifetimes** | `labs/core/c02-cpp17-core/` (Part B) + `labs/core/c07-native-debugging/` | `std::thread`, `std::mutex`, `std::lock_guard`, `std::unique_lock`, `std::condition_variable`, `std::atomic`, `std::shared_ptr` + `std::weak_ptr`. | Thread-safe ring buffer + callback listener registry pass under a **separate TSan** build preset; seeded UAF, lock-order deadlock, and dangling `this` callback bugs are diagnosed and fixed. |
| **Gate 3: Android Native C++** | `labs/core/c04-soong-and-build/` + `labs/core/c05-init-native-daemon/` | Soong `Android.bp` (`cc_binary`, `cc_library`, proper `vendor: true` vs. system), `-fno-exceptions` error handling (`std::optional` / status codes), `android-base/logging.h`, clean POSIX signal shutdown (`sig_atomic_t`). | Native daemon launches via `.rc` on Cuttlefish with zero SELinux `avc: denied` errors; `service_contexts` and `coredomain` `.te` rules cleanly pass neverallow checks. |
| **Gate 4: AIDL NDK & Binder C++** | `labs/tracks/track-a-framework-middleware/01-aidl-hal/` | Inheriting `Bn*`, `ndk::SharedRefBase::make<>`, `ndk::ScopedAStatus`, `SpAIBinder`, `AIBinder_linkToDeath`, Binder thread-pool mutex protection, `dump(fd)`, VINTF fragment XML, frozen `aidl_api/` snapshot. | Native GTest client verifies `oneway` async callbacks, mutex safety under multi-threaded Binder pool, and automatic cleanup on client process death. |
| **Gate 5: JNI (Native Library) & VHAL C++** | `labs/tracks/track-a-framework-middleware/02-jni-bridge/` + `03-aaos-vhal/` | `JNIEnv` vs. `JavaVM`, `AttachCurrentThread`/`DetachCurrentThread`, `NewGlobalRef`/`DeleteGlobalRef`; extending `DefaultVehicleHal` + `FakeVehicleHardware` and custom vendor property IDs (`VehiclePropertyGroup::VENDOR`). | JNI native core library unit-tested and safely delivers native-thread callbacks to Java; custom vendor VHAL property verified at **both** HAL layer (`dumpsys ...IVehicle/default`) and `CarService` layer (`cmd car_service inject-vhal-event`). |

*Note on Track Flexibility:* **Track B (HMI)** learners only need Gates 1–2. **Track C (BSP)** learners swap Gates 4–5 for C + Kernel/Driver/GBL labs. **Track A (Framework)** and **Track D (Audio/Multimedia)** learners complete all 5 gates.

---

## 7. Two Major Reinventions (Beyond Reorganization)

### Reinvention 1: Unify All Labs Around One Living Vehicle Feature (`CabinSense`)

Replace `15-full/` with one continuous automotive subsystem—**`CabinSense` (Cabin Telemetry & Driver Alert System)**—so every lab builds on the previous one and gives you a complete, defensible architecture to whiteboard in interviews:

- **Core (`c02-cpp17-core`):** Thread-safe C++17 `libcabinsense_core` ring buffer + `ListenerRegistry` storing simulated cabin temperature, speed, and driver-alert samples.
- **Core (`c05-init-native-daemon` + `c06-selinux-essentials`):** Native daemon sampling telemetry under enforcing SELinux. Clearly separates `coredomain` daemon policy (`my_daemon.te`) from vendor AIDL HAL policy (`hal_cabinsense_default.te`, `service_contexts`, `hal_service_type`, `hal_attribute_service`, `hal_server_domain` — **no `vendor_service_contexts`**, **no `vndservice_contexts`**).
- **Core (`c07-native-debugging`):** Seeded Use-After-Free (`uaf_target.cpp`), mutex lock-order deadlock, and dangling `this` callback crash inside the telemetry collector—fixed using ASan, TSan, `std::weak_ptr`, and tombstone analysis.
- **Track A (`01-aidl-hal`, `02-jni-bridge`, `03-aaos-vhal`, `04-car-service`):**
  - **`01-aidl-hal`:** `@VintfStability` NDK AIDL HAL (`oneway` callback, `AIBinder_linkToDeath`, mutex-guarded state, `dump(fd)`, `.rc` file, VINTF manifest XML, and `aidl_api/` snapshot).
  - **`02-jni-bridge`:** Properly motivated JNI wrapper around your native C++17 `libcabinsense_core` signal-processing/ring-buffer library (demonstrating `JavaVM::AttachCurrentThread` and `NewGlobalRef`/`DeleteGlobalRef`). **Explicit interview note:** Java `system_server` calls `@VintfStability` AIDL HALs **directly via generated Java AIDL stubs**, *not* through JNI.
  - **`03-aaos-vhal`:** Custom vendor property (`VENDOR_DRIVER_ALERT_LEVEL`) using correct bit-field composition (`VehiclePropertyGroup::VENDOR | VehicleArea | VehiclePropertyType`) wired through `DefaultVehicleHal` + `FakeVehicleHardware` (with host-side logic tests first, then Cuttlefish).
  - **`04-car-service`:** System service + `CarPropertyManager` consumer with explicit permission declaration, `onChangeEvent` / `onErrorEvent` handling, and **dual-layer verification**:
    - HAL layer: `adb shell dumpsys android.hardware.automotive.vehicle.IVehicle/default --help` (`--get` / `--set`)
    - Framework layer: `adb shell cmd car_service inject-vhal-event <PROP_ID> <VALUE>`
- **Track B (`01-hmi-app`, `02-rro-theme`, `03-scalable-ui`):** Minimal AAOS HMI app + RRO overlay + Scalable UI panel/variant config running on `aosp_cf_x86_64_auto-aosp_current-userdebug`, displaying live alerts from `CarPropertyManager` and your custom Java service.
- **Track C (`bsp-kernel`):** Swaps the simulated telemetry generator for a virtual character/platform driver (with Linux 6.11+ `void (*remove)`) feeding the same upper stack, plus GBL architecture notes.
- **Optional Elective (`electives/sdv-core-multi-vm`):** Notes on how `CabinSense` native telemetry could move into a headless SDV Core VM (`aosp_cf_x86_64_sdv_core-aosp_current-userdebug`) communicating with an IVI VM.

### Reinvention 2: The "Code-First, Site-Second" Freeze

Polishing a Docusaurus site (`TerminalSandbox`, `Glossary`, `Roadmap`, CSS) creates the illusion of progress while interviewers evaluate **C++, Binder, JNI, VHAL, SELinux, and debugging depth**.
- **Rule:** Freeze all React/UI/CSS component work in `aosp-mastery-site/src/` until **Core (`c02`–`c07`) + Track A** compile, pass sanitizers, and are verified end-to-end.
- **Workflow:** Build the lab in `labs/` first → intentionally break and debug it → only *then* capture real compiler errors, `avc: denied` logs, `dumpsys` outputs, and tombstones into `.mdx`.

---

## 8. Execution Roadmap (8 Weeks — Host-First, Risk-Buffered)

### Host Prerequisites for Full AOSP Cuttlefish Phases (Weeks 5–6+)
- **Core (`c02`, `c07`) & Track A host-only logic:** Any Linux/WSL2/macOS machine with `cmake`, `ninja`, `g++` or `clang++` (plus ASan/TSan support).
- **Full `aosp_cf_x86_64_auto` Cuttlefish build:** Linux x86_64 host with KVM enabled (`/dev/kvm`), **400+ GB free disk**, **64 GB RAM recommended** (32 GB minimum with heavy swap risk).

| Timeline | Focus | Concrete Deliverables & Verification Gate |
| :--- | :--- | :--- |
| **Week 1** | Restructure + Coupling Fixes + C++ Gates 1–2 | Reorganize `spine-starter/` → `labs/core/` & `labs/tracks/`; move `v3.docx` / `v4.md` to `archive/`; update **all 23 `spine-starter`/`spine/` couplings** (including `load-competency-map.mjs` and `ci.yml`); add `labs/verify.sh` + CI jobs (`asan-ubsan`, `tsan`, `bash -n`); fix `ring_buffer.hpp` move bug & `CMakeLists.txt` warnings/sanitizers; build `CabinSense` `ListenerRegistry`. |
| **Weeks 2–3** | C++ Gate 3 + SELinux + Debugging | Merge & upgrade `c05-init-native-daemon` (fix `vendor_available` bug, clean POSIX signal shutdown); split `c06-selinux-essentials` into `coredomain` vs. vendor HAL (`service_contexts`, `hal_service_type`, no `vendor_service_contexts`); fix `c07-native-debugging` (`uaf_target.cpp` determinism + mutex deadlock + `weak_ptr` callback crash); fix `10.5-driver`, `11-image-analysis`, `12-pixel`, and `14-patch-series` bugs while archiving them into Tracks C/E. |
| **Week 4** | Track A — Host-First Milestone | Build & unit-test `CabinSense` core library (`libcabinsense_core`), JNI native-thread callback test harness (where supported), and custom `VENDOR_DRIVER_ALERT_LEVEL` hardware-simulation logic with GoogleTest under ASan/TSan **before** starting full AOSP image builds. |
| **Weeks 5–6** | Track A — Full AAOS Integration (Cuttlefish) | Sync `-b android-latest-release` and build `aosp_cf_x86_64_auto-aosp_current-userdebug` booted via **`cvd create`**. Complete `01-aidl-hal` (`.rc`, VINTF XML, `aidl_api/`, `oneway` callback, `AIBinder_linkToDeath`, `dump()`), `02-jni-bridge`, `03-aaos-vhal` (`DefaultVehicleHal` + `FakeVehicleHardware`), and `04-car-service` (`CarPropertyManager`). Verify with **both** `dumpsys android.hardware.automotive.vehicle.IVehicle/default` and `adb shell cmd car_service inject-vhal-event`, with SELinux enforcing and zero `avc: denied` logs. |
| **Weeks 7–8** | Track B HMI Slice + Site Unfreeze | Build the minimal Track B AAOS HMI app + RRO + Scalable UI note consuming your Track A service and VHAL property on `aosp_cf_x86_64_auto`; unfreeze site work to add `track` metadata to `competency-map.yaml`, derive `Roadmap` directly from YAML, version `localStorage` (`v2`/migration), replace remaining `11 launch_cvd` references, align Android 15 → 17 / Linux 6.1 → 6.18 strings, and publish as your portfolio centerpiece. |
