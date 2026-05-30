# Useless Taper Roadmap

Purpose: implementation order for Useless Taper, a four-track tape recorder instrument.

## Current Handoff

Status at the end of this session:

- Product direction is now locked around the product-ready model:
  `Bounce = offline deterministic render`, `Resample = realtime capture`, `Phase = live playhead/read-head modulation`, and `Print = not a separate product verb`.
- The step-by-step implementation path is tracked in `docs/04-projects/useless_taper_resample_dual_machine_guide.md`.
- Steps 1-6 of that guide are implemented in the JS oracle and C++ core.
- JS oracle now owns first-class Resample runtime state with `beginResample`, source track selection, read-head seek/speed/direction, realtime simulation, commit, cancel, snapshots, undo/redo, normal-mode behavior, and Dual Machine routing rules.
- JS oracle now owns live Phase state separate from legacy Phase Print: `enabled`, `assignment normal|A|B`, `target read_offset|read_speed|reverse_gate`, waveform/from/to/cycle/depth/elapsed. `read_speed` and `reverse_gate` are functional; `read_offset` is represented but still needs a dedicated live application path.
- C++ core now mirrors the Resample runtime: target write-head, source read-head, source mask, target/source machine ids, read speed/direction, elapsed samples, UI snapshot state, undoable commit, cancel, edge-preserving replacement, and Dual Machine source validation.
- C++ core now has live Phase state and controller APIs. Phase is applied to normal transport, Machine A/B transport, playback blocks, and normal-mode Resample source read-head. Project bytes now preserve live Phase settings in project format v6.
- C++ `EngineController` exposes the new Resample and live Phase commands so Max can forward controls without owning product semantics.
- Max external message parsing for unified Resample and live Phase is implemented: `resample`, `resample_source`, `resample_read_seek`, `resample_read_speed`, `resample_read_direction`, `phase_enable`, `phase_assign`, `phase_target`, `phase_waveform`, `phase_value_a`, `phase_value_b`, `phase_cycle_ms`, `phase_sync`, `phase_rate`, and `phase_depth`.
- Max JSUI now consumes `resample_runtime` and `live_phase` snapshots. During Resample capture it renders the target write-head and selected source read-heads from C++ snapshot state, and the timeline shows live Phase modulation.
- Golden fixtures cover normal Resample, reverse Resample, source seek discontinuity, normal Phase capture by Resample, A->B Resample, and B->A edge preservation. C++ smoke tests cover Resample runtime, Dual Machine routing, Phase live playback/isolation, reverse gate, Phase capture by Resample, and Phase save/load.
- Existing Phase Print code remains as legacy/provisional implementation material and compatibility coverage. It should not drive new product UI; remaining `phase-print-*` patcher names are historical UI identifiers and should be renamed/cleaned when the panel is next touched.
- The Phase panel now forwards live Phase controls and assignment. It still needs presentation wording cleanup so visible UI no longer says `print`.
- Product vocabulary should expose one Resample operation; A->B/B->A behavior is a Dual Machine Resample source/target case, not a separate Print operation.
- Git ignore cleanup is active: generated `dist/`, Max externals, build outputs, vendored SDK, and `.DS_Store` are ignored; previously tracked generated/dist files are removed from the index.
- Diagnostic Max Phase Process UI was removed from the product layer. The old Max `phase` snapshot path is intentionally gone, with a JSUI compatibility no-op for older installed externals that may still emit `phase`.
- JSUI Dual Machine B loop/grid path no longer draws the green filled background block; loop ranges are thin overlays.
- Installed Max external currently contains the unified Resample/live Phase message symbols and was verified by `strings` on `max/externals/useless.taper~.mxo/Contents/MacOS/useless.taper~`. After future C++ external changes, still run `tools/build_max_external.sh`, quit Max completely, and reopen the patcher before manual Max validation.

Verification already run:

- `tools/run_all_tests.sh`
- Current passing coverage from that command:
  - `160/160` JS oracle tests.
  - input adapter and timeline UI sync tests pass.
  - `10/10` JS fuzz sequences.
  - `105/105` C++ core smoke tests.
  - `19/19` C++ golden fixture parity cases.
  - Max external target builds under `build/max`.

Next steps, in order:

1. Clean up remaining visible legacy wording/IDs in the Max Phase panel: remove or rename product-facing `print`/`phase-print-*` labels while keeping compatibility code only where tests still need migration coverage.
2. Keep Max as a thin interface layer: Max forwards commands, C++ owns state/behavior, JSUI renders snapshots and local view math only.
3. Implement live Phase `read_offset` application path if it remains a desired product target; `read_speed` and `reverse_gate` are already functional in JS/C++.

## Current Product Priorities

These are the active priorities for the C++/Max product path. The pure JS engine remains the oracle where behavior already exists, but a feature is not product-ready until it works in C++/Max and is manually validated in Max.

## Product Decision: Phase And Resample

This decision supersedes the earlier Phase Print product framing.

Useless Taper should expose one realtime capture operation:

```text
Resample = source read-head -> target write-head -> committed take
```

Product rules:

- Bounce remains the offline deterministic render path.
- Resample is the realtime capture path. It writes to a target track at normal recording/write speed while reading selected source tracks or a source machine through an independently controllable read-head.
- Print is not a separate product verb for now. A->B and B->A are Dual-mode Resample routing cases.
- Phase is not a capture operation. Phase is a live playhead/read-head motion modulator that can target Machine A, Machine B, or the normal-mode source/read-head.
- Normal-mode Resample creates a temporary target write-head on the selected target lane and a temporary shared source read-head for the selected source tracks. The source read-head can be grabbed, scrubbed, slowed/sped up, reversed, and phase-modulated without changing the target write-head timing.
- Dual-mode Resample uses the selected target track to determine the target machine. Source tracks must come from one machine only; a single resample pass cannot mix source tracks from A and B.
- Existing Phase Print implementation is provisional code material. Refactor it toward live Phase transport/read-head modulation plus the unified Resample capture model.

