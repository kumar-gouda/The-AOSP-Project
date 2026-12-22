# Core Labs (`labs/core/`)

Mandatory Hub curriculum shared by **every** AOSP/AAOS career track. Start with `c00` if you are new to Modern C++ memory and ownership, then complete `c01` through `c07` (C++ Gates 1–3 included) before branching into a specialization under [`../tracks/`](../tracks/).

| Lab | Focus Area | C++ Gate |
| :--- | :--- | :--- |
| `c00-cpp-onramp/` | Beginner C++17 on-ramp: stack/heap/RAII, pointers & refs, smart pointers, mutex & CV, `-fno-exceptions` `Result` (ASan/UBSan/TSan) | On-ramp |
| `c01-env-and-cuttlefish/` | Environment verification gate (tools, RAM/disk, KVM/Cuttlefish notes) | — |
| `c02-cpp17-core/` | Modern C++17 RAII, move semantics, thread-safe `RingBuffer`, `ListenerRegistry`, GoogleTest + ASan/UBSan/TSan | Gates 1–2 |
| `c03-ipc-and-binder/` | POSIX shared memory (`shm_open`, `mmap`) & semaphore IPC fundamentals | — |
| `c04-soong-and-build/` | Soong (`Android.bp`) build definitions and ASan/UBSan/integer-overflow flags | Gate 3 |
| `c05-init-native-daemon/` | Android `init` (`.rc`), signal-safe daemon shutdown, and `libbinder_ndk` thread pool | Gate 3 |
| `c06-selinux-essentials/` | SELinux domains, `file_contexts`, and Treble-compliant separation (`coredomain` vs. vendor HAL) | — |
| `c07-native-debugging/` | Deterministic Use-After-Free, deadlock, and dangling-callback triage with ASan/TSan & tombstones | Gate 2 |

## Lab Convention

Each lab uses a **working, CI-verified reference implementation** rather than half-filled `// TODO:` stubs. "Break It / Extend It" drills are documented in each module so reviewers see clean, passing code while learners still practice hands-on debugging.
