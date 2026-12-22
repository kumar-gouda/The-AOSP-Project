# Elective — SDV Core Multi-VM Notes (`aosp_cf_x86_64_sdv_core`)

Reference guide for **headless Software-Defined Vehicle (SDV) Core** deployments on **Android 17 QPR2 / AAOS 26Q4** (API 37.2; annual Q2 releases serve as the AAOS production baseline, while Q4 is for evaluating/testing new features).

> **When to use this:** Only for headless multi-VM / domain-controller service-bundle experiments. For `CabinSense` Track A (`CarService`/VHAL) and Track B (HMI/RRO/Scalable UI), keep using `aosp_cf_x86_64_auto-aosp_current-userdebug`.

## Key Cuttlefish Targets (Android 17 QPR2+)

| Target | Purpose |
| :--- | :--- |
| `aosp_cf_x86_64_sdv_core-aosp_current-userdebug` | Primary headless SDV Core image (`sdv_core_cf` was **removed** in Android 17 QPR2) |
| `aosp_cf_arm64_sdv_core-aosp_current-userdebug` | ARM64 SDV Core for Cuttlefish and hardware virtualization |
| `aosp_cf_x86_64_sdv_core_perf` / `_tiny` | Performance-tuned (omits sample bundles) and minimal-footprint x86-64 builds |
| `aosp_cf_x86_64_sdv_media-aosp_current-userdebug` | Headless media VM with virtIO media APIs and High Availability Renderer (HAR) |
| `sdv_ivi_cf-aosp_current-userdebug` / `aosp_cf_x86_64_auto_sdv` | IVI image with Display Safety and `ENABLE_SDV_INTEGRATION` enabled by default |

## VSIDL System Graph (`vsidlc`)

Android 17 QPR2 lets `.vsidl` files declare `apex` and `host` (VM, orchestration, `health`, `qos`) topology alongside service units and protobuf data types:

- Build the compiler with `m vsidlc`, then run `vsidlc -c <catalog_dir> -o <out_dir> -p`.
- **Genrule mode (default on QPR2+):** emits Soong rules and configs under `<output>/generated/{rust,apex,vm,services}` (main genrule `Android.bp` in `generated/rust/Android.bp`), integrates `vsidl_rc_generator` (`someip-config.binpb`, `vsidl-config.binpb`), and auto-generates least-privilege `permissions.textproto`.
- **Handwritten code isolation:** passing `--services` places modifiable Rust sources under `--hwc <path>` (default `<output>/hwc/services/<package_path>/<Bundle>/src/main.rs`) so regenerating with `-p` does not overwrite your edits.
- **Authorization default shift:** runtime authorization on `sdv-cf` (`-z=permissions_only`) switched from `Lenient` to `PermissionsOnly` in QPR2—bundles missing `permissions.textproto` are denied unless `sdv.authz.enable=acls_only` is set during migration.

## Inner-Loop Deployment & Updates

- **Fast dev iteration (QPR2+ `userdebug`/`eng`):** run `adb root && adb remount -R` once to enable writable overlays, rebuild your APEX module, push it to `/product/apex/`, and run `adb reboot` (no version bump required). Preinstalled bundles can also be deployed from Android Studio for Platform (ASfP) after enabling the SDV plugin.
- **Staged OTA verification:** bump `version` in `apex_manifest.json`, push to `/data/mydir/`, and stage/activate/commit via `sdv_update_manager_client` (omitted on `_perf` builds).

## Health Monitor (QPR2 Changes)

- Removed the global `ro.boot.sdv.health_monitor.agent_startup_timeout_sec` property.
- Replaced with optional per-agent `binder_timeout_ms` (default **3,000 ms**) on `BinderServiceAgent` inside `HealthMonitorConfiguration` (`ro.sdv.health_monitor.config_path`).
- Per-bundle `instance { health { ... } qos { ... } }` blocks in VSIDL require declaring a `com.android.sdv.health.ServiceHeartbeat` publisher (compiler check `E41F`).

## Official Sources

- [AAOS 26Q4 Release Notes](https://source.android.com/docs/automotive/start/releases/aaos-26q4)
- [Migrate from AAOS 26Q2 to 26Q4](https://source.android.com/docs/automotive/sdv/getting-started/migrate-26q2-to-26q4)
- [Generate Middleware (`vsidlc`)](https://source.android.com/docs/automotive/sdv/core-areas/vsidl/generate-middleware)
- [SDV Health Monitoring](https://source.android.com/docs/automotive/sdv/core-areas/health-monitor)
- [SDV Update Manager](https://source.android.com/docs/automotive/sdv/core-areas/sdv-update-manager)