This is the product-ready direction because it avoids duplicate verbs and scales to Phase, drift, reverse, manual scrub, Chop, Fragment, and later analog print-stage behavior through one capture model.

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
   - [x] Core export behavior exists for single-track export and all-track aligned export, covered by automatic tests.
   - [ ] User-facing export track stems from C++/Max.
   - [ ] User-facing stereo mix/export.
   - [ ] Save/load UX polish: clear controls, sensible default paths, and readable error/status feedback.
   - [ ] Packaging/install validation for opening the Max package without fragile dev setup.

4. Product-ready Resample / Phase direction.
   - [x] Product decision: Bounce remains offline deterministic; Resample is the single realtime capture path; Phase is live modulation; Print is not a separate product verb.
   - [x] JS oracle Resample runtime state and API.
   - [x] JS tests for stable target write-head, independent source read-head speed/reverse/seek, target edge preservation, undo/redo, and Dual Machine source routing.
   - [x] JS live Phase state and tests for normal transport, Dual A/B isolation, reverse gate, and normal Resample capture.
   - [x] Golden fixtures for normal/reverse/seek Resample, Phase-captured Resample, A->B, and B->A.
   - [x] C++ Resample runtime state, snapshots, controller APIs, undoable commit, cancel, normal mode, and Dual Machine routing.
   - [x] C++ live Phase state, snapshots, controller APIs, normal transport, Machine A/B transport, playback blocks, Resample capture, and project save/load.
   - [x] Max external message parsing for unified Resample and live Phase.
   - [x] Max JSUI consumes C++ `resample_runtime` snapshots and renders target write-head plus source read-heads during capture.
   - [x] Max product UI exposes one Resample path and forwards Phase panel controls as live `phase_*` commands.
   - [ ] Implement live Phase `read_offset` application path; currently represented in state/API but not yet behaviorally applied.
   - [ ] Product UI cleanup: rename/hide remaining visible `print`/`phase-print-*` wording and historical identifiers where they are no longer compatibility-relevant.
   - [x] Manual Max validation for normal Resample, Dual Machine Resample, Phase playback, Phase capture, undo/redo, save/load, and invalid source selection.

5. Tape slot and timeline usability.
   - [ ] Expose usable tape slot selection for the existing multi-tape core.
   - [ ] Expose tape name state where it helps the workflow.
   - [ ] Review active track, selection, clipboard, loop, zoom, and pan feedback in the Max UI.

6. Analog tape modules.
   - [x] Product decision: no separate Studio/Vintage modes for now. The base machine stays clean, and analog behavior is exposed as independent on/off modules.
   - [x] Product decision: no tape presets and no main-UI per-parameter controls for analog behavior.
   - [x] Create analog tape module design doc grounded in physical tape references and licensing constraints.
   - [x] Refine analog module design around physical decomposition, monitor/record/generation paths, and tape-as-moving-matter before coloration.
   - [x] Add OP-1 Field reference notes as workflow/product comparison without adopting its style-mode structure.
   - [x] Add implementation architecture for saved state, calibration, runtime, source analog metadata, path context, head-position hook, deterministic print rendering, and tests.
   - [x] Add detailed implementation roadmap and research-backed algorithm plan in `docs/04-projects/useless_taper_analog_implementation_roadmap.md`.
   - [x] Add persistent C++/Max module state and message/snapshot wiring for Color, Transport Physics, Wow/Flutter, Generation Loss, and Noise/Wear, with no DSP behavior yet.
   - [x] Add visible Max UI toggle controls for Color, Transport Physics, Wow/Flutter, Generation Loss, and Noise/Wear.
   - [x] Add source analog metadata fields for generation, seed, recorded speed, and printed analog flags, with project serialization and undo/redo source-state coverage.
   - [x] Add deterministic source seed derivation and lineage policy for generated/printed sources; new printed flags are intentionally deferred until audible DSP writes them.
   - [x] Add `TapePathContext` and central head-position hook before DSP modules.
   - [x] Implement C++/Max Transport Physics as actual tape speed slew for play/stop/reverse/varispeed.
   - [ ] Implement C++/Max Wow/Flutter as deterministic head-position/read-time modulation, not a chorus insert.
   - [ ] Implement C++/Max Color as a documented reduced tape record/playback path.
   - [ ] Implement C++/Max Generation Loss as print-stage behavior for committed operations.
   - [ ] Implement C++/Max Noise/Wear after the core tape path is believable.
   - [ ] Manual Max validation that module state saves/loads and each toggle has the intended audible/behavioral scope.

7. Chop tied to the grid.
   - [ ] Define C++/Max chop transport state and repeat length from active tape grid.
   - [ ] Implement Chop as performance playback behavior first, not destructive editing.
   - [ ] Max UI control for Chop with visible active state.
   - [ ] Manual Max validation while playing, looping, reversed, and at non-1x speed.

8. Manual tape control.
   - [ ] Rec-arm mode: record armed while tape moves manually by scrub/crank-like control.
   - [ ] Manual Max validation of recording and playback with manual tape movement.

