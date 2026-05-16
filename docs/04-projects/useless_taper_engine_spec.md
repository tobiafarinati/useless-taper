# Useless Taper Engine Spec

Purpose: technical contract for the audio engine and visual interface.

This document defines how to build the tape recorder so every feature comes from one coherent model.

Status: base engine contract. It remains authoritative for the four-track tape/take/source model, command/state ownership, and editing invariants. Dual Machine, live Phase, and the unified Resample capture model are newer product layers; use `docs/04-projects/useless_taper_resample_dual_machine_guide.md` and the roadmap for those details where they supersede the older single-transport assumptions below.

## Core Rule

The engine is authoritative.

The visual interface must not calculate tape structure, take boundaries, clipboard state, loop range, edit results, overdub splits, or region placement. The interface renders engine state and sends user commands. The engine returns updated state.

```text
UI input
  -> command
  -> engine
  -> state/event output
  -> UI render
```

No duplicated tape model in the UI.

## Target Behavior

The engine is an Useless Taper four-track tape machine:

- one shared transport;
- four stereo tape tracks;
- multiple tapes;
- tape styles;
- takes/clips on each track;
- source audio pool;
- clipboard for lift/drop;
- loop markers;
- track mixer;
- pre-tape recording level and pan;
- render path for overdub, bounce, join, merge drop;
- undoable destructive tape operations;
- later file import/export.

## Main Objects

### Transport

```text
playheadSample
isPlaying
isRecording
isArmed
direction
speed
targetSpeed
actualSpeed
physicsEnabled
activeTrack
selectedTakeId
activeTapeId
```

Rules:

- `playheadSample` is in tape timeline samples.
- `direction` is `1` forward or `-1` reverse.
- `speed` is tape speed, not an effect speed.
- Speed changes playback pitch and timing together.
- All tracks share the same transport.
- When tape physics is enabled, `targetSpeed` is the requested speed and `actualSpeed` ramps toward it.
- When tape physics is disabled, speed changes are immediate.
- Scrub reads the audio under the moving playhead and returns a scrub audio preview for the UI/audio layer.

### Record Controls

```text
recordLevel
recordPan
inputMonitoring
countInEnabled
countInBeats
countInActive
countInRemainingSamples
```

Rules:

- `recordLevel` and `recordPan` are pre-tape controls and are printed into recorded source audio.
- `inputMonitoring` is engine/UI state in the pure JS model; routing happens later in C++/Max.
- Count-in is engine state only in the pure JS model; it does not generate click/audio yet.
- Armed recording state is independent from active recording.

### Loop

```text
loopEnabled
loopStartSample
loopEndSample
```

Rules:

- loop markers are transport markers;
- loop markers are not selection;
- selected take can set loop markers as a shortcut;
- playback wraps only when `loopEnabled` is true.

### Track State

```text
trackActive[4]
trackMute[4]
trackSolo[4]
trackLevel[4]
trackPan[4]
```

First version can expose one track visually, but the engine layout must already support four stereo tracks.

### Tape State

```text
MAX_TAPES = 8

tapeActive[MAX_TAPES]
tapeStyle[MAX_TAPES]
tapeLength[MAX_TAPES]
tapeName[MAX_TAPES]
tapeMixerState[MAX_TAPES]
```

Rules:

- Useless Taper can store up to 8 tapes.
- Tape style is part of tape state.
- Per-tape mixer settings should be stored with the tape.

Tape styles:

```text
studio_4_track
vintage_4_track
```

Decision: Useless Taper only needs two tape identities for now:

- `studio_4_track`: clean, stable, low-coloration studio tape.
- `vintage_4_track`: more colored/aged tape; later this can own generation-loss behavior for overdub, bounce, resample, merge drop, and album print.

### Take Table

Fixed C++/Max-safe arrays:

```text
MAX_TAKES = 256

takeActive[MAX_TAKES]
takeId[MAX_TAKES]
takeTrack[MAX_TAKES]
takeTimelineStart[MAX_TAKES]
takeLength[MAX_TAKES]
takeSourceId[MAX_TAKES]
takeSourceStart[MAX_TAKES]
takeGain[MAX_TAKES]
takePan[MAX_TAKES]
takeFadeIn[MAX_TAKES]
takeFadeOut[MAX_TAKES]
takeFlags[MAX_TAKES]
```

