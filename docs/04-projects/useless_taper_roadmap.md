# Useless Taper Roadmap

Purpose: implementation order for Useless Taper, a four-track tape recorder instrument.

## Current Product Priorities

These are the active priorities for the C++/Max product path. The pure JS engine remains the oracle where behavior already exists, but a feature is not product-ready until it works in C++/Max and is manually validated in Max.

1. Selected-region reverse.
   - [x] C++ reverse selected region/take using rendered source replacement, preserving track, start, length, fades, and undo/redo.
   - [x] Max external message for reverse selected region.
   - [x] Max UI button for reverse selected region.
   - [x] Multiple selected regions reverse independently without implicit join.
   - [x] Newly recorded selected take can be reversed via `selectedTakeId` fallback.
   - [x] Manual Max validation: record, select, reverse, play, undo, redo, save, load.

2. Grid as a first-class performance/editing surface.
   - [x] C++ active tape grid metadata and beat/bar navigation, using the JS oracle behavior as reference.
   - [x] Max UI grid controls for tempo, beats-per-bar, bar jump, and musical edit division up to `1/64`.
   - [x] Max timeline grid rendering at usable zoom levels.
   - [x] C++/Max split selected region by grid, cutting only at grid-division markers without moving audio.
   - [x] Grid split is one undo gesture and reverse of many grid-split regions is covered by C++ regression tests.
   - [x] Manual Max validation for grid visibility, grid navigation, division selector, grid split, undo, and reverse-after-grid-split.

3. File workflow and product usability.
   - [x] C++ portable project byte save/restore.
   - [x] Max save/load v0 through portable C++ project bytes.
   - [x] User-facing import audio into C++/Max through portable C++ `import_audio <path>` and the Max UI Import button.
   - [x] C++/Max default tape length extended to 10 minutes for longer audio imports.
   - [x] C++ waveform snapshot detail increased to 512 bounded peak bins per take.
   - [x] C++/Max viewport-aware waveform requests return peak bins for the visible take range, so waveform detail increases as the timeline zooms in.
   - [x] Max timeline grid density adapts to zoom level so full-tape views show coarse bar multiples and zoomed views reveal finer beats/subdivisions.
   - [x] Manual Max validation for audio import, high-resolution waveform rendering, and zoom-adaptive grid behavior.
   - [ ] User-facing export track stems from C++/Max.
   - [ ] User-facing stereo mix/export.
   - [ ] Save/load UX polish: clear controls, sensible default paths, and readable error/status feedback.
   - [ ] Packaging/install validation for opening the Max package without fragile dev setup.

4. Tape slot and timeline usability.
   - [ ] Expose usable tape slot selection for the existing multi-tape core.
   - [ ] Expose tape name state where it helps the workflow.
   - [ ] Review active track, selection, clipboard, loop, zoom, and pan feedback in the Max UI.

5. Analog tape modules.
   - [x] Product decision: no separate Studio/Vintage modes for now. The base machine stays clean, and analog behavior is exposed as independent on/off modules.
   - [x] Product decision: no tape presets and no main-UI per-parameter controls for analog behavior.
   - [x] Create analog tape module design doc grounded in physical tape references and licensing constraints.
   - [x] Refine analog module design around physical decomposition, monitor/record/generation paths, and tape-as-moving-matter before coloration.
   - [x] Add OP-1 Field reference notes as workflow/product comparison without adopting its style-mode structure.
   - [x] Add implementation architecture for saved state, calibration, runtime, source analog metadata, path context, head-position hook, deterministic print rendering, and tests.
   - [ ] Add persistent C++/Max module state and UI toggles for Color, Transport Physics, Wow/Flutter, Generation Loss, and Noise/Wear.
   - [ ] Add source analog metadata for generation, deterministic seed, recorded speed, and printed analog flags.
   - [ ] Add `TapePathContext` and central head-position hook before DSP modules.
   - [ ] Implement C++/Max Transport Physics as actual tape speed slew for play/stop/reverse/varispeed.
   - [ ] Implement C++/Max Wow/Flutter as deterministic head-position/read-time modulation, not a chorus insert.
   - [ ] Implement C++/Max Color as a documented reduced tape record/playback path.
   - [ ] Implement C++/Max Generation Loss as print-stage behavior for committed operations.
   - [ ] Implement C++/Max Noise/Wear after the core tape path is believable.
   - [ ] Manual Max validation that module state saves/loads and each toggle has the intended audible/behavioral scope.

