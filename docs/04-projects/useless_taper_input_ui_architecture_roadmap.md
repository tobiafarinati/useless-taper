# Useless Taper Input and UI Architecture Roadmap

Purpose: make keyboard, future hardware controllers, Max UI controls, and any non-Max UI use the same professional command architecture without fragile patcher-specific behavior.

This roadmap starts from the current stable baseline: timeline rendering on `jsui`, C++ owning product behavior, Max acting as an adapter, and shortcut behavior routed through explicit commands where possible.

## Current Implementation State

Last updated: 2026-05-21.

- Phase 2 is complete for the current scope: portable product actions have C++ `ControlCommand` coverage and focused smoke tests.
- Phase 3 is complete for the current scope: keyboard/controller input is routed through a host-neutral input command adapter before Max translates commands to the current external messages.
- The Max runtime currently keeps adapter code inlined in `useless_taper_timeline.js` because Max `include(...)` loading broke shortcut handling during testing. The separate adapter files remain as portable source/test targets.
- The timeline remains on `jsui`; no `v8ui` timeline migration is active.
- All input routing now uses one dispatch path in Max: raw input -> input command -> host command handler -> legacy external/UI adapter.
- Verified test pass before this update: JS input adapter tests, C++ smoke tests, `build/max`, and `tools/run_all_tests.sh`.
- Multi-region lift/drop now preserves separate dropped regions and their relative offsets. `merge_drop` remains the operation that intentionally renders/merges material.
- Phase 4 is complete for the current scope: live Max controls with clear state ownership are declared in a UI control registry and synced from snapshots through guarded `set` updates. The inventory is in `docs/04-projects/useless_taper_max_ui_sync_inventory.md`, and the sync contract is covered by `tools/run_useless_taper_timeline_ui_sync_tests.js`.
- Phase 5 is complete for the current scope: slow shuttle moved to `Z + arrow`, avoiding OS-level modifier-arrow collisions. The experimental input-only `v8ui` capture was removed from the main patcher; the global `key`/`keyup` fallback remains the current Max keyboard path because it is reliable for product shortcuts.

## Goals

- Keep product behavior portable outside Max.
- Make keyboard and future hardware input call the same C++ command layer.
- Avoid Max feedback loops: no snapshot -> UI control -> engine -> snapshot recursion.
- Keep timeline rendering stable while improving input handling.
- Eliminate shortcut ambiguity and define consistent encoder behavior.
- Make any `v8ui` migration deliberate, isolated, and reversible.

## Non-Goals

- Do not convert the full timeline to `v8ui` as a quick fix.
- Do not add shortcut-only behavior that cannot be called from C++ or a future host.
- Do not rely on Max patcher wiring as the product command model.
- Do not introduce background `Task` schedulers unless ownership, cancellation, and re-entry rules are explicit.

## Current Baseline

- C++ exposes `ControlCommand` and `ControlCommandType` for portable command dispatch.
- C++ owns keyboard shuttle state and region-under-playhead selection.
- Max external exposes command messages such as `keyboard_shuttle`, `keyboard_shuttle_end`, and `toggle_region_under_playhead`.
- Timeline is back on `jsui` after `v8ui` caused stack overflow in the main UI.
- UI control synchronization is direct and deduplicated with `set`, not scheduled through an additional sync task.

## Phase 1: Stabilization Baseline

Status: complete for the input-command work. Keep using this as the manual checklist after each substantial change.

Tasks:

- Commit current known-working state.
- Reopen Max from a clean launch.
- Validate play/stop, record/stop via Space, Enter record, arrows, Shift arrows, speed, track pan/level, Tab region toggle, import, and resample basics.
- Capture any remaining regressions as separate bugs before deeper migration.

Acceptance:

- No `Maximum call stack size exceeded`.
- No crash on first interaction.
- Core tests pass.
- Max patch opens and basic operations work.
- Current input-command branch passed automated tests; Max manual retest after the last one-dispatch cleanup is still recommended before deeper UI sync work.

Rollback:

- Revert only the post-baseline commit if a later architecture step breaks Max.

## Phase 2: Command API Audit

Goal: every product action triggered by UI, keyboard, or hardware has a C++ command path.

Status: complete for the current architecture phase. Discrete product commands are represented in the C++ `ControlCommand` API and covered by smoke tests. Host/runtime lifecycle actions and rich gestures remain intentionally direct APIs until their ownership model is designed in a later phase.

Tasks:

- Review all current Max messages and keyboard shortcuts.
- Map each action to one of:
  - existing C++ API;
  - `ControlCommand`;
  - host-only UI action, such as opening an import dialog.
- Add missing `ControlCommandType` entries for portable product actions only.
- Keep file-dialog requests separate from engine state changes.
- Add focused C++ tests for every command that mutates engine state.

