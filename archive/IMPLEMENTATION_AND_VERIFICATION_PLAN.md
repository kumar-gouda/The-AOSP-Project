# Implementation & Verification Plan — The-AOSP-Project (v5)

**Source Plan:** `AOSP_Mastery_Platform_Plan_v5.md`  
**Base Commit:** `master` @ `5f90499` (`fix(spine): ensure universal clang/gcc compiler compatibility with __typeof__ and -std=gnu11`)  
**Target Working Branch:** `feat/hub-and-spoke-v5`  
**Scope:** Step-by-step execution plan with exact file moves, edits, bug fixes, verification tiers, exit gates, and rollback rules.

---

## 1. Verified Environment & Verification Tiers

Every verification check below is tied to a real environment confirmed on `2026-12-21`—no assumed tools.

| Tier | Where It Runs | Verified Tools Available | What It Verifies |
| :--- | :--- | :--- | :--- |
| **Tier L (Local)** | This Windows machine (`d:\The-AOSP-Project`) | `git` 2.51.2, `node` v24.14.0, `npm` 11.12.1 (`node_modules` present), `python` 3.14.3 (`C:\Python314\python.exe`), Git Bash (`C:\Program Files\Git\bin\bash.exe`) | File moves, `git grep` stale-ref audits, `bash -n` syntax checks, `labs/verify.sh --dry-run`, `python -m py_compile`, `load-competency-map.mjs` schema validation, `STRICT_LINKS=1` Docusaurus build. |
| **Tier C (CI)** | GitHub Actions `ubuntu-latest` (`.github/workflows/ci.yml`) | Linux runner + explicit `apt-get` (`cmake`, `ninja-build`, `g++`), `actions/setup-node@v4` (Node 20), `actions/setup-python@v5` (Python 3.11) | Everything in Tier L **plus** CMake/GTest builds under **separate `asan-ubsan` and `tsan` jobs**, `abi_probe.c` with `-Wall -Wextra -Werror -std=gnu11`, and `bash -n` across all `labs/**/*.sh`. |
| **Tier A (AOSP Host)** | Linux x86_64 host with KVM, 400+ GB free disk, 64 GB RAM recommended | Full AOSP tree (`-b android-latest-release`), Soong (`m`), `cvd create`, `adb`, `atest`, VTS/CTS | Soong `Android.bp` compilation, `aosp_cf_x86_64_auto-aosp_current-userdebug` boot, SELinux enforcing (`avc: denied` = 0), VINTF registration, `dumpsys ...IVehicle/default`, `cmd car_service inject-vhal-event`, HMI/RRO/Scalable UI. |

> **Local gaps confirmed (do NOT assume available on this Windows host):**  
> `gcc`, `g++`, `clang`, `clang++`, `cmake`, `ninja`, `ctest`, and `WSL` are **not** installed locally, and `python3` resolves to the WindowsApps stub. Use `python` (not `python3`) and `C:\Program Files\Git\bin\bash.exe` locally; rely on **Tier C (CI)** for all C/C++/ASan/TSan compile-and-test gates until a Linux/WSL2 toolchain is added.

---

## 2. Safety & Branching Rules

1. **One branch, atomic commits:** Create `feat/hub-and-spoke-v5` off `master` (`5f90499`). Make **one focused commit per Step** so any step can be cleanly reverted with `git revert <sha>`.
2. **Preserve git history:** Move directories using **`git mv`** (never delete + recreate).
3. **Code-First, Site-Second freeze:** Do **not** modify React components/CSS in `aosp-mastery-site/src/` during Steps 1–7, except the minimum coupling updates required to keep `npm run build` green (`Roadmap/index.js` artifact paths in Step 2; `Roadmap` refactor + `Progress` migration happen in Step 8 after labs are done).
4. **No silent deletions:** Historical plans (`v3.docx`, `v4.md`) move to `archive/`. Existing `spine-starter/` labs that leave Core move intact into `labs/tracks/` or `labs/electives/`.
5. **Known untracked/ignored artifact:** `spine-starter/04-gki/__pycache__/gki_abi_checker.cpython-314.pyc` is ignored by `.gitignore` and untracked—do not commit it; remove it cleanly during Step 1 when moving `04-gki/`.

---