6. Chop tied to the grid.
   - [ ] Define C++/Max chop transport state and repeat length from active tape grid.
   - [ ] Implement Chop as performance playback behavior first, not destructive editing.
   - [ ] Max UI control for Chop with visible active state.
   - [ ] Manual Max validation while playing, looping, reversed, and at non-1x speed.

7. Manual tape control.
   - [ ] Rec-arm mode: record armed while tape moves manually by scrub/crank-like control.
   - [ ] Manual Max validation of recording and playback with manual tape movement.

8. Loop and performance tricks.
   - [ ] Loop in trick.
   - [ ] Loop out trick.
   - [ ] Loop toggle trick.
   - [ ] Break trick distinct from Stop, preserving timing behavior where appropriate.
   - [ ] Reverse trick while rolling, separate from destructive region reverse.
   - [ ] Memo 1 / Memo 2 capture and recall for transport, loop, mixer, tape trick state, active track, and selected tape.

## Phase 0: Specification

- [x] Treat four-track tape recorder behavior as the design target.
- [x] Create a reverse-engineering document.
- [x] Create engine and visual-interface technical spec.
- [x] Add edge-case policy for drop overlap, lift all, loop record, clipboard, source pool, and visual sync.
- [x] Use the modern reference behavior as the primary target when references differ.
- [x] Add implementable spec sections for invariants, transactions, undo, memory, varispeed, fades, snapshot schema, error codes, and reference behavior tests.
- [x] Decide whether the first build exposes 1 track or 4 tracks.
- [x] Decide product architecture: C++ core + Max wrapper/UI, with pure JS kept as oracle/reference model.
- [x] Create C++/Max operational implementation plan.

Default decision for now:

```text
Engine: 4 stereo tracks.
First UI: 4-track capable; it may initially show one focused track plus overview if that is faster.
Audio: 32-bit float stereo-capable source storage.
Tapes: data model supports up to 8 tapes.
```

## Phase 1: Core Data Model

- [x] Define fixed-size-style take/source limits.
- [x] Define source audio storage strategy for pure JS prototype.
- [x] Define clipboard format.
- [x] Define tape table for up to 8 tapes.
- [x] Define tape style state.
- [x] Define undo/redo checkpoint format.
- [x] Define engine invariants and validation functions in code.
- [x] Define command transaction wrapper.
- [x] Define error codes.
- [x] Define debug snapshot schema.
- [x] Define active track.
- [x] Define selected take.
- [x] Define playhead, loop in, loop out, speed, direction.
- [x] Define sample-accurate split points.

Pass condition:

```text
The pure JS engine can represent an empty 4-track tape and a list of takes without playing audio yet.
```

## Phase 1.5: Engine Test Harness

- [x] Seed source audio without UI.
- [x] Create test takes without UI.
- [x] Assert no same-track overlap.
- [x] Assert take cannot read outside source.
- [x] Test split invariants.
- [x] Test lift/drop invariants.
- [x] Test source pool full failure.
- [x] Test debug snapshot shape.
- [x] Test undo checkpoint dry run.
- [x] Test transaction rollback on invalid command.
- [x] Test drop replace/refuse overlap policy.
- [x] Test slide collision clamps.
- [x] Test metadata join for source-contiguous adjacent takes.
- [x] Test remove-range edge cases: whole take, left edge, right edge, middle split, multiple takes/gaps.
- [x] Test reverse record near tape start.
- [x] Test varispeed recording timeline mapping.
- [x] Test 2x recording plays normally at 2x and slow at normal speed.
- [x] Test 0.5x recording plays normally at 0.5x.
- [x] Test stable take ordering in snapshots.
- [x] Test project restore rejects missing source audio.
- [x] Test source/tape mapping for varispeed split.
- [x] Test source/tape mapping for varispeed remove middle.
- [x] Test source/tape mapping for varispeed region lift.
- [x] Test drop preserves source/tape mapping.
- [x] Test split + join reconstructs varispeed mapping.
- [x] Test merge drop reads varispeed clipboard through source/tape mapping.
- [x] Test overdub over varispeed material flattens rendered segment to 1:1.
- [x] Test reverse selection renders varispeed take/range predictably.
- [x] Test normalize selection renders varispeed range predictably.
- [x] Test per-tape loop, mixer, and grid state isolation.
- [x] Test tape switch clears clipboard without touching undo/redo stack.
- [x] Test serialize/restore with multi-tape state and rendered destructive edits.