Rules:

- take timeline ranges are sample-accurate;
- a take belongs to exactly one tape track;
- gaps between takes are silence;
- source audio is not moved when a take moves;
- splitting a take changes metadata only;
- lifting a whole take changes metadata only;
- dropping a non-overlapping take changes metadata only;
- render operations create new source audio and then create/update takes.

## Engine Invariants

These rules must always be true outside a command transaction.

### Timeline

- Take length is always greater than zero.
- Take start and end are integer tape samples.
- Takes on the same tape and track must not overlap.
- Gaps are represented by absence of takes, not by fake silent takes.
- A take can only reference an active source.
- A take cannot read outside its source range.
- Tape playhead is always clamped or wrapped by transport rules.
- Loop start is always lower than loop end.

### Source Storage

- Source audio is immutable after finalization.
- Source pool append-only writes forward.
- Rendered sources become visible only after render success.
- Failed render leaves take table unchanged.
- Source cleanup/compaction is not part of real-time command execution.

### Clipboard

- Clipboard can outlive removed takes because it references sources.
- Clipboard remains valid after Drop.
- Failed Drop does not clear clipboard.
- Multi-track clipboard entries store relative offsets from clipboard start.
- Clipboard mixer state is captured at Lift time.

### UI Contract

- UI cannot create or repair takes.
- UI cannot infer selection from pixels without engine confirmation.
- UI never has authority over timeline overlap or collision.
- Engine snapshot is the only valid render input.

## Take Lookup Policy

Playback resolves takes deterministically.

```text
for each track:
  result = silence
  for each take in take table:
    if take.active
    and take.tape == activeTape
    and take.track == track
    and take.start <= playhead < take.start + take.length:
      tapeOffset = playhead - take.start
      sourceOffset = tapeOffset * take.sourceLength / take.length
      result = read source at take.sourceStart + sourceOffset
      break
```

Policy:

- overlapping takes on the same tape/track are invalid state;
- commands must prevent overlap before commit;
- debug builds should emit `overlap_detected` if overlap is found;
- release builds may mute the invalid track and emit an error rather than guessing priority.

Important:

- `take.length` is tape timeline duration.
- `take.sourceLength` is source audio duration.
- These are equal for normal printed audio, merge drop, bounce, and rendered overdub.
- They can differ after varispeed recording or imported material with explicit source/tape mapping.
- Split, lift, drop, remove-range, and join must preserve the source/tape ratio instead of assuming 1:1 mapping.

## Command Transaction Model

Every command follows this pattern:

```text
receive command
validate input
build mutation plan
validate resulting invariants
create undo checkpoint if destructive
apply mutation atomically
emit events
emit snapshot
```

If any step fails:

```text
rollback temporary allocations
keep existing state
emit error
emit unchanged snapshot if needed
```

Command classes:

```text
metadata_only:
  split
  lift
  drop without overlap
  slide
  loop edit
  selection edit

render_required:
  overdub
  destructive drop replace
  merge drop
  bounce
  join non-contiguous material
  import decode/resample
```

Render-required commands have two phases:

```text
prepare render target
render audio into hidden source
commit source + take metadata atomically
```

### Source Pool

The source pool stores audio material that takes point to.

```text
MAX_SOURCES = 256

sourceActive[MAX_SOURCES]
sourceStart[MAX_SOURCES]
sourceLength[MAX_SOURCES]
sourceChannels[MAX_SOURCES]
sourceType[MAX_SOURCES]
sourceSampleRate[MAX_SOURCES]
sourceFlags[MAX_SOURCES]
```

Take metadata stores both tape-time and source-time:

```text
takeStartSample
takeLengthSamples          # tape timeline duration
takeSourceId
takeSourceStartSample
takeSourceLengthSamples    # source duration referenced by the take
```

Audio storage:

```text
sourcePoolL
sourcePoolR
sourceWriteHead
```

Rules:

- source pool is append-only during normal operation;
- record creates source audio;
- import creates source audio;
- bounce creates source audio;
- overdub render creates source audio;
- join render creates source audio when metadata-only join is impossible;
- unused source audio may remain allocated until a cleanup/compaction feature exists.
- source audio should be stereo-capable because Useless Taper tape tracks are stereo.
- internal representation should prefer 32-bit float for Useless Taper-style behavior.

