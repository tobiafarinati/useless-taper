# Max for Live General Knowledge Base

Purpose: general AI-readable reference for designing Max for Live instruments, audio effects, MIDI effects, MIDI tools, Live API devices, UI devices, and wrappers around RNBO/Gen cores.

Status: primary knowledge base.

Last verified: 2026-05-01.

## Official Sources

- Max for Live overview: https://docs.cycling74.com/userguide/m4l/_m4l_overview/
- Creating Max for Live devices: https://docs.cycling74.com/userguide/m4l/live_creatingdevices/
- Creating Audio Effect devices: https://docs.cycling74.com/userguide/m4l/live_audiodevices/
- Max for Live limitations: https://docs.cycling74.com/userguide/m4l/live_limitations/
- Device parameters: https://docs.cycling74.com/userguide/m4l/live_parameters/
- Creating Live API devices: https://docs.cycling74.com/userguide/m4l/live_api/
- Live API overview: https://docs.cycling74.com/api/latest/max7/vignettes/live_api_overview/
- Max for Live MIDI Tools: https://docs.cycling74.com/userguide/m4l/live_miditools/
- Sharing Max for Live devices: https://docs.cycling74.com/userguide/m4l/live_sharing/
- Max externals overview: https://docs.cycling74.com/userguide/externals/
- Max SDK repository: https://github.com/Cycling74/max-sdk
- Max package template: https://github.com/Cycling74/max-package-template
- Max 8.2 SDK overview: https://cycling74.com/articles/the-max-8-2-sdk-an-overview
- `plugin~`: https://docs.cycling74.com/reference/plugin~
- `plugout~`: https://docs.cycling74.com/reference/plugout~
- `live.path`: https://docs.cycling74.com/reference/live.path
- `live.object`: https://docs.cycling74.com/reference/live.object
- `live.observer`: https://docs.cycling74.com/reference/live.observer
- `live.remote~`: https://docs.cycling74.com/reference/live.remote~
- `buffer~`: https://docs.cycling74.com/reference/buffer~/
- `waveform~`: https://docs.cycling74.com/api/latest/max8/refpages/waveform~/
- `pattr`: https://docs.cycling74.com/reference/pattr/

## What Max for Live Can Build

Max for Live can build:

- Audio Effects;
- MIDI Effects;
- Instruments;
- MIDI Transformations and Generators;
- control-surface utilities;
- sequencers and modulators;
- Live API tools;
- custom UI/editor devices;
- wrappers around RNBO, Gen, JavaScript, or Node for Max components.

Always start from the correct Live device template because it defines the valid I/O and host context.

## Device Types

Audio Effect:

```text
Live audio input -> plugin~ -> MSP/RNBO/Gen DSP -> plugout~ -> Live audio output
```

MIDI Effect:

```text
Live MIDI input -> notein/midiin -> MIDI processing -> noteout/midiout -> downstream device
```

Instrument:

```text
Live MIDI input -> notein/midiin -> synth/sampler -> plugout~
```

MIDI Tool:

```text
live.miditool.in -> transform/generate clip MIDI data -> live.miditool.out
```

MIDI Tools are for manipulating/generating MIDI clip data, not for normal realtime MIDI effects.

## Audio I/O

By convention:

```text
plugin~ 1 2
plugout~ 1 2
```

Verified facts:

- `plugin~` receives audio from Live in a Max for Live audio device.
- If no channels are specified, `plugin~` defaults to two input channels.
- `plugout~` sends audio back to Live.
- Standard Max for Live audio effect I/O is limited to two channels.
- Sending audio between Max for Live devices using Max `send~`/`receive~` is not supported.

Use MC or special routing only when the design specifically requires it and Live routing supports the intended behavior.

## MIDI I/O

Realtime MIDI devices commonly use:

```text
notein
noteout
midiin
midiout
ctlin
ctlout
midiparse
midiformat
```

Max for Live MIDI limitations:

- MIDI input/output is limited to messages Live passes between devices.
- Direct system MIDI driver access is not available in the same way as standalone Max when authorized only through Live.
- SysEx/program-change behavior depends on what Live recognizes and passes.

Use Live MIDI routing and device placement rather than direct driver assumptions.

## Parameters

Max for Live includes `live.*` UI objects designed for Live's parameter system:

```text
live.dial
live.toggle
live.menu
live.text
live.tab
live.slider
live.numbox
```

Parameter fields to set carefully:

- Long Name;
- Short Name;
- Type: Float, Int, Enum, Blob;
- Range/Enum;
- Unit Style;
- Initial Enable and Initial;
- Parameter Visibility;
- Clip Modulation Mode/Range;
- Exponent;
- Steps;
- Update Limit;
- Defer Automation Output.

Visibility meanings:

- Visible/automatable: good for performance controls.
- Stored Only: saved in presets/sets but not automated.
- Hidden: ignored for storage/recall where appropriate.
- Visible (Not Stored): useful for momentary or UI-only controls.

Use `set`/`assign` style messages to update UI without creating unwanted feedback loops or undo spam.

## Persistence

Use:

```text
pattr
pattrstorage
autopattr
dict
coll
Live parameter storage
```

Guidelines:

- Use Live parameters for user controls that should automate/map.
- Use `pattrstorage`/`dict` for structured state not suitable as automation lanes.
- Store version numbers in complex saved dictionaries so future migrations are possible.
- Keep audio buffers and large assets separate from small parameter state.

## Live API

Use Live API when the device needs to inspect or control the Live Set.

Core objects:

```text
live.path      navigate Live object model paths
live.object    get/set properties and call functions
live.observer  observe properties/children
live.remote~   signal-rate control of selected Live parameters
```

Verified constraints:

- Live API runs on Live's main thread.
- Messages to/from Live API are automatically deferred.
- Do not use Live API for sample-accurate audio/MIDI timing.
- Do not modify the Live Set directly from a spontaneous observer notification path.
- Not every Live property is accessible or observable.

Use Live API for:

- transport state;
- tempo;
- selected track/clip/device;
- clip metadata;
- device parameter mapping;
- browser/control utilities.

Avoid Live API for:

- per-sample DSP;
- high-rate modulation unless using `live.remote~` deliberately;
- large audio data movement;
- timing-critical sequencing.

## Buffers, Samples, and Waveforms

Use:

```text
buffer~
waveform~
peek~
poke~
record~
play~
groove~
info~
```

Design notes:

- `buffer~` stores audio samples.
- `waveform~` can display/edit a `buffer~`.
- `peek~` reads/writes buffer samples.
- `record~`, `play~`, and `groove~` are useful for standard record/playback workflows.
- For custom tape/looper behavior, a Gen/RNBO engine may be more reliable than chaining high-level playback objects.

Do not block Live's main thread with huge synchronous buffer edits. Chunk long operations.

## Scheduler and Audio Thread Boundaries

Separate:

- audio-rate DSP;
- scheduler/UI events;
- Live API events;
- file I/O;
- drawing;
- network/API calls.

Rules:

- Audio-rate work belongs in MSP/Gen/RNBO.
- UI and Live API work belongs in Max scheduler/JS.
- File and network work should not block performance-critical operations.
- Use `deferlow`, queues, or chunked jobs where appropriate.

## Native Externals

Use a native external when:

- the audio core needs C/C++ performance or deterministic memory behavior;
- MSP block processing is the integration point;
- the Max patch should remain a command/UI wrapper around a stable engine;
- the same engine may later be tested outside Max.

Recommended architecture:

```text
Max/MSP external
  -> message methods convert Max atoms to core commands
  -> dsp64 perform method moves audio blocks only
  -> core emits bounded state/events
  -> Max UI renders snapshots/events
```

Keep the external wrapper thin. The external should not duplicate take tables, source mapping, overlap rules, undo rules, or tape timelines.

