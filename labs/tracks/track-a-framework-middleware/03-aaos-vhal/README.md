# Track A / 03 — AAOS AIDL VHAL (`DefaultVehicleHal` + `FakeVehicleHardware`)

Integrates the custom vendor property `VENDOR_DRIVER_ALERT_LEVEL` (`0x21400101` / decimal `557842689`) into the reference AAOS AIDL VHAL.

## Property Bit Composition (Verified against `source.android.com`)
```text
VehiclePropertyGroup::VENDOR (0x20000000)
| VehicleArea::GLOBAL        (0x01000000)
| VehiclePropertyType::INT32 (0x00400000)
| Unique ID                  (0x00000101)
= 0x21400101 (557842689)
```

## Emulator Config Override vs. Production VHAL

Per [`source.android.com/docs/automotive/vhal/reference-implementation`](https://source.android.com/docs/automotive/vhal/reference-implementation):

| Mode | Mechanism | Where Used |
| :--- | :--- | :--- |
| **Default config JSON** | `/vendor/etc/automotive/vhalconfig/*.json` loaded at VHAL startup by `FakeVehicleHardware` (Android 14+) | Cuttlefish / AAOS emulator prototyping |
| **Override config JSON** | `/vendor/etc/automotive/vhaloverride/*.json` when `persist.vendor.vhal_init_value_override` is set at build time or very early before VHAL init | Dynamic test overrides without replacing default configs |
| **Remote/VM proxy** | `GRPCVehicleHardware` (Android 16+) forwarding requests to a remote server/VM | Hardware-in-the-loop (HIL) / multi-VM mock servers |
| **Production ECU** | Custom C++ `IVehicleHardware` implementation talking to CAN / SOME/IP / vehicle buses | Shipped automotive ECUs (config list stays static after init) |

## Integrating With `FakeVehicleHardware` (AOSP Tree)
1. Bundle `vhalconfig/CabinSenseProperties.json` into `/vendor/etc/automotive/vhalconfig/` (or `/vendor/etc/automotive/vhaloverride/` with `persist.vendor.vhal_init_value_override` set before VHAL init). Confirm whether your AOSP branch's `JsonConfigLoader` expects numeric IDs or enum strings.
2. Boot `aosp_cf_x86_64_auto-aosp_current-userdebug` with `cvd create`.

## Dual-Layer Verification Commands (Linux KVM AOSP Host)
```bash
# Layer 1 — Directly at the AIDL VHAL service:
adb root
adb shell dumpsys android.hardware.automotive.vehicle.IVehicle/default --help
adb shell dumpsys android.hardware.automotive.vehicle.IVehicle/default --get 0x21400101
adb shell dumpsys android.hardware.automotive.vehicle.IVehicle/default --set -p 0x21400101 -i 2

# Layer 2 — Through CarService (PropertyHalService -> CarPropertyManager):
# GLOBAL property (2-arg form documented on source.android.com/docs/automotive/driver_distraction/consume):
adb shell cmd car_service inject-vhal-event 0x21400101 3
# Note: Check `adb shell cmd car_service inject-vhal-event --help` on your branch for optional area/zone flags on non-GLOBAL properties.
```
