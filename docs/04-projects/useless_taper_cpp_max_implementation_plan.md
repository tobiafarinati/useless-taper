# Useless Taper C++ / Max Implementation Plan

Purpose: operational path from the current pure JS oracle to a finished C++ + Max instrument.

Status: historical baseline plus engineering rules. The C++/Max scaffold described here mostly exists now. For the next product phase, especially live Phase, unified Resample, and Dual Machine completion, use `docs/04-projects/useless_taper_resample_dual_machine_guide.md` as the implementation guide.

This is the execution document. The JS engine remains the reference model and test oracle. The product engine is a new C++ core exposed to Max. Do not port the JS file line by line.

## Final Architecture

```text
JS oracle
  -> defines behavior
  -> generates golden fixtures
  -> runs fuzz/property tests

C++ core
  -> realtime tape transport/playback/record core
  -> fixed-size metadata tables
  -> bounded memory/event/undo systems
  -> deterministic command API

Max layer
  -> UI and interaction
  -> waveform/peak drawing
  -> file import/export
  -> project save/load wrapper
  -> buffer ownership bridge
  -> command dispatch and event polling
```

Core rule:

```text
Max UI command -> C++ core command -> C++ state/events -> Max UI render
```

The Max interface must not maintain a parallel take/region model. It renders snapshots and events from the core.

## Non-Negotiable Engineering Rules

- Keep behavior portable: C++ owns audio/state/editing commands; portable JS owns reusable view/input math; Max patchers only wire controls, audio I/O, and rendering clients.
- New musical behavior must not live only in `.maxpat` patch wiring.

- No dynamic allocation in the audio callback.
- No locks in the audio callback.
- No exceptions across realtime paths.
- No full JSON/state clone in production commands.
- No per-sample linear scan through all takes.
- Source audio is append-only during normal operation.
- Undo restores logical references; source compaction is offline/non-realtime.
- Every destructive command is a transaction: preflight, reserve, checkpoint, mutate, validate, emit.
- Tape/source-time mapping is preserved everywhere.
- UI-only convenience must not become DAW-style arranger behavior.

## What Lives Where

### C++ Realtime Core V1

- transport and shared playhead;
- loop wrap;
- reverse direction;
- desired speed, target speed, actual speed;
- optional tape physics ramp;
- fixed take/source metadata arrays;
- source pool read/write;
- 4-track playback and mix;
- per-track level/pan/mute/solo;
- record input into source pool;
- record first take;
- commit-at-stop overdub v1;
- finite event queue;
- scoped snapshots for Max.

### C++ Editor/Command Core

These commands can run outside the audio callback:

- split;
- lift;
- drop;
- join metadata-only;
- rendered join;
- insert blank;
- reverse print;
- bounce/resample;
- merge drop;
- tape erase/new/select/rename/style/grid;
- undo/redo;
- project state export/import metadata.

### Max Layer

- visual tape/take renderer;
- waveform peaks and region masks;
- mouse/keyboard mapping;
- file decoding and import;
- project save/load UI;
- export tracks and album print;
- command buttons;
- event polling;
- optional offline source compaction UI later.

## Current Concrete Layout

The implementation is now split by domain instead of keeping product behavior inside one large `engine.cpp`.