Likely command groups:

- Transport: play, stop, play/stop, record start/stop, reverse, speed set, speed adjust.
- Navigation: shuttle begin/end, grid jump, playhead seek, region under playhead.
- Editing: split, grid cut, lift, drop, merge drop, join, normalize, reverse region, bounce, resample begin/commit/cancel.
- Mixer: select track, mute, solo, pan adjust, level adjust.
- UI-only requests: import dialog, save dialog, load dialog.

Acceptance:

- Keyboard mapping does not call raw edit behavior unavailable outside Max.
- Future hardware can issue the same command types without knowing Max object names.
- C++ smoke tests cover command semantics.

Current audit snapshot:

- Covered by `ControlCommand`: play, stop, play/stop, record toggle, reverse toggle, speed set/adjust/semitone adjust, playhead seek, loop set/toggle, grid jump, keyboard shuttle begin/end, select track, mute, solo, pan adjust, level adjust, dual-machine transport/machine/phase controls, select/toggle take, split, grid cut, lift, drop, merge drop, join, gain, normalize, reverse region, toggle region under playhead, undo, and redo.
- Still intentionally direct C++/host APIs: record wrapper lifecycle in Max, resample/bounce transfer setup/commit/cancel, loop edit begin/update/end, machine loop edit begin/update/end, slide gesture, take click/release, file dialogs, save/load, and waveform request scheduling.
- Host/UI-only actions: import/save/load dialogs and waveform request scheduling. These should stay outside engine commands, while imported/decoded audio still enters through C++ import APIs.
- Current JS shortcut layer creates command intent first, then emits stable Max messages such as `split`, `lift`, `track_pan`, `speed`, and `toggle_region_under_playhead`. This keeps the Max patch stable while preserving a future path where a standalone host or controller can call `EngineController` directly.

## Phase 3: Input Adapter Layer

Goal: one adapter turns raw keyboard/controller events into portable commands.

Status: complete for the current architecture phase. The input adapter owns `inputEvent` -> `inputCommand` routing and can run with an explicit host callback interface, so Max, a standalone app, or a hardware/MIDI adapter can provide the same command semantics without copying Max key logic. In Max, every input command now dispatches through one host function, `handleMaxInputCommand(command)`, which translates to legacy messages or local UI helper updates. Headless tests cover current Max keyboard mapping plus standalone host command, encoder, track-chord, and continuous hold/release paths. For Max runtime stability the adapter code is currently inlined in `useless_taper_timeline.js`; the separate adapter files remain as portable source/test targets until a Max-safe module loading strategy is verified manually.

Tasks:

- Define host-neutral input events:
  - `press`;
  - `release`;
  - `repeat`;
  - modifier state;
  - directional encoder movement;
  - track chord state.
- Implement a small input mapper with no rendering responsibility.
- Keep the mapper host-portable where possible; Max JS should only translate Max key data into input events.
- Separate discrete commands from continuous gestures.

Encoder rules:

- Normal arrow hold on an encoder: continuous movement until release.
- `Shift + arrow` on an encoder: one discrete step.
- Speed `Shift + Up/Down`: one semitone step.
- Track level/pan `Shift + arrow`: fine step.
- Track level/pan normal hold: continuous movement.

Acceptance:

- Same input state machine can be used by keyboard and future hardware.
- Switching directions does not stick.
- Releasing a key ends continuous movement reliably.

## Phase 4: Max UI Sync Architecture

Goal: UI reflects engine state without creating feedback loops.

Status: complete for the current scope. The control inventory is in `docs/04-projects/useless_taper_max_ui_sync_inventory.md`. Stateful controls with clear ownership now sync from snapshots through `syncUiControl(...)`, `uiControlRegistry`, and guarded `set` updates. Paired play/stop machine buttons remain momentary commands. Disconnected legacy Phase print controls were removed from the main patcher. Headless tests now verify snapshot-to-control sync does not emit engine commands.

Rules:

- UI gesture -> command -> engine state -> snapshot -> UI render.
- Snapshot updates controls with `set` or equivalent non-command messages only.
- UI controls must not emit engine commands when the value came from snapshot sync.
- Any scheduler must have single ownership and explicit cancellation.

Tasks:

- Inventory all live.dial/live.text/toggle controls.
- For each control, document:
  - command emitted by user gesture;
  - snapshot field that updates display;
  - guard that prevents feedback.
- Add a small reusable sync helper if the current dedupe pattern grows.
- Avoid per-control ad hoc patching.

Acceptance:

- Changing speed from keyboard rotates the dial.
- Changing reverse from keyboard updates reverse UI.
- Track mute/solo/pan/level shortcuts update Max UI.
- No recursive snapshot/control loop.

## Phase 5: Keyboard Focus and macOS Beep

