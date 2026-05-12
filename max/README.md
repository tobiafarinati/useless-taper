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

For local Max loading, use:

```text
tools/build_max_external.sh
```

This builds the external and creates:

```text
max/externals/useless.taper~.mxo -> build/max/externals/useless.taper~.mxo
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
```

Initial signal behavior:

```text
adc~ microphone input -> optional record input -> C++ playback block -> ezdac~
```

The external should eventually emit compact snapshot/event data for Max UI patchers.