```text
include/useless_taper_core/engine.hpp
  public Engine API
  private operational internals

include/useless_taper_core/engine_constants.hpp
include/useless_taper_core/engine_types.hpp
include/useless_taper_core/engine_snapshot_types.hpp
include/useless_taper_core/project_data.hpp
  split public constants, shared state types, snapshot schema, and durable project schema

include/useless_taper_core/engine_controller.hpp
  host-agnostic facade with command methods, cached snapshots, and drainable host events

include/useless_taper_core/project_serializer.hpp
  reusable durable project byte serializer/deserializer on top of `ProjectData`

src/useless_taper_core/engine.cpp
  shared helpers and residual core state operations

src/useless_taper_core/engine_controller.cpp
  host/app-layer facade logic above the core Engine

src/useless_taper_core/engine_transport.cpp
  transport, seek/play/stop, dual-machine transport, machine focus routing

src/useless_taper_core/engine_loop.cpp
  transport loop + dual-machine loop editing

src/useless_taper_core/engine_edit.cpp
  selection, split/lift/drop/join/slide/reverse/gain/normalize

src/useless_taper_core/engine_record.cpp
  record, overdub, playback/render helpers, live preview inputs

src/useless_taper_core/engine_transfer.cpp
  bounce/resample selection and transfer state transitions

src/useless_taper_core/engine_snapshot_builder.cpp
  UI snapshot assembly

src/useless_taper_core/project_serializer.cpp
  durable project export/restore
  byte serialization/deserialization

max/externals/useless_taper_tilde.cpp
  Max message parsing
  MSP perform glue
  snapshot emission
  thin wrapper-side temporary runtime state only
  current Max host integration via `EngineController`

max/patchers/useless_taper_timeline.js
  drawing
  viewport math
  hit-testing
  input gesture math that turns pointer movement into engine commands
```

## Boundary Rules After Refactor

Keep the following ownership rules explicit in future work:

- Add product behavior in the C++ engine first. If the UI needs a fact to render reliably, prefer exposing it in `UiSnapshot` instead of reconstructing it from partial fields in JS.
- Keep standalone-ready seams explicit: public data schemas and project serialization should remain reusable without Max headers or Max runtime concepts.
- Prefer integrating hosts through `EngineController` or a future equivalent facade instead of teaching each host to coordinate raw engine calls in its own ad-hoc way.
- Keep `max/externals/useless_taper_tilde.cpp` mechanical. It may keep short-lived runtime state that exists only to bridge Max/MSP interaction, but it should not own transfer policy, selection policy, or durable edit logic.
- Keep `max/patchers/useless_taper_timeline.js` focused on rendering and pointer math. It may map coordinates to commands, but it should not maintain a parallel take model or infer durable engine state that can be emitted directly.
- When a new UI need appears, first ask: "is this view math, wrapper glue, or engine-owned product state?" Put it in the lowest layer that can own it without duplicating behavior.
- Prefer bounded, render-ready snapshot fields over UI-side heuristics. Recent examples are active machine focus, transfer active/selectable state, and primary selection feedback.

### JS Oracle

- keep current JS engine as behavior source;
- generate golden test fixtures;
- compare C++ snapshots and render buffers against JS output;
- keep high-level fuzz tests in JS;
- never treat JS implementation style as realtime architecture.

## Initial Fixed Limits

These are starting values, not final product promises:

```text
TRACKS = 4
CHANNELS = 2
MAX_TAPES = 8
ACTIVE_TAPES_IN_MEMORY_V1 = 1
MAX_TAKES = 512
MAX_SOURCES = 512
MAX_CLIPBOARD_TAKES = 128
UNDO_LEVELS = 7
EVENT_QUEUE_SIZE = 128
DEFAULT_SAMPLE_RATE = host sample rate
```

Memory budget reference:

```text
48 kHz stereo float32 = 384,000 bytes/sec
60 sec = about 23 MB
300 sec = about 115 MB
360 sec = about 138 MB
```

V1 should start with one active tape source pool in memory. Full multi-tape persistence can be Max/project-managed until disk-backed storage is designed.

## C++ Data Layout

Use data-oriented fixed arrays. Do not model the core as many heap-owned clip objects.

### Take Table

```text
takeActive[MAX_TAKES]
takeId[MAX_TAKES]
takeTapeId[MAX_TAKES]
takeTrack[MAX_TAKES]
takeStart[MAX_TAKES]
takeLength[MAX_TAKES]
takeSourceId[MAX_TAKES]
takeSourceStart[MAX_TAKES]
takeSourceLength[MAX_TAKES]
takeGain[MAX_TAKES]
takePan[MAX_TAKES]
takeFadeIn[MAX_TAKES]
takeFadeOut[MAX_TAKES]
takeFlags[MAX_TAKES]
```

