# Project State

Start here in every new chat.

## Current Goal

Build Useless Taper.

The target is a tape machine with:

- 4 tape tracks on one shared timeline;
- takes/clips as first-class objects;
- destructive recording behavior;
- lift/drop/split/join editing;
- loop in/out;
- reverse and varispeed as transport behavior;
- later bounce/resample and album-style mixdown.

## Source Of Truth

Read these project docs first:

```text
PROJECT_STATE.md
docs/04-projects/useless_taper_engine_spec.md
docs/04-projects/useless_taper_roadmap.md
docs/04-projects/useless_taper_analog_tape_modules.md
docs/04-projects/useless_taper_cpp_max_implementation_plan.md
```

Use this only as supporting reference:

```text
docs/04-projects/useless_taper_reference_research.md
docs/04-projects/useless_taper_reference_notes.md
```

## Technical Direction

The engine must be designed around a four-track tape model:

```text
transport playhead
  -> shared tape timeline
  -> 4 tracks
  -> take/clip metadata
  -> audio source storage
```

Engine and visual interface are separated by a command/state contract:

```text
UI command -> engine -> state snapshot/events -> UI render
```

The visual layer renders engine state only. It must not maintain its own take model.

Portability rule for UI work:

```text
C++ owns behavior and audio: transport, record/play/stop, seek, scrub audio, active track, selection, edit commands, snapshots.
Portable JS may own view/input math: timeline layout, x-to-sample mapping, lane hit-testing, visual hit-testing.
Max owns only temporary client wiring: adc/ezdac, buttons, JSUI drawing, and forwarding commands to C++.
```

Do not hide durable product behavior inside `.maxpat` patch wiring.

A take is metadata that points to audio:

```text
takeId
trackIndex
timelineStart
length
sourceStart
sourceLength
sourceId
sourceLengthSamples
gain
pan
fadeIn
fadeOut
active
```

Audio samples should not be moved around casually. Editing should change take metadata first. Rendering audio is allowed when tape behavior requires committed audio, such as overdub, join, merge drop, bounce, or resample.

## First Implementation Target

The first pure JS engine has started.

Current pure JS implemented files:

```text
src/useless_taper_engine/errors.js
src/useless_taper_engine/schema.js
src/useless_taper_engine/engine.js
src/useless_taper_engine/index.js
tools/run_useless_taper_engine_tests.js
tools/run_useless_taper_fuzz_tests.js
tools/run_all_tests.sh
```

Current C++ core scaffold files:

```text
include/useless_taper_core/engine.hpp
src/useless_taper_core/engine.cpp
tools/cpp_tests/core_smoke_test.cpp
tools/cpp_tests/golden_fixture_parity_test.cpp
tools/run_useless_taper_cpp_tests.sh
tools/export_useless_taper_golden_fixtures.js
fixtures/useless_taper_core_golden.json
max/README.md
max/CMakeLists.txt
max/externals/useless_taper_tilde.cpp
max/patchers/useless_taper_timeline.js
max/patchers/useless_taper_ui_v0.maxpat
max/package-info.json
max/old
vendor/max-sdk
```

The C++ core scaffold currently proves:

- fixed constants for 4 tracks, 8 tapes, 512 takes, 512 sources;
- empty engine snapshot;
- append-only stereo source pool;
- source creation;
- take creation;
- same-track overlap rejection;
- different-track overlap allowed;
- source range validation;
- JS-compatible interpolated source/tape-time mapping;
- gap silence;
- offline track rendering;
- offline 4-track mix rendering;
- track level/pan/mute/solo state;
- loop playhead wrap.
- realtime-shape playback block API writes into caller-provided stereo buffers;
- playback block advances the shared playhead;
- playback block stops at tape end when loop is disabled;
- playback block wraps and keeps playing when loop is enabled;
- C++ record first take on empty tape;
- C++ recording appends input blocks directly to source pool;
- C++ recording supports multiple input blocks and mono input duplication;
- C++ zero-length recording is rejected;
- C++ reverse recording follows transport direction, writes audio backward onto the tape timeline, and clamps at tape start instead of creating negative takes;
- C++ varispeed recording preserves recorded source audio and creates source/tape-time mapping through `sourceLengthSamples` instead of destructively stretching empty-tape recordings;
- C++/Max recording supports changing reverse and speed while recording. Dynamic transport changes are committed as one rendered region using timeline-to-source interpolation, avoiding micro-regions and rounded-sample varispeed glitches.
- C++ recording over existing takes commits a destructive overdub at stop;
- C++ overdub renders old track audio plus input into a new source/take;
- C++ overdub splits covered source-contiguous material around the printed region;
- C++ undo/redo restores overdub layout/audio.
- C++ loop record v1 wraps input into the loop range and commits accumulated passes at stop;
- C++ loop record can overdub existing loop material and undo restores the prior tape state.
- C++ select take;
- C++ split selected take at playhead using metadata/source-time mapping;
- C++ lift selected take/selection to clipboard;
- C++ drop clipboard at playhead and advance playhead;
- C++ drop can destructively replace covered material while preserving edge pieces;
- C++ merge drop prints clipboard audio additively onto the active target track;
- C++ merge drop preserves target material outside the printed span and avoids duplicated/compressed target audio;
- C++ join source-contiguous adjacent takes by metadata;
- C++ join of adjacent non-contiguous takes renders the range into a committed source/take;
- C++ rendered join is undoable/redoable.
- C++ bounded undo/redo delta stack with 7 levels;
- C++ undo/redo covers record first take, split, lift, drop, and metadata join;
- C++ redo is invalidated by a new destructive delta.
- Max external scaffold `useless.taper~` wraps the C++ core behind message methods and an MSP `dsp64` perform hook;
- Max scaffold routes `play`, `stop`, `seek`, `loop`, `record_start`, `record_stop`, `split`, `lift`, `drop`, `join`, `undo`, and `redo`;
- Max scaffold keeps non-trivial C++ state behind a heap-allocated state pointer, not embedded directly in Max object memory;
- Max SDK is cloned recursively under `vendor/max-sdk`.
- Max scaffold builds locally to `build/max/externals/useless.taper~.mxo`.
- C++ exposes a bounded `UiSnapshot` with transport, loop, mixer, takes, clipboard, and undo/redo flags.
- Max external exposes `snapshot` and emits `transport`, `loop`, `undo`, `clipboard`, `take`, and `snapshot_done` messages from a data outlet.
- Max smoke patch routes snapshot output to `print useless_taper_snapshot`.
- Max UI v0 patcher has microphone input, hidden auto-starting `ezdac~` plus `adstatus switch` output, contextual stop/rewind, basic transport/edit buttons, hidden snapshot polling for the timeline, and no visible diagnostic state fields.
- Max UI v0 record/play/stop has been manually validated in Max with microphone input.
- Max UI v0 patcher has a minimal JSUI timeline renderer fed only by engine snapshots: 4 lanes, take rectangles, playhead, active track, and selected-take highlight.
- Max UI v0 exposes active track selection for T1-T4; C++ record uses the current active track.
- Max UI v0 timeline supports click/drag scrub to seek the C++ playhead; C++ holds playback at the scrubbed sample and emits preview audio while dragging.
- Max external exposes `select <takeId>` so the timeline can select a take without owning edit state.
- Max UI v0 timeline supports clicking a take rectangle to select it through the C++ `select` command.
- Max UI v0 timeline draws bounded waveform silhouettes for takes from C++ snapshot peak data. Normal regions are light tape-colored waveform regions instead of blue blocks; selected regions use a red outline drawn in a final overlay pass so it stays above adjacent regions.
- Max UI v0 timeline draws a lightweight live waveform preview while recording, fed by bounded peak data from the Max external rather than raw audio in JSUI.
- C++/Max exposes `bounce` and `resample` as target-track transfer modes. The active track at button press becomes the destination; T1-T4 lane selectors then arm one or more source tracks, excluding the target; confirming the same button prints/records the selected internal mix.
- C++/Max `stop` cancels Bounce/Resample while source selection or confirm is armed; during active Resample recording it commits the recorded print.
- C++ `bounceToTrack` renders a selected source-track mask into the target track over the loop range when loop is enabled, otherwise from the playhead to recorded content end, replacing covered target material while preserving edge pieces and supporting undo.
- C++/Max resample records the selected internal source-track mix into the active target track in realtime, replacing covered target material instead of adding the old target back into the print.
- C++/Max resample now prints the destination forward at normal recording rate while source playback speed/direction are captured separately, so reverse and speed moves are recorded as audio content rather than remapping the printed target region.
- Max UI v0 draws bounce/resample target/source state in the timeline lane selectors; Bounce/Resample themselves are standard Max message buttons like the other transport/edit controls.
- Max UI v0 Bounce and Resample have been manually validated in Max: both print audible audio and render waveform regions correctly.
- C++ exposes portable `ProjectData` export/restore API for durable save/restore outside Max. The project data includes format version, sample rate, tape length, stopped transport state, mixer, source audio, and take metadata.
- C++ project restore validates version, counts, transport, mixer, source audio consistency, take source ranges, duplicate ids, selected take reference, and same-track overlaps before mutating the engine.
- C++ project restore is covered by round-trip render parity and invalid-restore rollback tests.
- C++ exposes portable project byte export/restore over the same `ProjectData` schema. The byte container uses an explicit magic/version header and little-endian primitive fields, and corrupted/truncated byte streams are rejected before engine mutation.
- Max external exposes `save <path>` and `load <path>` as thin file I/O around the portable C++ project byte container. Max does not own the project schema or restore validation. File I/O uses Max `path_frompathname`, `path_createsysfile`, `path_opensysfile`, and `sysfile_*` APIs so Max-style paths such as `Macintosh HD:/Users/...` work.
- C++/Max supports cumulative region selection across tracks via `select_toggle <takeId>`.
- C++ `join` now requires two or more selected regions on the same track. Selected regions must be adjacent on the timeline; source-contiguous selections merge by metadata, otherwise the selected span is rendered into one region.
- C++ `lift` uses the current selection set, including multitrack selections. Multiple selected regions are lifted together into a clipboard that preserves relative gaps; `drop` recreates the selected regions on the active track and advances to the clipboard range end.
- C++ drop places the clipboard on the current active track, so lifted audio can be moved across tracks by selecting T1-T4 before Drop. If dropped over existing regions, drop performs destructive tape replace: covered material is removed, edge pieces are preserved, and inserted regions replace the covered span.
- C++/Max `merge_drop` prints clipboard audio additively onto the active target track, preserves gaps in the clipboard range, preserves target material outside the printed span, and avoids duplicated/compressed audio before the playhead.
- C++/Max edited edges use short automatic fades on split/lift/drop/join/record/merge boundaries to reduce clicks.
- C++/Max exposes `slide <deltaSamples>` for selected regions. Sliding keeps selected regions on their track and clamps against tape start/end and neighboring unselected regions, matching OP-1-style slide interference limits.
- C++/Max slide gestures use `slide_begin`/`slide_end`, so one drag becomes one undo step and does not move the playhead.
- C++/Max exposes `reverse_region` for selected regions/takes on one track. A single selected region is rendered to one reversed committed source/take; multiple selected regions are reversed independently without joining gaps; multitrack selections are rejected; undo/redo is supported. If a newly recorded take is only selected via `selectedTakeId`, `reverse_region` uses that as a fallback.
- C++ exposes product-ready selected-region gain and normalize operations. `applyGainToSelectedTake` and `normalizeSelectedTake` render the selected single-track span into committed audio, preserve surrounding edge pieces, select the new rendered take, reject multitrack/silent invalid cases, and support undo/redo.
- C++ exposes direct track mixer setters for level, pan, mute, and solo. Track level rejects negative/non-finite values, pan clamps to `[-1, 1]`, and mix rendering applies the resulting mixer state.
- Max external exposes `normalize_region`, `gain_region`, `track_level`, `track_pan`, `track_mute`, and `track_solo`. Max UI v0 has one Normalize command for the selected region plus per-track level/pan encoders and mute toggles.
- C++/Max exposes reverse transport direction through `reverse <0|1>` and `direction <-1|1>`.
- C++/Max exposes continuous transport speed through `speed <value>`.
- C++/Max exposes per-tape grid metadata through `grid <bpm> <beatsPerBar> <mode>`, bar movement through `jump_grid <steps> 2`, and selected-region grid splitting through `split_grid <denominator>` for musical divisions up to `1/64`. Grid split is one undo step.
- Max UI v0 has basic BPM, beats-per-bar, division, previous/next bar, and split-grid controls. The timeline always renders the tempo ruler above the tracks and reveals finer subdivisions as zoom increases.
- C++ realtime playback uses a fractional internal playhead and interpolated mix reads for continuous varispeed.
- C++/Max reverse and varispeed recording have been manually validated in Max, including changing reverse/speed while recording.
- Max UI v0 has reverse toggle and an official `live.dial` speed encoder. The dial uses a wide continuous float range from `-100` to `100`, centers at `0`, maps left to slower playback and right to faster playback, then sends `speed <float>` to the C++ external.
- Max UI v0 reverse playback and continuous varispeed playback have been manually validated in Max.
- DAW-style edge resize/trim for regions is intentionally out of scope. Region length changes should use tape-style split, lift, drop, join, and destructive record.
- Max timeline viewport no longer auto-zooms to content. It uses a stable sample viewport; vertical wheel/trackpad scroll zooms around the pointer and horizontal scroll pans left/right.
- Max timeline uses the OP-1-inspired dark palette: black background, muted tape lanes, cream labels/playhead, blue normal regions, red/orange selected regions, and copper loop markers.
- Max timeline clips offscreen regions/loop bars to the visible viewport, centers T1-T4 labels in their boxes, and uses a left/right loop switch where on is right.
- Max UI v0 shows selected takes, active track, and clipboard-valid feedback from engine snapshots.
- Max UI v0 draws the C++ loop range in a thin top timeline bar; the left toggle enables/disables loop, dragging empty bar creates a range, dragging loop body moves it, and dragging range edges resizes it.
- Max UI v0 `reverse_region` has been manually validated in Max: record, select, reverse, play, undo, redo, save, and load.
- Max UI v0 grid workflow has been manually validated in Max: grid visibility, bar navigation, division selector, grid split, undo, and reverse after grid split.
- C++ exposes `importAudioToTrack` for user-facing audio import: it creates a source/take at the target track and playhead, can replace covered material while preserving edge pieces, selects the imported take, advances the playhead, and supports undo.
- C++ has a portable `loadAudioFileAsStereo` file loader backed by vendored `miniaudio`; it decodes WAV, FLAC, and MP3 to stereo float audio at the engine sample rate.
- Max external exposes `import_audio <path>` as the product import path. Max resolves the chosen file path, then C++ decodes and imports the audio. `import_buffer <buffer~ name>` remains only as a legacy/dev bridge.
- Max UI v0 has an Import button that opens an audio file and sends `import_audio <path>` to the C++ external.
- C++/Max default tape length is 10 minutes. This supports full-track imports such as 7-minute source files while still rejecting material beyond the current tape length.
- C++ snapshot waveform peaks now use 512 bounded bins per take, giving long imported files a much more detailed timeline silhouette without moving waveform ownership into JSUI.
- C++/Max exposes viewport-aware waveform detail through `request_waveform <takeId> <visibleStart> <visibleLength> <binCount>` and `waveform_view` responses. The timeline asks C++ for peak data matching the current visible range and pixel width, so zooming in requests higher-resolution waveform data instead of stretching the snapshot peaks.
- Max timeline grid rendering is zoom-adaptive: when the full 10-minute tape is visible it draws coarse bar multiples, and finer beats/subdivisions appear only as zoom increases.
- Max audio import, high-resolution waveform rendering, and zoom-adaptive grid behavior have been manually validated.
- Max timeline playhead scrubbing now keeps seeking with clamped x coordinates while dragging outside the timeline bounds, so fast drags toward the left edge land precisely at the viewport start instead of stopping slightly short.
- The active Max package lives inside the repo at `max/`; `~/Documents/Max 9/Packages/UselessTaper` is only a symlink to that folder.
- After changing C++ external methods/messages, Max must be quit with `Cmd+Q` before testing or it may keep the old in-memory class.
- `tools/build_max_external.sh` builds the Max external and symlinks it into `max/externals` for local Max loading.
- JS golden fixture export for empty engine, take/gap read, multitrack mute mix, source/tape-time mapping, loop wrap, and a more audio-like level/pan phrase.
- C++ golden fixture parity reads the JS fixture JSON, rebuilds the C++ engine state, renders, and compares output buffers.