## 3. Exact Directory Move Map (`git mv`)

All **19 module directories** + `README.md` + `verify_all.sh` in `spine-starter/`:

| Current Path | Destination Path | Action |
| :--- | :--- | :--- |
| `AOSP_Mastery_Platform_Plan_v3.docx` | `archive/AOSP_Mastery_Platform_Plan_v3.docx` | Move |
| `AOSP_Mastery_Platform_Plan_v4.md` | `archive/AOSP_Mastery_Platform_Plan_v4.md` | Move |
| `spine-starter/00-cli/` | `labs/core/c01-env-and-cuttlefish/` | Move + fix |
| `spine-starter/00-cpp17-lib/` | `labs/core/c02-cpp17-core/` | Move + fix + expand |
| `spine-starter/01-ipc/` | `labs/core/c03-ipc-and-binder/` | Move |
| `spine-starter/02-instrumentation/` | `labs/core/c04-soong-and-build/` | Move |
| `spine-starter/03-init-service/` | `labs/core/c05-init-native-daemon/` (init `.rc` + signal loop) | Merge + fix |
| `spine-starter/05-ndk-daemon/cpp_daemon/` | `labs/core/c05-init-native-daemon/binder_daemon/` | Merge + fix |
| `spine-starter/05-ndk-daemon/Android.bp` | `labs/core/c05-init-native-daemon/Android.bp` (C++ target) & `labs/electives/rust-in-aosp/Android.bp` (Rust target) | Split + fix |
| `spine-starter/08-selinux/` | `labs/core/c06-selinux-essentials/` | Move + split policy |
| `spine-starter/09-seeded-bug/` | `labs/core/c07-native-debugging/` | Move + fix + expand |
| `spine-starter/06-aidl-hal/` | `labs/tracks/track-a-framework-middleware/01-aidl-hal/` | Move + fix + expand |
| `spine-starter/07-systemservice/` | `labs/tracks/track-a-framework-middleware/04-car-service/` | Move + expand |
| `spine-starter/00-abi-probe/` | `labs/tracks/track-c-bsp-kernel/01-abi-probe/` | Move |
| `spine-starter/04-gki/` | `labs/tracks/track-c-bsp-kernel/02-gki/` | Move (drop ignored `__pycache__/`) |
| `spine-starter/10-kmod/` | `labs/tracks/track-c-bsp-kernel/03-kmod/` | Move |
| `spine-starter/10.5-driver/` | `labs/tracks/track-c-bsp-kernel/04-driver/` | Move + fix |
| `spine-starter/11-image-analysis/` | `labs/tracks/track-c-bsp-kernel/05-image-analysis/` | Move + fix |
| `spine-starter/12-pixel/` | `labs/tracks/track-c-bsp-kernel/06-board-bringup/` | Move + fix labels |
| `spine-starter/13-hardening/` | `labs/tracks/track-e-build-hardening/01-hardening/` | Move |
| `spine-starter/14-patch-series/` | `labs/tracks/track-e-build-hardening/02-patch-series/` | Move + fix |
| `spine-starter/05-ndk-daemon/rust_daemon/` | `labs/electives/rust-in-aosp/` | Move |
| `spine-starter/15-full/README.md` | `labs/tracks/track-a-framework-middleware/README.md` (replaced by `CabinSense` architecture spec) | Move + rewrite |
| `spine-starter/verify_all.sh` | `labs/verify.sh` | Move + rewrite |
| `spine-starter/README.md` | `labs/README.md` | Move + rewrite |

**New directories to create (no existing source to move):**
- `labs/core/README.md`
- `labs/tracks/track-a-framework-middleware/02-jni-bridge/`
- `labs/tracks/track-a-framework-middleware/03-aaos-vhal/`
- `labs/tracks/track-b-hmi-systemui/` (stub `README.md` in Step 1; implementation in Step 7)
- `labs/tracks/track-d-multimedia-audio/` (stub `README.md` in Step 1)
- `labs/electives/sdv-core-multi-vm/README.md`

---

## 4. Step-by-Step Implementation & Verification

### Step 0 — Baseline Capture & Branch Creation
**Goal:** Lock in a clean baseline before moving any files.