Pass condition:

```text
Core metadata behavior can be tested without Max UI or audio monitoring.
```

## Phase 2: Playback

- [x] Implement offline track rendering through take metadata.
- [x] Resolve timeline position to active take per track.
- [x] Read source audio through take metadata.
- [x] Mix tracks to stereo output.
- [x] Add per-track level and pan.
- [x] Add mute/solo behavior.
- [x] Handle gaps as silence.
- [x] Apply deterministic take fade in/out.
- [x] Pure JS transport clamps at tape end unless loop is active.
- [x] Pure JS transport emits stop event at tape end/start unless loop is active.

Pass condition:

```text
Manually seeded takes play back correctly across gaps and track boundaries in the pure JS offline renderer.
```

## Phase 3: Record First Take

- [x] Record input arrays into source storage in pure JS simulation.
- [x] Create a take on the selected track from record start to record stop.
- [x] Preserve exact sample start and length.
- [x] Undo simulated record.
- [x] Pure JS source metadata is separated from raw source audio storage.
- [x] Pure JS public source creation is transactional.
- [x] Pure JS non-destructive public commands validate through transactions.
- [x] Draw the take visually.
- [x] Pure JS jump to tape start.
- [x] Pure JS jump to recorded content end.
- [x] Pure JS jump to next/previous take boundary.
- [x] Pure JS play/stop/toggle transport helpers.
- [x] Pure JS arm on/off transport helpers.
- [x] Pure JS record on/off wrappers around record start/stop.
- [x] Pure JS tape erase with undo.

Pass condition:

```text
Record, stop, rewind, play behaves like basic tape recording.
```

Manual Max validation:

```text
record/play/stop validated with microphone input in useless_taper_ui_v0.maxpat.
```

## Phase 4: Take Editing

- [x] Pure JS select active track.
- [x] Pure JS select take under playhead.
- [x] Show take states: inactive, active track, selected/editable.
- [x] Scrub playhead.
- [x] Pure JS split take at playhead.
- [x] Pure JS lift selected take to clipboard and remove it from tape.
- [x] Pure JS drop clipboard at playhead.
- [x] Pure JS repeated Drop advances playhead to end of dropped take.
- [x] Pure JS slide take without overlapping neighbors.
- [x] Pure JS metadata join selected take with nearest adjacent source-contiguous take.
- [x] Pure JS rendered join for adjacent non-contiguous takes and selected regions.
- [x] Pure JS insert blank tape/splice-in silence globally across tracks.
- [x] Add short crossfades after split/lift/drop/join/record/merge edges where needed.
- [x] C++/Max cumulative multi-region selection across tracks.
- [x] C++/Max lift selected regions into one clipboard preserving relative gaps.
- [x] C++/Max join selected regions on the same track.
- [x] C++/Max slide selected regions with neighbor collision clamp and single undo gesture.

Decision: DAW-style edge resize/trim for regions is not part of the roadmap. Region length changes should come from tape-style operations: split, lift, drop, join, and destructive record.

Pass condition:

```text
The core take workflow works before overdub or loop is added.
```

## Phase 5: Loop And Region Lift

- [x] Pure JS loop in marker.
- [x] Pure JS loop out marker.
- [x] Pure JS loop toggle.
- [x] Pure JS selected take sets loop range.
- [x] Pure JS transport wraps inside loop.
- [x] Pure JS render can cross loop boundary.
- [x] Pure JS loop record wraps and overdubs earlier passes.
- [x] Pure JS undo restores previous state after loop record.
- [x] Pure JS region lift using range/loop-style selection.
- [x] Pure JS region lift across gaps preserves clipboard range length.
- [x] Pure JS Lift All / multitrack range clipboard.
- [x] Pure JS Drop All preserves relative track offsets.
- [x] Pure JS undo restores multitrack lift state.
- [ ] Hardware/reference verification for exact single-track vs all-track region lift behavior.
- [ ] Move looped sections by bar while playing.

Pass condition:

```text
Loop is transport state, not the same thing as take selection.
```

## Phase 6: Overdub And Destructive Tape Behavior

