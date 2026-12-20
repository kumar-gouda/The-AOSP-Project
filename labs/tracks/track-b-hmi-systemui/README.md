# Track B — AAOS HMI, CarSystemUI & Scalable UI

Branch here after completing [`../../core/`](../../core/) (C++ Gates 1–2 minimum). Connects directly to the `CabinSense` Track A vehicle property (`VENDOR_DRIVER_ALERT_LEVEL = 0x21400101`) on **`aosp_cf_x86_64_auto-aosp_current-userdebug`** (booted via `cvd create`).

## Modules

| Module | Status | Scope |
| :--- | :--- | :--- |
| `01-hmi-app/` | Implemented (Step 7) | Privileged AAOS app subscribing to `0x21400101` via `CarPropertyManager` |
| `02-rro-theme/` | Implemented (Step 7) | Runtime Resource Overlay (`CabinSenseHmiRRO`) re-skinning colors & title |
| `03-scalable-ui/` | Implemented (Step 7) | Scalable UI panel/variant/event/transition architecture notes (mandatory CTS on AAOS 16+) |

## Runtime Verification Commands (Linux KVM AOSP Host)

```bash
# Inject a CabinSense alert event and observe live HMI update:
adb shell cmd car_service inject-vhal-event 0x21400101 2

# Toggle the OEM RRO overlay without rebuilding the HMI APK:
adb shell cmd overlay enable com.example.cabinsense.hmi.rro.oem
adb shell cmd overlay disable com.example.cabinsense.hmi.rro.oem
```