## Memory Budget

Useless Taper scale is large enough that memory strategy matters.

```text
32-bit float stereo = 8 bytes per sample frame
48 kHz stereo = 384,000 bytes/sec
6 minutes stereo = about 138 MB
4 stereo tracks x 6 minutes = about 552 MB per tape
8 tapes fully resident = about 4.4 GB
```

Implications:

- the first build can use a fixed in-memory source pool for prototyping;
- a full Useless Taper-scale clone should not keep all 8 complete tapes in realtime engine memory;
- long-term storage should be host-managed, disk-backed, segmented, or lazily loaded;
- source pool full must be a normal engine error, not a crash;
- source compaction must be offline/non-realtime.

First build memory policy:

```text
single active tape resident
fixed source pool duration chosen after memory test
32-bit float stereo source storage
inactive tapes represented by metadata only until storage strategy exists
```

### Clipboard

Clipboard supports multiple future modes.

```text
clipboardValid
clipboardMode
clipboardLength
clipboardTrackCount
clipboardTakeIds[]
clipboardRelativeStarts[]
clipboardSourceIds[]
clipboardSourceStarts[]
clipboardLengths[]
```

Modes:

```text
single_take
single_track_range
multi_track_range
merged_audio
```

Rules:

- Lift writes clipboard and removes material from tape.
- Drop reads clipboard and places material at playhead.
- Repeated Drop is allowed.
- After Drop, playhead advances to the end of dropped material.
- Multi-track clipboard data preserves relative track offsets.
- Multi-track clipboard data preserves track level, pan, and mute when needed for Merge Drop or sampler transfer behavior.

### Selection

```text
selectionValid
selectionMode
selectionTrack
selectionStartSample
selectionEndSample
selectionTakeId
```

Modes:

```text
none
take
range
multi_track_range
```

Rules:

- take selection follows active track and playhead unless user explicitly selects a take;
- range selection is a command input, not an alternate tape model;
- all edit commands resolve through engine selection state.

## Command API

The UI sends commands. Commands are small and declarative.

Transport commands:

```text
play
stop
record_on
record_off
arm_on
arm_off
seek sample
scrub sample velocity
set_speed value
set_direction value
select_track index
select_tape index
set_tape_style style
```

Loop commands:

```text
set_loop_start sample
set_loop_end sample
loop_on
loop_off
loop_from_selected_take
```

Take commands:

```text
select_take takeId
select_take_under_playhead
split_at_playhead
lift_selection
drop_at_playhead
slide_selected_take deltaSamples
join_selected_take
splice_out_selection
```

Source commands:

```text
start_record_source
stop_record_source
import_source sourceId metadata
bounce_to_source sourceRange
```

Mixer commands:

```text
set_track_level track value
set_track_pan track value
set_track_mute track value
set_track_solo track value
set_record_level value
set_record_pan value
```

Undo commands:

```text
undo
redo
```

## Undo / Redo Design

Useless Taper has tape undo, so the data model must be undo-ready from the first implementation.

Suggested first target:

```text
UNDO_LEVELS = 7
```

Undo checkpoint:

```text
checkpointId
commandType
activeTapeId
activeTrack
transportSnapshot
loopSnapshot
selectionSnapshot
clipboardSnapshot
takeTableSnapshot
sourceRefSnapshot
sourceWriteHeadLogical
createdSourceIds
```

Checkpoint types:

```text
metadata_only_checkpoint:
  stores metadata snapshots and source reference state

render_checkpoint:
  stores metadata snapshots plus list of sources created by the command
```

Rules:

- split, lift, drop, slide, loop edit, and selection edit can be metadata-only undo;
- overdub, bounce, merge drop, destructive replace, join render, and import need render-aware undo;
- undo does not need to erase source audio immediately;
- undo removes references to sources created by undone commands;
- redo is invalidated after any new destructive command;
- failed commands do not create checkpoints;
- real-time audio must not block while copying huge checkpoint data.

## Engine Output API

The engine outputs snapshots and events.

### State Snapshot

Sent at UI rate, not audio rate.

