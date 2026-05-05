# OP-1 Tape Recorder Reference

Purpose: compact reference for the OP-1 tape workflow.

This file is supporting context. The detailed implementation interpretation lives in:

```text
docs/04-projects/useless_taper_reference_research.md
```

## Primary Sources

- Teenage Engineering OP-1 Field user guide: https://teenage.engineering/guides/op-1
- Teenage Engineering OP-1 Field OS updates: https://teenage.engineering/downloads/op-1/field
- Teenage Engineering MTP guide: https://teenage.engineering/guides/mtp
- Teenage Engineering OP-1 original tape mode guide: https://teenage.engineering/guides/op-1/original/tape-mode

## Core Facts

- OP-1 Field tape has 4 stereo tracks.
- All tracks share one transport timeline.
- OP-1 Field stores up to 8 tapes.
- OP-1 Field tape length is 6 minutes per track at normal tape speed.
- OP-1 Field tape is 32-bit.
- OP-1 Field has four tape styles: studio 4-track, vintage 4-track, porta 4-track, disk mini.
- T1-T4 select tape tracks in tape mode.
- Recording is direct to tape.
- OP-1 Field has recording level and recording pan.
- If recorded material already exists on the same track, tape recording overdubs.
- To avoid overdub, the existing take must be lifted out first.
- Recorded material is referred to as takes.
- Takes are edited by playhead position.
- A take under the playhead can be lifted, dropped, split, slid, or joined.
- Loop in/out are tape markers, not the same thing as a take.
- Region lift uses loop in/out to define a lifted range.
- Varispeed changes speed, pitch, and recording character.
- Reverse is transport behavior.
- Out-to-in recording is used for bounce/resample.
- OP-1 Field uses MTP for import/export of tape files.
- Imported tape WAV files create corresponding clips.
- Tape WAV export is trimmed to actual recording length in recent OP-1 Field OS.

## Editing Vocabulary

```text
Take       Recorded tape segment.
Lift       Cut take/range to clipboard.
Drop       Paste clipboard at playhead.
Split      Cut a take at playhead.
Join       Join active take with nearest adjacent take.
Slide      Move a take until it would collide with another take.
Lift All   Lift all tracks into clipboard.
Merge Drop Drop lifted multi-track material merged to one track.
Loop In    Set loop start marker.
Loop Out   Set loop end marker.
Break      Stop audible tape while loop keeps time internally.
Chop       Tempo-locked repeat tape trick.
```

## Important OP-1 Field Clues

The OP-1 Field changelog confirms that the tape implementation has clip/take-level behavior:

- tape undo;
- clips created from imported WAV;
- crossfades after lift and drop;
- fixes for multi-track drop;
- merge drop;
- merge drop uses clipboard mixer levels;
- lift/drop clipboard surviving power-off;
- lifting multiple tracks keeping mute and pan info;
- MTP tape WAV files trimmed to actual recording length.
- fixes for loop pops and loop misalignment;
- fixes for dropping clips lifted from track starts or across tracks;
- fixes for small-increment take sliding.

These are strong evidence that our clone should use explicit take/clip metadata, not a single raw waveform as the editing model.