9. Loop and performance tricks.
   - [ ] Loop in trick.
   - [ ] Loop out trick.
   - [ ] Loop toggle trick.
   - [ ] Break trick distinct from Stop, preserving timing behavior where appropriate.
   - [ ] Reverse trick while rolling, separate from destructive region reverse.
   - [ ] Memo 1 / Memo 2 capture and recall for transport, loop, mixer, tape trick state, active track, and selected tape.

## Open Product Questions

These are the active topics that still need discussion or deeper design before they become implementation tasks.

1. Export and stem workflow.
   - First file format: WAV only, or WAV plus AIFF.
   - Export range: recorded content, full tape, loop range, or selected region.
   - Stem semantics: raw tracks, mixer-applied tracks, or both.
   - Naming and destination: folder export for T1-T4 plus mix, or separate explicit save dialogs.

2. Stereo mix versus album print.
   - Offline stereo mix/export can be deterministic and fast.
   - Realtime album print should capture live speed, reverse, loop tricks, Chop, Break, and manual gestures.
   - Decide whether album print is only a file export or can become committed tape material.

3. Tape browser and tape switching.
   - Current core supports 8 tape slots, per-tape loop/grid/mixer/name/style, new tape, erase tape, and restore.
   - Product UI still needs slot selection, names, active slot feedback, and clear behavior for unsaved changes.

4. Analog module architecture.
   - Confirm monitor-only versus print/record behavior for Color, Transport Physics, Wow/Flutter, Generation Loss, and Noise/Wear.
   - Confirm whether Transport Physics should stay optional or become the default transport once validated.
   - Define source analog metadata and deterministic seeds before adding audible DSP.

5. Performance controls.
   - Chop repeat length should likely come from the active grid, but the exact control surface is still open.
   - Break must be distinct from Stop, especially with loop and optional transport physics.
   - Memo 1 / Memo 2 need a precise recall scope and behavior for abrupt versus slewed changes.

6. Host and control integration.
   - Decide clock ownership: internal tape transport first, host-follow mode, or hybrid.
   - Decide first external mappings for MIDI/key control.

## Functions To Deepen

These are functions/features that exist as roadmap intent, partial core behavior, or product direction, but still need functional design before production implementation.

1. Export / stems / mixdown.
   - Define Max-facing command names and file-writing behavior.
   - Decide export range: recorded content, full tape, loop range, selected region, or multiple commands.
   - Decide stem semantics: raw track audio, mixer-applied stems, mute/solo-aware stems, or separate modes.
   - Decide folder/file naming and error/status reporting.

2. Album print.
   - Decide whether album print is offline render, realtime capture, committed tape material, or a separate mode.
   - Define how album print captures live transport speed, reverse, loop changes, Chop, Break, and manual gestures.
   - Define whether album print should be undoable if committed back into the tape engine.

3. Tape browser.
   - Define UI for the 8 existing tape slots.
   - Define slot names, new tape, erase tape, active slot feedback, and unsaved-change behavior.
   - Decide whether tape browser lives in the main patcher or a secondary panel.

4. Analog modules.
   - Define exact audible/behavioral scope of Color, Transport Physics, Wow/Flutter, Generation Loss, and Noise/Wear.
   - Separate monitor path, record path, playback path, and print/generation path behavior.
   - Define saved state, source analog metadata, deterministic seeds, and validation tests before adding DSP.

5. Chop.
   - Define repeat divisions from the active grid.
   - Define phase behavior when transport is looped, reversed, varispeeded, or scrubbed.
   - Decide whether Chop is live-only first and whether a later print path commits it to tape.

6. Manual tape control / rec-arm.
   - Define recording while tape movement is controlled by scrub/crank gestures.
   - Define input monitoring, playhead ownership, interpolation quality, and undo boundaries.
   - Decide whether manual movement can be captured by album print.

7. Loop tricks.
   - Define Loop In, Loop Out, and Loop Toggle as performance actions distinct from normal loop editing.
   - Define timing rules with grid, Chop, reverse, varispeed, and Transport Physics.
   - Decide whether loop tricks can be printed or only performed live.

8. Break.
   - Define how Break differs from Stop.
   - Decide whether the playhead keeps logical timing while audio is interrupted.
   - Define resume behavior and optional Transport Physics ramping.

9. Reverse trick while rolling.
   - Keep this distinct from destructive `reverse_region`.
   - Define whether live reverse toggles instantly, ramps, or follows Transport Physics.
   - Decide whether reverse trick movement can be captured by resample/album print.

10. Memo 1 / Memo 2.
   - Define captured state: transport speed/direction, loop, mixer, tape trick state, active track, selected tape, and possibly grid.
   - Define recall timing: instant, slewed, quantized, or mode-dependent.
   - Define whether memo recall creates undo history or is performance-only state.

11. Host sync and external control.
   - Define clock ownership between internal tape transport and host transport.
   - Define behavior for host play, stop, continue, tempo changes, and song-position jumps.
   - Define first MIDI/key mappings for transport, reverse, loop, grid jump, and tape tricks.

12. Count-in and metronome.
   - Define click generation, routing, level, and whether it is saved.
   - Define alignment between count-in, active grid, and actual record start.
   - Decide whether count-in follows internal grid or host tempo when synced.

13. Disk-backed storage.
   - Decide when in-memory source storage becomes insufficient.
   - Define whether long projects use Max/host-managed buffers, project-local audio files, or a custom disk-backed source store.
   - Define save/load migration rules before this affects the project byte container.

14. Dual Tape Mode.
   - Deepen the idea of splitting T1+T2 and T3+T4 into two tape recorders: Machine A and Machine B.
   - Define whether each machine has independent playhead, speed, reverse, loop, grid, record state, and tape tricks.
   - Define sync, resync, drift, and cross-machine Resample operations.
   - Define UI grouping for two machines while preserving the physical tape-machine model.
   - Decide how undo, save/load, bounce, resample, export, and album print behave across two machines.