Important distinction:

```text
takeLength = duration on tape timeline
takeSourceLength = duration inside recorded source audio
```

This is required for true tape varispeed recording.

### Source Metadata

```text
sourceActive[MAX_SOURCES]
sourceId[MAX_SOURCES]
sourceStartFrame[MAX_SOURCES]
sourceLengthFrames[MAX_SOURCES]
sourceChannels[MAX_SOURCES]
sourceFlags[MAX_SOURCES]
sourceRefCount[MAX_SOURCES]
```

### Source Audio Pool

V1 recommendation:

```text
C++ owns one contiguous stereo float source pool for the active tape.
Max copies decoded/imported audio into the pool through commands.
Max exports by asking the core to render/copy ranges out.
```

This gives deterministic memory and avoids depending on UI buffer lifetime inside realtime playback.

Later:

```text
Max-managed disk/project storage
offline source compaction
multi-tape lazy load
```

### Transport

```text
isPlaying
isRecording
isArmed
direction
desiredSpeed
targetSpeed
actualSpeed
physicsEnabled
playheadSample
activeTrack
activeTapeId
selectedTakeId
```

Rules:

- `desiredSpeed` is the user-selected tape speed.
- `targetSpeed` is the current physical ramp target.
- `actualSpeed` is the integrated instantaneous tape speed.
- `play()` sets target to desired speed.
- `stop()` sets target to zero.
- with physics disabled, actual speed snaps immediately.
- with physics enabled, actual speed ramps.

## Command Model

Every public command is an enum plus a compact POD payload.

Examples:

```text
PLAY
STOP
SEEK(sample)
SET_SPEED(value)
SET_DIRECTION(direction)
SET_LOOP(enabled,start,end)
SPLIT(sample)
LIFT(selection)
DROP(playhead, policy)
JOIN(selection)
INSERT_BLANK(sample,length)
RECORD_START(track, sample)
RECORD_STOP
ERASE_TAPE(tapeId)
UNDO
REDO
```

### Realtime-Safe Commands

These can be consumed by the audio/control thread with bounded work:

- play;
- stop;
- toggle play;
- seek;
- set speed;
- set direction;
- loop toggle;
- set loop markers;
- set mixer values;
- select track;
- arm on/off.

### Editor Commands

These run on the Max/message thread or a non-realtime worker:

- split;
- lift;
- drop;
- join;
- insert blank;
- rendered join;
- reverse print;
- normalize, if kept as a hidden utility;
- bounce;
- merge drop;
- import;
- export;
- serialize/restore;
- tape erase/new/select.

## Transaction Flow

Metadata command:

```text
validate input
build small undo delta
mutate fixed arrays
sort/repair affected track order if needed
validate invariants
push undo delta
emit event
```

Rendered command:

```text
validate input
reserve source pool space
render into temporary or reserved source span
build undo delta
commit source metadata
mutate take table
validate invariants
push undo delta
emit event
```

If any step fails before commit, state remains unchanged.

## Playback Lookup

Do not scan all takes for every sample.

Use per-track playback cursors:

```text
currentTakeSlot[4]
nextBoundarySample[4]
```

At block start:

- resolve the active take for each track;
- compute the next take boundary, loop boundary, or tape edge;
- process only until that boundary;
- update cursor when boundary is crossed.

The JS oracle can stay simpler; C++ must be block-aware.

## Recording Model

V1 production choice:

```text
audio callback writes input into a preallocated record/source area;
record stop commits metadata and renders overdub regions if needed;
loop recording can wrap while writing;
overdub is committed at stop in V1.
```

This keeps the realtime path bounded while preserving tape behavior.

Varispeed recording:

- source audio stores recorded host-time samples;
- take metadata maps source time to tape time;
- recording at 2x occupies twice the tape distance for the same source duration;
- playback at 2x sounds normal for material recorded at 2x;
- playback at normal speed sounds slower/lower.