- [x] C++/Max realtime recording on empty space creates a new take.
- [x] Pure JS record on empty space creates a new take.
- [x] Pure JS recording over existing material overdubs automatically.
- [x] Pure JS overdub renders committed audio for the affected span.
- [x] Existing takes are split around the overdub span.
- [x] The overdubbed span becomes a new take/region.
- [x] Overdub across multiple takes and gaps is covered by automatic tests.
- [x] Undo restores pre-overdub layout/audio in automatic tests.
- [x] Pure JS record level controls printed input level.
- [x] Pure JS record pan controls printed input pan.
- [x] Pure JS input monitoring state.
- [x] Pure JS count-in/armed recording state without audio click generation.

Pass condition:

```text
Recording over a take sounds like overdub and leaves editable take boundaries.
```

## Phase 7: Varispeed And Reverse

- [x] Pure JS varispeed render changes playback speed/timing.
- [x] Pure JS fractional varispeed render uses interpolation.
- [x] Pure JS transport speed advances playhead by speed.
- [x] Pure JS optional tape physics ramps actual speed toward target speed.
- [x] Pure JS scrub reads audio under the moved playhead.
- [x] Pure JS reverse transport direction.
- [x] Pure JS reverse playback render.
- [x] Pure JS reverse record.
- [x] Pure JS reverse record clamps at tape start.
- [x] Pure JS reverse loop record.
- [x] Pure JS reverse selected take/range with undo.
- [x] Pure JS normalize selected take/range with undo.
- [x] C++/Max reverse selected region/take with undo.
- [x] Max UI button for reverse selected region/take.
- [x] Pure JS varispeed recording maps source time to tape time without destructively stretching source audio.
- [x] C++/Max reverse transport toggle.
- [x] C++/Max realtime reverse playback.
- [x] C++/Max continuous varispeed transport value.
- [x] Max UI official `live.dial` encoder-style varispeed control.
- [x] C++/Max realtime varispeed playback interpolation.
- [x] Manual Max validation of reverse playback and continuous varispeed playback.
- [x] C++/Max reverse recording behavior.
- [x] C++/Max varispeed recording source/tape-time mapping.
- [x] C++/Max reverse and varispeed changes while recording.
- [x] C++/Max dynamic varispeed recording commits as one interpolated rendered region instead of micro-regions.
- [ ] Tape-style quality/color changes with speed.
- [ ] Fixed speed steps with modifier.
- [ ] C++/Max physical tape speed ramps for play/stop/reverse/varispeed changes.
- [x] Pure JS reverse is transport direction, not an effect.
- [ ] Rec-arm mode: record armed while tape moves manually by scrub/crank-like control.
- [x] Pure JS tape grid metadata command.
- [x] Pure JS beat/bar navigation from per-tape tempo/grid.
- [x] Pure JS grid split cuts selected range at beat/bar markers without moving audio.
- [x] C++/Max tape grid metadata and beat/bar navigation.
- [x] Max timeline grid rendering.
- [x] C++/Max grid split selected region.
- [x] Pure JS bounce can print live speed changes into the destination track.

Pass condition:

```text
Tape speed and direction behave like physical tape in the C++/Max instrument, with continuous encoder control and reverse as transport behavior.
```

## Phase 8: Multitrack Workflow

- [x] Expose 4 track lanes.
- [x] Track select T1-T4.
- [x] Pure JS track select T1-T4.
- [x] Pure JS mixer level per track.
- [x] Pure JS mixer pan per track.
- [x] Pure JS mute/solo behavior.
- [x] Pure JS Lift all tracks/range.
- [x] Pure JS Drop all tracks/range.
- [x] Pure JS Merge drop to one track.
- [x] Pure JS Bounce/resample via out-to-in simulation.
- [x] C++/Max merge drop prints clipboard audio additively onto the active target track.
- [x] C++/Max merge drop preserves target material outside the printed span without duplicated/compressed audio.
- [x] C++/Max drop can move lifted audio across tracks by selecting a target track before Drop.
- [x] C++/Max bounce/resample implementation after reverse + continuous varispeed are usable.
- [x] Manual Max validation of C++/Max Bounce and Resample audio print plus waveform rendering.

Pass condition:

```text
The tape behaves as a 4-track machine.
```

## Phase 9: Storage And Export