The pure JS engine currently proves:

- one shared playhead;
- 4-track data model;
- source creation;
- take creation;
- split creates two takes;
- lift removes a take and stores it in clipboard;
- drop places clipboard at playhead;
- drop overlap can replace or refuse;
- slide clamps against neighboring takes;
- join works for source-contiguous adjacent takes;
- undo/redo restores metadata state;
- transaction rollback preserves state after invalid commands;
- debug snapshot hides raw source audio arrays.
- offline track rendering;
- offline 4-track mix rendering;
- deterministic gap silence;
- take fade in/out;
- track level/pan/mute/solo;
- record simulation from input arrays to source and take;
- undo of simulated record.
- destructive tape-style overdub render simulation;
- overdub creates a new source and a new take/region;
- overdub splits original material at record boundaries;
- overdub across multiple takes and gaps;
- undo of overdub restores original layout/audio.
- loop range validation;
- loop-from-selected-take;
- transport wrap inside loop;
- render through loop boundary;
- loop record wrap;
- loop record immediately overdubs earlier loop passes;
- undo of loop record.
- transport speed and direction simulation;
- varispeed offline render with integer and fractional steps;
- interpolated half-speed render;
- reverse render;
- reverse record;
- reverse record clamps at tape start instead of creating negative takes;
- reverse loop record;
- reverse selected take/range with undo;
- normalize selected take/range with undo.
- optional tape physics ramps actual speed toward target speed;
- scrub returns audio under the moved playhead.
- public source creation is transactional;
- source metadata is separated from raw source audio storage in the JS model;
- public non-destructive commands use transaction validation/rollback;
- range selection;
- region lift with loop/range-style selection;
- region lift across gaps while preserving clipboard range length;
- lift all / multitrack range clipboard;
- drop all with preserved relative track offsets;
- undo of multitrack region lift.
- merge drop renders a multitrack clipboard into one committed stereo take;
- merge drop uses the mixer state captured when the clipboard was lifted;
- merge drop preserves empty gaps inside the lifted range;
- bounce renders the current 4-track mix into a target track;
- bounce excludes the target track while printing, so existing destination audio is replaced without being re-recorded into itself;
- undo of bounce restores the previous destination take/audio.
- bounce can print live speed changes into the destination track.
- split selection by grid cuts at beat/bar markers without moving audio.
- join take and join region share the same join command; non-contiguous/region joins render one committed take.
- insert blank tape splices empty tape globally across tracks with undo.
- remove-range edge cases are covered: whole take, left cut, right cut, middle cut, and multiple takes/gaps.
- varispeed recording preserves recorded source time and maps it to tape time with `sourceLengthSamples`;
- recording at 2x plays normally at 2x and slower/lower at normal speed;
- recording at 0.5x plays normally at 0.5x.
- project serialization and restore preserve rendered audio exactly;
- invalid project restore rolls back without changing tape state;
- audio import creates source + take and supports replace/refuse overlap policy;
- import undo restores previous tape state;
- single-track export trims to recorded content on that track;
- all-track export uses common trimmed tape length for alignment.
- destructive commands use internal selection/loop helpers to avoid nested transactions;
- pan law is centralized in one helper;
- take ordering is stable in snapshots;
- source metadata must always have matching source audio;
- `recordSamples` is marked as JS model/test code, not the realtime audio callback path.
- source/tape mapping is tested for split, remove middle, region lift, drop, join, merge drop, and overdub flattening.
- 8 tape slots are selectable;
- each tape stores independent loop, grid, style, name, and mixer state;
- tape rename/style/grid commands are implemented;
- new tape resets content and metadata with undo;
- erase tape clears only one tape with undo.
- tape erase is the only explicit erase command; selected material is removed through lift.
- jump to tape start and jump to recorded end are implemented;
- jump to next/previous take boundary is implemented;
- play, stop, toggle play, arm on/off, and record on/off transport wrappers are implemented;
- record level and record pan are printed into recorded source audio;
- input monitoring and count-in are represented as engine state without generating audio;
- transport emits stop-at-end/start behavior when loop is disabled;
- transport wraps without stopping when loop is enabled;
- beat/bar grid navigation is implemented from per-tape grid metadata.
- stabilization tests cover varispeed reverse/normalize, per-tape loop/mixer/grid isolation, tape-switch clipboard clearing, and multi-tape serialize/restore.
- deterministic JS fuzz/property tests cover random edit sequences across create, split, lift, drop, join, record/overdub, undo/redo, loop, tape switch, and erase.
- fuzz testing found and fixed drop-at-end preflight: drop now rejects tape overflow with `invalid_command` before invariant rollback.

