# OP-1 Tape Reverse Engineering

Purpose: technical behavior spec for building an OP-1-style tape recorder clone.

This is not a visual mood board. It describes the machine behavior we need to reproduce.

## Source Priority

1. Official Teenage Engineering OP-1 Field guide.
2. Official OP-1 Field OS changelog.
3. Official Teenage Engineering OP-1 original tape guide.
4. Community reports only when they clarify ambiguous behavior.

Known sources:

- https://teenage.engineering/guides/op-1
- https://teenage.engineering/downloads/op-1/field
- https://teenage.engineering/guides/mtp
- https://teenage.engineering/guides/op-1/original/tape-mode
- https://op-forums.com/t/does-the-region-lift-function-actually-work/7182

## Version Target

The clone follows OP-1 Field behavior when Field differs from the original OP-1.

Reasons:

- OP-1 Field is the newer tape design.
- OP-1 Field has 4 stereo tracks.
- OP-1 Field stores up to 8 tapes.
- OP-1 Field tape is 32-bit.
- OP-1 Field adds tape styles.
- OP-1 Field updates reveal corrected edge cases around clips, lift, drop, crossfades, import, multitrack behavior, loop pops, and undo.

## Mental Model

OP-1 Field tape is a four-track stereo tape machine.

The user records material onto tape, then manipulates recorded takes with tape-style operations.

The correct clone model is:

```text
Transport
  one playhead
  one speed
  one direction
  optional loop markers

Tape
  4 stereo tracks
  shared timeline
  gaps are silence

Takes
  recorded regions on tracks
  selected by track + playhead
  can be lifted, dropped, split, slid, joined

Clipboard
  last lifted take or multi-track region
  can be dropped repeatedly
```

## OP-1 Field Tape Facts

- Each tape has 4 stereo tracks.
- Each track has 6 minutes at normal tape speed.
- Up to 8 tapes can be stored.
- Tape resolution is 32-bit.
- Tape has styles: studio 4-track, vintage 4-track, porta 4-track, disk mini.
- The orange encoder controls recording level.
- Shifted orange controls recording pan.
- T1-T4 are tape tracks in tape mode.
- Shift + Lift lifts all four tracks within an active loop.
- Join joins two nearby takes.
- Shift + Rec arms recording.
- Shift + Play plays in reverse.
- Shift + arrows jump between beat markers.
- Mixer controls level and pan for the four tape tracks.
- Track mute is part of mixer behavior.
- MTP is the primary import/export path for tape files on OP-1 Field.

## Observed User-Level Behavior

### Record

Basic record flow:

```text
select sound/input
enter tape mode
select T1-T4
set record level and recording pan
press REC + PLAY
perform
press STOP
rewind
play back
```

Technical interpretation:

- recording creates a take on the selected track;
- recording can be panned before tape on OP-1 Field;
- take start is the playhead position at record start;
- take length is record stop minus record start, in tape time;
- the recorded source audio must be associated with that take.

### Overdub

Official behavior:

```text
If recorded material exists on the same track, recording overdubs.
To avoid overdub, lift the existing take out first.
```

Technical interpretation:

- record over empty timeline creates a new take;
- record over existing take commits input plus existing playback into new audio;
- the affected span must become a new editable take or set of takes;
- material outside the affected span remains intact;
- if the record pass crosses take boundaries, the timeline must be split exactly at the record boundaries.

This is a destructive tape operation from the user's point of view, even if our internal engine uses metadata and source pools.

### Playback

Playback uses one shared playhead across all tracks.

At each sample:

```text
for each track:
  find take covering playhead
  if found, read source audio at take-relative offset
  else silence
mix tracks
```

### Rewind / Fast Forward / Scrub

- Arrow keys move through tape.
- Blue encoder scrubs precisely.
- Stop + left jumps to tape start.
- Stop + right jumps to the end of the last take.
- Shift + arrows jump by bar when beat markers are available.

Technical interpretation:

- playhead movement is independent from takes;
- take selection follows the playhead and active track;
- bar navigation depends on tempo/beat-match state.