15. Drift Head / Loose Heads.
   - Define small per-track or per-machine head drift, phase drift, micro-speed differences, head spread, and stable seeds.
   - Separate nondestructive Live Drift from committed Drift Print.
   - Decide whether drift belongs inside the normal machine, Dual Tape Mode, or a separate product mode.

16. Fragment Head / Micro-Splice Head.
   - Define an alternate tape head that reads tiny fragments around the playhead.
   - Define amount, size, scatter, freeze, reverse, live behavior, and print behavior.
   - Keep the model framed as tape/head/micro-splice behavior, not as a generic granular insert effect.

17. Product mode framing.
   - Deepen whether the long-term product has modes such as Machine, Drift, Dual, and Fragment.
   - Define what makes a concept mature enough to become a product mode.
   - Define compatibility with undo, save/load, export, album print, and Max UI complexity.

## Dual Tape Mode Roadmap

Purpose: evolve Dual Tape Mode from a safe prototype into a product-grade two-machine tape workflow. The guiding model is:

```text
Machine A = T1 + T2
Machine B = T3 + T4
```

Dual Tape Mode must feel like two tape recorders, not four independent DAW tracks. It should preserve the existing single-machine 4-track workflow until explicitly enabled.

Implementation order rule:

```text
1. Specify the Dual Tape behavior for the next version.
2. Implement and test it first in the pure JS engine oracle.
3. Export golden fixtures for the agreed behavior.
4. Port to C++ only after JS behavior is stable.
5. Add thin Max UI/message wiring only after C++ parity passes.
```

Do not implement Dual Tape Mode directly in C++ first. Dual Mode changes the shared-playhead invariant, so JS must define the behavior before the realtime/product core adopts it.

### Dual Tape v0: Model And Playback Prototype

Goal: prove the core model without changing the main Max UI.

- [x] JS oracle: add a mode flag for normal four-track machine versus Dual Tape Mode.
- [x] JS oracle: define two machine groups: A owns tracks 1-2, B owns tracks 3-4.
- [x] JS oracle: give each machine independent playhead, play/stop state, speed, reverse, and loop range.
- [x] Route basic recording through the selected Dual machine transport; keep editing, clipboard, bounce, resample, and export routed through the existing normal mode until explicitly designed.
- [x] JS oracle: mix Machine A and Machine B into the same stereo output.
- [x] JS oracle: add debug snapshots that expose both machine transports.
- [x] Export Dual Tape v0 golden fixtures after the v0 render cases are finalized.
- [x] Port Dual Tape v0 state/playback/snapshot to C++ after JS behavior is stable.

Automatic tests:

- [x] JS model test: enabling Dual Mode preserves normal transport behavior.
- [x] JS model test: Machine A playback advances only A playhead; Machine B playback advances only B playhead.
- [x] JS model test: A and B can play at different speeds and directions.
- [x] JS model test: A and B loop independently.
- [x] JS model test: normal four-track mode behavior is unchanged when Dual Mode is off.
- [x] JS model test: Dual render mixes Machine A and Machine B track groups.
- [x] JS model test: Dual render uses each machine loop range.
- [x] JS model test: Dual Mode serializes and restores machine state.
- [x] C++ test: snapshot exposes independent A/B transport state.
- [x] C++ test: realtime playback block mixes A+B without advancing stopped machines.
- [x] Golden fixture: basic A/B independent playback parity between JS and C++.

Manual Max tests:

- [x] Temporary diagnostic messages can start/stop A and B separately.
- [x] Record/import simple material on T1/T3 in normal mode, enable Dual Mode, verify A and B play independently.
- [x] Verify A and B different speed/reverse settings are audible.
- [x] Disable Dual Mode and verify normal four-track transport still works.

### Dual Tape v1: Recording And Basic UI

Goal: make Dual Mode usable as two recorders.

- [x] Add active machine selection: A or B via current track/machine focus and visible machine playhead controls.
- [x] Route recording to the active machine's active track within its two-track group.
- [x] Define track selection inside a machine through existing T1/T2 and T3/T4 track selection; current UX is accepted for v1.
- [x] Add minimal Max UI feedback for A/B playheads, play state, speed, reverse, and loop.
- [x] Decide whether the main timeline shows two playheads or visually grouped machine lanes: Dual Mode hides the global playhead, shows separate A/B playheads, and groups T1+T2 / T3+T4 with left-side machine brackets.
- [x] Wire Max JSUI Dual loop bars so the top bar controls Machine A loop and the middle bar controls Machine B loop.
- [x] Make global Play/Stop/Speed/Reverse control both machines when Dual Mode is enabled, while Tape A/B controls remain local.
- [x] When Dual Mode is enabled from normal mode, inherit the current normal transport speed and reverse state immediately.
- [x] Keep local A/B reverse state independent from global reverse state; turning global reverse off must not clear a still-enabled per-tape reverse.
- [x] Route grid jump, split, and drop through the last moved visible A/B machine playhead in Dual Mode instead of the hidden global playhead or only the active track.
- [x] Make grid jump snap to the previous/next selected grid-division line in normal and Dual Mode instead of preserving the current offset between grid lines.
- [x] Make general Stop and per-machine Stop rewind A/B playheads to the start on the second press in Dual Mode.
- [x] Add Dual Mode scrub preview from the active machine group while dragging A/B playheads.
- [x] Save/load Dual Mode transport state.

Automatic tests:

- [x] JS model test: recording on Machine A cannot create material on T3/T4.
- [x] JS model test: recording on Machine B cannot create material on T1/T2.
- [x] JS model test: recording follows the selected machine transport and machine loop.
- [x] C++ test: record/playback on A and B are isolated.
- [x] JS/C++ tests: global Play/Stop/Speed/Reverse control both machines in Dual Mode.
- [x] JS/C++ tests: enabling Dual Mode while normal reverse/speed is active applies that state to both machines immediately.
- [x] JS/C++ tests: grid jump, split, and drop use the last moved visible machine playhead in Dual Mode, even when the active track belongs to the other machine.
- [x] JS/C++ tests: grid jump follows the selected grid division.
- [x] JS/C++ tests: Dual Mode global and per-machine Stop rewind stopped machines on second press.
- [x] JS/C++ tests: per-machine reverse remains active after global reverse is turned off.
- [x] C++ test: project save/load preserves Dual Mode enabled state and A/B transports.
- [x] Fuzz tests include mode toggles, A/B transport changes, and simple record/play operations.

Manual Max tests:

- [x] Record on A track 1 and B track 1 independently.
- [x] Play A while B is stopped, then B while A is stopped, then both together.
- [x] Validate independent reverse and speed controls.
- [x] Save/load a Dual Mode project and verify A/B state returns.

### Dual Tape v2: Sync, Drift, And Machine Relationship

Goal: define why two machines are musically useful.

- [x] Add sync command: align B to A or A to B.
- [x] Add resync command while rolling.
- [x] Simplify exposed UI to resync only; sync remains a lower-level diagnostic command.
- [x] Add optional drift offset between machines, initially as deterministic transport/playhead offset rather than analog head instability.
- [x] Define whether drift is temporary performance state or saved machine state: saved Dual Tape state.
- [x] Define what happens when one machine loops and the other does not: sync/resync/drift are momentary relationship commands. The target position is normalized through the target machine transport; if the target loop is enabled, the calculated position wraps into the target loop, otherwise it clamps to the full tape. After the command, both machines continue independently with their own play/stop/speed/reverse/loop state.

Automatic tests:

- [x] JS/C++ tests: sync aligns target machine playhead to source machine playhead.
- [x] JS/C++ tests: resync while rolling does not corrupt takes or source mappings.
- [x] JS/C++ tests: deterministic drift is repeatable after save/load.
- [x] JS/C++ tests: independent loop boundaries remain valid after sync/resync.

Manual Max tests:

- [ ] Start A, start B offset, sync B to A and verify audible alignment.
- [ ] Let A/B drift, then resync while rolling.
- [ ] Validate looped A against free-running B and free-running A against looped B.

### Multi-track Record Arm

Goal: separate "selected track for editing/navigation" from "track armed for recording" only when the product needs multi-track record.

This is intentionally not part of Dual Tape v1. Current behavior stays simple and tape-like: clicking a track selects it, and record writes to that active track. Record Arm becomes useful when Useless Taper needs simultaneous recording on more than one track.

- [ ] Define record-arm state for T1-T4 that works in normal mode and Dual Mode.
- [ ] Decide UI affordance for armed tracks without making accidental recording more likely.
- [ ] Decide whether a single armed track replaces active-track recording or whether both modes can coexist.
- [ ] Define simultaneous recording semantics for multiple armed tracks in normal mode.
- [ ] Define simultaneous recording semantics in Dual Mode, including T1/T2 on Machine A and T3/T4 on Machine B.
- [ ] Extend the core recording model beyond one active recording if multi-track record is approved.
- [ ] Keep C++ as the source of truth for armed state and recording destinations; Max/JSUI only forwards user intent and renders snapshots.

Automatic tests:

- [ ] JS oracle tests: arming one track records only that track.
- [ ] JS oracle tests: arming multiple tracks records aligned takes on each armed track.
- [ ] JS oracle tests: active track editing can change without changing armed tracks if the final UX chooses that separation.
- [ ] C++ tests: multi-track record creates deterministic take/source metadata and remains undoable.
- [ ] Dual Mode tests: armed T1/T3 records against Machine A/B playheads correctly.

Manual Max tests:

- [ ] Normal mode: arm T1+T2, record once, verify aligned takes.
- [ ] Dual Mode: arm one track per machine and verify each records at its machine playhead.
- [ ] Verify visual arm state is clear and does not conflict with selected track feedback.

### Dual Tape v3: Phase Live Modulation

Goal: turn Phase into a live head/playhead motion system that can be heard directly and captured later through Resample. The earlier Phase Print framing is superseded by the Product Decision: Phase And Resample section.

Product framing:

- [x] Treat Phase as live head/playhead motion, not as random drift, a DAW modulation matrix, an insert effect, or a print-only feature.
- [x] Phase can target Machine A, Machine B, or the normal-mode Resample source read-head.
- [x] The assigned playhead/read-head speed and reverse-gate direction can be modulated; read-offset is represented in state/API but still needs a dedicated live application path.
- [x] Phase does not write audio by itself. Resample captures the resulting motion when committed material is desired.
- [x] Remove A->B/B->A Phase Print as a separate product workflow; those are Resample routing cases with Phase enabled on the source/read path.
- [x] Keep live playback useful first; committed capture is handled by Resample.
- [x] Make every phase process deterministic and saveable so a project recalls the same relationship state.
- [ ] Define how Phase Process coexists with manual sync/resync/drift commands.

Core controls:

- [x] `phase_enable <0|1>`: enable/disable the phase process.
- [x] `phase_assign <normal|A|B>`: playhead/read-head receiving Phase.
- [x] `phase_target <read_offset|read_speed|reverse_gate>`: target selection exists; `read_speed` and `reverse_gate` are behaviorally applied, while live `read_offset` still needs its application path.
- [x] `phase_waveform <sine|triangle|ramp_up|ramp_down|square>`: modulation shape for the read movement.
- [x] `phase_value_a <value>` and `phase_value_b <value>`: two endpoint values for the selected target.
- [x] `phase_cycle_ms <value>` / `phase_rate <value>` / `phase_sync <free|loop>`: cycle timing controls exposed through Max and C++.
- [x] `phase_depth <0..1>`: scales movement between the two endpoint values.
- [ ] `phase_direction <-1|1>`: cycle direction.
- [ ] `phase_return_sync <off|cycle|manual>`: whether the target stays slipped, returns automatically at cycle end, or only returns when commanded.
- [ ] `phase_return_ms <value>`: time used for a smooth return to sync when return is enabled.
- [ ] `phase_reset`: restart the phase cycle from the current sync relationship.
- [ ] `phase_resync`: return the target to the reference immediately or through `phase_return_ms`.
- [ ] No `phase_print` product command. Committing Phase movement should happen through Resample.

Modulation targets:

- [x] v0 oracle target: source read offset in milliseconds. The source machine is read earlier/later according to the selected waveform while the destination writes normally.
- [x] Product target: source read speed. The assigned playhead/read-head speeds up/slows down and can be captured by Resample.
- [x] Product target: reverse gate. Reverse is treated as a transport/read-head direction event pattern, not audio reversal DSP.
- [ ] Later target: source loop start/end slip. Loop boundaries can move as tape-control gestures only after basic phase print behavior is stable.
- [ ] Keep level, pan, filter, and coloration out of Phase Process unless they are later framed as print-stage or mixer automation.

Behavior rules:

- [x] Phase works in normal mode by targeting the normal-mode source/read-head, including Resample capture of read-speed modulation.
- [x] Existing Phase Process requires Dual Tape Mode; this is legacy behavior to relax in the new model.
- [ ] If A and B are not aligned when phase starts, `phase_reset` captures the current source/destination relationship as the zero relationship.
- [x] Phase speed modulation must preserve each machine's normal local/global reverse semantics.
- [x] Phase Process must not silently change recorded take metadata while live-only.
- [x] Existing Phase Print creates new destination source/take material and is undoable.
- [x] Existing Phase Print preserves destination material outside the printed range.
- [x] Existing Phase Print must not re-record the destination machine into itself.
- [x] New model: Resample owns committed source/take creation and undo boundaries.
- [ ] If either machine is stopped, define whether the phase clock pauses, continues internally, or waits for both machines to roll.
- [ ] If the source machine loops, source read offset is normalized through source machine loop rules.
- [ ] If the destination machine loops, destination write position is normalized through destination machine loop rules.
- [ ] Manual `machine_resync` should be able to override the current phase position without corrupting the saved process settings.
- [ ] Disable should restore ordinary Dual Tape transport control without jumping playheads unless the user explicitly resyncs.
- [x] Live Phase intentionally affects the assigned real playhead/read-head. Preview-only virtual heads are legacy Phase Print behavior.

UI rules:

- [ ] Show Phase as a compact modulation panel, not as a print panel. The controls are wired to live Phase, but visible `print` wording and historical `phase-print-*` identifiers still need cleanup.
- [x] Display assignment target, waveform, selected modulation target, value A, value B, cycle/rate, and sync controls.
- [x] Provide one main `PHASE` enable toggle, assignment selector, waveform selector, endpoint controls, and cycle/rate controls.
- [x] Remove the first diagnostic B fast/B slow/off/reset/return controls because they did not expose the intended Phase workflow.
- [ ] Avoid generic open-ended modulation routing in the first UI; keep the first version grounded in "assign Phase to this playhead/read-head".
- [x] Timeline shows live Phase modulation while Phase is active.
- [x] Timeline Phase Print read/write heads are emitted by C++ preview state, not integrated in JSUI.
- [x] Phase Print visualizer is intentionally minimal: no text block, no filled background, just a modulation curve and a moving vertical marker.
- [x] Dual machine loop bars no longer fill the loop range with a green block; loop ranges are drawn as a thin line over the grid.

Relationship to Resample:

- [x] Phase is live by default.
- [x] Resample captures the current Phase movement as committed tape material.
- [x] Resample captures source speed/reverse/phase movement as audio, while target recording remains tape-like and undoable.
- [x] Without Phase enabled, Resample remains a direct source-read-head to target-write-head capture.

Implementation sequence:

Legacy completed items below describe the current provisional Phase Print implementation. Do not extend that workflow except as migration/refactor work toward live Phase plus unified Resample.

