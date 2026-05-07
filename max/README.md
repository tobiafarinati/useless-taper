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
2. Open `max/patchers/useless_taper_ui_v0.maxpat` in Max.
3. If `useless.taper~` is not found, add `/Users/tobiafarinati/Desktop/useless-taper/max` to Max's File Preferences search path, then reopen the patch.
4. Allow microphone access if macOS asks.
5. Speak into the microphone, click `record_start 0 0`, then click `record_start 0 0` again or `stop`.
6. Click `snapshot` once if you want to inspect the current state.
7. Click `stop` again to rewind to zero, then `play`.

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
seek <sample>
loop <enabled> <start> <end>
record_start <track> <sample>
  while already recording: stop, commit the take, and rewind to zero
record_stop
split
lift
drop
join
undo
redo
```

Initial signal behavior:

```text
adc~ microphone input -> optional record input -> C++ playback block -> ezdac~
```

The external should eventually emit compact snapshot/event data for Max UI patchers.
