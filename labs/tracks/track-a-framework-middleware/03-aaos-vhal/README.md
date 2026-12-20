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

## Integrating With `FakeVehicleHardware` (AOSP Tree)
1. Bundle `vhalconfig/CabinSenseProperties.json` into `/vendor/etc/automotive/vhalconfig/` (note: confirm whether your AOSP branch's `JsonConfigLoader` expects numeric IDs or enum strings in `DefaultProperties.json`).
2. Boot `aosp_cf_x86_64_auto-aosp_current-userdebug` with `cvd create`.
3. Note: To test overrides dynamically without reflashing `/vendor`, `FakeVehicleHardware` checks `persist.vendor.vhal_init_value_override` / config dir overrides.

## Dual-Layer Verification Commands (Linux KVM AOSP Host)
```bash
# Layer 1 — Directly at the AIDL VHAL service:
adb root
adb shell dumpsys android.hardware.automotive.vehicle.IVehicle/default --help
adb shell dumpsys android.hardware.automotive.vehicle.IVehicle/default --get 0x21400101
adb shell dumpsys android.hardware.automotive.vehicle.IVehicle/default --set -p 0x21400101 -i 2

# Layer 2 — Through CarService (PropertyHalService -> CarPropertyManager):
adb shell cmd car_service inject-vhal-event 0x21400101 3
```
