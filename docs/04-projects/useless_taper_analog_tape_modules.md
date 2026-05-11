# Useless Taper Analog Tape Modules

Purpose: define the product model, code architecture, and first implementable physical formulas for analog tape behavior before DSP implementation.

This document is the product/engineering bridge. It is not a claim that Useless Taper fully models every microscopic property of magnetic recording. It defines a reduced tape-machine model that is physically motivated, deterministic, testable, and compatible with the existing C++/Max engine.

---

## Product Decision

Useless Taper should not expose separate Studio and Vintage tape modes for now.

The base product is one clean four-track tape machine. Analog character is added through a small set of user-facing toggles:

```text
Color
Transport Physics
Wow/Flutter
Generation Loss
Noise/Wear
```

No presets are planned. No per-parameter controls are planned in the main UI. Each module is on/off.

Internally, modules may still have fixed calibrated constants, hidden advanced constants, and deterministic seeds. Those constants must come from documented tape-recorder behavior, measured references, or explicitly cited modeling papers, not arbitrary effect design.

The guiding principle is:

```text
Useless Taper should model tape first as moving recorded matter, then as coloration.
```

This means the first physically credible work is time mapping, not saturation.

---

## Licensing Rule

Reference implementations can be studied, but product DSP must be written as our own implementation.

CHOW Tape Model / AnalogTapeModel is useful as research context because it follows the DAFx physical-model paper, but the available package metadata identifies it as GPL-3.0-only. Do not copy code, coefficient tables, class structure, class names, source organization, or implementation details into Useless Taper unless the license strategy changes explicitly.

Correct workflow:

```text
paper / textbook / measurement concept
  -> our own reduced model
  -> our own constants and tests
  -> listening validation against references
```

---

## Ground Truth References

Primary DSP / modeling references:

- Jatin Chowdhury, “Real-Time Physical Modelling for Analog Tape Machines,” DAFx 2019.  
  https://www.dafx.de/paper-archive/2019/DAFx2019_paper_3.pdf  
  Models a Sony TC-260 tape machine from physical principles, including tape magnetization, record/playback heads, hysteresis, loss, wow/flutter, and hiss.

- Otto Mikkonen, Alec Wright, Eloi Moliner, Vesa Välimäki, “Neural Modeling of Magnetic Tape Recorders,” DAFx 2023.  
  https://www.dafx.de/paper-archive/2023/DAFx23_paper_51.pdf  
  Useful for the high-level decomposition: hysteretic nonlinear/filtering block, fluctuating delay from transport, and additive noise component.

- Magnetic Tape Recorder Dataset, Zenodo.  
  https://zenodo.org/records/8085482  
  Useful as practical comparison material for sweep, impulse, noise, speed, and real recorder behavior.

Timing / wow-flutter references:

- Jamie Howarth and Patrick J. Wolfe, “Correction of Wow and Flutter Effects in Analog Tape Transfers,” AES 2004.  
  https://secure.aes.org/forum/pubs/conventions/?elib=12870  
  Useful because it frames wow/flutter as nonuniform sampling and playback-rate irregularity, not chorus.

- AES6-style wow/flutter measurement references should be used for terminology and test design: wow/flutter should be treated as measurable speed/frequency deviation, not arbitrary LFO design.

Magnetic recording / engineering references:

- SBE, “Principles of Magnetic Recording.”  
  https://sbe.org/handbook/fundamentals/Audio/Audio-Magnetic_Recording.pdf  
  Useful for magnetic recording fundamentals, head/tape behavior, noise, and mechanical speed irregularity.

- Jiles-Atherton hysteresis model.  
  High-level physical reference for magnetic hysteresis. It may be too expensive or complex for the first realtime implementation, but the reduced Color model should remain conceptually compatible with hysteresis and magnetic memory.

- Marvin Camras, “Magnetic Recording Handbook.”  
  Useful for heads, media, tape transports, electronic systems, and noise limits.

- John G. McKnight / MRL tape recorder measurement and equalization material.  
  Useful for heads, media, transport, equalization, and measurement practice.

OP-1 / workflow reference:

- Teenage Engineering OP-1 Field user guide and OS update notes can inform workflow and product constraints, but Useless Taper does not need to clone OP-1 Field style modes.

---

## Physical Model Decomposition

The full conceptual tape path is:

```text
input
  -> record amplifier
  -> record head
  -> bias + hysteresis / tape magnetization
  -> transport time mapping
  -> playback head spatial filtering
  -> playback amplifier
  -> noise / media defects
  -> output
```

Useless Taper does not need to implement the complete physical chain in the first DSP version, but every simplification should map back to this chain.

Reduced product model:

```text
Transport:
  actualSpeed, inertia, acceleration, braking, direction reversal

Timing:
  read/write position modulation, deterministic wow/flutter, nonuniform sampling

Tone:
  speed-dependent filtering + level-dependent nonlinear memory

Print:
  committed passes accumulate generation loss

Noise:
  seeded hiss, modulation noise, sparse dropouts
```

---

## User State Vs Internal Model

The UI stays simple:

```text
Color ON/OFF
Transport Physics ON/OFF
Wow/Flutter ON/OFF
Generation Loss ON/OFF
Noise/Wear ON/OFF
```

The internal model can be more detailed:

