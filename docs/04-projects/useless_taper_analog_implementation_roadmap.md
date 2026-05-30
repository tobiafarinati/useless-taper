# Useless Taper Analog Implementation Roadmap

Purpose: turn the analog tape module design into a staged implementation plan with research-backed algorithms, validation gates, and clear integration order.

This roadmap complements:

```text
docs/04-projects/useless_taper_analog_tape_modules.md
docs/04-projects/useless_taper_roadmap.md
PROJECT_STATE.md
```

The existing analog design document already contains the first implementable formulas. This roadmap defines how to implement them without weakening the current stable tape engine.

---

## Quality Bar

The goal is not a generic lo-fi insert. The analog layer must behave like a tape machine:

```text
tape movement -> head position -> source/take mapping -> monitor or print path -> committed source metadata
```

Minimum quality rules:

1. All modules off must remain bit-compatible with the current clean engine where the render path has not intentionally changed.
2. Every analog behavior must have a deterministic test path.
3. Monitor-only behavior must never mutate committed source audio.
4. Print behavior must be written into newly created source audio and tagged with source analog metadata.
5. Undo/redo and save/load must restore both audio and analog metadata.
6. Max must remain a thin control/snapshot layer.
7. No GPL/reference implementation code, coefficient tables, class structures, or source organization may be copied into this project.
8. Listening validation is required, but it is not a substitute for deterministic tests.

---

## Research Baseline

The current local design already cites the right foundations:

- Jatin Chowdhury, "Real-Time Physical Modelling for Analog Tape Machines", DAFx 2019.
  - Key takeaway: a physically grounded tape model separates record head, tape magnetization/hysteresis, playback head/losses, wow/flutter, and hiss.
  - Use as conceptual reference, not as code source.
  - URL: https://www.dafx.de/paper-archive/2019/DAFx2019_paper_3.pdf

- Otto Mikkonen, Alec Wright, Eloi Moliner, Vesa Valimaki, "Neural Modeling of Magnetic Tape Recorders", DAFx 2023.
  - Key takeaway: a strong modern decomposition is hysteretic nonlinearity/filtering, fluctuating transport delay, and additive noise.
  - The neural approach is useful as a validation/decomposition reference, but should not be the first product implementation.
  - URL: https://arxiv.org/abs/2305.16862

- Magnetic Tape Recorder Dataset, Zenodo.
  - Key takeaway: measured Akai reel-to-reel data exists for comparing nonlinear response, delay trajectory, and noise behavior.
  - Use as optional validation/reference material, not as a runtime dependency.
  - URL: https://zenodo.org/records/8085482

- Howarth and Wolfe, "Correction of Wow and Flutter Effects in Analog Tape Transfers", AES 2004.
  - Key takeaway: wow/flutter is best treated as nonuniform sampling / playback-rate irregularity.
  - URL: https://secure.aes.org/forum/pubs/conventions/?elib=12870

- IEC 60386.
  - Key takeaway: wow/flutter measurement uses weighted peak speed-fluctuation measurement. Use for validation vocabulary and thresholds.
  - URL: https://webstore.iec.ch/en/publication/2015

- SBE, "Principles of Magnetic Recording".
  - Key takeaway: head gap loss, spacing loss, long-wavelength effects, and head bumps are physical frequency-response effects, not arbitrary EQ.
  - URL: https://sbe.org/handbook/fundamentals/Audio/Audio-Magnetic_Recording.pdf

- RBJ Audio EQ Cookbook.
  - Key takeaway: acceptable implementation reference for standard biquad peaking/lowpass/highpass filters used in the reduced Color path.
  - URL: https://www.musicdsp.org/en/latest/Filters/197-rbj-audio-eq-cookbook.html

Research conclusion:

```text
Best first product path:
  deterministic physical-reduced model
  + measured/reference validation
  + optional later neural comparison

Not first path:
  black-box neural model
  generic saturation/noise insert
  copied open-source tape plugin internals
```

---

## Existing Local Algorithms

Already documented in `useless_taper_analog_tape_modules.md`:

1. Persistent state:
   - `AnalogTapeModules`
   - `AnalogTapeState`
   - `AnalogTapeCalibration`
   - `AnalogTapeRuntime`

2. Source metadata:
   - `SourceAnalogMetadata`
   - generation count
   - deterministic seed
   - recorded tape speed
   - printed analog flags