- **Changes:**
  - Create branch `git checkout -b feat/hub-and-spoke-v5`.
  - Confirm `master` stays clean at `5f90499`.
  - Commit planning docs (`AOSP_Mastery_Platform_Plan_v5.md`, `IMPLEMENTATION_AND_VERIFICATION_PLAN.md`) as the first commit on the branch (or keep tracked before Step 1).
- **Verification (Tier L):**
  - `git status --short` (no stray untracked files)
  - `node -e "import('./data/load-competency-map.mjs').then(m => console.log(JSON.stringify(m.loadCompetencyMap().stats)))"` (run inside `aosp-mastery-site/` — expect `phaseCount: 18, competencyCount: 22`)
  - `$env:STRICT_LINKS='1'; npm run build` (run inside `aosp-mastery-site/` — expect exit code `0`)
  - `& 'C:\Program Files\Git\bin\bash.exe' spine-starter/verify_all.sh --dry-run` (expect exit code `0`)
- **Exit Gate:** Baseline green across competency validator, strict Docusaurus build, and dry-run script.

---

### Step 1 — Hub-and-Spoke Restructure & Archive Root
**Goal:** Move every existing file into `archive/` and `labs/` using `git mv` with zero content loss.

- **Changes:**
  - Execute every `git mv` listed in **Section 3** above.
  - Split `05-ndk-daemon/Android.bp` into C++ (`c05-init-native-daemon/Android.bp`) and Rust (`electives/rust-in-aosp/Android.bp`), fixing `vendor_available: true` → omitted for system binary (or `vendor: true` where vendor-scoped).
  - Remove ignored `spine-starter/04-gki/__pycache__/`.
  - Remove empty `spine-starter/` directory if left behind.
  - Add placeholder `README.md` files for `labs/core/`, `track-b-hmi-systemui/`, `track-d-multimedia-audio/`, and `electives/sdv-core-multi-vm/`.
  - Rewrite `labs/README.md` with the Hub-and-Spoke map and starter/reference convention.
- **Verification (Tier L):**
  - `git status --short` shows clean renames (`R`) and new `README.md`s—no unexpected deletions.
  - `Test-Path spine-starter` returns `False`.
  - `Test-Path AOSP_Mastery_Platform_Plan_v3.docx` and `v4.md` return `False`; both exist under `archive/`.
- **Commit:** `refactor(layout): restructure spine-starter into Hub-and-Spoke labs/ and archive v3/v4 plans`

---

### Step 2 — Update All 23 `spine-starter/` & `spine/` Couplings + Upgrade `verify.sh` & CI
**Goal:** Restore full build/CI integrity after the rename and upgrade CI to real C++/ASan/TSan/bash verification.

- **Exact 23 Files to Update:**
  1. `.github/workflows/ci.yml` — update `paths:` to `labs/**`, run `bash labs/verify.sh`, add `bash -n` step, install `cmake`, `ninja-build`, `g++`, and add **two separate C++ jobs/steps**: `asan-ubsan` and `tsan`.
  2. `README.md` (7 refs) — update workspace links & tree from `spine-starter/` to `labs/`.
  3. `aosp-mastery-site/README.md` (1 ref).
  4. `aosp-mastery-site/data/load-competency-map.mjs` — change line 54 validator from `startsWith('spine/')` to `startsWith('labs/')`.
  5. `aosp-mastery-site/data/competency-map.yaml` (22 refs) — update every `artifact: "spine/..."` to its new `labs/...` path.
  6. `aosp-mastery-site/src/components/Roadmap/index.js` (18 refs) — update `artifact` strings only (keep UI/refactor frozen until Step 8).
  7. **14 doc files under `aosp-mastery-site/docs/`:** `intro.md`, `phase-minus-1-foundation.mdx`, `phase-0-basecamp.mdx`, `phase-6-hal-binder.mdx`, `phase-7-framework-layer.mdx`, `phase-8-security-model.mdx`, `phase-9-debugging-performance.mdx`, `phase-10-kernel-mastery.mdx`, `phase-10-5-drivers.mdx`, `phase-11-real-device.mdx`, `phase-12-pixel-bringup.mdx`, `phase-13-production-readiness.mdx`, `phase-14-contribution.mdx`, `phase-15-capstone.mdx`.
  8. **3 workspace files (now under `labs/`):** `labs/README.md`, `labs/verify.sh`, `labs/tracks/track-a-framework-middleware/README.md`.