Current test commands:

```text
tools/run_all_tests.sh
tools/build_max_external.sh
node tools/run_useless_taper_engine_tests.js
node tools/run_useless_taper_fuzz_tests.js
bash tools/run_useless_taper_cpp_tests.sh
node tools/export_useless_taper_golden_fixtures.js
cmake -S max -B build/max -DMAX_SDK_PATH=/Users/tobiafarinati/Desktop/useless-taper/vendor/max-sdk
cmake --build build/max
```

Current result:

```text
113/113 tests passed
10/10 JS fuzz sequences passed
63/63 C++ core smoke tests passed
6 golden fixture cases exported
6/6 C++ golden fixture parity cases passed
Max external build succeeded: build/max/externals/useless.taper~.mxo
```

Next implementation layer: complete the core feature set before export/polish/packaging.

Immediate priority:

```text
1. Analog tape modules: persistent C++/Max toggles first, DSP in stages after the model is fixed.
2. Tape slot UI and timeline usability pass around selection, active track, clipboard, loop, zoom, and pan.
3. Chop tied to the grid as a performance playback behavior.
4. Rec-arm/manual tape movement and remaining loop/performance tricks.
5. Later: user-facing export, save/load UX polish, packaging/install validation.
```

Analog tape product decision:

```text
Do not expose separate Studio/Vintage modes for now.
The base product is one clean four-track tape machine.
Analog behavior is exposed as independent on/off modules:
Color, Transport Physics, Wow/Flutter, Generation Loss, and Noise/Wear.
No presets and no main-UI per-parameter controls.
Product DSP must be our own implementation derived from papers, magnetic-recording references, and measured behavior. Do not copy GPL/reference implementation code.
The guiding design rule is: model tape first as moving recorded matter, then as coloration.
Internally, one UI toggle may map to separate monitor, record, and generation/print paths.
Implementation must start with architecture, not DSP: saved analog state, hidden calibration, realtime runtime, source analog metadata, TapePathContext, and a central head-position hook.
```

