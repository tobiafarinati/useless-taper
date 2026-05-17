# Resample And Dual Machine Implementation Guide

Purpose: step-by-step path from the current provisional Phase Print / Dual Tape state to a product-ready Dual Machine workflow with one strong Resample capture model.

This guide is authoritative for the next implementation phase:

```text
Bounce = offline deterministic render
Resample = realtime capture
Phase = live playhead/read-head modulation
Print = not a separate product verb for now
```

## Current Implementation Status

Completed:

- Step 1 vocabulary freeze is reflected in the roadmap/product direction.
- Step 2 Resample runtime state exists in JS and C++ snapshots.
- Step 3 JS oracle behavior is implemented and covered by unit tests, fuzz compatibility, and golden fixtures.
- Step 4 live Phase state/behavior is implemented in JS and covered by tests.
- Step 5 Resample runtime is ported to C++ core and `EngineController`, with C++ smoke tests and golden parity coverage.
- Step 6 live Phase is ported to C++ core and `EngineController`, with C++ smoke tests and project save/load coverage.

Current caveats:

- Live Phase `read_speed` and `reverse_gate` are behaviorally implemented. `read_offset` is represented in JS/C++ state and APIs but still needs a dedicated live application path.
- Existing `phase_print` code remains legacy/provisional compatibility material.
- Max product message/UI wiring has not yet been updated to the new C++ Resample/live Phase APIs.
- The installed Max external has not yet been rebuilt/copied after the latest C++ changes; run `tools/build_max_external.sh` before manual Max validation.

Next active step:

- Step 7: Max Message And UI Wiring.

## Final Product Model

Useless Taper should expose one realtime capture operation:

```text
source read-head -> target write-head -> committed take
```

Normal mode:

- User selects one target track.
- User starts Resample.
- User selects source tracks, excluding the target.
- Target write-head advances at normal recording speed.
- Source tracks share one performable read-head.
- Source read-head can be grabbed, scrubbed, slowed/sped up, reversed, and phase-modulated.
- Stop commits the captured audio as a normal undoable take on the target track.

Dual Machine mode:

- T1+T2 are Machine A.
- T3+T4 are Machine B.
- Selecting the target track also selects the target machine.
- Source tracks must come from one machine only.
- A single Resample pass must not mix source tracks from A and B.
- Cross-machine capture is still Resample: A to B or B to A is a routing case, not a separate Print operation.

Phase:

- Phase is live motion applied to an assigned playhead/read-head.
- Phase does not write audio.
- Resample captures Phase when committed material is desired.

## Step 1: Freeze The Vocabulary

Goal: remove conceptual duplication before adding behavior.

Actions:

- Keep `bounce` as the offline render button.
- Keep one `resample` button/path.
- Remove product-facing `print`, `phase_print`, A>B Print, and B>A Print language from new UI work.
- Keep legacy `phase_print` code only as provisional implementation material until migrated.
- Document all future committed live processes as "captured by Resample".

Exit criteria:

- Roadmap and handoff docs use Resample as the single realtime capture verb.
- UI mock/plan has no separate Print controls.
- Any remaining `phase_print` references are explicitly marked legacy/provisional.

## Step 2: Define The Resample Runtime State

Goal: make Resample a first-class engine mode instead of Max-only runtime glue.

State shape:

```text
ResampleState
  active
  targetTrack
  targetMachineId optional
  sourceTrackMask
  sourceMachineId optional
  writeSample
  readSample
  readSpeed
  readDirection
  phaseAssigned
  replaceOverlap
  startedAtSample
  elapsedSamples
```

Rules:

- `writeSample` advances at normal recording speed unless a later explicit target-write mode is designed.
- `readSample` is independent from `writeSample`.
- Source read movement must never silently remap the target take metadata. It must be printed into audio.
- Target track replacement must preserve material outside the committed range.
- Resample commit must be undoable and redoable.

Exit criteria:

- JS oracle owns durable Resample runtime state.
- C++ can later mirror the state without relying on Max-only variables.
- Snapshots expose enough state for JSUI to draw both heads.

## Step 3: JS Oracle First

Goal: lock behavior before C++/Max.

Implement in JS:

- `beginResample(targetTrack)`.
- `toggleResampleSourceTrack(track)`.
- `setResampleReadHead(sample)`.
- `setResampleReadSpeed(speed)`.
- `setResampleReadDirection(direction)`.
- `advanceResample(frames)` for realtime simulation.
- `commitResample()` creates source audio and target take.
- `cancelResample()` exits without mutation.

Normal-mode tests:

- Target write-head advances at 1x while source read-head advances at read speed.
- Source reverse is printed into target audio without reversing target timeline direction.
- Dragging/seeking source read-head during capture creates the expected discontinuity in printed audio.
- Target overlap is replaced only inside the committed range.
- Undo/redo restores pre/post capture layouts and audio.

Dual-mode tests:

- Target T1/T2 means target machine A.
- Target T3/T4 means target machine B.
- Source tracks cannot span A and B.
- A to B Resample captures A speed/reverse/loop behavior into a B target track.
- B to A Resample preserves target edge material.

Exit criteria:

- JS tests define every normal and Dual Resample rule.
- Golden fixtures cover normal speed, reverse, source seek, A to B, B to A, and undo/redo.

## Step 4: Redesign Phase As Live Motion

Goal: Phase affects what the user hears before any capture happens.

State shape:

```text
PhaseState
  enabled
  assignment normal|A|B
  target read_offset|read_speed|reverse_gate
  waveform
  valueA
  valueB
  cycleSamples
  depth
  elapsedSamples
```

Rules:

- In normal mode, Phase assignment targets the normal playback/read-head or the active Resample source read-head when Resample is active.
- In Dual mode, Phase assignment targets Machine A or Machine B.
- Phase does not create takes.
- Resample captures the audible result if active.
- Disable Phase must not jump playheads unexpectedly.

Tests:

- Phase changes live playback/read-head motion.
- Phase assigned to A does not affect B.
- Phase assigned to B does not affect A.
- Normal-mode Resample with Phase captures modulated source motion while target write-head remains stable.

Exit criteria:

- Phase is useful when simply pressing Play.
- Phase capture requires no special print path.

## Step 5: Port Resample To C++

Goal: move proven JS behavior into the product core.

Implementation areas:

- `engine_types.hpp`: add product Resample runtime state or extend `TransferState` carefully.
- `engine_transfer.cpp`: move from selection-only transfer into active realtime Resample state.
- `engine_record.cpp`: commit captured blocks through existing record/overdub replacement logic where possible.
- `engine_snapshot_builder.cpp`: emit read/write-head state for UI.
- `project_serializer.cpp`: only serialize durable settings, not transient active capture unless save-during-capture is explicitly supported.

Critical decision:

- Do not leave source read-head behavior only in `max/externals/useless_taper_tilde.cpp`.
- Max should forward controls; C++ should own product behavior and snapshots.

Tests:

- Mirror JS tests in `tools/cpp_tests/core_smoke_test.cpp`.
- Add golden fixture parity for normal Resample and cross-machine Resample.
- Verify undo/redo around committed captures.

Exit criteria:

- C++ behavior matches JS fixtures.
- Max runtime no longer owns unique Resample semantics.

## Step 6: Port Phase To C++

Goal: align Phase with live motion and Resample capture.

Actions:

- Replace reference/target-only Phase with assignment-based Phase.
- Support normal-mode assignment.
- Apply Phase during playback/read-head advancement, not only during print preview.
- Make Resample read-head consume Phase when assigned to normal/source read-head.
- Preserve legacy project load by normalizing old Phase state into the new defaults where possible.

Tests:

- C++ live Phase playback tests.
- C++ normal-mode Resample with Phase tests.
- C++ Dual A/B Phase isolation tests.
- Save/load preserves Phase settings.

Exit criteria:

- Pressing Play with Phase enabled audibly/visually changes the assigned playhead/read-head.
- Resample captures Phase without a `phase_print` path.

## Step 7: Max Message And UI Wiring

Goal: expose the model without duplicating it in patch wiring.

Messages:

- `resample` starts/confirms/stops the single Resample workflow.
- `resample_source <track> <0|1>` selects source tracks.
- `resample_read_seek <sample>` moves the source read-head.
- `resample_read_speed <speed>` controls source read speed.
- `resample_read_direction <-1|1>` controls source read direction.
- `phase_enable <0|1>`.
- `phase_assign <normal|A|B>`.
- `phase_waveform`, `phase_value_a`, `phase_value_b`, `phase_cycle_ms`, `phase_depth`.

UI:

- One Resample button.
- Track lane selectors show target and source eligibility.
- During Resample, draw target write-head and source read-head distinctly.
- Phase panel contains only Phase controls and assignment.
- No A>B Print or B>A Print buttons.
- In Dual mode, invalid source tracks are visually unavailable when they would span both machines.

Exit criteria:

- User can understand which head is writing and which head is being performed.
- Max JSUI renders C++ snapshots, not its own capture state.

## Step 8: Manual Validation In Max

Normal mode:

- Import or record material on T1/T2.
- Select T4 as target.
- Start Resample and select T1/T2 as sources.
- Move source read-head while target write-head advances normally.
- Change source speed.
- Reverse source direction.
- Enable Phase and verify it affects source read motion.
- Stop and verify committed target waveform/audio.
- Undo/redo.
- Save/load.

Dual mode:

- Put material on A and B.
- Target a B track and Resample from A only.
- Confirm B receives A material and edge preservation works.
- Target an A track and Resample from B only.
- Try selecting sources across A and B; verify rejection.
- Change A speed/reverse/loop/Phase while resampling into B.
- Stop, undo/redo, save/load.

Failure cases:

- Resample with no source selected.
- Resample with target included as source.
- Cross-machine source mix in Dual mode.
- Stop/cancel during source selection.
- Stop/commit during active Resample.
- Tape end and loop boundary behavior.

Exit criteria:

- No crash.
- No ambiguous UI state.
- No hidden Max-only behavior.
- Captured audio matches audible performance.

## Step 9: Remove Or Hide Legacy Phase Print

Goal: prevent old workflow from returning through hidden controls.

Actions:

- Remove Phase Print UI controls.
- Hide or remove Max `phase_print` message from product patcher.
- Keep core functions temporarily only if tests still use them as migration coverage.
- Rename docs/comments to legacy/provisional where removal is not immediate.

Exit criteria:

- Product UI has Bounce, Resample, and Phase.
- No product-facing Print verb remains.

## Step 10: Product-Ready Dual Machine Criteria

Dual Machine mode is solid only when all of these are true:

- A and B playback are independent and saveable.
- A and B speed/reverse/loop are independent and visible.
- Normal mode remains unchanged when Dual is off.
- Recording routes to the selected machine correctly.
- Grid/edit/drop/split use the correct visible playhead.
- Resample handles normal, internal machine, and cross-machine capture without separate verbs.
- Phase works live in normal and Dual modes.
- Resample captures Phase and manual read-head gestures.
- Undo/redo covers every committed capture.
- Save/load preserves durable state and committed material.
- Max UI is a thin rendering/control layer over C++ state.

Do not call Dual Machine finished until these are covered by JS tests, C++ tests, golden fixtures where useful, and manual Max validation.