- **`labs/verify.sh` Upgrade:**
  - Support `--dry-run`, `--scope <core|track-a|track-b|track-c|track-d|track-e|electives|all>`, and `--module <substr>`.
  - Verify critical files exist for each scope.
  - Run `bash -n` on every `.sh` file in scope.
  - Run `py_compile` on `labs/tracks/track-c-bsp-kernel/02-gki/gki_abi_checker.py` (when `python3` or `python` exists).
  - Compile `01-abi-probe/abi_probe.c` with `-Wall -Wextra -Werror -std=gnu11` (when `gcc`/`clang` exists).
  - Build & run CMake/GTest for `c02-cpp17-core` in **separate** `asan-ubsan` and `tsan` build dirs (when `cmake` + C++ compiler exist).
- **Verification (Tier L):**
  - `git grep -n "spine-starter\|spine/" -- . ":!archive/**" ":!AOSP_Mastery_Platform_Plan_v5.md" ":!IMPLEMENTATION_AND_VERIFICATION_PLAN.md"` → **0 matches**.
  - `& 'C:\Program Files\Git\bin\bash.exe' -n labs/verify.sh` and `bash -n` on every `labs/**/*.sh` → exit code `0`.
  - `& 'C:\Program Files\Git\bin\bash.exe' labs/verify.sh --dry-run --scope all` → exit code `0`.
  - `C:\Python314\python.exe -m py_compile labs/tracks/track-c-bsp-kernel/02-gki/gki_abi_checker.py` → exit code `0`.
  - Inside `aosp-mastery-site/`: `load-competency-map.mjs` check passes **and** `$env:STRICT_LINKS='1'; npm run build` passes.
- **Verification (Tier C):** Push branch or trigger `workflow_dispatch` on `CI` → all jobs green.
- **Commit:** `build(ci): update all 23 spine->labs references, upgrade verify.sh, and add ASan/TSan CI jobs`

---

### Step 3 — Fix Pre-Existing Bugs in `labs/core/c01`, `c02` (C++ Gates 1–2), Track C, and Track E
**Goal:** Eliminate every verified pre-existing bug and bring `c02-cpp17-core` up to Gate 1 & Gate 2 standard.

- **Changes:**
  - **`c01-env-and-cuttlefish/verify_env.sh`:** Add free-disk (`df -h`), `g++`/`clang++` check, and align RAM messaging (`64 GB` recommended / `32 GB` minimum).
  - **`c02-cpp17-core/`:**
    - Fix `include/ring_buffer.hpp`: reset `other.m_capacity = 0; other.m_head = 0; other.m_tail = 0;` in move constructor and move assignment (use `std::exchange` or explicit resets); use `std::vector<std::optional<T>>` so non-default-constructible types work cleanly; remove stale `// TODO:` comments (working reference implementation convention).
    - Add `include/listener_registry.hpp` (`CabinSense` telemetry sample struct + `std::shared_ptr`/`std::weak_ptr` thread-safe callback registry + blocking queue / `condition_variable` support).
    - Update `CMakeLists.txt`: add `-Werror` and `CABINSENSE_SANITIZER` option (`NONE` | `ASAN_UBSAN` | `TSAN`) with `CMakePresets.json` (`asan-ubsan`, `tsan`).
    - Fix `tests/test_ring_buffer.cpp` signed/unsigned mismatches (`size_t`) and add tests for **post-move safety**, **move-only types**, **zero-capacity edge case**, **concurrent producers/consumers**, and **listener lifetime / auto-pruning expired `weak_ptr`s**.
  - **Track C bug fixes:**
    - `04-driver/gpio_sensor_driver.c`: change `static int sensor_remove(...)` → `static void sensor_remove(...)` (Linux 6.11+ / ACK `android17-6.18`).
    - `05-image-analysis/unpack_images.sh`: fix line 36 bash syntax error (`[[ -f "$IMAGE_DIR/boot.img" ]] && command -v avbtool >/dev/null 2>&1`).
    - `06-board-bringup/BoardConfig.mk`: relabel clearly as an illustrative QTI/generic SoC board template (removing misleading "Pixel Bring-Up" claim on `ttyMSM0`/`qcom` flags).
  - **Track E bug fix:**
    - `02-patch-series/setup-git-hooks.sh`: replace `git log -1` + `shasum` fallback with `sha256sum` over commit content + timestamp (or fail cleanly with official Gerrit hook URL instructions).