```text
transport playheadSample isPlaying isRecording direction speed activeTrack
loop loopEnabled loopStartSample loopEndSample
selection selectionMode selectionTrack selectionStart selectionEnd selectionTakeId
clipboard clipboardValid clipboardMode clipboardLength
track trackIndex mute solo level pan
take takeId track start length sourceId sourceStart flags gain pan fadeIn fadeOut
source sourceId start length channels type flags
undo canUndo canRedo undoDepth
```

Minimal JSON-style debug snapshot:

```json
{
  "transport": {
    "activeTapeId": 0,
    "activeTrack": 0,
    "playheadSample": 0,
    "isPlaying": false,
    "isRecording": false,
    "direction": 1,
    "speed": 1.0
  },
  "loop": {
    "enabled": false,
    "startSample": 0,
    "endSample": 0
  },
  "selection": {
    "mode": "none",
    "takeId": -1,
    "track": -1,
    "startSample": 0,
    "endSample": 0
  },
  "takes": [
    {
      "id": 1,
      "tape": 0,
      "track": 0,
      "startSample": 0,
      "lengthSamples": 48000,
      "sourceId": 1,
      "sourceStartSample": 0,
      "fadeInSamples": 144,
      "fadeOutSamples": 144
    }
  ],
  "clipboard": {
    "valid": false,
    "mode": "none",
    "lengthSamples": 0
  },
  "undo": {
    "canUndo": false,
    "canRedo": false,
    "depth": 0
  }
}
```

The UI may cache the latest snapshot for drawing, but it must not modify or infer the tape model.

### Events

Events describe changes.

```text
take_created takeId
take_removed takeId
take_updated takeId
source_created sourceId
clipboard_updated mode length
selection_updated mode
transport_changed
loop_changed
tape_changed
undo_changed
render_started
render_finished
error code
```

Error codes:

```text
invalid_command
invalid_take_id
invalid_source_id
invalid_track
invalid_tape
invalid_loop_range
invalid_selection
zero_length_take
overlap_detected
collision_blocked
clipboard_empty
source_pool_full
render_failed
import_failed
unsupported_audio_format
undo_empty
redo_empty
state_invariant_failed
```

Events are useful for efficient redraw, but snapshots remain the reliable state source.

## Visual Interface Contract

The visual interface is a renderer and command surface.

It may do:

- draw tracks;
- draw takes from engine snapshot;
- draw waveform peaks supplied by engine/source analysis;
- draw playhead from engine transport state;
- draw loop markers from engine loop state;
- draw selected take/range from engine selection state;
- send commands for click, drag, wheel, buttons, key modifiers.

It must not do:

- create take boundaries;
- decide overdub splits;
- decide lift/drop results;
- maintain its own region list;
- calculate source offsets;
- alter clipboard state;
- decide whether a drop overlaps or collides;
- infer tape length from drawn waveform;
- repair engine state visually.

## Visual Layers

Draw order:

```text
background
track lanes
take containers
waveform inside each take
loop range overlay
selection outline
playhead
hover/drag handles
transport status
```

Each visible item maps to engine state:

```text
track lane      <- track snapshot
take rectangle  <- take snapshot
waveform        <- source/take peak data
loop markers    <- loop snapshot
selection       <- selection snapshot
playhead        <- transport snapshot
clipboard mark  <- clipboard snapshot
```

## Waveform Strategy

Waveform data is derived from source audio, but stored as visual analysis data owned by the engine side.

Possible first version:

```text
sourcePeakMin[sourceId][bin]
sourcePeakMax[sourceId][bin]
```

Take drawing maps timeline pixels to source peak bins using take metadata.

Rules:

- waveform drawing cannot be the source of edit truth;
- waveform peak data can be approximate;
- take start/end and edit positions must be sample-accurate;
- after render/import/record, engine emits `source_created` and peak analysis becomes available.

## Operation Semantics

### Record On Empty Tape

```text
record start:
  reserve new source
  remember timeline start

record running:
  write input into source pool
  advance playhead

record stop:
  finalize source length
  create take on active track
```

### Record Over Existing Takes

```text
record start:
  determine affected timeline span
  create render source

record running:
  read existing tape at playhead
  mix with input according to record mode/level
  write committed result into render source

record stop:
  split/remove affected portions
  create new take for rendered span
```

