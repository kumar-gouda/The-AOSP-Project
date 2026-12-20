# Core c07 — Deterministic Native Debugging Sandbox

Three classic AOSP native crashes paired with clean fixed reference implementations.

| Buggy Target | Repro Command | Failure Mode | Fixed Reference |
| :--- | :--- | :--- | :--- |
| `uaf_target` | `./build/asan-ubsan/uaf_target --trigger` | Deterministic `heap-use-after-free` | `uaf_fixed` (`std::shared_ptr` + `std::weak_ptr`) |
| `deadlock_target` | `timeout 2s ./build/tsan/deadlock_target --trigger` | Deterministic AB/BA lock-order inversion | `deadlock_fixed` (`std::scoped_lock`) |
| `dangling_callback_target` | `./build/asan-ubsan/dangling_callback_target --trigger` | Raw `this` callback outliving object | `dangling_callback_fixed` (`enable_shared_from_this` + `weak_ptr`) |

## Build & Verify (Linux / WSL2 / CI)

```bash
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan && ctest --preset asan-ubsan
cmake --preset tsan && cmake --build --preset tsan && ctest --preset tsan
```