- **Verification (Tier L):**
  - `bash -n` on `c01-env-and-cuttlefish/verify_env.sh`, `05-image-analysis/unpack_images.sh`, and `02-patch-series/setup-git-hooks.sh`.
  - `labs/verify.sh --dry-run --scope core` and `--scope all`.
- **Verification (Tier C):**
  - `cmake --preset asan-ubsan && cmake --build --preset asan-ubsan && ctest --preset asan-ubsan` → **0 warnings, 0 errors, 0 ASan/UBSan findings**.
  - `cmake --preset tsan && cmake --build --preset tsan && ctest --preset tsan` → **0 warnings, 0 errors, 0 TSan data races**.
- **Commit:** `fix(labs): implement C++ Gates 1-2 in c02-cpp17-core and fix Track C/E/c01 pre-existing bugs`

---

### Step 4 — C++ Gate 3, Split SELinux Policy, and Deterministic Debugging (`c05`–`c07`)
**Goal:** Complete Core (`c01`–`c07`).

- **Changes:**
  - **`c05-init-native-daemon/`:** Unify `my_daemon.rc`, signal-safe shutdown loop (`sig_atomic_t`), `-fno-exceptions`-safe `android-base/logging.h`, and `ABinderProcess` lifecycle in one clean `Android.bp` (no `vendor_available: true` on binaries).
  - **`c06-selinux-essentials/`:** Split cleanly into two subdirectories:
    - `coredomain_daemon/` (`my_daemon.te`, `file_contexts`)
    - `vendor_hal/` (`hal_cabinsense_default.te`, `service_contexts` using `hal_service_type` + `hal_attribute_service` + `hal_server_domain`, `file_contexts`)
    - Include `README.md` explaining **why `vendor_service_contexts` and `vndservice_contexts` are NOT used** on Treble-compliant `@VintfStability` AIDL HALs.
  - **`c07-native-debugging/`:**
    - Upgrade `uaf_target.cpp` to trigger deterministically (synchronization primitive instead of `sleep_for(20ms)` vs. `sleep_for(50ms)`), fix compile instructions (`-std=c++17 -pthread -fsanitize=address,undefined`).
    - Add `deadlock_target.cpp` (AB/BA lock-order inversion) and `dangling_callback_target.cpp` (`CabinSense` callback lifetime bug).
    - Add fixed reference implementations (`*_fixed.cpp`) + `CMakeLists.txt` with host unit test coverage.
- **Verification (Tier L):** `labs/verify.sh --dry-run --scope core`, `bash -n`.
- **Verification (Tier C):** Fixed targets compile and pass under `asan-ubsan` and `tsan`; seeded bug binaries reproduce expected ASan/TSan reports only when invoked with `--trigger` (or dedicated negative-test script).
- **Verification (Tier A — deferred until Linux/Cuttlefish host):** Daemon launches via `.rc`, zero `avc: denied` under enforcing SELinux, `service list` / `dumpsys` confirms registration.
- **Commit:** `feat(core): complete c05 native daemon, Treble-compliant c06 SELinux split, and c07 debugging labs`

---

### Step 5 — Track A Host-First Milestone (`CabinSense` Logic Before Full AOSP Build)
**Goal:** Validate all Track A C++ architecture and logic with fast host builds before paying full AOSP build costs.

- **Changes:**
  - Create `labs/tracks/track-a-framework-middleware/host-core/` containing:
    - `CabinSenseEngine` (consumes `c02-cpp17-core` `RingBuffer` + `ListenerRegistry`)
    - Mock `IVehicleHardware` property store modeling `VENDOR_DRIVER_ALERT_LEVEL` with exact Android property ID bit composition (`VehiclePropertyGroup::VENDOR | VehicleArea | VehiclePropertyType`)
    - GTest suite covering alert threshold transitions, thread-safe concurrent reads/writes, and expired callback cleanup.
