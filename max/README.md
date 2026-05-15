# Useless Taper Max Scaffold

This folder is the Max integration layer.

Current status:

- `externals/useless_taper_tilde.cpp` is a minimal Max/MSP external wrapper scaffold.
- The C++ core remains in `include/useless_taper_core` and `src/useless_taper_core`.
- The Max wrapper owns message routing and audio callback glue only.
- The Max UI must render snapshots from the core; it must not maintain its own take model.

## SDK Requirement

The Max SDK is not vendored in this repo.

Builds expect a Cycling '74 Max SDK checkout.

```text
MAX_SDK_PATH=/path/to/max-sdk
```

Official SDK source:

```text
https://github.com/Cycling74/max-sdk
```

The SDK README recommends cloning recursively and using CMake.

This repo currently uses:

```text
vendor/max-sdk
```

## Intended Build Shape

```text
mkdir -p build/max
cd build/max
cmake ../../max -DMAX_SDK_PATH=../../vendor/max-sdk
cmake --build .
```

Current verified local output:

```text
build/max/externals/useless.taper~.mxo
```

Important: this output is not necessarily the bundle Max loads from the local package.
Manual Max validation must use the installed/copy target below.

Development workflow:

- During active development, edit and test the live Max package under `max/`.
- The installed Max package should be a symlink:
  `~/Documents/Max 9/Packages/UselessTaper -> <repo>/max`.
- Open the development patch from `max/patchers/useless_taper_ui_v0.maxpat`.
- Do not update files under `dist/` for normal development/testing. `dist/` is the packaged/release copy and should only be refreshed when intentionally preparing a package or release.
- Avoid whole-file rewrites of `.maxpat` files. Make targeted patcher edits so diffs stay reviewable.

For local Max loading, use:

```text
tools/build_max_external.sh
```

This builds the external and copies it to:

```text
max/externals/useless.taper~.mxo
```

`tools/run_all_tests.sh` is not enough before manual Max testing after external changes:
it verifies the core and builds under `build/max`, but it does not install/copy the bundle
that the Max package loads. After `tools/build_max_external.sh`, quit Max completely with
`Cmd+Q` before reopening the patcher because Max can keep an old external class in memory.

When in doubt, verify the loaded-target bundle contains the expected message or diagnostic:

```text
strings max/externals/useless.taper~.mxo/Contents/MacOS/useless.taper~ | rg "expected_text"
```

This scaffold is intentionally separated from the normal C++ core tests.

## Current Patch

```text
max/patchers/useless_taper_ui_v0.maxpat
```

Old technical test patchers live under `max/old/patchers`.

Manual Max test:

1. Run `tools/build_max_external.sh`.
2. If the C++ external changed, quit Max completely with `Cmd+Q`.
3. Open `max/patchers/useless_taper_ui_v0.maxpat` in Max.
4. If `useless.taper~` is not found, add `/Users/tobiafarinati/Desktop/useless-taper/max` to Max's File Preferences search path, then reopen the patch.
5. Allow microphone access if macOS asks.
6. Speak into the microphone, click `record`, then click `record` again or `stop`.
7. Click `stop` again to rewind to zero, then `play`.

Important: Max can keep an old external class in memory. If a newly added message says `doesn't understand`, quit Max with `Cmd+Q` and reopen it.

Expected v0 behavior:

- recording creates a take;
- snapshot prints transport/take messages;
- play outputs recorded audio from the C++ core;
- UI is diagnostic only, not the final visual design.

## Max Object Boundary

Proposed object name:

```text
useless.taper~
```

Initial messages:

```text
play
stop
  while recording: stop, commit the take, and rewind to zero
  while playing: stop playback
  while already stopped: rewind to zero
record
  while stopped: record on the active track at the current playhead
  while already recording: stop, commit the take, and rewind to zero
seek <sample>
track <index>
loop <enabled> <start> <end>
record_start <track> <sample>
  while already recording: stop, commit the take, and rewind to zero
record_stop
split
lift
drop
join
reverse_region
normalize_region [targetPeak]
gain_region <gain>
track_level <track> <level>
track_pan <track> <pan>
track_mute <track> <0|1>
track_solo <track> <0|1>
undo
redo
save <absolute-or-Max-resolvable-path>
  writes the portable C++ project byte container to disk
load <absolute-or-Max-resolvable-path>
  reads the portable C++ project byte container and restores through C++ validation
import_audio <absolute-or-Max-resolvable-path>
  decodes WAV, FLAC, or MP3 through the portable C++ audio-file loader and imports it at the active track/playhead
import_buffer <buffer~ name>
  legacy/dev bridge that copies mono/stereo audio from a Max buffer into the C++ core at the active track/playhead
request_waveform <takeId> <visibleStart> <visibleLength> <binCount>
  asks C++ for viewport-resolution peak data; the external replies with `waveform_view`
dual <0|1>
  diagnostic Dual Tape Mode switch; when enabled, T1-T2 are Machine A and T3-T4 are Machine B
machine_play <A|B> <0|1>
  diagnostic per-machine play/stop for Dual Tape Mode
machine_seek <A|B> <sample>
  diagnostic per-machine seek for Dual Tape Mode
machine_speed <A|B> <speed>
  diagnostic per-machine speed for Dual Tape Mode
machine_direction <A|B> <-1|1>
  diagnostic per-machine direction for Dual Tape Mode
machine_reverse <A|B> <0|1>
  diagnostic per-machine reverse toggle for Dual Tape Mode
machine_sync <target A|B> <source A|B>
  diagnostic Dual Tape command that aligns the target machine playhead to the source machine playhead;
  if the target loop is enabled, the target playhead wraps into the target loop.
  Kept as a low-level diagnostic command; the UI exposes resync instead.
machine_resync <target A|B> <source A|B>
  rolling-safe resync command; currently the same deterministic playhead alignment as machine_sync
machine_drift <target A|B> <source A|B> <offset samples>
  diagnostic deterministic drift command; stores source/target/offset and moves target to source + offset;
  if source + offset falls before tape start, the target stays at zero and starts after the missing samples
  have elapsed; if the target loop is enabled, the target playhead wraps into the target loop
machine_drift_clear
  clears the stored deterministic Dual Tape drift relationship
phase <0|1>
  diagnostic Phase Process switch for Dual Tape Mode; requires Dual Tape Mode when enabling
phase_set <enabled 0|1> <reference A|B> <target A|B> <amount ms> <cycle ms> <direction -1|1> <return off|cycle|manual> <return ms>
  diagnostic Phase Process setup; the target machine slips against the reference by amount over cycle time,
  optionally returning to sync according to the return mode
phase_reset
  aligns the phase target to the reference and restarts phase progress
phase_resync
  starts a manual return-to-sync using the current Phase Process return time
phase_print <source A|B> <destination A|B> [triangle|sine|ramp_up|ramp_down|square] [valueA ms] [valueB ms] [cycle ms] [depth 0..1] [length ms]
  prints the source machine into the destination machine using read-offset modulation; if the destination
  machine loop is enabled the loop range is printed, otherwise one cycle is printed from the destination playhead
machine_loop <A|B> <0|1> <start> <end>
  diagnostic per-machine loop range for Dual Tape Mode
```

Initial signal behavior:

```text
adc~ microphone input -> optional record input -> C++ playback block -> ezdac~
```

The external should eventually emit compact snapshot/event data for Max UI patchers.
