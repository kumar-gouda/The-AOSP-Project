# Elective — SDV Core Multi-VM Notes (`aosp_cf_x86_64_sdv_core`)

Optional reference note for **headless Software-Defined Vehicle (SDV) Core** deployments introduced in modern AAOS.

- **Target:** `aosp_cf_x86_64_sdv_core-aosp_current-userdebug`
- **How it differs from `aosp_cf_x86_64_auto`:** SDV Core is a lightweight, **headless** Android instance engineered for multi-VM / domain-controller architectures and omits the heavy IVI graphical/JVM stack in favor of native and Rust services.
- **When to use it:** Only for headless multi-VM / inter-domain vehicle service experiments—use `aosp_cf_x86_64_auto-aosp_current-userdebug` for `CabinSense` Track A (`CarService`/VHAL) and Track B (HMI/RRO/Scalable UI).
