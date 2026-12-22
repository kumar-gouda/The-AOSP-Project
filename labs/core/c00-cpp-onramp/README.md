# Core c00 — C++17 Warm-Up On-Ramp

Before opening [`../c02-cpp17-core/`](../c02-cpp17-core/) (`ring_buffer.hpp` and `listener_registry.hpp`), complete these **5 tiny, self-contained C++17 exercises**. They compile in under 2 seconds with zero external downloads (`-Wall -Wextra -Werror -Wpedantic`).

## Java / Kotlin → Modern C++17 Mental Model

| Exercise | Java / Kotlin Habit | Modern C++17 / AOSP Pattern |
| :--- | :--- | :--- |
| `01_stack_heap_raii.cpp` | `try (var r = ...)` + GC | Stack objects + deterministic destructors (**RAII**) |
| `02_pointers_refs_const.cpp` | Object references & nullable refs | `const T&` for read-only input, `T* out` for optional output (`nullptr` checked) |
| `03_smart_pointers.cpp` | GC keeps everything alive | `unique_ptr` (move), `shared_ptr` (refcount), `weak_ptr` (breaks cycles) |
| `04_mutex_and_cv.cpp` | `synchronized` / `wait()` / `notify()` | `std::mutex` + `std::lock_guard` / `std::unique_lock` + `std::condition_variable` predicate |
| `05_no_exceptions_result.cpp` | `throw IllegalArgumentException` | `std::optional<T>` + status enum (`-fno-exceptions` safe, like AOSP HALs) |

## Build & Run

```bash
cd labs/core/c00-cpp-onramp
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan && ctest --preset asan-ubsan
cmake --preset tsan       && cmake --build --preset tsan       && ctest --preset tsan
```