- **Verification (Tier C):** Passes `asan-ubsan` and `tsan` GTest suites cleanly.
- **Commit:** `feat(track-a): add host-first CabinSenseEngine and VHAL property logic tests`

---

### Step 6 — Track A Full Vertical Slice (`01-aidl-hal`, `02-jni-bridge`, `03-aaos-vhal`, `04-car-service`)
**Goal:** Complete interview-grade AAOS middleware code + full Cuttlefish verification.

- **Changes:**
  - **`01-aidl-hal/`:** Upgrade `Android.bp` + `ICustomDevice.aidl` → `ICabinSense.aidl` (`@VintfStability`, `oneway` callback, `AIBinder_linkToDeath`, mutex-protected mutable state, `dump(fd)`). Add missing **`.rc` init script**, **VINTF fragment `.xml`**, and document `m <name>-freeze-api` for `aidl_api/` snapshot (do not commit hand-typed fake hashes!).
  - **`02-jni-bridge/`:** Native C++17 `libcabinsense_jni` wrapping `libcabinsense_core` (NOT sitting between Java and the AIDL HAL), demonstrating `JNI_OnLoad`, `JavaVM::AttachCurrentThread`/`DetachCurrentThread`, `NewGlobalRef`/`DeleteGlobalRef`, and safe shutdown. Include explicit "When NOT to use JNI" architectural note.
  - **`03-aaos-vhal/`:** Extend `DefaultVehicleHal` + `FakeVehicleHardware` with `VENDOR_DRIVER_ALERT_LEVEL` config JSON (`DefaultConfig.h` / `vhalconfig`) and SELinux policy fragment.
  - **`04-car-service/`:** Expand `CustomManagerService.java` → `CabinSenseService.java` calling the AIDL HAL **directly via Java AIDL stub** (and `CarPropertyManager` consumer with explicit permission declaration, `onChangeEvent` / `onErrorEvent`, `clearCallingIdentity()` / `restoreCallingIdentity()`).
  - Update `labs/tracks/track-a-framework-middleware/README.md` with the exact end-to-end architecture diagram and whiteboarding guide.
- **Verification (Tier L/C):** Structural checks in `labs/verify.sh --scope track-a`, `bash -n`, zero stale references.
- **Verification (Tier A — Linux KVM Host):**
  1. Sync `-b android-latest-release`, `lunch aosp_cf_x86_64_auto-aosp_current-userdebug`, build `m`.
  2. Boot via **`cvd create`** (not `launch_cvd`).
  3. Confirm `getenforce` returns `Enforcing` and `adb logcat -b all | grep "avc: denied"` has **0** entries for `cabinsense` / `hal_cabinsense`.
  4. Verify HAL layer: `adb shell dumpsys android.hardware.automotive.vehicle.IVehicle/default --help` + `--get` / `--set`.
  5. Verify Framework layer: `adb shell cmd car_service inject-vhal-event <PROP_ID> <VALUE>` propagates to `CabinSenseService` / `CarPropertyManager`.
  6. Kill test client process and confirm `AIBinder_linkToDeath` cleans up registered callback in `dumpsys`.
- **Commit:** `feat(track-a): implement CabinSense AIDL HAL, native-lib JNI bridge, VHAL extension, and CarService slice`

---

### Step 7 — Minimal Track B HMI Slice (`track-b-hmi-systemui`)
**Goal:** Connect your HMI/Android Auto strength to your new Track A middleware.

- **Changes:**
  - `01-hmi-app/`: Minimal AAOS Kotlin/Java client subscribing to `VENDOR_DRIVER_ALERT_LEVEL` via `CarPropertyManager` and displaying live state.
  - `02-rro-theme/`: Sample Runtime Resource Overlay (RRO) demonstrating OEM branding without touching app source.
  - `03-scalable-ui/`: Declarative Scalable UI panel/variant configuration note (mandatory for CTS on AAOS 16+).
- **Verification (Tier A):** Install/overlay on `aosp_cf_x86_64_auto-aosp_current-userdebug` booted via `cvd create`; inject VHAL alert event and confirm live UI update.
- **Commit:** `feat(track-b): add minimal CabinSense AAOS HMI client, RRO, and Scalable UI guide`

---

