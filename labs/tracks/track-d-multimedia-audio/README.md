# Track D — Automotive Multimedia & Audio *(Planned)*

> **Status:** Planned optional track (no lab source code implemented yet). Complete [`../../core/`](../../core/) first before building C++ middleware here.

## Planned Architecture Scope

Based on current Android Automotive OS documentation (`source.android.com`):

### 1. Automotive Audio (`CarAudioService` → `AudioFlinger` → `AudioControl` HAL)
- **`CarAudioService`:** manages audio routing, volume/mute groups, ducking, multi-zone audio routing (e.g., passenger cast/mirror), audio focus via a static interaction matrix (`Concurrent`, `Exclusive`, `Reject`), and power state via `CarAudioPowerListener` on `CarPowerManagementService`.
- **Configurable Audio Policy (CAP) engine:** maps users to audio zones (e.g., `setProductStrategiesZoneIdForUser`) and falls back to default `AudioService` behavior when dynamic routing is disabled.
- **`AudioFlinger`:** handles mixing and sample-rate conversion in native C++.
- **`AudioControl` HAL:** executes OEM-level device muting/ducking, audio device gain changes, and audio port configuration changes.

### 2. Automotive Camera (EVS → `Camera2` Migration)
- **Extended View System (EVS) & `CarEvsService`:** historically provided early-boot rearview and surround-view camera capture/display outside the full Java stack.
- **Current direction:** AOSP plans to deprecate EVS APIs (the EVS display and automotive display service are already marked deprecated) and recommends migrating automotive camera implementations to **Camera2** APIs. Any future Track D camera lab should document both legacy EVS concepts and the Camera2 migration path.

## Proposed Lab Outline (Future)
1. `01-audio-zones/` — Multi-zone audio policy XML and focus-interaction study.
2. `02-audiocontrol-hal/` — Stubbed AIDL `AudioControl` gain/ducking callback walkthrough.
3. `03-camera2-vs-evs/` — Early-boot exterior camera lifecycle comparing `Camera2` and legacy `EVS`.

## Official Sources
- [AAOS Audio Overview](https://source.android.com/docs/automotive/audio)
- [Car Audio Plugin Service](https://source.android.com/docs/automotive/audio/car-audio-plugin)
- [Audio Control HAL](https://source.android.com/docs/automotive/audio/audio-control-hal)
- [AAOS Camera Overview & Camera2 Migration](https://source.android.com/docs/automotive/camera/acs/overview)

