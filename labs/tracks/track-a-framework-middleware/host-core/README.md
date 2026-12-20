# Track A Host-First Milestone (`host-core/`)

Validates `CabinSense` C++17 architecture and VHAL property logic with GoogleTest under **ASan/UBSan** and **TSan** *before* paying full AOSP/Cuttlefish build times.

## What Is Verified Here
- **`vhal_property_ids.hpp`:** Official AAOS bit layout (`VENDOR=0x20000000 | GLOBAL=0x01000000 | INT32=0x00400000 | 0x0101` = `0x21400101`) with `static_assert` proofs.
- **`cabinsense_engine.hpp`:** Reuses `labs/core/c02-cpp17-core/` (`RingBuffer` + `ListenerRegistry`) with a thread-safe `MockVehiclePropertyStore` mirroring `FakeVehicleHardware` (no nested locks, no exceptions).
- **`tests/test_cabinsense_engine.cpp`:** Alert thresholds, ring eviction, unknown-property rejection, expired `weak_ptr` pruning, and concurrent stress test.

## Build & Verify (Linux / WSL2 / CI)

```bash
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan && ctest --preset asan-ubsan
cmake --preset tsan && cmake --build --preset tsan && ctest --preset tsan
```