## Undo / Redo

JS full snapshots are acceptable only in the oracle.

C++ uses bounded deltas:

```text
commandType
changedTakeSlots[]
previousTakeValues[]
changedSourceSlots[]
previousSourceValues[]
previousLoop
previousSelection
previousClipboard
previousTrackState
previousTransportMinimal
```

Source audio policy:

- source pool is append-only during normal editing;
- undo removes or restores logical source metadata;
- orphaned audio remains until offline compaction;
- compaction is never done in the audio callback.

## Events And Snapshots

Use a finite event ring:

```text
eventCounter
eventType[EVENT_QUEUE_SIZE]
eventA[]
eventB[]
eventC[]
```

Snapshot scopes:

```text
transportSnapshot   high frequency
mixerSnapshot       on mixer edit
timelineSnapshot    on take/edit event
tapeBrowserSnapshot on tape management event
debugSnapshot       manual/non-realtime only
```

Max should poll events by counter and request only the snapshot it needs.

## Test Strategy

The JS engine is the oracle.

Required test layers:

```text
JS unit tests
JS fuzz/property tests
JS golden fixture generator
C++ unit tests against golden fixtures
C++ invariant tests after every command
C++ render parity tests against JS buffers
Max external smoke tests
Max UI interaction tests
```

Golden fixtures should include:

- empty project;
- one take playback;
- gaps and multiple takes;
- split;
- lift/drop;
- drop replace;
- metadata join;
- rendered join;
- insert blank;
- reverse playback;
- varispeed playback;
- varispeed recording 0.5x and 2x;
- reverse record near tape start;
- loop record multi-pass;
- overdub across take/gap/take;
- bounce with speed automation;
- undo/redo after destructive commands.

Fuzz invariants:

- no same-track overlap;
- no zero-length active takes;
- every take reads inside an active source;
- every selected take exists;
- clipboard references valid sources;
- loop range valid;
- render never reads outside source pool;
- undo/redo never corrupts validation.

## Implementation Phases

### Phase A: Freeze JS Oracle

- keep current 113-test suite passing;
- remove direct mutation from tests where possible;
- add golden fixture export command;
- add fuzz/property tests for random edit sequences;
- mark normalize as advanced utility, not main tape operation.

Pass condition:

```text
JS oracle can generate deterministic fixtures and expected render buffers.
```

### Phase B: C++ Scaffold

- create C++ core folder;
- add build system;
- add standalone C++ test runner;
- add Max external scaffold;
- add CI-like local test command;
- define fixed constants in one header.

Pass condition:

```text
C++ tests build and run with an empty engine.
```

### Phase C: C++ Data Model

- implement fixed take/source/tape/track arrays;
- implement invariants;
- implement error codes;
- implement state reset;
- implement timeline sorting;
- implement source/tape mapping helpers.

Pass condition:

```text
C++ can load simple JS fixtures and validate matching metadata.
```

### Phase D: Offline Render Parity

- implement source pool read;
- implement take lookup;
- implement track render;
- implement 4-track mix;
- implement gaps as silence;
- implement fades and pan law;
- compare render buffers with JS fixtures.

Pass condition:

```text
C++ offline render matches JS oracle within tolerance.
```

### Phase E: Max External Skeleton

- load external in Max;
- create/destroy core safely;
- expose reset, snapshot, and test commands;
- output events to Max;
- verify command roundtrip without UI.

Pass condition:

```text
Max can instantiate the C++ core and receive a valid snapshot.
```

### Phase F: Realtime Playback

- implement audio callback playback;
- add per-track playback cursors;
- add loop wrap;
- expose transport direction to Max and add reverse playback;
- expose a continuous transport speed value to Max;
- add varispeed playback interpolation for realtime output;
- add Max official `live.dial` encoder-style control for continuous speed;
- keep fixed speed steps/modifier behavior as a later UI convenience;
- add mixer controls;
- test CPU and glitch behavior.