Goal: eliminate modifier-arrow beep without destabilizing timeline rendering.

Status: complete for the current scope. Slow shuttle moved to `Z + arrow`, which avoids OS-level modifier-arrow collisions and works when `Z` is pressed before or during an arrow hold. Removing the main patcher `key`/`keyup` fallback broke shortcuts, so it remains in place as the product keyboard path in Max. The experimental `v8ui` capture object was removed from the main patcher. The full timeline remains on `jsui`.

Investigation order:

1. Keep timeline as `jsui`; improve focus and event capture only if safe.
2. Prefer a non-OS modifier product shortcut before adding capture complexity.
3. Use the global `key` object as the current Max product keyboard path.
4. Convert full timeline to `v8ui` only if future product requirements cannot be satisfied with the current `jsui` timeline plus host-neutral input adapter.

Acceptance:

- `Z + arrow` performs slow shuttle without OS modifier beep risk.
- Arrow shortcuts still work.
- Timeline rendering and mouse interaction remain stable.
- The solution is isolated enough to revert without touching rendering.

## Phase 6: Standalone Readiness And Product Surface Cleanup

Goal: keep Max useful as the current host while reducing product semantics that only exist in the Max patcher.

Status: started. Dual Machine and Phase are treated as product controls, not diagnostics, because they are required to operate the instrument in Dual Mode. Cleanup work should keep them visible while making ownership, labeling, and snapshot sync clearer.

Tasks:

- Make input command payloads explicit enough for a standalone host to emit without Max keycode assumptions.
- Define a snapshot UI contract document that names product state fields, ownership, and command-free UI sync rules.
- Separate file/project UX into host requests and engine mutations:
  - host opens save/load/import dialogs;
  - C++ validates and applies loaded/imported content;
  - UI reports clear success/failure state.
- Design an audio I/O host boundary outside Max:
  - device lifecycle;
  - sample-rate/buffer-size changes;
  - input monitoring;
  - latency/error reporting.
- Keep the Max Presentation surface focused on tester workflows.
- Keep Dual Machine and Phase visible because they are part of the current product workflow.
- Hide or remove only controls that are truly diagnostic, disconnected, or unsupported.

Acceptance:

- Tester-facing Max UI exposes supported product workflows by default, including Dual Machine and Phase.
- Any hidden diagnostic controls remain available in patching mode and do not break snapshot sync tests.
- A future standalone host can implement input, snapshot display, file UX, and audio I/O without copying Max patcher semantics.

## Phase 7: Optional Timeline `v8ui` Migration

Only do this if there is a clear reason beyond shortcut handling.

Prerequisites:

- Input adapter exists.
- UI sync has anti-feedback guards.
- Current `jsui` behavior is covered by a manual checklist.
- A dedicated branch/commit exists for the migration.

Migration checklist:

- Painting: grid, takes, waveforms, recording preview, resample preview, loops, playheads.
- Mouse: click, drag, scrub, loop edit, region drag, resample source scrub.
- Keyboard: native keydown/up, fallback key route, modifiers, track chords, continuous movement.
- Performance: no runaway redraws, no retained tasks after release.
- Stability: no stack overflow on load, snapshot, first click, or control sync.

Acceptance:

- Equal or better behavior than `jsui`.
- No stack overflow.
- No feedback loop through live controls.
- Clear rollback commit.

## Phase 8: Regression Harness

Tasks:

- Keep C++ command tests in `tools/cpp_tests/core_smoke_test.cpp`.
- Keep JS headless tests for input mapping in `tools/run_useless_taper_input_adapter_tests.js`.
- Keep JS headless tests for Max timeline UI sync in `tools/run_useless_taper_timeline_ui_sync_tests.js`.
- Maintain a short manual Max validation checklist.
- Add a minimal dedicated Max input test patch if necessary.

Manual Max checklist:

- Open patch from a clean Max launch.
- Press Space stopped: play.
- Press Space recording: stop/commit.
- Press Enter: record.
- Hold Left/Right while stopped: shuttle.
- Hold Left/Right while playing: playback continues while playhead moves.
- Shift Left/Right: grid movement.
- Hold Up/Down: continuous speed encoder movement.
- Shift Up/Down: semitone speed step.
- `1..4 + M/S`: mute/solo.
- `1..4 + arrows`: pan/level behavior.
- Tab: toggle region under playhead on active track.
- Resample: source/target preview and waveform behave.

## Suggested Commit Order

1. Baseline stable state.
2. Roadmap document.
3. Command API audit additions.
4. Input adapter layer.
5. One-dispatch Max adapter cleanup.
6. Lift/drop separated-region bug fix.
7. UI sync guard cleanup.
8. Keyboard focus/beep layer.
9. Standalone readiness/product surface cleanup.
10. Optional `v8ui` migration, if still needed.