```text
tapeSpeedIPS
headGapMeters
headSpacingMeters
spacingLoss
biasLevel
hysteresisDrive
hysteresisMemory
wowDepth
wowRateRange
flutterDepth
flutterRateRange
noiseFloorDb
modulationNoiseAmount
dropoutDensity
sourceGeneration
```

These values are not main-UI controls. They are calibrated constants, hidden advanced constants, or test fixtures.

---

## Signal Paths

One user-facing toggle may affect multiple internal paths.

```text
Monitor path:
  what the user hears while playing or monitoring input.

Record path:
  what is written as new tape material.

Generation / print path:
  what happens when existing material is copied through the machine again.
```

For example, `Color` can be one toggle in the UI while still having separate monitor, record, and generation code paths. This keeps the instrument simple without pretending that monitoring and printing are the same physical event.

---

# Module Definitions

## Color

Physical target:

```text
record amplifier / record head
  -> tape magnetization and hysteresis
  -> playback head and reproduce amplifier
  -> bandwidth loss and level-dependent saturation
```

Implementation target:

- separate monitor, record, and generation color paths internally;
- a realtime monitor coloration path may be implemented first for audibility;
- print-stage coloration is required before Color can be considered complete;
- level-dependent nonlinear magnetization with memory/hysteresis if CPU cost is acceptable;
- frequency response shaped by head/tape loss, not a generic EQ curve;
- speed-dependent response, because tape speed changes head/tape wavelength behavior.

Main risk:

```text
If this becomes tanh + low-pass only, it is a tape-flavored distortion, not a tape-machine model.
```

## Transport Physics

Physical target:

```text
target speed changes instantly from the UI
actual tape speed follows with inertia, ramp, braking, and direction-change behavior
```

Implementation target:

- C++ transport stores both `targetSpeed` and `actualSpeed`;
- play/stop/reverse/varispeed changes slew actual speed over time;
- recording and resampling use actual speed, not target speed;
- no audio coloration required by this module itself, but it changes time mapping.

This should be the first analog module to implement because it affects existing tape behavior without needing saturation research.

## Wow/Flutter

Physical target:

```text
tape transport speed instability
  -> fluctuating read/write delay
  -> pitch and timing modulation
```

Implementation target:

- model as read-position or write-position modulation, not a chorus insert;
- use deterministic low-frequency trajectory for wow and faster smaller trajectory for flutter;
- support playback wow/flutter, recording wow/flutter, and print/resample wow/flutter as separate internal cases;
- module affects live playback immediately;
- print path is active when a committed tape operation intentionally captures transport behavior.

Important distinction:

```text
Wow/flutter changes where the head reads from or writes to the tape over time.
It should not be implemented as an unrelated post-mix pitch LFO.
```

If a recording pass captures unstable transport and playback later also has unstable transport, those are two different timing errors. The first version may simplify this, but the model must leave room for both.

## Generation Loss

Physical target:

```text
copying or re-recording tape material through the machine adds another record/playback pass
```

Implementation target:

- print-stage only;
- applied to destructive/committed operations such as overdub, bounce, resample, merge drop, rendered join, and album print;
- not a live-only output effect;
- increments or derives a generation count per committed source/take where practical;
- combines selected committed modules: color, bandwidth loss, noise/wear, and possibly wow/flutter if the print operation captures transport motion.

Main rule:

```text
Generation Loss should change committed tape material.
If it only changes monitoring, it is not generation loss.
```

## Noise/Wear

Physical target:

```text
tape hiss, modulation noise, dropouts, and small defects from media/transport condition
```

Implementation target:

- deterministic seeded noise so save/load and undo/redo are stable;
- separate steady hiss from level-dependent modulation noise;
- dropouts/wear should be sparse and subtle by default;
- live output can monitor it;
- print path only commits it when Generation Loss or an explicit print operation requires it.

This should be implemented later than Color and Wow/Flutter because it is easy to make it feel like a cheap lo-fi effect if the rest of the machine model is not in place.

---

# Live Vs Print Behavior

| Module | Live monitor | Destructive record/overdub | Bounce/resample/merge drop | Album print |
| --- | --- | --- | --- | --- |
| Color | yes | yes when record/print color is enabled internally | yes when print color is enabled internally | yes |
| Transport Physics | yes | yes | yes | yes |
| Wow/Flutter | yes | yes when capturing record transport | yes when capturing print transport | yes |
| Generation Loss | no | yes | yes | yes |
| Noise/Wear | yes | only if print path enabled | only if print path enabled | yes |

---

# Bypass / Idempotency Rules

These rules protect Useless Taper from double-processing and accidental plugin-chain behavior.

```text
1. If all analog modules are off, rendering must match the current clean engine.
2. Monitor processing must never mutate source audio.
3. Print processing must always write deterministic new source audio.
4. Already printed analog behavior must not be recomputed during normal playback.
5. Source analog flags record what has already been committed.
6. Loading a project and exporting immediately must produce the same committed audio as before saving.
7. Undo/redo must restore both audio and source analog metadata.
8. A module bypass test must exist before the module is considered integrated.
```

---

# C++ State Model

The implementation must separate saved project state, hidden calibration, and realtime/runtime state.

