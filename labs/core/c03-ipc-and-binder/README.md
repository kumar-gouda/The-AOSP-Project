# Core c03 — POSIX IPC & Binder `AParcel` Intro

Contrasts raw POSIX shared memory IPC with Android's Binder marshaling layer:

| File | IPC Layer | Key Primitives |
| :--- | :--- | :--- |
| `shm_producer.c` / `shm_consumer.c` | POSIX shared memory | `shm_open`, `ftruncate`, `mmap`, named semaphore (`sem_open`) |
| `binder_parcel_demo.cpp` | Android Binder (`libbinder_ndk`) | `AParcel_create` (API 31+), `AParcel_writeInt32`, `::ndk::AParcel_writeString`, `AParcel_setDataPosition`, FIFO read-back, `AParcel_delete` |

## Why Both Matter
- **POSIX shared memory** moves raw bytes fast, but provides zero interface contracts, caller UID/PID identity, or death notifications.
- **Binder + `AParcel`** adds single-copy kernel transport, typed marshaling, SELinux service labels (`service_contexts`), caller identity (`getCallingUid`/`clearCallingIdentity`), and `AIBinder_linkToDeath`.
- Full cross-process AIDL service + client IPC lives in [`../../tracks/track-a-framework-middleware/01-aidl-hal/`](../../tracks/track-a-framework-middleware/01-aidl-hal/).