This is Useless Taper destructive overdub behavior.

### Varispeed Recording Model

Tape time and host time are separate.

```text
normal speed:
  1 host sample = 1 tape sample

playback speed S:
  playhead advances by S tape samples per host sample
  source read position advances by S source samples per host sample
  pitch changes with speed

recording speed S:
  playhead advances by S tape samples per host sample
  recorded source stores incoming host samples
  take maps tape duration to source duration using speed-aware metadata
```

First build policy:

- varispeed playback and pure JS varispeed recording are implemented in the model;
- varispeed recording stores incoming host samples unchanged in source audio;
- the take stores source-to-tape mapping via `sourceLengthSamples`;
- recording at 2x creates a take that occupies twice as much tape time as source time;
- playing that take at 2x sounds normal, while playing at 1x sounds slower/lower;
- tape style quality degradation is a later render/playback coloration layer, not required for the first data model.

Open design choice:

```text
Option A: source is stored at host rate and take stores speed mapping.
Option B: source is resampled/rendered into tape-rate form at record time.
```

Chosen model implementation: Option A. Source audio remains in recorded host time, and take metadata maps source time to tape time.

Rendered destructive operations are different:

- overdub render commits a new source for the affected tape span;
- merge drop commits a new source;
- bounce commits a new source;
- those rendered takes are flattened to 1:1 source/tape mapping for the rendered segment.

### Fade / Crossfade Policy

Useless Taper updates added crossfades after Lift/Drop and fixed loop pops/misalignment. The clone needs explicit fade policy.

Initial constants:

```text
EDIT_FADE_MS = 3
LOOP_CROSSFADE_MS = 5
MIN_FADE_SAMPLES = 16
MAX_FADE_SAMPLES = 1024
```

Rules:

- `takeFadeIn` and `takeFadeOut` are stored per take;
- Split can create zero fades unless the split would click in playback testing;
- Lift/Drop replace boundaries receive edit fades;
- rendered joins bake or preserve fades according to render mode;
- loop playback uses loop crossfade when enabled;
- fade length must clamp to half the affected take length.

### Split

```text
if selected take contains playhead:
  create left take metadata
  create right take metadata
  remove original take
```

No source render.

### Lift

```text
resolve selection
write clipboard metadata
remove selected material from take table
```

If lifting a range inside a take, resolve the selected tape range into source-aware segment metadata:

```text
sourceTrimStart = sourceLengthForTapeOffset(selectionStart - take.start)
clipboard.sourceStart = take.sourceStart + sourceTrimStart
clipboard.sourceLength = sourceLengthForTapeLength(selectionLength)
```

Do not use `sourceStart + tapeLength` unless `take.length == take.sourceLength`.

### Drop

```text
read clipboard
place copied take metadata at playhead
resolve overlap according to chosen Useless Taper behavior
advance playhead by clipboard length
```

Default behavior:

- dropping into empty space creates take metadata only;
- dropping over existing material performs a destructive tape-style replace over the overlapped span;
- the replaced span is split at drop boundaries;
- the dropped material becomes the visible take for that span;
- clipboard remains valid after drop;
- playhead advances to the end of the dropped material.

Open behavior to verify on hardware:

- exact Useless Taper behavior when Drop overlaps a clip;
- whether overlap should always replace, overdub, or refuse in any special case.

### Reverse Selection

```text
resolve selected take or single-track range
render selected tape span
reverse rendered stereo audio
replace the same tape span with a new committed source/take
```

Rules:

- Reverse selection is destructive and undoable.
- Reversing a full take replaces it with one reversed take in the same position.
- Reversing an inner range preserves the material before and after the range.
- Multi-track reverse is not implemented yet; it must be explicit rather than accidental.

### Normalize Selection

```text
resolve selected take or single-track range
render selected tape span
find stereo peak
apply gain so peak reaches targetPeak
replace the same tape span with a new committed source/take
```

Rules:

- Normalize selection is destructive and undoable.
- Default `targetPeak` is `1.0`.
- Reversing/normalizing an inner range preserves the material before and after the range.
- Silent material is rejected instead of creating an unnecessary rendered take.
- Multi-track normalize is not implemented yet; it must be explicit rather than accidental.