```cpp
struct AnalogTapeModules {
    bool color = false;
    bool transportPhysics = false;
    bool wowFlutter = false;
    bool generationLoss = false;
    bool noiseWear = false;
};

struct AnalogTapeState {
    AnalogTapeModules modules;
    uint32_t wowFlutterSeed = 0;
    uint32_t noiseWearSeed = 0;
};

struct AnalogTapeCalibration {
    double tapeSpeedIps = 15.0;

    // Transport physics
    double transportAttackMs = 80.0;
    double transportReleaseMs = 160.0;
    double reverseBrakeMs = 220.0;
    double stopThreshold = 1.0e-5;

    // Wow / flutter as fractional speed deviation
    double wowDepth = 0.0008;
    double flutterDepth = 0.00015;
    double wowMinHz = 0.1;
    double wowMaxHz = 2.0;
    double flutterMinHz = 4.0;
    double flutterMaxHz = 30.0;
    double wowFlutterMaxOffsetSamples = 2048.0;

    // Color
    double colorDrive = 1.0;
    double hysteresisMemory = 0.15;
    double hysteresisLeak = 0.995;
    double hysteresisInjection = 0.005;
    double headBumpHz = 80.0;
    double highLossHz = 14000.0;
    double minHighLossHz = 3500.0;
    double maxHighLossHz = 22000.0;

    // Generation loss
    double generationHighLossPerPass = 0.10;
    double generationNoisePerPassDb = 3.0;
    double generationDrivePerPass = 0.08;

    // Noise / wear
    double hissDb = -68.0;
    double modulationNoiseAmount = 0.002;
    double dropoutDensity = 0.00001;
    double dropoutMinMs = 2.0;
    double dropoutMaxMs = 35.0;
};

struct AnalogTapeRuntime {
    double actualSpeed = 0.0;
    double targetSpeed = 0.0;
    double speedVelocity = 0.0;

    double wowPhaseA = 0.0;
    double wowPhaseB = 0.0;
    double flutterPhaseA = 0.0;
    double flutterPhaseB = 0.0;
    double wowFlutterIntegratedOffset = 0.0;

    uint64_t absoluteSampleCounter = 0;
};
```

`AnalogTapeState` is project-persistent and exposed in C++ snapshots. The Max UI renders it as toggles, not as a style selector.

`AnalogTapeCalibration` is not main-UI state. It is fixed product calibration, hidden advanced calibration, or test fixture data.

`AnalogTapeRuntime` is realtime state and should not be serialized as durable project data unless a future feature explicitly needs exact resumed physical phase.

---

# Source / Take Analog Metadata

Generation and printed analog state belong to recorded material, not to one global project counter.

Each committed source should carry analog metadata:

```cpp
enum SourceAnalogFlag : uint32_t {
    kSourcePrintedColor = 1u << 0,
    kSourcePrintedNoise = 1u << 1,
    kSourcePrintedWowFlutter = 1u << 2,
    kSourcePrintedGenerationLoss = 1u << 3,
};

struct SourceAnalogMetadata {
    int generation = 0;
    uint32_t seed = 0;
    uint32_t analogFlags = 0;
    double recordedTapeSpeedIps = 15.0;
};
```

Initial rules:

- imported audio starts as generation 0 with no printed analog flags;
- direct input recording starts as generation 0 unless the record path intentionally commits analog modules;
- bounce, resample, merge drop, rendered join, overdub print, and album print create new source material;
- when Generation Loss is enabled for a committed print, the new source generation is `max(inputGenerations) + 1`;
- printed flags record what has already been written into the source audio, so playback does not accidentally apply the same committed degradation again.

Takes may not need separate analog metadata in v1 if all committed analog state lives on sources. If a future operation creates take-level printed behavior without a new source, then take metadata must gain matching flags.

---

# Path Context

Every engine path that touches tape audio must declare its physical context. This prevents analog behavior from becoming scattered conditional logic.

```cpp
enum class TapePathKind {
    Monitor,
    Record,
    Print,
    AlbumPrint,
};

struct TapePathContext {
    TapePathKind kind = TapePathKind::Monitor;
    bool captureTransport = false;
    bool commitColor = false;
    bool commitNoise = false;
    bool applyGenerationLoss = false;
    int sourceGeneration = 0;
    uint32_t deterministicSeed = 0;
};
```

Suggested context rules:

```text
Monitor:
  captureTransport = false
  commitColor = false
  commitNoise = false
  applyGenerationLoss = false

Record:
  captureTransport = true when physical timing should be printed
  commitColor = Color toggle when recording through the machine should print color
  commitNoise = Noise/Wear toggle only when record policy intentionally commits it
  applyGenerationLoss = false for first-generation direct input

Print:
  captureTransport = Wow/Flutter toggle when the print should capture transport instability
  commitColor = Color toggle
  commitNoise = Noise/Wear toggle
  applyGenerationLoss = Generation Loss toggle

AlbumPrint:
  captureTransport = Wow/Flutter toggle
  commitColor = Color toggle
  commitNoise = Noise/Wear toggle
  applyGenerationLoss = Generation Loss toggle if album print is meant to sound like another pass through the machine
```

The exact record policy may change after listening tests, but it must remain explicit in `TapePathContext`.

---

# Engine Integration

Analog tape behavior should be integrated into the tape engine, not added as a generic post-output effect.

Target shape:

```text
Engine
  -> Transport
       targetSpeed
       actualSpeed
       physics update
  -> TapeTimeline
       takes
       sources
       source/tape mapping
       source analog metadata
  -> AnalogTape
       state
       calibration
       runtime
       computeHeadPosition()
       processMonitor()
       processRecord()
       processPrint()
  -> Renderer
       renderTrack()
       renderMix()
       renderPrintOperation()
  -> Commands
       record_stop
       overdub_commit
       bounce
       resample
       merge_drop
       rendered_join
       album_print
```

Wrong architecture:

```cpp
audio = playbackTape();
audio = applyColor(audio);
audio = applyWowFlutter(audio);
audio = applyNoise(audio);
```

Correct architecture:

```text
transport decides how the tape moves
head position decides where the machine reads or writes
source/take mapping decides what material is under the head
record/print paths decide what is written into the source pool
monitor path decides what is only heard
generation path decides what is degraded when material is reprinted
```

---

# Final Implementable Physical Formulas

These are final formulas for the first complete implementation. They are physically motivated reduced models, not exhaustive magnetic recorder simulation.

Notation:

```text
Fs             sample rate
n              current sample index
dt = 1 / Fs
s_target       target tape speed ratio, e.g. -2.0 ... +2.0
s_actual       physical tape speed ratio used by engine
x_tape         nominal tape position in samples
x_head         physical head position in samples
v_dev          wow/flutter fractional speed deviation
w              wow/flutter integrated offset in samples
g              source generation count
```

---

## 1. Transport Physics Formula

### Goal

UI changes `s_target` immediately, but the physical machine moves with inertia:

```text
s_actual[n] -> s_target[n]
```

### Exponential one-pole slew

Use separate time constants for attack, release, and reverse braking.

```text
tau_ms =
  reverseBrakeMs       if sign(s_target) != sign(s_actual) and abs(s_actual) > epsilon
  transportAttackMs    if abs(s_target) > abs(s_actual)
  transportReleaseMs   otherwise
```

Convert to samples:

```text
tau_samples = max(1, tau_ms * Fs / 1000)
alpha = 1 - exp(-1 / tau_samples)
```

Update:

```text
s_actual[n] = s_actual[n-1] + alpha * (s_target[n] - s_actual[n-1])
```

If Transport Physics is off:

```text
s_actual[n] = s_target[n]
```

Tape position update:

```text
x_tape[n+1] = x_tape[n] + s_actual[n]
```

For reverse, do not jump from +speed to -speed. The speed should cross zero:

```text
+1.0 -> +0.5 -> +0.1 -> 0 -> -0.1 -> -0.5 -> -1.0
```

### C++ shape

```cpp
inline double updateActualSpeed(
    double actual,
    double target,
    double sampleRate,
    const AnalogTapeCalibration& cal,
    bool enabled)
{
    if (!enabled) return target;

    const bool reversing =
        (actual > cal.stopThreshold && target < -cal.stopThreshold) ||
        (actual < -cal.stopThreshold && target >  cal.stopThreshold);

    const double tauMs = reversing
        ? cal.reverseBrakeMs
        : (std::abs(target) > std::abs(actual)
            ? cal.transportAttackMs
            : cal.transportReleaseMs);

    const double tauSamples = std::max(1.0, tauMs * sampleRate / 1000.0);
    const double alpha = 1.0 - std::exp(-1.0 / tauSamples);

    double next = actual + alpha * (target - actual);

    if (std::abs(next) < cal.stopThreshold && std::abs(target) < cal.stopThreshold)
        next = 0.0;

    return next;
}
```

---

## 2. Wow/Flutter Formula

### Goal

Wow/flutter is not chorus. It is physical speed instability:

```text
speed deviation -> integrated position error -> nonuniform read/write location
```

### Fractional speed deviation

Use deterministic low-frequency wow plus faster low-depth flutter. The simplest stable model uses two quasi-periodic components for wow, two for flutter, and a slow wander term later if needed.

```text
v_wow[n] =
  D_wow * (
    0.65 * sin(phi_wow_A[n]) +
    0.35 * sin(phi_wow_B[n])
  )

v_flutter[n] =
  D_flutter * (
    0.60 * sin(phi_flutter_A[n]) +
    0.40 * sin(phi_flutter_B[n])
  )

v_dev[n] = v_wow[n] + v_flutter[n]
```

Phase updates:

```text
phi_i[n+1] = phi_i[n] + 2*pi*f_i/Fs
```

Recommended first calibration:

```text
wow A:      0.23 Hz
wow B:      0.71 Hz
flutter A:  6.7 Hz
flutter B: 13.3 Hz
```

Use seeded random phase offsets so different projects/tapes differ but remain deterministic.

### Integrate speed deviation into head-position error

```text
w[n] = clamp(
  leak * w[n-1] + v_dev[n] * abs(s_actual[n]),
  -wowFlutterMaxOffsetSamples,
  +wowFlutterMaxOffsetSamples
)
```

Recommended first `leak`:

```text
leak = 0.9999
```

Physical head position:

```text
x_head[n] = x_tape[n] + w[n]
```

If Wow/Flutter is off, or context does not capture transport:

```text
x_head[n] = x_tape[n]
```

Important: the UI playhead should show `x_tape`, not `x_head`, otherwise the visible playhead will jitter confusingly.

### C++ shape

