# Core c03 — Host POSIX IPC & Android Binder `AParcel` Intro

Contrasts host-Linux POSIX shared memory with Android's Binder marshaling layer:

| File | Runs On | Build File | Key Primitives |
| :--- | :--- | :--- | :--- |
| `shm_producer.c` / `shm_consumer.c` | **Host Linux only** | `Makefile` (`-lrt -pthread`) | `shm_open`, `ftruncate`, `mmap`, `sem_open` |
| `binder_parcel_demo.cpp` | **Android (`libbinder_ndk`)** | `Android.bp` | `AParcel_create` (API 31+), `AParcel_writeInt32`, `::ndk::AParcel_writeString`, `AParcel_setDataPosition`, `AParcel_delete` |

## Why `shm_producer` / `shm_consumer` Are NOT in `Android.bp`
Android's **Bionic libc does not implement `shm_open()` or `shm_unlink()`**. Compiling them with Soong/NDK fails at link time. On Android, use:
- **`ASharedMemory`** (`<android/sharedmem.h>`) passed across Binder, or
- **`memfd_create()`** (Bionic API 30+).

Full cross-process AIDL service + client IPC lives in [`../../tracks/track-a-framework-middleware/01-aidl-hal/`](../../tracks/track-a-framework-middleware/01-aidl-hal/).
