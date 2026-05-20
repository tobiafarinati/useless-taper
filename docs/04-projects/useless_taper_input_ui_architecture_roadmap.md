# Useless Taper Input and UI Architecture Roadmap

Purpose: make keyboard, future hardware controllers, Max UI controls, and any non-Max UI use the same professional command architecture without fragile patcher-specific behavior.

This roadmap starts from the current stable baseline: timeline rendering on `jsui`, C++ owning product behavior, Max acting as an adapter, and shortcut behavior routed through explicit commands where possible.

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

Status: do immediately before architectural work.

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

Rollback:

- Revert only the post-baseline commit if a later architecture step breaks Max.

## Phase 2: Command API Audit

Goal: every product action triggered by UI, keyboard, or hardware has a C++ command path.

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

Initial audit snapshot:

- Already covered by `ControlCommand`: play, stop, play/stop, reverse toggle, speed set/adjust/semitone adjust, select track, mute, solo, pan adjust, level adjust, split, grid cut, lift, drop, merge drop, join, normalize, reverse region, toggle region under playhead.
- Already covered by direct C++ APIs but not yet represented as `ControlCommand`: record start/stop/toggle, loop toggle/edit, machine play/seek/speed/direction, phase controls, resample controls, bounce/resample transfer state, undo/redo, slide gesture, take click/release.
- Host/UI-only actions: import/save/load dialogs and waveform request scheduling. These should stay outside engine commands, while imported/decoded audio still enters through C++ import APIs.
- Current JS shortcut layer still emits Max messages such as `split`, `lift`, `track_pan`, `speed`, and `toggle_region_under_playhead` directly. The next architecture step should route shortcut intent through a single input-command adapter, then let Max translate commands to external messages until the host can call `EngineController` directly.

## Phase 3: Input Adapter Layer

Goal: one adapter turns raw keyboard/controller events into portable commands.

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

Goal: eliminate `Option + arrow` beep without destabilizing timeline rendering.

Investigation order:

1. Keep timeline as `jsui`; improve focus and event capture only if safe.
2. Add an input-only `v8` or `v8ui` object dedicated to keyboard capture.
3. Use the global `key` object only as fallback.
4. Convert full timeline to `v8ui` only if the input-only approach cannot satisfy product requirements.

Acceptance:

- `Option + arrow` does not beep when the app has intended focus.
- Arrow shortcuts still work.
- Timeline rendering and mouse interaction remain stable.
- The solution is isolated enough to revert without touching rendering.

## Phase 6: Optional Timeline `v8ui` Migration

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

## Phase 7: Regression Harness

Tasks:

- Keep C++ command tests in `tools/cpp_tests/core_smoke_test.cpp`.
- Add JS headless tests for input mapping where practical.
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
5. Encoder behavior cleanup.
6. UI sync guard cleanup.
7. Keyboard focus/beep layer.
8. Optional `v8ui` migration, if still needed.