```cpp
struct WowFlutterGenerator {
    double phaseWowA = 0.0;
    double phaseWowB = 0.0;
    double phaseFlutterA = 0.0;
    double phaseFlutterB = 0.0;
    double integratedOffset = 0.0;

    double process(
        double sampleRate,
        double actualSpeed,
        const AnalogTapeCalibration& cal)
    {
        auto advance = [&](double& phase, double hz) {
            phase += 2.0 * M_PI * hz / sampleRate;
            if (phase >= 2.0 * M_PI) phase -= 2.0 * M_PI;
        };

        const double wowAHz = 0.23;
        const double wowBHz = 0.71;
        const double flutterAHz = 6.7;
        const double flutterBHz = 13.3;

        const double wow =
            cal.wowDepth *
            (0.65 * std::sin(phaseWowA) +
             0.35 * std::sin(phaseWowB));

        const double flutter =
            cal.flutterDepth *
            (0.60 * std::sin(phaseFlutterA) +
             0.40 * std::sin(phaseFlutterB));

        const double speedDeviation = wow + flutter;

        const double leak = 0.9999;
        integratedOffset =
            leak * integratedOffset +
            speedDeviation * std::abs(actualSpeed);

        integratedOffset = std::clamp(
            integratedOffset,
            -cal.wowFlutterMaxOffsetSamples,
            +cal.wowFlutterMaxOffsetSamples);

        advance(phaseWowA, wowAHz);
        advance(phaseWowB, wowBHz);
        advance(phaseFlutterA, flutterAHz);
        advance(phaseFlutterB, flutterBHz);

        return integratedOffset;
    }
};
```

### Monitor vs print

Monitor playback:

```text
read at x_head
do not mutate source audio
```

Record/print capture:

```text
use x_head in the render/write mapping
write resulting audio into new source
mark source with kSourcePrintedWowFlutter
```

---

## 3. Central Head Position Hook

Playback, recording, resampling, bounce, merge drop, rendered join, and album print should use one central head-position function.

```cpp
struct TapeHeadPosition {
    double nominalPosition = 0.0;
    double physicalPosition = 0.0;
    double actualSpeed = 0.0;
};

TapeHeadPosition computeTapeHeadPosition(
    double nominalPlayhead,
    const TapePathContext& context,
    AnalogTapeState& state,
    AnalogTapeRuntime& runtime,
    const AnalogTapeCalibration& calibration,
    double sampleRate)
{
    runtime.actualSpeed = updateActualSpeed(
        runtime.actualSpeed,
        runtime.targetSpeed,
        sampleRate,
        calibration,
        state.modules.transportPhysics);

    double physical = nominalPlayhead;

    const bool useWowFlutter =
        state.modules.wowFlutter &&
        (context.kind == TapePathKind::Monitor || context.captureTransport);

    if (useWowFlutter) {
        physical += runtimeWowFlutter.process(
            sampleRate,
            runtime.actualSpeed,
            calibration);
    }

    return TapeHeadPosition{
        nominalPlayhead,
        physical,
        runtime.actualSpeed
    };
}
```

Responsibilities:

- update `actualSpeed` from `targetSpeed` when Transport Physics is enabled;
- return target speed immediately when Transport Physics is disabled;
- apply Wow/Flutter as deterministic read/write position modulation when module and context require it;
- represent wow/flutter as speed deviation integrated into position, not pitch LFO or chorus;
- keep nominal and physical positions separate so the UI/playhead remains intelligible.

Usage:

```text
Monitor playback:
  read tracks at physicalPosition
  optionally apply monitor color/noise
  advance playhead by actualSpeed

Record:
  write or map input using physicalPosition when captureTransport is enabled
  commit record-path color/noise only if context says so

Print:
  render selected material at physicalPosition
  commit print color/noise/generation loss into new source
```

---

## 4. Color Formula

### Goal

Reduced magnetic color should be more than `tanh + low-pass`.

First complete model:

```text
record/playback spectral shaping
+ level-dependent nonlinear saturation
+ simple magnetic memory
+ speed-dependent high-frequency loss
+ optional head bump
```

### Speed-dependent high-frequency loss

Let:

```text
r = clamp(abs(s_actual), 0.25, 4.0)
```

Speed-scaled cutoff:

```text
fc_high = clamp(highLossHz * r, minHighLossHz, maxHighLossHz)
```

One-pole lowpass coefficient:

```text
a_lp = exp(-2*pi*fc_high/Fs)
y_lp[n] = (1 - a_lp) * x[n] + a_lp * y_lp[n-1]
```

### Optional head-bump contour

Use a low-frequency peaking biquad centered near `headBumpHz`, optionally scaled with speed:

```text
fc_bump = clamp(headBumpHz * sqrt(r), 30, 180)
gain_bump_db = 1.0 to 2.5 dB for early calibration
Q = 0.7
```

The exact biquad formula can use the standard RBJ peaking-EQ equations.

### Hysteretic reduced saturator

This is not full Jiles-Atherton. It is a reduced memory nonlinearity designed to be compatible with later hysteresis work.

Memory state:

```text
m[n] = hysteresisLeak * m[n-1] + hysteresisInjection * y_sat[n-1]
```

Drive input:

```text
u[n] = drive * x[n] + hysteresisMemory * m[n]
```

Saturation:

```text
y_sat[n] = tanh(u[n])
```

DC-safe output:

```text
y[n] = highpass_dc(y_sat[n])
```

Generation scaling:

```text
drive_g = colorDrive * (1 + generationDrivePerPass * g)
```

Recommended first values:

```text
hysteresisLeak = 0.995
hysteresisInjection = 0.005
hysteresisMemory = 0.15
generationDrivePerPass = 0.08
```

### Processing order

First reduced Color path:

```text
input
  -> optional record pre-emphasis / DC protection
  -> hysteretic reduced saturator
  -> speed-dependent high-frequency loss
  -> optional head bump
  -> output
```

### C++ shape

```cpp
class ReducedTapeColor {
public:
    void prepare(double sr) { sampleRate = sr; reset(); }
    void reset() { memoryL = memoryR = 0.0f; }

    void processStereo(float& l, float& r, double speedRatio, int generation) {
        l = processOne(l, memoryL, speedRatio, generation);
        r = processOne(r, memoryR, speedRatio, generation);
    }

private:
    double sampleRate = 48000.0;
    float memoryL = 0.0f;
    float memoryR = 0.0f;

    float processOne(float x, float& memory, double speedRatio, int generation) {
        const double r = std::clamp(std::abs(speedRatio), 0.25, 4.0);

        const float drive =
            float(cal.colorDrive *
            (1.0 + cal.generationDrivePerPass * generation));

        const float u = drive * x + float(cal.hysteresisMemory) * memory;
        const float ySat = std::tanh(u);

        memory =
            float(cal.hysteresisLeak) * memory +
            float(cal.hysteresisInjection) * ySat;

        float y = ySat;

        y = speedDependentHighLoss.process(y, r);
        y = headBump.process(y, r);

        return y;
    }

    AnalogTapeCalibration cal;
    SpeedDependentLowpass speedDependentHighLoss;
    SpeedDependentHeadBump headBump;
};
```

### Monitor vs print

Monitor Color:

```text
process live output only
do not mutate source audio
```

Print Color:

```text
process rendered sample before writing new source
mark source with kSourcePrintedColor
```

---

## 5. Generation Loss Formula

### Goal

Every committed copy/re-recording pass can degrade the material.

Generation is source metadata, not global project state.

### Output generation

For a print operation using multiple sources:

```text
g_out =
  max(g_input_sources) + 1     if Generation Loss is enabled
  max(g_input_sources)         otherwise
```

For direct input recording:

```text
g_out = 0
```

unless a deliberate “record through machine” policy later decides otherwise.

### High-frequency loss per generation

Let:

```text
L = 1 - pow(1 - generationHighLossPerPass, g)
```

Recommended:

```text
generationHighLossPerPass = 0.10
```

Then:

```text
fc_generation = lerp(18000, 7000, clamp(L, 0, 1))
```

Or, if speed-dependent:

```text
fc_generation = clamp(fc_generation * r, 3000, 22000)
```

### Noise growth per generation

Noise floor in dB:

```text
hissDb_g = hissDb + generationNoisePerPassDb * g
```

Convert dB to amplitude:

```text
amp = pow(10, hissDb_g / 20)
```

### Saturation drive per generation

```text
drive_g = colorDrive * (1 + generationDrivePerPass * g)
```

### C++ shape

```cpp
struct GenerationLossParams {
    int generation = 0;
    double speedRatio = 1.0;
    uint32_t seed = 0;
};

void processGenerationLossStereo(
    float& l,
    float& r,
    const GenerationLossParams& p)
{
    if (p.generation <= 0) return;

    const double loss =
        1.0 - std::pow(
            1.0 - cal.generationHighLossPerPass,
            double(p.generation));

    generationLowpass.setCutoff(
        lerp(18000.0, 7000.0, std::clamp(loss, 0.0, 1.0)));

    l = generationLowpass.processL(l);
    r = generationLowpass.processR(r);

    color.processStereo(l, r, p.speedRatio, p.generation);

    if (analog.state.modules.noiseWear) {
        addDeterministicNoise(l, r, p.seed, currentSourceSample, p.generation);
    }
}
```

Rule:

```text
Generation Loss is written into the new source audio.
It is not recomputed on every playback.
```

---

## 6. Noise/Wear Formula

### Goal

Noise/wear must be reproducible for committed material.

Do not use an unseeded global random generator for print operations.

Stable coordinates:

```text
sourceId
sourceSampleIndex
trackIndex where needed
seed
generation
```

### Deterministic white noise

Hash-based noise:

```cpp
inline uint32_t hash32(uint32_t x) {
    x ^= x >> 16;
    x *= 2246822519u;
    x ^= x >> 13;
    x *= 3266489917u;
    x ^= x >> 16;
    return x;
}

inline float deterministicNoise(uint32_t seed, uint64_t sampleIndex) {
    uint32_t x =
        seed ^
        uint32_t(sampleIndex) ^
        uint32_t(sampleIndex >> 32) * 747796405u;

    x = hash32(x);

    return (float(x) / 4294967295.0f) * 2.0f - 1.0f;
}
```

### Hiss amplitude

```text
amp_hiss = pow(10, hissDb / 20)
```

Generation-scaled:

```text
amp_hiss_g = pow(10, (hissDb + generationNoisePerPassDb * g) / 20)
```

### Modulation noise

Modulation noise should depend slightly on signal level:

```text
modNoise[n] = modulationNoiseAmount * abs(signal[n]) * noise[n]
```

Output:

