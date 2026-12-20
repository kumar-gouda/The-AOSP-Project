# Core c05 — Android Init & Native C++ Binder Daemon

Combines a persistent `init`-managed native service (`my_daemon`) and a `libbinder_ndk` thread-pool daemon (`native_cpp_daemon`) in one Soong `Android.bp`.

## Key Design Points
- **No `vendor_available: true` on binaries:** System binaries live under `/system/bin/`; vendor binaries set `vendor: true` (never `vendor_available`, which is for libraries).
- **`sigaction` + `sig_atomic_t`:** Uses async-signal-safe shutdown without logging or heap allocation inside the signal handler.
- **Persistent service `.rc`:** `oneshot` is omitted because `my_daemon` runs continuously until `SIGTERM`/`SIGINT`.
- **Binder thread pool:** `ABinderProcess_setThreadPoolMaxThreadCount(4)` allows concurrent Binder calls; any shared mutable state accessed from Binder handlers must be protected by a mutex or atomic.