- [x] Specify the JS oracle state shape and command names first.
- [x] Implement first experimental phase process in JS as deterministic speed modulation.
- [x] Add JS tests for sync start, phase amount/cycle timing, return-to-sync, pause/stop behavior, loop interaction, save/load, and disable behavior.
- [x] Export golden fixtures for simple forward phase and return-to-sync cases.
- [x] Port the stable behavior to C++ state, transport advance, snapshot, and project serialization.
- [x] Remove Max diagnostic Phase Process messages, snapshot output, JSUI overlay, and run/stop controls after proving that workflow was not product-useful.
- [x] Add JS oracle Phase Print: render source/read machine through read-offset modulation into destination/write machine.
- [x] Add first JS tests for waveform/value A/B behavior, source/destination direction, destination edge preservation, and undo.
- [x] Export golden fixtures for simple Phase Print A -> B and B -> A cases.
- [x] Port Phase Print to C++ only after JS behavior is stable.
- [x] Add first Max command/buttons only after C++ parity passes.
- [x] Replace the first preset buttons with first Phase Print controls for waveform, value A/B, cycle, and depth.
- [ ] Do not add new Phase Print UI polish unless it directly supports migration to Resample.
- [x] Add JSUI Phase Print waveform visualizer with moving modulation marker.
- [x] Convert Max Phase Print A>B/B>A into toggle-style print: first press starts visual/source-destination motion, second press commits the printed take.
- [x] Switch the first Max Phase Print preset from read-offset to read-speed modulation, initially 0.75x -> 1.25x over 8 seconds.
- [x] Promote `PhasePrintTarget` to JS oracle/export fixtures for read-speed parity, not only Max/C++ exploratory behavior.
- [x] Keep Max Phase Print runtime/view state separate from diagnostic Phase Process state, with JSUI timing driven by C++ runtime elapsed time.
- [x] Add first real Max UI controls for waveform, value A/B, cycle, depth, source/destination, and print toggle state instead of fixed message presets.
- [x] Move active Phase Print preview ownership into C++ snapshots: elapsed samples, source read sample, destination write sample, target, waveform, values, cycle, and depth.
- [x] Keep the audio-thread preview advance lightweight by updating C++ preview state directly and rebuilding UI snapshots only when the UI polls.
- [x] Add explicit Max Phase assignment selection for normal/A/B.
- [x] Replace committed `PRINT` controls with Resample capture, so live motion and committed result share one capture model. Remaining `print` text is UI cleanup, not the active command path.
- [x] Decide whether active Phase Print should always move both machine playheads or only show a virtual read/write head overlay: use virtual read/write heads for now, because print preview must not fight normal machine transport state.

Automatic tests:

- [x] JS tests: Phase Process requires Dual Tape Mode.
- [x] JS tests: experimental target machine accumulates the requested phase amount over the requested cycle time.
- [x] JS tests: experimental positive and negative slip directions produce opposite offsets.
- [x] JS tests: return-to-sync restores the target relationship without mutating takes.
- [x] JS/C++ tests: save/load preserves phase settings and deterministic progress state.
- [x] JS/C++ tests: phase behavior respects machine loops.
- [x] Golden fixture: A/B phase playback parity for simple forward and return-cycle cases.
- [x] JS tests: Phase Print A -> B writes processed A material into B.
- [x] JS tests: Phase Print B -> A writes processed B material into A.
- [x] JS tests: triangle read-offset waveform moves between value A and value B deterministically.
- [x] JS tests: destination edge material is preserved.
- [x] JS/C++ tests: undo/redo restores pre-print and post-print layouts/audio.
- [x] C++ tests: Phase Print preview begin/update/advance/clear emits deterministic read/write heads without relying on JSUI integration.

Manual Max tests:

- [x] Validate live Phase assignment in normal mode and Dual Mode in Max.
- [x] Validate Resample captures Phase movement from source/read-head into target/write-head.
- [x] Validate undo/redo after Resample capture with Phase enabled.
- [x] Validate save/load after Resample capture with Phase-derived material.

### Dual Tape v4: Cross-Machine Resample

Goal: make two machines capturable through the same Resample operation, not a separate Print verb.

- [x] Define Resample A to B and Resample B to A as source/target cases of the general Resample operation.
- [x] Define whether cross-machine Resample targets one selected destination track or both tracks of the target machine: selected target track determines the target machine and destination track.
- [x] Cross-machine Resample captures source machine speed/reverse state without requiring Phase modulation.
- [x] Reframe Phase Print: Phase first modulates live playhead movement; Resample captures that live behavior when Phase is enabled on the source/read path.
- [x] Preserve destination material outside the printed span.
- [x] Make committed capture undoable.
- [x] Remove duplicate product framing between Print and Resample in the command path. Remaining visible wording is UI cleanup.

### Transfer Semantics: Bounce And Resample

Goal: make capture operations distinct enough that the UI does not expose duplicate verbs.

- [x] Bounce is offline/deterministic: render selected source tracks over a fixed range into the target track using committed tape state, without live gestures.
- [x] Resample is realtime capture: write to the target track at normal recording/write speed while selected source tracks or source machine are read through an independently controllable source read-head.
- [x] Normal-mode Resample: user selects one target track, starts Resample, then source tracks share one source read-head that can be grabbed, scrubbed, slowed/sped up, reversed, and phase-modulated.
- [x] During normal-mode Resample, the target write-head is visually and engine-wise independent from the source read-head and continues at normal recording speed.
- [x] Dual-mode Resample: selected target track determines the target machine; source tracks may only come from one machine and must not span A and B in one resample pass.
- [x] Cross-machine Resample captures source machine speed/reverse/Phase into committed material on the selected target track.
- [ ] Define target monitoring, overdub replacement, undo boundary, loop range, and stop/commit behavior for realtime Resample.

Automatic tests:

- [x] JS/C++ tests: Resample A to B renders A audio into B destination track/range.
- [x] JS/C++ tests: Resample B to A preserves target edge material.
- [x] JS/C++ tests: resample captures source reverse/speed/phase process state.
- [x] JS/C++ tests: undo/redo restores pre-resample and post-resample layouts/audio.
- [x] Golden fixture: cross-machine resample parity for simple speed/reverse/phase cases.

Manual Max tests:

- [ ] Resample A into B and verify waveform/audio result.
- [ ] Resample B into A over existing target material and verify edge preservation.
- [ ] Undo/redo printed machine transfer.
- [ ] Save/load after resample and verify rendered material persists.