Build notes:

- Cycling '74's Max SDK is the primary low-level C/C++ SDK for externals.
- The SDK uses CMake in current examples/templates.
- Clone SDK repositories recursively when submodules are required.
- On Apple Silicon, unsigned built externals may need ad-hoc codesigning.
- Do not vendor the Max SDK into a project unless there is an explicit packaging decision.

C++ object notes:

- Max object memory is allocated through Max object allocation APIs.
- Do not assume C++ constructors/destructors run for fields embedded directly in a Max object struct.
- Store non-trivial C++ state behind a pointer allocated with `new`, or use a known SDK pattern that explicitly constructs/destructs it.
- Call `dsp_free` for MSP objects during free.

Realtime notes:

- Do not allocate, lock, print, parse JSON, or perform file I/O inside the audio perform method.
- Pre-size scratch buffers during setup or DSP changes.
- Route heavy editor commands outside the audio callback.
- Keep message-side commands deterministic and bounded when they may be triggered during playback.

## UI Design

Use Presentation Mode for user-facing layout. Keep patching logic separate from presentation where possible.

Useful UI groups:

- compact controls for common performance actions;
- collapsible/secondary editor views for deep state;
- clear visual state feedback;
- meters where audio levels matter;
- waveform/timeline views for sample tools.

Avoid making every internal state visible as an automatable parameter. Too many parameters make Live automation and controller mapping noisy.

## RNBO and Gen in Max for Live

Good architecture:

```text
Max for Live wrapper
  Live UI
  Live API
  persistence
  file/waveform tools
  rnbo~ or gen~ core
```

Use RNBO/Gen for:

- DSP;
- sample-accurate timing;
- portable core logic;
- eventual export to other targets.

Use Max for:

- UI;
- Live API;
- preset browser;
- waveform display;
- editing commands;
- asset management.

If a device may later target Move, keep the RNBO core free of Live API and Max-only UI dependencies.

## Packaging and Sharing

For shareable devices:

- include required abstractions;
- include JS files;
- include media/assets;
- avoid absolute local paths;
- test on a clean copy of the Live Set/device;
- document required Max packages/externals;
- freeze or package dependencies when appropriate.

## Device Design Checklist

Before implementation:

- choose device type: Audio Effect, MIDI Effect, Instrument, MIDI Tool;
- define I/O;
- list visible parameters;
- list stored-only internal state;
- decide whether Live API is required;
- decide whether RNBO/Gen is required;
- identify assets/buffers;
- plan preset/state persistence;
- plan CPU-heavy operations and chunking.

Before delivery:

- test audio/MIDI passthrough;
- verify parameter automation/storage;
- verify Live Set reload;
- verify no missing files;
- verify UI layout in Presentation Mode;
- verify CPU use and latency;
- document known limitations.

Native external reload rule:

- Max can keep a compiled external class loaded in memory after the `.mxo` file is rebuilt.
- If a C++ external adds or removes messages/methods, quit Max completely with `Cmd+Q` before testing.
- Reopening only the patch can still use the old in-memory class and produce errors like `doesn't understand "track"` even when the rebuilt bundle contains the method.
- Before blaming the patch, verify the installed bundle with `strings path/to/useless.taper~ | rg "method_name"`.

## Common Patterns

Audio effect:

```text
plugin~ -> gain/safety -> DSP -> wet/dry -> limiter -> plugout~
```

Instrument:

```text
notein/midiin -> voice allocator -> synth/sampler -> audio output
```

Sequencer:

```text
transport/clock -> pattern state -> MIDI notes or audio triggers
```

Modulator:

```text
LFO/envelope/random source -> Live parameter via mapping or live.remote~
```

Editor:

```text
UI + waveform/dict state -> chunked edit jobs -> buffer/state mutation
```

RNBO wrapper:

```text
Live UI params -> rnbo~ params/messages
rnbo~ audio/MIDI -> Live outputs
Max stores project/editor state
```
