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

Current implemented files:

```text
src/useless_taper_engine/errors.js
src/useless_taper_engine/schema.js
src/useless_taper_engine/engine.js
src/useless_taper_engine/index.js
tools/run_useless_taper_engine_tests.js
```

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

Current test command:

```text
node tools/run_useless_taper_engine_tests.js
```

Current result:

```text
113/113 tests passed
```

Next implementation layer: C++ + Max product implementation, with the pure JS engine kept as oracle/reference model.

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