3. `TapePathContext`:
   - monitor path
   - record path
   - print path
   - album print path

4. Physical formulas:
   - one-pole actual-speed slew for Transport Physics
   - deterministic integrated speed deviation for Wow/Flutter
   - central `computeTapeHeadPosition(...)`
   - reduced memory saturation plus speed-dependent filtering for Color
   - generation-dependent high loss, noise growth, and drive for Generation Loss
   - deterministic hash noise, modulation noise, and sparse dropout shape for Noise/Wear

The local document is good enough to start implementation. The missing work is integration discipline, tests, and calibration.

---

## Product Decisions Before Code

These decisions should be explicit before audible DSP is merged:

1. Toggles stay binary in the main UI.
2. Transport Physics remains optional until validated; it can become default later.
3. Color affects monitor playback when enabled.
4. Print Color is committed only in contexts where `TapePathContext.commitColor` is true.
5. Wow/Flutter affects monitor playback and can be captured by record/print contexts.
6. Generation Loss is print-stage only.
7. Noise/Wear affects monitor playback when enabled, and is committed only when `TapePathContext.commitNoise` is true.
8. Existing committed sources are not re-degraded on every playback; printed analog state lives in source audio plus metadata.

---

## Implementation Phases

### Phase A: State, Snapshot, Max Toggles, No DSP

Goal: create the product contract without changing audio.

Tasks:

1. Add public analog types:
   - `AnalogTapeModules`
   - `AnalogTapeState`
   - `AnalogTapeCalibration`
   - `AnalogTapeRuntime`

2. Add analog state to the C++ engine and controller.

3. Add commands:
   - `analog_color <0|1>`
   - `analog_transport <0|1>`
   - `analog_wow_flutter <0|1>`
   - `analog_generation <0|1>`
   - `analog_noise_wear <0|1>`

4. Add snapshot output:
   - C++ snapshot field
   - Max `analog_modules` snapshot message
   - JSUI sync state

5. Add project serialization version bump.

6. Add Max UI toggles.

Status: visible `live.text` controls are present in `max/patchers/useless_taper_ui_v0.maxpat` as `color`, `phys`, `wow`, `gen`, and `wear`, and they send the existing `analog_*` messages to `useless.taper~`.

7. Add tests:
   - default all modules off
   - toggle commands update state
   - save/load preserves modules and seeds
   - all modules off does not change existing render output
   - Max wrapper emits/accepts commands

Exit criteria:

- No audible behavior changes.
- Project roundtrip preserves analog state.
- Max UI can toggle all five modules and reflect snapshot state.

### Phase B: Source Analog Metadata Skeleton

Goal: make committed audio able to carry analog history before any module writes audio.

Status: implemented for metadata storage, project bytes, undo/redo source state, deterministic seed derivation, and lineage preservation. New printed flags are deliberately not added until the relevant DSP path actually writes that analog behavior into audio.

Tasks:

1. Add `SourceAnalogMetadata`.

2. Attach metadata to every source:
   - imported audio
   - direct recording
   - overdub
   - bounce
   - resample
   - merge drop
   - rendered join

3. Serialize/deserialize source metadata.

4. Add seed derivation:
   - project seed
   - operation kind
   - source ids / target track / start sample
   - output generation

5. Add metadata to undo/redo checkpoints.

Tests:

- [x] imported/source-created audio has generation 0 and no printed flags
- [x] direct recording has generation 0 and deterministic seed
- [x] generated print/render operations preserve source generation and printed flags without inventing new flags before DSP
- [x] save/load restores metadata
- [x] undo/redo restores metadata through source-state checkpoints
- [x] metadata does not affect audio while DSP is off

Exit criteria:

- [x] Every source has deterministic analog metadata.
- [x] No committed-operation path creates untagged source audio.

### Phase C: TapePathContext And Central Head Position Hook

Status: implemented in C++ core as a neutral, no-DSP hook.

Goal: route monitor, record, and print paths through one context-aware tape path.

Tasks:

1. Add `TapePathKind`:
   - `Monitor`
   - `RecordMonitor`
   - `Resample`
   - `PhasePrint`
   - `Bounce`

2. Add `TapePathContext`:
   - path kind
   - capture transport
   - commit color
   - commit noise
   - apply generation loss
   - source/target track context
   - seed
   - generation

