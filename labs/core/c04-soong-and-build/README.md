# Core c04 — Soong Build Patterns & Sanitizers

Demonstrates four real-world Soong (`Android.bp`) patterns used across AOSP:

1. **`cc_defaults` (`c04_common_defaults`)**: Shares compiler warnings (`-Wall -Wextra -Werror`), sanitizer settings (`address`, `integer_overflow`, `undefined`), and common libs (`libbase`, `liblog`).
2. **`cc_library_shared` (`libtelemetry_math`) with `export_include_dirs`**: Exports `include/` cleanly without forbidden `..` relative paths.
3. **`visibility: ["//visibility:private"]`**: Prevents unintended linkage from outside this Soong package (portable regardless of where you drop this directory in an AOSP tree).
4. **`vendor_available: true` + `vendor: true` consumer (`instrumentation_sample_vendor`)**: Builds matching system and vendor variants alongside `instrumentation_sample`.

## Verification Status
- `telemetry_math.cpp` / `telemetry_math.hpp`: `HOST-TESTED` (`clang++ -std=c++17 -Wall -Wextra -Werror -c`).
- Full `Android.bp` (`libtelemetry_math`, `instrumentation_sample`, `instrumentation_sample_vendor`): `DOCUMENTED` / `STATIC-CHECKED` — requires an AOSP checkout (`m libtelemetry_math instrumentation_sample instrumentation_sample_vendor`) for `DEVICE-TESTED`.
