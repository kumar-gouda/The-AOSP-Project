# The-AOSP-Project Companion Workspace (`labs/`)

Hub-and-Spoke hands-on engineering workspace aligned with **Android 17 / API 37**, **ACK `android17-6.18`**, `-b android-latest-release`, `aosp_current`, and Cuttlefish (`cvd create`).

Every learner completes **`core/`** first (C++ Gates 1–3 built in), then branches into **one** specialization under **`tracks/`**.

---

## Layout

```text
labs/
├── core/                                    # Mandatory for ALL tracks (c00–c07)
│   ├── c00-cpp-onramp/                      # Beginner C++17 on-ramp (RAII, smart ptrs, mutex, Result)
│   ├── c01-env-and-cuttlefish/              # Environment verification gate
│   ├── c02-cpp17-core/                      # C++17 RingBuffer, ListenerRegistry, GTest + sanitizers
│   ├── c03-ipc-and-binder/                  # POSIX shared memory & semaphore IPC
│   ├── c04-soong-and-build/                 # Soong Android.bp + ASan/UBSan flags
│   ├── c05-init-native-daemon/              # Android init .rc + native C++ Binder daemon
│   ├── c06-selinux-essentials/              # SELinux policy & contexts (coredomain vs. vendor HAL)
│   └── c07-native-debugging/                # Seeded UAF, deadlock & callback lifetime debugging
│
├── tracks/                                  # Pick ONE track after finishing core/
│   ├── track-a-framework-middleware/        # CabinSense: AIDL HAL + JNI lib + VHAL + CarService
│   ├── track-b-hmi-systemui/                # AAOS HMI + RRO + Scalable UI
│   ├── track-c-bsp-kernel/                  # ABI probe, GKI/KMI, kmod, driver, image analysis, board bring-up
│   ├── track-d-multimedia-audio/            # Planned: AudioFlinger, CarAudioService, Mock EVS
│   └── track-e-build-hardening/             # Hardening (CFI/Fortify/StackProtector) + Gerrit hooks
│
├── electives/                               # Optional modules
│   ├── rust-in-aosp/                        # Rust native daemon starter
│   └── sdv-core-multi-vm/                   # Headless aosp_cf_x86_64_sdv_core notes
│
└── verify.sh                                # Verification suite (--dry-run | --scope <scope>)
```

## Verification

```bash
# Structural dry-run across all scopes
bash labs/verify.sh --dry-run

# Verify a specific scope (core | track-a | track-b | track-c | track-d | track-e | electives | all)
bash labs/verify.sh --scope core
```

> **Verification scope honesty:** `labs/verify.sh` checks directory integrity, `bash -n`, Python AST + `gki_abi_checker.py --self-test` (real CRC diff unit tests), and `01-abi-probe` (`-Werror`). GitHub Actions CI runs `c00`, `c02`, `c07` (including negative `--trigger` bug proofs via `check_triggered_bugs.sh`), and `track-a/host-core` under separate `asan-ubsan` and `tsan` presets, plus portable host compile/run checks for `c03`, `c04`, `01-abi-probe`, and `track-e`. Soong/Java/NDK/kernel `.ko`/SELinux enforcing/VTS checks require a Linux KVM AOSP host.