3. Add `TapeHeadPosition`:
   - nominal position
   - physical position
   - speed
   - transport offset

4. Implement `computeTapeHeadPosition(...)` with DSP disabled behavior first.

5. Route existing read/render operations through the hook incrementally:
   - normal playback block
   - dual-machine playback block
   - record monitor block
   - resample source read-head
   - remaining offline render helpers as needed by audible module integration

Tests:

- [x] with analog modules off, physical position equals nominal position
- [x] existing golden fixtures still pass
- [x] playback/resample paths still produce current clean output through existing smoke and golden coverage
- [x] context flags are visible in targeted unit tests

Exit criteria:

- [x] There is one central place to add transport/wow position modulation.
- [x] Existing clean behavior remains intact.

### Phase D: Transport Physics

Goal: physical tape speed slews toward the target speed.

Status: implemented in C++ core and exposed through the existing C++/Max analog `TransportPhysics` toggle. The implementation keeps a signed physical speed internally, exposes `actualSpeed` as magnitude, and leaves behavior instant when the module is off. Varispeed remains the only user-facing speed control and defines the target speed. Physics only changes how internal tape motion reaches that target. Stopped changes update the setpoint without moving tape; the first Stop starts a physical rundown while clearing the UI Play latch; and a second Stop during rundown interrupts residual motion and rewinds immediately to zero.

Record, Mute Record, and Resample temporarily bypass Transport Physics at runtime. The saved/user-facing module toggle remains enabled, but write operations use instant speed so digital capture has no preroll latency or transport-curve side effects. Physics restores automatically when Record stops or Resample commits/cancels.

Dual Machine uses two internal instances of this same motor model rather than bypassing Transport Physics or sharing one physical state. Machine A and Machine B preserve independent speed targets, direction, startup, reverse braking, rundown, and second-Stop rewind behavior. Global transport commands address both instances, while per-machine controls address one instance. Digital-write bypass snaps both Dual runtimes temporarily and restores the physical model automatically afterward.

The implementation is now extracted into reusable C++ analog modules:

```text
include/useless_taper_core/analog/tape_path.hpp
include/useless_taper_core/analog/transport_motor.hpp
src/useless_taper_core/analog/tape_path.cpp
src/useless_taper_core/analog/transport_motor.cpp
```

`TransportMotor` owns the runtime physical-speed state and integration curve. Normal transport and Dual A/B each hold an instance of the same component. `TapePath` owns the central head-position hook shared by monitor, record, and resample paths. New analog DSP belongs behind these module boundaries rather than inside Max glue or duplicated transport branches.

Preferred algorithm:

- one-pole exponential slew
- separate attack, release, reverse-brake constants
- reverse crosses zero instead of jumping sign

Why:

- stable, cheap, deterministic
- behaves like a reduced capstan/reel inertia model
- integrates naturally with existing transport speed and direction

Implementation:

1. Add target speed vs actual speed to runtime.
2. Keep varispeed as the single user-facing target speed.
3. Update actual speed per sample/block.
4. Use actual speed to advance tape position when module is enabled.
5. Keep existing behavior when module is off.
6. Apply to:
   - playback
   - stop deceleration
   - reverse
   - varispeed
   - record uses current `actualSpeed` at segment boundaries as before

Tests:

- [x] off: actual speed equals target speed immediately through existing transport coverage
- [x] on: play start ramps
- [x] stopped varispeed updates desired speed without moving the tape
- [x] varispeed remains the only user-facing target speed; motor inertia stays internal
- [x] stop decays to zero
- [x] first Stop clears the motor/UI latch while rundown remains active; second Stop interrupts rundown and rewinds immediately to zero
- [x] Record, Mute Record, and Resample temporarily bypass Physics and restore it automatically after digital writes
- [x] Dual Machine A/B use independent instances of the same Physics motor model as normal transport
- [x] extract reusable `TransportMotor` and central `TapePath` C++ modules before adding further analog DSP
- [x] reverse crosses zero
- [x] varispeed target changes slew
- [x] loop boundaries remain stable through existing transport/golden coverage
- [x] record/resample behavior remains deterministic through smoke/golden coverage

Calibration starting point:

```text
attack: 80 ms
release: 160 ms
reverse brake: 220 ms
```

Exit criteria:

- [x] It behaves like tape mass rather than UI lag at the engine level.
- [x] No jumps, no stuck near-zero speed, no broken loops in automated coverage.

### Phase E: Wow/Flutter

Goal: deterministic nonuniform head position, not chorus.

Preferred algorithm:

- fractional speed deviation
- integrate deviation into head-position offset
- deterministic seeded phases
- separate low-frequency wow and faster low-depth flutter

Why:

- follows the nonuniform sampling framing from wow/flutter transfer literature
- compatible with record/print capture
- avoids a generic post-output pitch modulation effect

Implementation:

1. Add seeded phase initialization.
2. Add `WowFlutterGenerator`.
3. Compute speed deviation and integrated head-position offset.
4. Apply offset in `computeTapeHeadPosition(...)`.
5. Ensure UI nominal playhead remains readable.
6. Mark printed source metadata when captured into a source.

Tests:

- off: no offset
- same seed: identical output
- different seed: different but bounded output
- offset is bounded
- rendered output differs only when enabled and context captures transport
- save/load preserves deterministic seed
- print capture writes result once and sets flags

Initial calibration:

```text
wow: 0.23 Hz and 0.71 Hz components
flutter: 6.7 Hz and 13.3 Hz components
wow depth: 0.0008
flutter depth: 0.00015
```

Validation:

- measure speed deviation percentage
- compare behavior against IEC-style wow/flutter vocabulary
- compare delay-trajectory behavior against public tape dataset where useful

Exit criteria:

- Subtle movement at normal settings.
- Clearly tape-speed based when increased internally for tests.
- No chorus-like wet/dry beating.

### Phase F: Color

Goal: reduced magnetic record/playback color that includes memory and speed-dependent response.

Preferred first algorithm:

- DC protection
- reduced hysteretic saturator with memory
- speed-dependent high-frequency loss
- low-frequency head bump using standard biquad equations

Why:

- maps to magnetic memory and head/tape frequency effects
- cheaper and safer than full Jiles-Atherton in v1
- can later be replaced or deepened without changing product API

Do not implement first:

- a plain `tanh` plus lowpass as the whole module
- copied CHOW/AnalogTapeModel code
- black-box neural model

Implementation:

1. Build reusable DSP primitives:
   - one-pole lowpass/highpass
   - RBJ peaking biquad for head bump
   - reduced memory saturator

2. Implement monitor Color.

3. Implement print Color through `TapePathContext.commitColor`.

4. Mark printed source flags.

5. Add generation-aware drive only after source metadata is validated.

Tests:

- off: transparent
- impulse/sine/sweep deterministic
- silence remains bounded and DC-safe
- higher level saturates smoothly
- higher/lower speed changes high-frequency loss
- print Color is committed once, not reapplied repeatedly

Validation:

- compare sweeps against physical expectations: high-frequency loss, head bump, saturation curve
- optional comparison against measured Akai dataset sweeps

Exit criteria:

- Musical but not exaggerated.
- Stable under resample/bounce/undo/save/load.

### Phase G: Generation Loss

Goal: committed reprints accumulate generational degradation.

Preferred algorithm:

- source generation = max(input generations) + 1 when Generation Loss is enabled
- generation-dependent high-frequency loss
- generation-dependent noise floor growth
- generation-dependent color drive
- deterministic print seed

Why:

- generation is a property of committed source material
- works naturally with overdub, bounce, resample, merge drop, and rendered join

Implementation:

1. Compute input generation for print operations.
2. Compute output generation.
3. Apply generation loss in print context only.
4. Write processed audio into the new source.
5. Set source metadata and flags.

Tests:

- generation increments only when enabled and in print context
- repeated print degrades more than first print
- playback does not reapply generation loss
- undo/redo restores generation and audio
- save/load restores generation and flags

Exit criteria:

- Generation is audible after repeated passes but not destructive after one pass.
- No hidden global generation counter.

### Phase H: Noise/Wear

Goal: deterministic tape noise and sparse wear artifacts.

Preferred algorithm:

- hash-based deterministic white noise
- generation-scaled hiss
- signal-dependent modulation noise
- sparse dropout envelopes, not hard mutes

Why:

- reproducible for print
- cheap and testable
- avoids unseeded random behavior

Implementation:

1. Add deterministic noise primitive.
2. Add monitor noise.
3. Add print-committed noise when context says so.
4. Add sparse dropout scheduler using stable coordinates.
5. Mark source flags when printed.

Tests:

- same seed and source sample index gives same output
- silence noise floor matches target range
- no unbounded peaks
- dropout envelopes are smooth
- committed noise is not regenerated differently on each playback

Exit criteria:

- Noise is believable and restrained.
- Wear does not sound like random sample loss.

### Phase I: Max Product Polish And Manual Validation

Goal: make the analog layer usable without exposing calibration complexity.

Tasks:

1. Five toggles only:
   - Color
   - Transport
   - Wow/Flutter
   - Generation
   - Noise/Wear

2. Snapshot sync for toggle state.

3. Status feedback for print-stage behavior:
   - whether a pass was clean or analog-printed
   - source generation where useful

4. Manual Max validation matrix:
   - save/load module state
   - each toggle on/off
   - transport start/stop/reverse
   - resample with wow/flutter and generation loss
   - bounce with generation loss
   - undo/redo after analog print
   - reload project and verify committed audio is stable

Exit criteria:

- User can understand the five switches.
- No hidden Max-only analog state.
- No analog print behavior happens accidentally.

---

## Calibration And Validation Strategy

To aim at best-in-class behavior, implementation must include measurement, not only listening.

### Required Test Signals

Generate local fixtures:

- silence
- impulse
- step
- sine at 100 Hz, 1 kHz, 10 kHz
- logarithmic sweep
- pink noise
- short drum transient
- sustained piano/guitar-like tone if available as a local fixture

### Measurements

Transport Physics:

- time to reach 63 percent and 95 percent of target speed
- reverse zero-crossing time
- loop-boundary stability

Wow/Flutter:

- fractional speed deviation
- maximum integrated offset
- deterministic seed repeatability
- frequency components in the intended wow/flutter bands

Color:

- harmonic distortion vs input level
- frequency response vs speed
- DC offset
- impulse stability

Generation Loss:

- high-frequency rolloff per pass
- noise floor per pass
- source generation metadata consistency

Noise/Wear:

- RMS noise floor
- dropout density
- envelope smoothness
- deterministic replay

### Reference Comparison

Use public measured data and papers to validate behavior:

- DAFx 2019 physical model for decomposition and rough physical constants.
- DAFx 2023 / Zenodo dataset for comparing nonlinear response, delay trajectory, and noise classes.
- SBE magnetic recording material for head gap/loss/head bump behavior.
- IEC 60386 and AES wow/flutter literature for speed-fluctuation framing.

Do not target a single commercial plugin. Target physical behavior, deterministic workflow, and musical usability inside Useless Taper.

---

## Milestones

Milestone 1: Analog State Is Real

- [x] Persistent module state.
- [x] Max external messages.
- [x] Snapshot sync.
- [ ] Visible Max UI toggles.
- [x] No DSP changes.

Milestone 2: Analog Metadata Is Real

- [x] Every source has analog metadata fields.
- [x] Project save/load and undo/redo source-state snapshots preserve it.
- [ ] Print operations derive deterministic seeds.

Milestone 3: Tape Path Is Real

- `TapePathContext`.
- Central head-position hook.
- Clean engine still passes.

Milestone 4: Machine Movement

- Transport Physics.
- Wow/Flutter.
- Record/resample/print can capture movement.

Milestone 5: Magnetic Tone

- Color monitor path.
- Color print path.
- Generation-aware behavior.

Milestone 6: Generational Tape

- Generation Loss.
- Noise/Wear.
- Printed analog flags prevent duplicate degradation.

Milestone 7: Product Validation

- Max manual test matrix.
- Measurement fixtures.
- Calibration pass.
- Roadmap update and release notes.

---

## First Implementation Recommendation

Start with Milestone 1 and Milestone 2 together only if the diff stays small. Otherwise split them:

```text
PR 1: analog module state + snapshots + Max toggles + save/load
PR 2: source analog metadata + serialization + undo/redo
PR 3: TapePathContext + central head-position hook, still clean-sounding
PR 4: Transport Physics
PR 5: Wow/Flutter
PR 6: Color
PR 7: Generation Loss
PR 8: Noise/Wear
```

This order is deliberately conservative. It keeps the stable engine intact while building toward a physically credible analog machine.
