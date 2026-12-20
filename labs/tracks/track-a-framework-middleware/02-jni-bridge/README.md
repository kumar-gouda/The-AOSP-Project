# Track A / 02 — JNI Bridge (`libcabinsense_jni`)

Wraps the native C++17 `CabinSenseEngine` (`host-core/` + `c02-cpp17-core/`) for Java callers.

## When NOT to Use JNI (Interview Rule)
In modern AOSP/AAOS, **Java `system_server` / `CarService` calls `@VintfStability` AIDL HALs directly through generated Java AIDL stubs**—never through a hand-rolled JNI shim. Use JNI only for wrapping native C/C++ libraries (like `libcabinsense_core`, codecs, or DSP pipelines).

## What This Lab Demonstrates
- Caching `JavaVM*` in `JNI_OnLoad` (never caching `JNIEnv*` across threads)
- `NewGlobalRef` / `DeleteGlobalRef` lifetime management
- `GetEnv` → `AttachCurrentThread` → `CallVoidMethod` → `ExceptionCheck` → `DetachCurrentThread` on a native worker thread
- `RegisterNatives` mapping to `com.android.server.cabinsense.CabinSenseNativeBridge`