- [x] C++ portable project state export.
- [x] C++ portable project state restore.
- [x] C++ restore rejects invalid project without changing state.
- [x] C++ portable project byte container export/restore.
- [x] User-facing save tape state v0 in Max through portable C++ project bytes.
- [x] User-facing restore tape state v0 in Max through portable C++ project bytes.
- [x] Max save/load handles Max-style file paths through Max file APIs.
- [x] Pure JS serialize project state.
- [x] Pure JS restore project state.
- [x] Pure JS restore rejects invalid project without changing state.
- [x] Pure JS source metadata/audio consistency validation.
- [ ] Host-managed or disk-backed storage strategy.
- [x] Pure JS import audio into tape as source + take.
- [x] Pure JS import replace/refuse overlap policy.
- [x] Pure JS import undo restores previous tape state.
- [ ] User-facing C++/Max audio import.
- [x] Pure JS export four tape tracks.
- [x] Pure JS trim exported tape tracks to actual recorded content length.
- [ ] User-facing C++/Max track stem export.
- [ ] User-facing C++/Max stereo mix export.
- [ ] Optional album stereo print.
- [ ] Album-style stereo print that records the live output/mixdown, including tape tricks and performance speed changes.
- [ ] Define whether album print is a separate stereo target or an export/render command in Useless Taper.
- [ ] User-facing tape undo/redo controls.

## Phase 10: Tape Browser And Tape Management

- [x] Pure JS load/select one of 8 tapes.
- [x] Pure JS create/reset new tape.
- [x] Pure JS rename tape.
- [x] Pure JS erase tape content.
- [x] Pure JS store tape style per tape.
- [x] Pure JS switch tape style without corrupting take/source state.
- [x] Pure JS persist loop points and tempo/grid metadata per tape.
- [x] Pure JS persist mixer state per tape.
- [x] Pure JS tape erase/new undo restores previous state.
- [ ] User-facing tape browser UI.

## Phase 11: Tape Tricks And Performance Controls

- [ ] Loop in trick.
- [ ] Loop out trick.
- [ ] Loop toggle trick.
- [ ] Break trick: stop audible tape while preserving timing behavior when loop is active.
- [ ] Define Break as distinct from normal Stop.
- [ ] Break trick with optional tape-physics ramp when physics is enabled.
- [ ] Reverse trick: toggle transport direction while rolling.
- [x] Pure JS rendered join uses the same join command for adjacent non-contiguous takes and selected regions.
- [ ] Chop trick: tempo-locked repeat effect.
- [ ] Define Chop repeat length from tape grid/tempo.
- [ ] Implement Chop as performance playback behavior first, not destructive editing.
- [ ] Memo 1 / Memo 2 state capture for tape/mixer parameters.
- [ ] Define Memo slots: transport speed/direction, loop state, mixer state, tape trick state, active track, and selected tape.
- [ ] Implement Memo 1 recall.
- [ ] Implement Memo 2 recall.

## Phase 11.5: Analog Tape Modules, Sync, And Performance Polish

- [x] Product decision: analog behavior is exposed as independent toggles, not as separate Studio/Vintage modes.
- [x] Product decision: no tape presets and no main-UI per-parameter analog controls.
- [x] Create analog tape module design doc: `docs/04-projects/useless_taper_analog_tape_modules.md`.
- [ ] Add persistent C++/Max module state and UI toggles for Color, Transport Physics, Wow/Flutter, Generation Loss, and Noise/Wear.
- [ ] Implement Transport Physics as actual speed slew for play/stop/reverse/varispeed changes.
- [ ] Implement Wow/Flutter as deterministic tape-head position modulation.
- [ ] Implement Color as a reduced physical record/playback tape path derived from documented references.
- [ ] Implement Generation Loss as print-stage behavior for overdub, bounce, resample, merge drop, and album print.
- [ ] Implement Noise/Wear as deterministic hiss/modulation noise/dropout behavior.
- [ ] Metronome/count-in audio generation.
- [ ] Count-in alignment tests against record start.
- [ ] External host transport sync: play, stop, continue, song-position style updates where Max/host allows.
- [ ] External MIDI/control mapping for play, stop, reverse, loop toggle, previous/next bar, and tape tricks.
- [ ] Define clock ownership rules: internal tape transport vs host-synced tape transport.

## Future Concept Sketches: Alternate Tape Machines And Heads

Status: exploratory. These are not active implementation tasks yet. They should be researched and designed before any code work. The shared rule is that they must remain tape-machine, head, transport, or print behaviors, not DAW insert effects or independent Ableton-style clips.

Design rule:

```text
Every non-standard tape process should be performable live and printable as committed tape material.
```

### Drift Head / Loose Heads