Pass condition:

```text
Seeded takes play correctly in Max in realtime.
```

### Phase G: Record First Take

- write input to preallocated source pool;
- commit source metadata at stop;
- create take at correct timeline range;
- support record level/pan;
- support reverse recording;
- support varispeed recording metadata/source-tape mapping;
- add undo.

Pass condition:

```text
Record, stop, rewind, play works in Max.
```

### Phase H: Core Editing

- split;
- lift;
- drop;
- repeated drop advance;
- drop replace/refuse policy;
- metadata join;
- selected take and selection state;
- jump to next/previous boundary;
- undo/redo deltas.

Pass condition:

```text
Basic tape editing matches JS oracle and is usable from Max messages.
```

### Phase I: Loop And Overdub

- loop in/out/toggle;
- loop record wrap;
- overdub commit-at-stop;
- split affected existing takes;
- render affected overdub spans;
- undo restores previous layout.

Pass condition:

```text
Recording over existing material creates a new committed region and keeps boundaries editable.
```

### Phase J: Rendered Tape Operations

- rendered join for non-contiguous regions;
- insert blank;
- reverse print;
- merge drop;
- bounce/resample after realtime reverse + continuous varispeed;
- speed automation print;
- optional normalize as hidden/dev utility.

Pass condition:

```text
Rendered operations match JS fixtures and preserve source/tape mapping.
```

### Phase K: UI Integration

- transport controls;
- 4-track visualizer;
- region/take masks;
- selection;
- loop handles;
- playhead scrub;
- lift/drop/split/join/insert blank controls;
- tape browser;
- mixer;
- clear separation between UI and engine snapshots.

Pass condition:

```text
All main tape workflows are usable without UI-side tape logic.
```

### Phase L: Storage And Import/Export

- project metadata format with version;
- save/restore active tape;
- later save/restore multiple tapes;
- import decoded audio as source + take;
- export four tape tracks trimmed to recorded length;
- optional album stereo print;
- source usage reporting.

Pass condition:

```text
Projects survive close/reopen and exported audio matches expected tape content.
```

### Phase M: Hardening

- stress tests;
- long-record tests;
- source pool full behavior;
- undo depth behavior;
- random edit fuzz against JS oracle;
- performance profiling;
- memory leak checks;
- crash recovery for invalid commands;
- UI snapshot load tests.

Pass condition:

```text
The instrument survives repeated real editing sessions without corrupting state.
```

### Phase N: Product Finish

- naming and parameter labels;
- default tape style;
- preset behavior;
- Max for Live packaging;
- documentation;
- example projects;
- final regression suite.

Pass condition:

```text
Useless Taper can be installed, opened, used, saved, reopened, and trusted.
```

## Product UI Scope

Main tape operations:

- record;
- play/stop;
- arm;
- speed;
- reverse transport;
- loop in/out/toggle;
- split;
- lift;
- drop;
- join;
- insert blank;
- tape erase;
- tape select/new/rename;
- track select;
- mixer.

Advanced or hidden utilities:

- normalize;
- deep debug snapshot;
- source usage;
- compaction dry run;
- fixture export.

Do not build as main workflow:

- DAW arranger lanes;
- per-region effects;
- per-region automation;
- warp/time-stretch independent from tape speed;
- quantize audio regions;
- unlimited region lanes;
- clip inspector;
- manual crossfade editor;
- manual fade editor;
- precise clip gain editor.

## Immediate Next Tasks

1. Add JS golden fixture exporter.
2. Add JS fuzz/property tests for random edit operations.
3. Create `cpp/` scaffold and fixed constants header.
4. Implement C++ empty engine and validation.
5. Implement C++ source/take mapping helpers.
6. Port offline render first, not realtime playback first.
7. Compare C++ render output to JS golden fixtures.
8. Build minimal Max external only after C++ render parity.
9. Add realtime playback once offline parity is stable.
10. Add recording only after playback and snapshots are reliable.
