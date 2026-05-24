# Useless Taper Max UI Sync Inventory

Date: 2026-05-21.

Scope: Phase 4 inventory for `max/patchers/useless_taper_ui_v0.maxpat` and the live runtime adapter in `max/patchers/useless_taper_timeline.js`.

Presentation note: Dual Machine and Phase controls are part of the current product surface because they are required to operate Dual Mode and live Phase workflows. They should remain visible while their state ownership and snapshot sync stay explicit.

## Current Sync Rule

- User gesture emits a Max message into `useless.taper~`.
- `useless.taper~` mutates C++ state and emits a snapshot.
- `useless_taper_timeline.js` receives snapshot messages and updates patcher controls through `syncUiControl(name, value)`.
- `syncUiControl` only updates controls declared in `uiControlRegistry`.
- `setPatcherControl` remains the low-level guard: it deduplicates through `uiControlValues` and sends `control.message("set", numeric)`.
- Do not replace this with a `Task` scheduler unless ownership, cancellation, and re-entry rules are designed first.

## Controls With Active Snapshot Sync

| Control | Class | User gesture command | Snapshot field | Sync guard |
| --- | --- | --- | --- | --- |
| `speed_offset` | `live.dial` | `speed <mapped speed>` | `transport(... speed ...)` | `syncTransportControls()` -> `syncUiControl("speed_offset", speedOffsetFromSpeed(...))` |
| `reverse-live` | `live.text` | `reverse $1` | `transport(... direction ...)` | `syncTransportControls()` -> `syncUiControl("reverse-live", ...)` |
| `reverse-toggle` | `toggle` | `reverse $1` | `transport(... direction ...)` | `syncTransportControls()` -> `syncUiControl("reverse-toggle", ...)` |
| `t1_level`..`t4_level` | `live.dial` | `track_level <track> $1` | `mixer(track, level, ...)` | `syncMixerControls(track)` -> `syncUiControl("tN_level", ...)` |
| `t1_pan`..`t4_pan` | `live.dial` | `track_pan <track> $1` | `mixer(track, pan, ...)` | `syncMixerControls(track)` -> `syncUiControl("tN_pan", ...)` |
| `track1-mute-toggle`..`track4-mute-toggle` | `toggle` | `track_mute <track> $1` | `mixer(track, mute, ...)` | `syncMixerControls(track)` -> `syncUiControl("trackN-mute-toggle", ...)` |
| `track1-mute-toggle-live`..`track4-mute-toggle-live` | `live.text` | `track_mute <track> $1` | `mixer(track, mute, ...)` | `syncMixerControls(track)` -> `syncUiControl("trackN-mute-toggle-live", ...)` |
| `track1-solo-toggle-live`..`track4-solo-toggle-live` | `live.text` | `track_solo <track> $1` | `mixer(track, solo, ...)` | `syncMixerControls(track)` -> `syncUiControl("trackN-solo-toggle-live", ...)` |
| `grid_division_dial` | `live.dial` | mapped `grid_division <denominator>` | `grid_division(denominator)` | `grid_division(...)` -> `syncUiControl("grid_division_dial", gridDivisionDialIndex(...))` |
| `dual-enable-live` | `live.text` | `dual $1` | `dual(enabled, activeMachineId)` | `dual(...)` -> `syncUiControl("dual-enable-live", ...)` |
| `dual-a-rev-live`, `dual-b-rev-live` | `live.text` | `machine_reverse <A/B> $1` | `machine(id, direction, ...)` | `syncMachineControls(key)` -> `syncUiControl("dual-*-rev-live", ...)` |
| `dual-a-speed-dial`, `dual-b-speed-dial` | `live.dial` | `machine_speed <A/B> <mapped speed>` | `machine(id, speed, ...)` | `syncMachineControls(key)` -> `syncUiControl("dual-*-speed-dial", ...)` |
| `dual-drift-a-ms-dial`, `dual-drift-b-ms-dial` | `live.dial` | `machine_drift_ms <target> <source> $1` | `dual_drift(enabled, source, target, offsetSamples, offsetMs)` | `syncDualDriftControls()` -> `syncUiControl("dual-drift-*-ms-dial", ...)` |
| `phase-enable-live` | `live.text` | `phase_enable $1` | `live_phase(enabled, ...)` | `syncLivePhaseControls()` -> `syncUiControl("phase-enable-live", ...)` |
| `phase-print-value-a-live`, `phase-print-value-b-live`, `phase-print-cycle-live` | `live.dial` | `phase_value_a`, `phase_value_b`, `phase_rate` | `live_phase(... valueA, valueB, rate)` | `syncLivePhaseControls()` -> `syncUiControl(...)` |

## Product Controls With Active Snapshot Sync

These controls have state ownership, sync tests, and are part of the default Presentation surface.

`dual-enable-live`, `dual-a-rev-live`, `dual-b-rev-live`, `dual-a-speed-dial`, `dual-b-speed-dial`, `dual-drift-a-ms-dial`, `dual-drift-b-ms-dial`, `phase-enable-live`, `phase-print-value-a-live`, `phase-print-value-b-live`, `phase-print-cycle-live`.

## User Command Controls Without Snapshot UI Sync Yet

These controls currently emit commands but are not updated from snapshot state in `useless_taper_timeline.js`.

| Control | Class | User gesture command | Candidate snapshot owner |
| --- | --- | --- | --- |
| `dual-a-play-live`, `dual-a-stop-live`, `dual-b-play-live`, `dual-b-stop-live` | `live.text` | `machine_play <A/B> <0/1>` | Deliberately momentary paired commands. Do not sync as state unless the UI is redesigned as one stateful play toggle per machine. |
No disconnected legacy controls remain in the main patcher inventory. The old Phase print A/B legacy objects were removed because they had no command patchlines.

## Momentary Command Controls

These are command buttons. They do not need persistent snapshot sync unless the UI uses their active state as product state.

`play-live`, `rec-start-live`, `stop-live`, `split-live`, `split-grid-beat-live`, `lift-live`, `drop-live`, `merge-drop-live`, `join-live`, `reverse-region-live`, `undo-live`, `redo-live`, `bounce-live`, `resample-live`, `normalize-region-live`, `prev-bar-live`, `next-bar-live`, `save-live`, `load-live`, `import-live`, `dual-resync-b-to-a-live`, `dual-resync-a-to-b-live`.

## Next Phase 4 Patch

1. Manual Max validation: speed keyboard/encoder changes move `speed_offset`; reverse keyboard changes both reverse controls; track mute/solo/pan/level shortcuts update their Max controls.
2. Manual Max validation: dual enable, machine speed/reverse, drift dials, grid division, and Phase controls stay in sync after command changes and project reload.
3. Keep all snapshot-driven updates routed through `syncUiControl(..., value)` and the `uiControlRegistry`; do not emit engine commands from snapshot sync.
