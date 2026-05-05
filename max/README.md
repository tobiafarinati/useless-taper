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

## Current Test Patches

```text
max/patchers/useless_taper_external_smoke.maxpat
max/patchers/useless_taper_ui_v0.maxpat
```

Manual Max test:

1. Run `tools/build_max_external.sh`.
2. Open `max/patchers/useless_taper_ui_v0.maxpat` in Max.
3. If `useless.taper~` is not found, add `/Users/tobiafarinati/Desktop/useless-taper/max` to Max's File Preferences search path, then reopen the patch.
4. Turn on the snapshot toggle.
5. Send audio into the device, click `record_start 0 0`, then `record_stop`.
6. Click `seek 0`, then `play`.
7. Check Max Console for `useless_taper_take` and `useless_taper_snapshot` output.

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
seek <sample>
loop <enabled> <start> <end>
record_start <track> <sample>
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
plugin~ input -> optional record input -> C++ playback block -> plugout~
```

The external should eventually emit compact snapshot/event data for Max UI patchers.