### Take Selection

Official behavior:

- recorded material appears as grey takes;
- active track material turns orange;
- a take under the tape head turns blue and is ready for edit/move.

Technical interpretation:

```text
inactive track take = passive
active track take = track-active
active track take under playhead = selected/editable
```

We should copy this state model even if our colors differ.

### Lift

Official behavior:

- Lift cuts the active take into memory.
- Lift can be used as delete.
- Drop can place the lifted take back.
- Drop can be repeated multiple times.

Technical interpretation:

```text
clipboard = selected take metadata + referenced audio
remove selected take from track
do not destroy source audio immediately
```

If a lifted range is only part of a take, split first or region-lift by loop markers.

### Drop

Official behavior:

- Drop places the last lifted material at the playhead.
- Repeated Drop pastes multiple copies.
- After each Drop, tape moves to the end of the dropped take.

Technical interpretation:

```text
insert or place clipboard take at playhead on selected track
advance playhead by dropped length
clipboard remains valid
```

Open question:

- If destination overlaps an existing take, OP-1 behavior must be tested carefully. For now assume drop commits destructively into the destination area or refuses/overwrites according to take collision rules discovered later.

### Split

Official behavior:

- Split cuts a take at the playhead.

Technical interpretation:

```text
if selected take covers playhead:
  left.length = playhead - take.start
  right.start = playhead
  right.sourceStart = take.sourceStart + left.length
```

No audio render is needed for a clean split.

### Join

Official behavior:

- Shift + Split joins takes.
- It joins the next closest take on either side of the active one.
- Repeated Join can join multiple takes.

Technical interpretation:

- find nearest adjacent compatible take on same track;
- if the two source ranges are contiguous, join metadata only;
- otherwise render a new source take containing both with the gap/crossfade behavior we decide from testing.

### Slide

Official behavior:

- Shift + Blue encoder slides a take.
- A take can slide until its start or end would interfere with another take.

Technical interpretation:

- slide changes `timelineStart`;
- source audio does not move;
- collision with neighboring takes clamps movement.

### Loop

Official behavior:

- Loop In sets loop start.
- Loop Out sets loop end.
- Loop Toggle turns looping on/off.
- Shift + Loop loops current take.
- With loop active, bar jumps can shift loop sections during playback.

Technical interpretation:

- loop markers are transport markers;
- loop is not selection;
- selected take can set loop range as a shortcut;
- playback wraps only when loop is enabled.

### Region Lift

Official behavior:

- Region Lift uses loop in/out to define the part to lift.

Community ambiguity:

- some users report that single-track region lift may require splitting the take first;
- Shift + Lift is associated with lifting all tracks.

Implementation decision:

- first implement take lift exactly;
- then implement loop-range lift as an explicit operation;
- keep single-track region lift and all-track region lift separate in our UI, even if OP-1 hardware combines them through modifiers.

### Lift All / Drop All / Merge Drop

Official and Field behavior:

- Shift + Lift lifts all tracks.
- OP-1 Field has multi-track drop and merge drop behavior.
- Changelog mentions merge drop and fixes for multi-track drop.
- OP-1 Field updates mention that lifting multiple tracks to sampler keeps mute and pan info.
- OP-1 Field merge drop uses clipboard mixer levels rather than active mixer levels.

Technical interpretation:

Clipboard must support:

```text
single take
single-track range
multi-track range
merged audio render
```

Clipboard metadata should preserve:

```text
relative track positions
track mute
track pan
track level
source references
```

### Varispeed

Official behavior:

- tape speed can change at any time, including during recording;
- speed changes pitch;
- faster tape speed means higher recording quality;
- shifted speed changes happen in fixed steps.

Technical interpretation:

- transport speed is a global tape parameter;
- playback rate and pitch are coupled;
- recording at non-normal speed must print audio in tape-time behavior, not as a detached effect;
- exact quality degradation can be modeled later, but the data model must allow speed-dependent recording.

### Reverse

Official behavior:

- Shift + Play starts reverse playback.
- Reverse tape trick changes tape direction while rolling.

