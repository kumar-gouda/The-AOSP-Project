# Track B — AAOS HMI, CarSystemUI & Scalable UI

Branch here after completing [`../../core/`](../../core/) (C++ Gates 1–2 minimum). Connects directly to the `CabinSense` Track A vehicle property and service on `aosp_cf_x86_64_auto-aosp_current-userdebug`.

## Planned Modules (Step 7)

- `01-hmi-app/` — Minimal AAOS Kotlin/Java client subscribing to `VENDOR_DRIVER_ALERT_LEVEL` via `CarPropertyManager`.
- `02-rro-theme/` — Runtime Resource Overlay (RRO) demonstrating OEM branding without modifying app source.
- `03-scalable-ui/` — Declarative Scalable UI panel/variant configuration notes (mandatory for CTS starting AAOS 16+).