### Dual Tape v5: Editing, Clipboard, Export, And Album Print

Goal: integrate Dual Mode with the rest of the product.

- [ ] Define whether selection can span both machines.
- [ ] Define lift/drop behavior within one machine and across machines.
- [ ] Define join/reverse/normalize/gain behavior in Dual Mode.
- [ ] Define stems export for Machine A and Machine B.
- [ ] Define stereo export while A/B have independent playheads.
- [ ] Define album print capture of A/B machine performance.
- [ ] Define UI status/error feedback for invalid cross-machine operations.

Automatic tests:

- [ ] JS/C++ tests: single-machine edits work with A/B independent transports.
- [ ] JS/C++ tests: invalid cross-machine edits fail without mutation.
- [ ] JS/C++ tests: allowed cross-machine drop/print operations preserve source/tape mapping.
- [ ] JS/C++ tests: export stems/mix are deterministic with independent A/B playheads.
- [ ] JS/C++ tests: album print captures A/B transport changes when that feature exists.

Manual Max tests:

- [ ] Select/edit material in A without affecting B.
- [ ] Select/edit material in B without affecting A.
- [ ] Attempt invalid cross-machine edits and verify readable feedback.
- [ ] Export A/B stems and stereo mix from a Dual Mode project.
- [ ] Album-print a short A/B performance if album print exists.

### Dual Tape vFinal: Product Readiness

Goal: Dual Mode is no longer a tech demo.

- [ ] Dual Mode has a clear UI entry/exit that does not surprise normal four-track users.
- [ ] The timeline clearly communicates two machines, two playheads, and grouped tracks.
- [ ] Save/load, undo/redo, export, print, and package install all work in Dual Mode.
- [ ] Manual validation covers normal mode after Dual Mode sessions to catch regressions.
- [ ] Documentation explains Dual Mode as two tape machines, not independent clip launching.

Automatic regression suite:

- [x] Full JS engine tests pass with Dual Mode tests included.
- [x] JS fuzz includes normal mode and Dual Mode transitions.
- [ ] C++ smoke tests cover A/B transport, record, save/load, edit-playhead routing, print, and export.
- [ ] Golden fixtures cover at least one normal project and one Dual Mode project.
- [x] Max external builds after current Dual Mode message additions.

Manual release checklist:

- [ ] New empty project in normal mode.
- [ ] Existing normal project loaded after Dual Mode code changes.
- [x] Dual Mode recording on A and B.
- [x] Independent A/B playback with speed, reverse, and loop.
- [ ] Sync/resync/drift if enabled.
- [ ] Cross-machine Resample if enabled.
- [ ] Save/load Dual project.
- [ ] Export Dual project.
- [ ] Disable Dual Mode and confirm normal four-track workflow still behaves correctly.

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
- [x] C++ recording preview waveform uses the committed take orientation during reverse recording.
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
- [x] User-facing C++/Max audio import.
- [x] Pure JS export four tape tracks.
- [x] Pure JS trim exported tape tracks to actual recorded content length.
- [x] Core single-track and all-track export behavior is covered by automatic tests.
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
- [x] Add persistent C++/Max module state and message/snapshot wiring for Color, Transport Physics, Wow/Flutter, Generation Loss, and Noise/Wear, with no DSP behavior yet.
- [x] Add visible Max UI toggle controls for Color, Transport Physics, Wow/Flutter, Generation Loss, and Noise/Wear.
- [x] Implement Transport Physics as internal actual-speed slew for play/stop/reverse/varispeed target changes, with separate motor latch and residual tape-motion state while varispeed remains the only user-facing speed control.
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
Every non-standard tape process should be performable live and capturable as committed tape material through Resample.
```

### Drift Head / Loose Heads

- [ ] Explore track/head drift as physical instability inside the existing four-track machine.
- [ ] Preserve one global tape identity while allowing small per-track read offsets, slow phase drift, and micro-speed differences.
- [ ] Define parameters: Drift Amount, Head Spread, Drift Rate, Speed Spread, Stable Seed, Live/Resample capture.
- [ ] Design Live Drift as nondestructive playback behavior.
- [ ] Design Drift capture as a committed Resample pass onto tape material.
- [ ] Avoid exposing this as generic async code or four unrelated independent loopers.

### Dual Tape Mode

- [ ] Explore Dual Tape Mode as the mature version of async: T1+T2 become Machine A, T3+T4 become Machine B.
- [ ] Define independent A/B playheads, speed, reverse, and loop state.
- [ ] Define A/B operations: Sync B to A, deterministic offset/drift, Phase Process, Resample A to B, Resample B to A.
- [ ] Treat Phase Process as intentional phasing between two tape machines, with amount, cycle time, slip direction, and return-to-sync controls.
- [ ] Design timeline UI for two machines: grouped T1-T2 and T3-T4, primary/secondary playheads, and clear active-machine feedback.
- [ ] Decide how undo, save/load, bounce/resample, and selection behave in Dual mode.
- [ ] Avoid making all four tracks fully independent unless a physical-machine explanation exists.

### Fragment Head / Micro-Splice Head

- [ ] Explore Fragment Head as an alternate tape head that reads micro-fragments around the playhead.
- [ ] Frame this as automatic micro-splicing/tiny tape-loop behavior, not a generic granular plugin.
- [ ] Define minimal parameters: Amount, Size, Scatter, Freeze, Reverse, Resample capture.
- [ ] Design Fragment Live as nondestructive playback behavior on a track or machine.
- [ ] Design Fragment capture as committed tape material rendered into a new take through Resample.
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