Technical interpretation:

- direction is part of transport;
- reverse is not an audio effect;
- playhead moves backward;
- recording in reverse should write tape in reverse direction.

### Rec Arm / Manual Tape Movement

Official behavior:

- Shift + Rec puts tape in rec arm with reels still.
- Blue encoder moves tape back and forth manually.
- Pitch varies with manual movement speed.

Technical interpretation:

- record can be armed without automatic transport;
- scrub velocity drives write speed and pitch.

This should be a later feature, but the transport model must not prevent it.

### Bounce / Out-To-In

Official behavior:

- out-to-in records everything you hear to the selected track;
- this works as bounce recording.

Technical interpretation:

- input source can be external input, instrument output, tape mix, or full output bus;
- bounce creates committed audio on the destination track.

### Backup / Export

Official behavior:

- tape file import/export uses MTP on OP-1 Field;
- OP-1 Field OS updates mention tape WAV import creating clips;
- OP-1 Field OS updates mention tape WAV exports trimmed to actual recording length;
- album/mixdown is separate from tape track export.

Technical interpretation:

- tape track render and stereo album render are separate outputs;
- track export should not include mixer/master processing unless explicitly rendering album.
- importing audio must create both source audio and corresponding clip/take metadata.
- exporting tape tracks should trim to actual content length when possible.

## Internal Architecture We Should Build

### Fixed Engine Objects

```text
TransportState
TapeState
TrackState[4]
TakeTable
SourcePool
Clipboard
SelectionState
LoopState
```

### Take Table

RNBO-friendly fixed arrays:

```text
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
```

### Source Pool

Append-only audio storage:

```text
sourceBufferL
sourceBufferR
sourceStart[sourceId]
sourceLength[sourceId]
```

Source audio should not be physically moved during normal editing.

### Rendering Rules

Metadata-only operations:

- split;
- lift whole take;
- drop without overlap;
- slide;
- simple loop marker edits.

Render-required operations:

- overdub;
- join non-contiguous sources;
- merge drop;
- bounce/out-to-in;
- destructive replace over existing material;
- crossfade commit if needed.

## Implementation Order

1. Take table only.
2. Playback through take table.
3. Record first take.
4. Select take under playhead.
5. Split.
6. Lift.
7. Drop.
8. Slide.
9. Join.
10. Loop markers.
11. Overdub render.
12. Varispeed.
13. Reverse.
14. Four-track UI.
15. Bounce/resample.

## Open Questions To Verify Later

- Exact Drop behavior when destination overlaps another take.
- Exact OP-1 single-track Region Lift behavior.
- Exact OP-1 Field multi-track Drop behavior after the 1.6.x fixes.
- Exact OP-1 Field Merge Drop behavior after the mixer-level fix.
- Exact crossfade lengths after Lift/Drop on OP-1 Field.
- Exact scope and command behavior of tape undo.
- Exact tape speed ratios and quality model.

## Lessons From OP-1 Field Updates

- Tape undo exists, so destructive operations should produce undoable command snapshots.
- Imported tape WAV files create corresponding clips, so import must produce both source audio and take metadata.
- Tape WAV files are trimmed to actual recording length, so export should not blindly export full tape duration.
- Crossfades after Lift/Drop were added, so edit boundaries need microfades.
- Multi-track Drop had bugs, so clipboard must preserve exact per-track offsets and source references.
- Merge Drop exists and must be treated as a render operation.
- Merge Drop mixer level behavior was corrected to use clipboard mixer levels, so clipboard mixer state matters.
- Lifting clips from one track and dropping on another had a bug, so track remapping must be explicit.
- Loop pops and misalignment were fixed repeatedly, so loop boundaries need sample-accurate handling and fades.
- Reverse loop at tape start had a fix, so reverse playback around zero must be a specific edge test.
- Sliding takes in small increments had a fix, so slide precision must be sample-accurate or at least sub-pixel internally.
- Rec-armed out-in recording had noise fixes, so armed recording must be separated from normal transport recording.
