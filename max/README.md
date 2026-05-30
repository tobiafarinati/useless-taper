# Useless Taper Max Scaffold

This folder is the Max integration layer.

Current status:

- `externals/useless_taper_tilde.cpp` is a minimal Max/MSP external wrapper scaffold.
- The C++ core remains in `include/useless_taper_core` and `src/useless_taper_core`.
- The Max wrapper owns message routing and audio callback glue only.
- The Max UI must render snapshots from the core; it must not maintain its own take model.
- Product direction: keep one realtime capture path, Resample. The Max wrapper now exposes unified Resample and live Phase messages; legacy Phase Print code remains compatibility/provisional material and must not become a second product workflow.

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

Known gotcha from prior debugging: seeing a successful build is not proof that Max is using
that binary. Always compare the timestamps of:

```text
build/max/externals/useless.taper~.mxo/Contents/MacOS/useless.taper~
max/externals/useless.taper~.mxo/Contents/MacOS/useless.taper~
```

If `max/externals/...` is older, manual patcher testing is still running old code.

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
  with Transport Physics during rundown: second press interrupts residual motion and rewinds immediately to zero
  while already stopped: rewind to zero
record
  while stopped: record on the active track at the current playhead
  with Transport Physics enabled: temporarily bypass Physics during digital capture and restore it when recording stops
  while already recording: stop, commit the take, and rewind to zero
seek <sample>
track <index>
speed <value>
  normal-mode varispeed target; Transport Physics changes how internal tape motion reaches it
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
  Transport Physics uses independent internal A/B motor instances with the same startup, reverse, and rundown model as normal transport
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
phase_print <source A|B> <destination A|B> [triangle|sine|ramp_up|ramp_down|square] [valueA speed] [valueB speed] [cycle ms] [depth 0..1] [length ms]
  legacy/provisional Phase Print path. It remains in the current external, but the product direction is to
  replace this workflow with live Phase modulation captured through the single Resample path.
machine_loop <A|B> <0|1> <start> <end>
  diagnostic per-machine loop range for Dual Tape Mode
```

Initial signal behavior:

```text
adc~ microphone input -> optional record input -> C++ playback block -> ezdac~
```

The external should eventually emit compact snapshot/event data for Max UI patchers.