```text
y[n] = x[n] + amp_hiss_g * noiseWhite[n] + modNoise[n]
```

### Dropout probability

Sparse dropout trigger probability per sample:

```text
p = dropoutDensity
```

For deterministic print, derive dropout events from block/time coordinates instead of random runtime state.

Dropout envelope:

```text
dropoutGain(t) = 1 - depth * sin(pi * phase)^2
phase in [0, 1]
```

Recommended first behavior:

```text
depth:      0.1 to 0.8
duration:   2 ms to 35 ms
density:    very low by default
```

Do not hard-mute individual samples.

### C++ shape

```cpp
float applyNoiseWear(
    float x,
    uint32_t seed,
    uint64_t sourceSampleIndex,
    int generation)
{
    const double hissDbG =
        cal.hissDb + cal.generationNoisePerPassDb * generation;

    const float hissAmp =
        float(std::pow(10.0, hissDbG / 20.0));

    const float n =
        deterministicNoise(seed, sourceSampleIndex);

    const float hiss = hissAmp * n;
    const float mod =
        float(cal.modulationNoiseAmount) * std::abs(x) * n;

    return x + hiss + mod;
}
```

---

# Deterministic Print Rendering

Committed analog operations must write their result into source audio.

This applies to:

- overdub commit;
- bounce;
- resample;
- merge drop;
- rendered join;
- album print when implemented.

For print operations:

```text
1. compute input source generations;
2. derive output generation;
3. create deterministic print seed;
4. render through TapePathContext;
5. write processed samples into a new source;
6. attach SourceAnalogMetadata to the new source;
7. create/replace take metadata;
8. make undo/redo restore both audio and analog metadata.
```

Generation Loss, printed Color, printed Noise/Wear, and printed Wow/Flutter must not be recomputed on every playback of already committed source material. They are part of that source once printed.

### Pseudocode

```cpp
SourceId Engine::renderPrintToNewSource(const PrintRequest& request)
{
    TapePathContext ctx = makePrintContext(request);

    preflightPrint(request);
    reserveSourcePool(request.length);

    const int inputGeneration =
        findMaxGeneration(request.sourceTracks);

    const int outputGeneration =
        ctx.applyGenerationLoss ? inputGeneration + 1 : inputGeneration;

    const uint32_t printSeed =
        derivePrintSeed(projectSeed, request, outputGeneration);

    SourceId newSource = createReservedSource(request.length);

    for (int i = 0; i < request.length; ++i) {
        const double nominalPos = request.startSample + i;

        TapeHeadPosition head = computeTapeHeadPosition(
            nominalPos,
            ctx,
            analog.state,
            analog.runtime,
            analog.calibration,
            sampleRate);

        float l = 0.0f;
        float r = 0.0f;

        renderSelectedTracksAt(
            head.physicalPosition,
            request.sourceMask,
            l,
            r);

        if (analog.state.modules.color && ctx.commitColor) {
            analog.printColor.processStereo(
                l, r, std::abs(head.actualSpeed), outputGeneration);
        }

        if (analog.state.modules.generationLoss && ctx.applyGenerationLoss) {
            analog.generationLoss.processStereo(
                l, r, outputGeneration, printSeed, i);
        }

        if (analog.state.modules.noiseWear && ctx.commitNoise) {
            l = applyNoiseWear(l, printSeed, i * 2 + 0, outputGeneration);
            r = applyNoiseWear(r, printSeed, i * 2 + 1, outputGeneration);
        }

        writeSourceSample(newSource, i, l, r);
    }

    SourceAnalogMetadata meta;
    meta.generation = outputGeneration;
    meta.seed = printSeed;
    meta.recordedTapeSpeedIps = analog.calibration.tapeSpeedIps;
    meta.analogFlags = derivePrintedFlags(ctx, analog.state.modules);

    attachSourceAnalogMetadata(newSource, meta);
    commitTakeForPrintedSource(newSource, request.targetTrack, request.startSample);

    return newSource;
}
```

---

# Realtime Playback Block Shape

Playback may apply monitor-only analog behavior, but must not mutate source audio.

```cpp
void Engine::processPlaybackBlock(float* outL, float* outR, int n)
{
    TapePathContext ctx = makeMonitorContext();

    for (int i = 0; i < n; ++i) {
        TapeHeadPosition head = computeTapeHeadPosition(
            transport.playheadSample,
            ctx,
            analog.state,
            analog.runtime,
            analog.calibration,
            sampleRate);

        float mixL = 0.0f;
        float mixR = 0.0f;

        for (int track = 0; track < 4; ++track) {
            float l = 0.0f;
            float r = 0.0f;

            readTrackAtPhysicalPosition(
                track,
                head.physicalPosition,
                l,
                r);

            applyTrackMixer(track, l, r);

            mixL += l;
            mixR += r;
        }

        if (analog.state.modules.color) {
            analog.monitorColor.processStereo(
                mixL,
                mixR,
                std::abs(head.actualSpeed),
                0);
        }

        if (analog.state.modules.noiseWear) {
            mixL = applyNoiseWear(
                mixL,
                analog.state.noiseWearSeed,
                analog.runtime.absoluteSampleCounter * 2 + 0,
                0);

            mixR = applyNoiseWear(
                mixR,
                analog.state.noiseWearSeed,
                analog.runtime.absoluteSampleCounter * 2 + 1,
                0);
        }

        outL[i] = mixL;
        outR[i] = mixR;

        transport.playheadSample += head.actualSpeed;
        analog.runtime.absoluteSampleCounter++;
    }
}
```