### Join

```text
find nearest adjacent compatible take
if source ranges are contiguous:
  metadata join
else:
  render joined source
  create one take
```

For metadata join, contiguity is checked in source time:

```text
left.sourceStart + left.sourceLength == right.sourceStart
```

The joined take length is the sum of tape lengths. The joined source length is the sum of source lengths.

If adjacent takes are not source-contiguous, the same join command renders the joined span into a new committed source. If a single-track range is selected, the same command joins that selected region into one rendered take, preserving gaps as silence.

### Grid Split

```text
resolve selected single-track range
find beat/bar markers inside the range
split any take crossing those markers
```

Rules:

- grid split only cuts; it never moves, quantizes, duplicates, or warps audio;
- beat/bar length comes from the active tape grid metadata;
- if no take crosses a grid marker, the command fails without changing tape state.

### Insert Blank

```text
split all takes crossing the splice point
shift all takes at or after the splice point later by blank length
leave empty tape between the split pieces
update loop/playhead/selection after the splice point
```

Rules:

- insert blank is global across the active tape, not per-track clip editing;
- it is destructive and undoable;
- it fails if the active tape would exceed its fixed tape length;
- it creates silence by absence of takes, not by fake silent takes.

### Bounce With Speed Changes

```text
read source tape while writing destination track at normal destination time
apply speed automation to source tape read position
commit rendered audio into destination take
```

Rules:

- speed automation is printed into the bounced audio;
- the destination take is normal 1:1 committed audio;
- this is a tape resampling gesture, not non-destructive automation.

### Slide

```text
delta = requested movement
clamp delta to nearest left/right take collision
update selected take timelineStart
```

No source render.

### Bounce

```text
read selected source bus or tape mix
write new source
create take on destination track
```

### Lift All

```text
resolve loop range or selected multi-track range
copy all four tracks into clipboard
remove lifted material from tape
```

Default behavior:

- only actual takes inside the lifted range are copied;
- empty tracks remain empty metadata, not fake visible takes;
- relative timing between tracks is preserved;
- mute and pan can be preserved in clipboard metadata for Useless Taper-style behavior.

Reason:

- Useless Taper changelog suggests multi-track drop and lift behavior was refined over time.

### Loop + Record

Default behavior:

- if loop is enabled and recording passes loop end, recording wraps and overdubs immediately;
- there is no automatic one-pass stop unless we explicitly add an optional terminal record mode;
- turning loop off preserves loop markers.

Reason:

- Useless Taper users report that recording into a loop keeps overdubbing after the first pass unless they stop precisely or disable loop.

## Import Strategy

Import must behave like recording from a pre-existing source.

```text
import audio file
decode/resample to engine rate
append to source pool
create source metadata
create corresponding take/clip metadata
```

Supported future import targets:

- file dropped into Max device;
- Ableton clip audio rendered/sent into device;
- recorded plugin input;
- Move sample import if later supported.

The timeline should not care where a source came from.

Reference import/export lessons:

- MTP is the primary file import/export path.
- Imported tape WAV should create a clip/take, not only raw audio.
- Exported tape WAV should be trimmed to actual recorded content length where possible.

## Ableton Recording Strategy

Ableton input recording is just source creation.

Possible inputs:

- plugin audio input;
- sidechain input if available;
- internal instrument output routed into the device;
- master/tape bus for resampling.

All become:

```text
new source -> new take
```

## Limits For First Build

Suggested first constants:

```text
SAMPLE_RATE = host samplerate
TRACKS = 4
CHANNELS_PER_TRACK = 2
MAX_TAPES = 8
MAX_TAKES = 256
MAX_SOURCES = 256
MAX_CLIPBOARD_TAKES = 64
SOURCE_POOL_SECONDS = decide after memory test
```

Do not finalize memory-heavy constants until testing C++/Max memory behavior.

## First Build Scope

Build this first:

```text
empty engine
single active tape state
take table
source pool
manual test source
playback through take table
record first take
select take under playhead
split
lift whole take
drop whole take
visual snapshot renderer
```

Do not build first:

```text
overdub
reverse
varispeed recording
multi-track UI
import UI
bounce
undo
album
Move version
```

## Acceptance Tests