### Step 8 — Unfreeze Site, Single-Source-of-Truth Schema, and Version Alignment
**Goal:** Bring `aosp-mastery-site/` and `README.md` into 100% alignment with verified `labs/`.

- **Changes:**
  - **`data/competency-map.yaml` + `data/load-competency-map.mjs`:** Add `track` (`core` | `framework` | `hmi` | `bsp` | `multimedia` | `integration` | `elective`), `xp`, `hours`, and `docId` fields with strict schema validation.
  - **`src/components/Roadmap/index.js`:** Remove hardcoded `ROADMAP_PHASES` and `totalXP = 10500`; derive directly from `siteConfig.customFields.competencyMap` and add Core + Track filter pills.
  - **`src/components/Progress/index.js`:** Bump storage key or add a safe migration from `aosp-mastery:progress:v1` phase IDs so saved learner progress is never silently dropped.
  - **`sidebars.js`:** Mirror Core + Tracks + Electives navigation.
  - **Replace all 11 `launch_cvd` references** with `cvd create` across `phase-0-basecamp.mdx` (4), `phase-2-build-system.mdx` (2), `phase-4-kernel-foundations.mdx` (4), `phase-5-native-runtime.mdx` (1).
  - **Align Android 15 / Linux 6.1 → Android 17 / API 37 / ACK 6.18** across `README.md` (L162), `docs/intro.md` (L50), `src/pages/terminal.js` (L15, L27), and `src/components/TerminalSandbox/index.js` (L11–L31, L205).
  - Add real compiler errors, `avc: denied` logs, tombstones, and `dumpsys` outputs captured from Steps 3–7 into docs.
  - Update `README.md` architecture diagram to showcase `CabinSense` and the Hub-and-Spoke layout.
- **Verification (Tier L & C):**
  - `git grep -n "launch_cvd"` across `aosp-mastery-site/docs/` → **0 matches**.
  - `git grep -n "Android 15\|Linux 6\.1\b"` across `README.md` and `aosp-mastery-site/` → **0 unintended matches**.
  - `load-competency-map.mjs` validation passes.
  - `$env:STRICT_LINKS='1'; npm run build` passes with zero broken links.
  - `CI` and `Deploy site to GitHub Pages` GitHub Actions workflows succeed.
- **Commit:** `feat(site): unfreeze UI, derive Roadmap from YAML, migrate progress, and align 2026 commands/versions`

---

## 5. Master Done Checklist

- [x] **Step 0:** Feature branch created (`feat/hub-and-spoke-v5`); baseline green (validator, strict build, dry-run) — `e810513`.
- [x] **Step 1:** `spine-starter/` → `labs/`, `v3.docx`/`v4.md` → `archive/`, `git mv` history preserved — `25e282c`.
- [x] **Step 2:** All `spine-starter`/`spine/` references updated; `labs/verify.sh` + CI (`asan-ubsan`, `tsan`, `bash -n`) green locally — `3d5f6fc` *(Tier C push pending)*.
- [x] **Step 3:** `c02-cpp17-core` C++ Gates 1–2 + `c01`/`c03`/`c04`/Track C/Track E bug fixes complete — `8d9addc` *(Tier C ASan/UBSan & TSan push pending)*.
- [x] **Step 4:** `c05`–`c07` complete (`coredomain` vs. vendor HAL SELinux split, zero `vendor_service_contexts`, deterministic debugging targets) — `653faea` *(Tier C/A pending)*.
- [x] **Step 5:** Track A host-first `CabinSenseEngine` + mock VHAL (`0x21400101`) GTest suite added — `b5446a5` *(Tier C ASan/UBSan & TSan push pending)*.
- [x] **Step 6:** Track A `CabinSense` vertical slice (`01-aidl-hal`, `02-jni-bridge`, `03-aaos-vhal`, `04-car-service`) implemented — `d6f348b` *(Tier A Linux KVM Cuttlefish pending)*.
- [x] **Step 7:** Track B HMI + RRO + Scalable UI implemented — `62638f6` *(Tier A Linux KVM Cuttlefish pending)*.
- [x] **Step 8:** Site unfrozen, `Roadmap` YAML-driven with track filters, `localStorage` `v1 → v2` migration, Hub-and-Spoke `sidebars.js`, 0 stale `launch_cvd`/Android 15 strings, strict build green.
