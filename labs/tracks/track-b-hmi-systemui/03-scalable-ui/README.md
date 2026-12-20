# Track B / 03 — AAOS Scalable UI Architecture Notes

**Scalable UI** is Android Automotive OS's declarative XML windowing framework for multi-panel IVI layouts (`source.android.com`).

## Why It Matters
- Strongly recommended for all new AAOS programs and **mandatory to pass CTS starting with AAOS 16+**.
- Replaces hardcoded CarSystemUI layout logic with declarative **panels**, **variants**, **events**, and **transitions**.
- Handles task focus and automatic panel restarts when a hosted app crashes.

## Core Building Blocks
| Concept | Role | `CabinSense` Mapping |
| :--- | :--- | :--- |
| **Panel** | Container hosting an app or system surface (maps, media, alert banner) | Dedicated `cabinsense_alert_panel` surface |
| **Variant** | Named geometry/visibility state (`hidden`, `compact`, `expanded`) | `alert_hidden` (level 0), `alert_banner` (levels 1–2), `alert_modal` (level 3) |
| **Event** | System or custom trigger (`home`, focus loss, task open, vendor signal) | Custom event fired when `VENDOR_DRIVER_ALERT_LEVEL` (`0x21400101`) transitions |
| **Transition** | Declarative rule mapping `(event, current variant) -> next variant` | Level 3 switches `cabinsense_alert_panel` to `alert_modal` without modifying `CarSystemUI` Java code |

## Cuttlefish Verification Target
Run Scalable UI experiments on **`aosp_cf_x86_64_auto-aosp_current-userdebug`** booted via `cvd create` (not headless `aosp_cf_x86_64_sdv_core`).