- [ ] Explore track/head drift as physical instability inside the existing four-track machine.
- [ ] Preserve one global tape identity while allowing small per-track read offsets, slow phase drift, and micro-speed differences.
- [ ] Define parameters: Drift Amount, Head Spread, Drift Rate, Speed Spread, Stable Seed, Live/Print.
- [ ] Design Live Drift as nondestructive playback behavior.
- [ ] Design Drift Print as a committed render/record pass onto tape material.
- [ ] Avoid exposing this as generic async code or four unrelated independent loopers.

### Dual Tape Mode

- [ ] Explore Dual Tape Mode as the mature version of async: T1+T2 become Machine A, T3+T4 become Machine B.
- [ ] Define independent A/B playheads, speed, reverse, and loop state.
- [ ] Define A/B operations: Sync B to A, Drift B from A, Print A to B, Print B to A.
- [ ] Design timeline UI for two machines: grouped T1-T2 and T3-T4, primary/secondary playheads, and clear active-machine feedback.
- [ ] Decide how undo, save/load, bounce/resample, and selection behave in Dual mode.
- [ ] Avoid making all four tracks fully independent unless a physical-machine explanation exists.

### Fragment Head / Micro-Splice Head

- [ ] Explore Fragment Head as an alternate tape head that reads micro-fragments around the playhead.
- [ ] Frame this as automatic micro-splicing/tiny tape-loop behavior, not a generic granular plugin.
- [ ] Define minimal parameters: Amount, Size, Scatter, Freeze, Reverse, Print.
- [ ] Design Fragment Live as nondestructive playback behavior on a track or machine.
- [ ] Design Fragment Print as committed tape material rendered into a new take.
- [ ] Decide whether Fragment belongs per track, per active machine, or as a print source mode.

### Product-Level Mode Framing

- [ ] Explore top-level mode framing: Machine, Drift, Dual, Fragment.
- [ ] Keep Machine as the default tape-recorder workflow.
- [ ] Treat Drift as instability controls, Dual as two physical tape machines, and Fragment as a special alternate head.
- [ ] Keep these modes out of the main UI until their interaction model is clear.

## Do Not Build Yet

- Full Move UI.
- Decorative tape graphics.
- Complex waveform editing.
- Generic DAW-style clip arranger.
- Arbitrary sample shifting without take metadata.
- Per-region effects or clip inspectors.
- Four fully independent timelines without a physical tape-machine model.
- Generic granular insert effects detached from the tape/head/print model.

## Phase 12: C++ / Max Product Path

- [x] Choose C++ + Max as the product path.
- [x] Keep pure JS as oracle/reference model.
- [x] Document why the JS engine must not be ported line by line.
- [x] Define C++ fixed-array/data-oriented direction.
- [x] Define Max responsibilities: UI, waveform, import/export, project wrapper, event polling.
- [x] Add JS golden fixture exporter.
- [x] Add JS fuzz/property tests for random edit sequences.
- [x] Create C++ core scaffold and build/test command.
- [x] Implement C++ fixed constants and empty engine.
- [x] Implement C++ take/source/tape/track arrays.
- [x] Implement C++ initial invariants and validation.
- [x] Implement C++ initial source/tape-time mapping helpers.
- [x] Implement C++ offline render parity against JS fixtures.
- [x] Implement minimal Max external scaffold.
- [x] Implement C++ realtime playback after offline parity.
- [x] Implement C++ record first take.
- [x] Implement C++ split/lift/drop/join metadata.
- [x] Implement C++ undo deltas.
- [x] Implement C++ loop/overdub commit-at-stop.
- [x] Implement C++/Max reverse and varispeed recording, including dynamic speed/direction changes during record.
- [x] Implement rendered editor operations in non-realtime C++/Max path.
- [x] Add bounded snapshot/event API for Max UI.
- [x] Add Max UI v0 diagnostic patcher using snapshot output only.
- [x] Implement Max UI timeline/take renderer after manual v0 validation.
- [x] Implement Max UI v0 record/play/stop with microphone input.
- [x] Implement Max UI v0 stable timeline viewport with wheel zoom and horizontal pan.
- [x] Implement Max UI v0 loop bar/toggle/drag/resize visuals.
- [x] Implement hidden Max audio autostart using `ezdac~` plus `adstatus switch`.
- [x] Implement bounded C++ waveform peak snapshots and Max JSUI waveform rendering, including live record preview.
- [x] Implement selected-region outline as a top overlay pass so selected regions stay visually above adjacent regions.

Pass condition:

```text
The product implementation follows the C++/Max plan and uses JS fixtures as the oracle for behavior.
```