---

# Implementation Order

1. Add persistent C++ state, snapshot output, save/load bytes, and Max toggles. No DSP yet.
2. Add source analog metadata and project serialization for source generation, seed, recorded speed, and printed flags.
3. Add `TapePathContext` and central `computeTapeHeadPosition(...)` hook.
4. Implement Transport Physics as actual-speed slew in C++ playback/record/resample paths.
5. Implement read/write time mapping hooks for monitor, record, and print paths.
6. Implement Wow/Flutter as deterministic tape-head position modulation.
7. Implement committed print capture for transport instability.
8. Implement Color as a documented reduced physical tape path.
9. Implement Generation Loss in committed print operations.
10. Implement Noise/Wear after the main tape path is believable.

Each module needs bypass tests, save/load tests, deterministic-render tests where applicable, and manual Max validation.

---

# Test Matrix

## Transport Physics

- physics off: `actualSpeed == targetSpeed` immediately;
- physics on: `actualSpeed` converges gradually;
- reverse crosses zero instead of jumping;
- recording uses `actualSpeed` where the record policy requires it;
- resample/print uses `actualSpeed` where the print policy requires it.

## Wow/Flutter

- bypass render matches the current engine;
- same seed and same operation render identical audio;
- different seed renders different timing modulation;
- modulation changes read/write position, not only amplitude;
- printed wow/flutter is written into new source audio;
- undo/redo restores the same rendered source;
- save/load reproduces the same rendered source.

## Color

- bypass render matches the current engine;
- monitor color does not change source audio;
- print color changes new source audio;
- speed changes affect response;
- higher generation can increase loss/color when Generation Loss is enabled.

## Generation Loss

- direct imported or input-recorded source starts at generation 0;
- bounce from generation 0 creates generation 1 when enabled;
- bounce from generation 1 creates generation 2 when enabled;
- mixed-generation print uses max input generation plus one;
- undo restores previous source metadata;
- export uses committed source audio, not live recomputation.

## Noise/Wear

- same source, seed, generation, and sample index produce the same noise;
- save/load preserves noise identity for committed material;
- undo/redo preserves noise identity;
- live noise does not change source audio;
- printed noise changes new source audio;
- dropout envelopes do not create hard clicks.

## Bypass / idempotency

- all modules off produces bit-compatible output with the clean engine where interpolation paths are unchanged;
- monitor processing never changes source pool contents;
- printed analog flags prevent double application of committed effects;
- save/load/export is deterministic;
- undo/redo restores source audio and analog metadata.

---

# OP-1 Field Reference Notes

These notes describe documented OP-1 Field behavior that is relevant to Useless Taper. They are not a requirement to clone OP-1 Field exactly.

Documented by Teenage Engineering:

- OP-1 Field tape is the central recording surface: four stereo tracks per tape.
- Each tape is 6 minutes long and uses 32-bit resolution.
- OP-1 Field can hold up to 8 tapes.
- It exposes four tape/recording formats: studio 4-track, vintage 4-track, porta 4-track, and disk mini.
- The guide describes studio 4-track as professional studio recording at 15 ips.
- The guide describes vintage 4-track as 7.5 ips.
- The guide describes porta 4-track as compact cassette at 3.75 ips.
- The guide describes disk mini as magneto-optical storage with psychoacoustic digital audio compression.
- Tape tricks include loop in, loop out, loop toggle, break, lift all, join, record arm, reverse playback, tape grid resolution, and beat-marker jump.
- Mixer is after tape and combines the four tape tracks into one stereo signal with levels, panning, EQ, master effect, output volume, and drive.
- MTP is the official import/export path for tape files.
- OP-1 Field OS 1.7.0 adds tape undo, with seven stages according to Teenage Engineering's announcement.
- OS 1.7.0 also notes that MTP tape WAV export is trimmed to actual recording length and imported tape WAV now creates a corresponding clip.

Important interpretation for Useless Taper:

```text
TE exposes tape style as format choice.
Useless Taper should not expose style modes now.
Instead, use documented OP-1 Field behavior as workflow reference:
four tracks, tape tricks, lift/drop/join, grid, import/export, undo, and print-like operations.
```

Open questions for listening/reverse-engineering:

- Whether OP-1 Field tape styles color input only when recording, playback only when monitoring, or both.
- Whether style character is destructively committed into tape files or applied on playback/mixdown.
- Whether speed labels mainly change coloration, time behavior, or both.
- How porta/disk mini differ in noise, bandwidth, transient behavior, stereo image, and generation-like behavior.
- Whether tape tricks are printable through internal mixdown/resampling in all cases.

---

# Notes On Completeness

This document is complete as architecture and first implementable formula set.

It is not the final mathematical model of every tape process. The first complete implementation should prioritize:

```text
persistent analog state
source analog metadata
TapePathContext
central head-position hook
actualSpeed / transport physics
wow/flutter as position modulation
deterministic print rendering
```

Only after the machine moves and records physically should Color, Generation Loss, and Noise/Wear be judged by listening tests.

The central implementation rule remains:

```text
Do not make a tape effect.
Make the tape engine behave like a physical tape machine.
```