### Metadata Tests

- create one source;
- create one take;
- split take at sample N;
- lift right take;
- drop right take elsewhere;
- join adjacent takes.
- assert same-track overlap is impossible after every command;
- serialize and restore debug snapshot;
- create undo checkpoint for split/lift/drop.

### Playback Tests

- play across gap gives silence;
- play across take boundary does not click beyond expected edit point;
- four tracks mix correctly;
- pan and level work.

### Visual Tests

- UI shows exactly the takes in engine snapshot;
- deleting a take in engine removes it visually;
- UI click sends command, engine returns selection;
- UI never stores its own take list.

### Future Audio Tests

- imported source plays at correct speed;
- imported source creates a take/clip;
- tape export trims to actual content length;
- lifted/dropped source sounds identical;
- overdub render sounds like existing tape plus input;
- merge drop creates one committed source.
- undo restores tape state after lift/drop/split.

## Reference Behavior Test Matrix

These tests describe behavior that originally came from hardware research and should be verified against Useless Taper behavior as the implementation matures.

### Drop Overlap

- Drop single take onto empty area on same track.
- Drop single take fully over existing clip on same track.
- Drop single take partially over start of existing clip.
- Drop single take partially over end of existing clip.
- Repeated Drop over existing material.
- Lift from track 1 and Drop to track 2.

### Region Lift

- Loop fully inside one take.
- Loop crosses two takes.
- Loop crosses take plus gap.
- Region Lift on active track.
- Lift All with some empty tracks.

### Merge Drop

- Set track levels/pans, Lift All, change mixer, then Merge Drop.
- Confirm whether Merge Drop uses clipboard mixer state.
- Confirm mute handling in merged material.

### Loop Record

- Record with loop enabled.
- Let recording wrap once.
- Listen for boundary pop.
- Verify whether first pass immediately overdubs on second pass.
- Repeat with reverse near tape start.

### Undo

- Undo Split.
- Undo Lift.
- Undo Drop.
- Undo overdub.
- Undo imported clip/drop.
- Redo each operation.

### Varispeed / Sync

- Record at non-normal tape speed.
- Playback at normal speed.
- Change speed while recording.
- Verify external clock/tape speed interaction.

## Edge Cases To Support

### Take Boundaries

- split at take start is a no-op;
- split at take end is a no-op;
- split outside selected take is a no-op;
- zero-length takes are invalid;
- take starts and ends are sample-accurate.

### Collision And Overlap

- slide clamps at nearest neighboring take;
- slide cannot create overlap;
- drop overlap uses replace semantics unless later Useless Taper testing proves otherwise;
- overdub overlap uses render semantics;
- join across a gap renders a new committed source or keeps a declared gap, depending on selected clone mode.

### Clipboard

- clipboard survives repeated Drop;
- Lift replaces previous clipboard;
- failed Drop must not clear clipboard;
- clipboard may contain single take, range, or multi-track range;
- clipboard preserves relative track offsets;
- clipboard preserves track level/pan/mute for multi-track and merge drop operations;
- clipboard sources are reference-counted logically, not deleted immediately.

### Loop

- loop start must be before loop end;
- loop end can reach tape end;
- loop outside tape content is allowed if Useless Taper-style empty tape navigation is desired;
- loop is not selection;
- loop-from-take sets markers without changing selected take.

### Source Pool

- source pool full must produce an engine error event;
- import with unsupported sample rate must resample or reject;
- import with invalid file must reject without changing tape state;
- render failure must rollback metadata changes.

### Visual Sync

- UI state after any command must come from engine snapshot;
- UI cannot keep deleted takes visible;
- UI cannot create empty blocks unless engine reports them;
- playhead display must use engine playhead;
- waveform peaks may be approximate, but take boundaries cannot be approximate.

### Undo

- destructive commands create undo checkpoints;
- undo must restore take table, source references, clipboard if affected, selection, loop, and transport where appropriate;
- source audio can remain allocated even when undo removes references;
- redo must be invalidated after a new destructive command;
- render failure must not create an undo checkpoint.

## Design Decision

The visual layer is replaceable.

If we later rebuild the UI, the engine and command/state contract should remain valid. This is the main safeguard against the project becoming visually impressive but technically inconsistent.