OP-1 Field reference direction:

```text
Use OP-1 Field as workflow/product reference, not as a mode structure to clone.
Documented OP-1 Field tape behavior includes 4 stereo tracks, 6-minute tapes, up to 8 tapes, four recording formats, tape tricks, tape browser, per-tape mixer, MTP tape import/export, and OS 1.7.0 tape undo.
For Useless Taper, keep analog character as toggles while borrowing the stronger workflow ideas: tape tricks, clips/takes, grid, import/export, undo, and committed print operations.
```

Exploratory future concepts are tracked in the roadmap, not as active implementation tasks:

- Drift Head / Loose Heads: small per-track head drift, phase drift, and micro-speed differences with Live and Print forms.
- Dual Tape Mode: T1+T2 as Machine A and T3+T4 as Machine B, with independent playhead/speed/reverse/loop, sync/drift, and A/B print operations.
- Fragment Head / Micro-Splice Head: alternate tape head that reads tiny fragments around the playhead, with Live and Print forms.
- Generation Loss: analog print-stage wear/decay/saturation/noise/high-cut for overdub, bounce, resample, merge drop, and album print.
- Product-mode framing to explore: Machine, Drift, Dual, Fragment.

Design constraint for these ideas:

```text
Every non-standard tape process should be performable live and printable as committed tape material.
They must remain tape-machine/head/transport/print behaviors, not DAW insert effects or independent clip systems.
```

C++/Max execution plan:

```text
docs/04-projects/useless_taper_cpp_max_implementation_plan.md
```

Important direction:

- Do not port the JS engine line by line.
- JS is the executable specification and golden-test oracle.
- C++ is the production core with fixed arrays, bounded memory, finite events, and realtime-safe audio paths.
- Max owns UI, command routing, waveform drawing, file import/export, and project wrapper behavior.

## Non-Negotiable Rules

- Do not implement editing by destructive buffer shifting as the primary model.
- Do not add UI before the data model can support the behavior.
- Every function must be explainable as a Useless Taper tape operation.
