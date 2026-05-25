"use strict";

const {
  TRACKS,
  CHANNELS_PER_TRACK,
  MAX_TAPES,
  DEFAULT_MAX_TAKES,
  DEFAULT_MAX_SOURCES,
  DEFAULT_UNDO_LEVELS,
  DEFAULT_SAMPLE_RATE,
  TapeStyles,
  SelectionModes,
  ClipboardModes,
  editFadeSamples,
} = require("./schema");
const { ErrorCodes, EngineError } = require("./errors");

function cloneJson(value) {
  return JSON.parse(JSON.stringify(value));
}

function endOf(take) {
  return take.startSample + take.lengthSamples;
}

function rangesOverlap(aStart, aEnd, bStart, bEnd) {
  return aStart < bEnd && bStart < aEnd;
}

function sampleArrayAt(values, position) {
  if (values.length <= 0) return 0;
  if (position <= 0) return Object.is(values[0], -0) ? 0 : values[0];
  if (position >= values.length - 1) return Object.is(values[values.length - 1], -0) ? 0 : values[values.length - 1];
  const i0 = Math.floor(position);
  const i1 = i0 + 1;
  const frac = position - i0;
  const value = values[i0] + (values[i1] - values[i0]) * frac;
  return Object.is(value, -0) ? 0 : value;
}

function cubicInterpolate(y0, y1, y2, y3, t) {
  const t2 = t * t;
  const t3 = t2 * t;
  return 0.5 * ((2 * y1) + (-y0 + y2) * t + (2 * y0 - 5 * y1 + 4 * y2 - y3) * t2 + (-y0 + 3 * y1 - 3 * y2 + y3) * t3);
}

function sampleArrayAtCubic(values, position) {
  if (values.length <= 0) return 0;
  if (position <= 0) return Object.is(values[0], -0) ? 0 : values[0];
  if (position >= values.length - 1) return Object.is(values[values.length - 1], -0) ? 0 : values[values.length - 1];
  const base = Math.floor(position);
  const frac = position - base;
  const valueAt = (index) => {
    const clamped = Math.max(0, Math.min(values.length - 1, index));
    return values[clamped];
  };
  if (base <= 0 || base + 2 > values.length - 1) {
    const value = valueAt(base) + (valueAt(base + 1) - valueAt(base)) * frac;
    return Object.is(value, -0) ? 0 : value;
  }
  const value = cubicInterpolate(valueAt(base - 1), valueAt(base), valueAt(base + 1), valueAt(base + 2), frac);
  return Object.is(value, -0) ? 0 : value;
}

function resampleArray(values, length) {
  if (length <= 0) return [];
  if (values.length === length) return values.slice();
  if (length === 1) return [values[0] || 0];
  const ratio = (values.length - 1) / (length - 1);
  return Array.from({ length }, (_, i) => sampleArrayAt(values, i * ratio));
}

function sourceLengthOf(take) {
  return Math.trunc(take.sourceLengthSamples || take.lengthSamples);
}

function sourceOffsetForTapeOffset(take, tapeOffset) {
  if (take.lengthSamples <= 0 || sourceLengthOf(take) <= 0) return 0;
  return (tapeOffset * sourceLengthOf(take)) / take.lengthSamples;
}

function trimSourceLength(take, tapeLength) {
  return Math.max(1, Math.round((tapeLength * sourceLengthOf(take)) / take.lengthSamples));
}

function panGainsLinear(level, pan) {
  const p = Math.max(-1, Math.min(1, pan));
  return {
    left: level * (p <= 0 ? 1 : 1 - p),
    right: level * (p >= 0 ? 1 : 1 + p),
  };
}

function phaseWaveformUnit(waveform, phase) {
  const p = ((phase % 1) + 1) % 1;
  switch (waveform) {
    case "sine":
      return (1 - Math.cos(p * Math.PI * 2)) * 0.5;
    case "ramp_up":
      return p;
    case "ramp_down":
      return 1 - p;
    case "square":
      return p < 0.5 ? 0 : 1;
    case "triangle":
    default:
      return p < 0.5 ? p * 2 : (1 - p) * 2;
  }
}

function phaseModValue({ waveform, valueA, valueB, depth }, sampleOffset, cycleSamples) {
  const cycle = Math.max(1, cycleSamples);
  const center = (valueA + valueB) * 0.5;
  const raw = valueA + (valueB - valueA) * phaseWaveformUnit(waveform, sampleOffset / cycle);
  return center + (raw - center) * depth;
}

function defaultTrackState() {
  return Array.from({ length: TRACKS }, () => ({
    active: true,
    mute: false,
    solo: false,
    level: 1,
    pan: 0,
  }));
}

function defaultLoopState() {
  return { enabled: false, startSample: 0, endSample: 0 };
}

function defaultGridState(sampleRate) {
  return {
    bpm: 120,
    beatsPerBar: 4,
    beatUnit: 4,
    grid: "off",
    sampleRate,
  };
}

function defaultRecordControls() {
  return {
    level: 1,
    pan: 0,
    inputMonitoring: false,
    countInEnabled: false,
    countInBeats: 0,
    countInActive: false,
    countInRemainingSamples: 0,
  };
}

function defaultDualMachineState(id, tracks) {
  return {
    id,
    tracks: tracks.slice(),
    playheadSample: 0,
    startDelaySamples: 0,
    isPlaying: false,
    direction: 1,
    localDirection: 1,
    speed: 1,
    loop: defaultLoopState(),
  };
}

function defaultDualTapeState() {
  return {
    enabled: false,
    globalDirection: 1,
    activeMachineId: "A",
    drift: {
      enabled: false,
      sourceMachineId: "A",
      targetMachineId: "B",
      offsetSamples: 0,
    },
    phase: defaultPhaseProcessState(),
    machines: {
      A: defaultDualMachineState("A", [0, 1]),
      B: defaultDualMachineState("B", [2, 3]),
    },
  };
}

function defaultPhaseProcessState() {
  return {
    enabled: false,
    referenceMachineId: "A",
    targetMachineId: "B",
    amountSamples: 0,
    cycleSamples: 1,
    direction: 1,
    returnMode: "off",
    returnSamples: 1,
    elapsedSamples: 0,
    returning: false,
    returnElapsedSamples: 0,
    returnStartOffsetSamples: 0,
  };
}

function defaultLivePhaseState() {
  return {
    enabled: false,
    assignment: "normal",
    target: "read_speed",
    waveform: "triangle",
    valueA: 1,
    valueB: 1,
    cycleSamples: 1,
    syncMode: "free",
    rate: 0.125,
    depth: 1,
  };
}

function defaultResampleState() {
  return {
    active: false,
    targetTrack: -1,
    targetMachineId: null,
    sourceTrackMask: 0,
    sourceMachineId: null,
    writeSample: 0,
    readSample: 0,
    readSpeed: 1,
    readDirection: 1,
    phaseAssigned: false,
    replaceOverlap: true,
    startedAtSample: 0,
    elapsedSamples: 0,
    left: [],
    right: [],
    preCommitCheckpoint: null,
  };
}

class UselessTaperEngine {
  constructor(options = {}) {
    this.sampleRate = options.sampleRate || DEFAULT_SAMPLE_RATE;
    this.maxTakes = options.maxTakes || DEFAULT_MAX_TAKES;
    this.maxSources = options.maxSources || DEFAULT_MAX_SOURCES;
    this.undoLevels = options.undoLevels || DEFAULT_UNDO_LEVELS;
    this.tapeLengthSamples = options.tapeLengthSamples || this.sampleRate * 60 * 6;
    this.nextTakeId = 1;
    this.nextSourceId = 1;
    this.nextCheckpointId = 1;
    this.tapes = [];
    this.takes = [];
    this.sources = [];
    this.sourceAudio = new Map();
    this.transport = {
      activeTapeId: 0,
      activeTrack: 0,
      playheadSample: 0,
      isPlaying: false,
      isRecording: false,
      recordMode: "off",
      isArmed: false,
      direction: 1,
      speed: 1,
      targetSpeed: 1,
      actualSpeed: 1,
      physicsEnabled: false,
      accelerationPerSample: 0.01,
      decelerationPerSample: 0.02,
      selectedTakeId: -1,
    };
    this.loop = defaultLoopState();
    this.selection = {
      mode: SelectionModes.NONE,
      takeId: -1,
      track: -1,
      startSample: 0,
      endSample: 0,
    };
    this.clipboard = {
      valid: false,
      mode: ClipboardModes.NONE,
      lengthSamples: 0,
      trackCount: 0,
      entries: [],
      mixer: [],
    };
    this.trackState = defaultTrackState();
    this.recordControls = defaultRecordControls();
    this.dualTape = defaultDualTapeState();
    this.phase = defaultLivePhaseState();
    this.resample = defaultResampleState();
    this.recording = null;
    this.undoStack = [];
    this.redoStack = [];
    this.events = [];
    this.errors = [];
    for (let i = 0; i < MAX_TAPES; i += 1) {
      this.tapes.push({
        id: i,
        active: true,
        style: TapeStyles.STUDIO,
        lengthSamples: this.tapeLengthSamples,
        name: `tape ${i + 1}`,
        loop: defaultLoopState(),
        grid: defaultGridState(this.sampleRate),
        trackState: defaultTrackState(),
      });
    }
    this.syncRuntimeFromTape(0);
    this.validateState();
  }

  transact(commandType, fn, { destructive = true } = {}) {
    const before = destructive ? this.captureCheckpoint(commandType) : null;
    const rollback = this.captureFullState();
    try {
      const result = fn();
      this.validateState();
      if (destructive) {
        this.pushUndo(before);
        this.redoStack = [];
        this.emit("undo_changed", {});
      }
      return result;
    } catch (error) {
      this.restoreFullState(rollback);
      if (error instanceof EngineError) {
        this.emitError(error.code, error.message, error.details);
        throw error;
      }
      const wrapped = new EngineError(ErrorCodes.INVALID_COMMAND, error.message);
      this.emitError(wrapped.code, wrapped.message, wrapped.details);
      throw wrapped;
    }
  }

  createSource({ left, right, type = "generated", sampleRate = this.sampleRate } = {}) {
    return this.transact("create_source", () => this.createSourceInternal({ left, right, type, sampleRate }));
  }

  createSourceInternal({ left, right, type = "generated", sampleRate = this.sampleRate } = {}) {
    if (this.sources.length >= this.maxSources) {
      throw new EngineError(ErrorCodes.SOURCE_POOL_FULL, "source table is full");
    }
    if (!left && !right) {
      throw new EngineError(ErrorCodes.IMPORT_FAILED, "source needs audio");
    }
    const l = Array.from(left || right || []);
    const r = Array.from(right || left || []);
    if (l.length !== r.length) {
      throw new EngineError(ErrorCodes.UNSUPPORTED_AUDIO_FORMAT, "left/right source lengths differ");
    }
    if (l.length <= 0) {
      throw new EngineError(ErrorCodes.IMPORT_FAILED, "source length is zero");
    }
    const source = {
      id: this.nextSourceId++,
      active: true,
      startSample: 0,
      lengthSamples: l.length,
      channels: CHANNELS_PER_TRACK,
      type,
      sampleRate,
      flags: {},
    };
    this.sources.push(source);
    this.sourceAudio.set(source.id, { left: l, right: r });
    this.emit("source_created", { sourceId: source.id });
    return source.id;
  }

  createTake({ tapeId = this.transport.activeTapeId, track = this.transport.activeTrack, startSample, lengthSamples, sourceId, sourceStartSample = 0, sourceLengthSamples = lengthSamples, gain = 1, pan = 0, fadeInSamples = 0, fadeOutSamples = 0 }) {
    return this.transact("create_take", () => this.createTakeInternal({
      tapeId,
      track,
      startSample,
      lengthSamples,
      sourceId,
      sourceStartSample,
      sourceLengthSamples,
      gain,
      pan,
      fadeInSamples,
      fadeOutSamples,
    }));
  }

  selectTape(tapeId) {
    return this.transact("select_tape", () => {
      const tape = this.getTape(tapeId);
      this.syncActiveTapeMetadata();
      this.transport.activeTapeId = tape.id;
      this.transport.playheadSample = 0;
      this.transport.selectedTakeId = -1;
      this.selection = { mode: SelectionModes.NONE, takeId: -1, track: -1, startSample: 0, endSample: 0 };
      this.clipboard = { valid: false, mode: ClipboardModes.NONE, lengthSamples: 0, trackCount: 0, entries: [], mixer: [] };
      this.syncRuntimeFromTape(tape.id);
      this.emit("tape_changed", { tapeId: tape.id });
      return tape.id;
    }, { destructive: false });
  }

  renameTape(tapeId = this.transport.activeTapeId, name) {
    return this.transact("rename_tape", () => {
      const tape = this.getTape(tapeId);
      const value = String(name || "").trim();
      if (!value) throw new EngineError(ErrorCodes.INVALID_COMMAND, "tape name is empty");
      tape.name = value;
      this.emit("tape_updated", { tapeId: tape.id });
      return tape.name;
    }, { destructive: false });
  }

  setTapeStyle(tapeId = this.transport.activeTapeId, style) {
    return this.transact("set_tape_style", () => {
      if (!Object.values(TapeStyles).includes(style)) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "invalid tape style");
      }
      const tape = this.getTape(tapeId);
      tape.style = style;
      this.emit("tape_updated", { tapeId: tape.id });
      return tape.style;
    }, { destructive: false });
  }

  setTapeGrid(tapeId = this.transport.activeTapeId, grid = {}) {
    return this.transact("set_tape_grid", () => {
      const tape = this.getTape(tapeId);
      const next = { ...this.ensureTapeMetadata(tape).grid, ...grid };
      if (!Number.isFinite(Number(next.bpm)) || Number(next.bpm) <= 0) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "grid bpm must be positive");
      }
      next.bpm = Number(next.bpm);
      next.beatsPerBar = Math.max(1, Math.trunc(next.beatsPerBar || 4));
      next.beatUnit = Math.max(1, Math.trunc(next.beatUnit || 4));
      tape.grid = next;
      this.emit("tape_updated", { tapeId: tape.id });
      return cloneJson(tape.grid);
    }, { destructive: false });
  }

  newTape(tapeId = this.transport.activeTapeId, { name = null, style = TapeStyles.STUDIO } = {}) {
    return this.transact("new_tape", () => {
      const tape = this.getTape(tapeId);
      this.eraseTapeContent(tape.id);
      Object.assign(tape, this.blankTape(tape.id, {
        active: tape.active,
        name: name || `tape ${tape.id + 1}`,
        style,
      }));
      if (this.transport.activeTapeId === tape.id) {
        this.transport.playheadSample = 0;
        this.transport.selectedTakeId = -1;
        this.selection = { mode: SelectionModes.NONE, takeId: -1, track: -1, startSample: 0, endSample: 0 };
        this.clipboard = { valid: false, mode: ClipboardModes.NONE, lengthSamples: 0, trackCount: 0, entries: [], mixer: [] };
        this.syncRuntimeFromTape(tape.id);
      }
      this.emit("tape_updated", { tapeId: tape.id });
      return tape.id;
    });
  }

  eraseTape(tapeId = this.transport.activeTapeId) {
    return this.transact("erase_tape", () => {
      const tape = this.getTape(tapeId);
      this.eraseTapeContent(tape.id);
      if (this.transport.activeTapeId === tape.id) {
        this.transport.playheadSample = 0;
        this.transport.selectedTakeId = -1;
        this.selection = { mode: SelectionModes.NONE, takeId: -1, track: -1, startSample: 0, endSample: 0 };
        this.clipboard = { valid: false, mode: ClipboardModes.NONE, lengthSamples: 0, trackCount: 0, entries: [], mixer: [] };
      }
      this.emit("tape_erased", { tapeId: tape.id });
      return tape.id;
    });
  }

  importAudioToTrack({ left, right = left, track = this.transport.activeTrack, startSample = this.transport.playheadSample, replaceOverlap = true, type = "import" } = {}) {
    return this.transact("import_audio", () => {
      this.assertTrack(track);
      const start = Math.trunc(startSample);
      const sourceId = this.createSourceInternal({ left, right, type });
      const source = this.getSource(sourceId);
      const end = start + source.lengthSamples;
      if (start < 0 || end > this.getTape(this.transport.activeTapeId).lengthSamples) {
        throw new EngineError(ErrorCodes.INVALID_SELECTION, "import range exceeds tape");
      }
      if (replaceOverlap) {
        this.removeRangeOnTrack(this.transport.activeTapeId, track, start, end);
      } else if (this.hasOverlap(this.transport.activeTapeId, track, start, end)) {
        throw new EngineError(ErrorCodes.COLLISION_BLOCKED, "import would overlap existing take");
      }
      const takeId = this.createTakeInternal({
        tapeId: this.transport.activeTapeId,
        track,
        startSample: start,
        lengthSamples: source.lengthSamples,
        sourceId,
        sourceStartSample: 0,
        sourceLengthSamples: source.lengthSamples,
      });
      this.selectTakeInternal(takeId);
      return takeId;
    });
  }

  setTrackLevel(track, level) {
    return this.transact("set_track_level", () => {
      this.assertTrack(track);
      this.trackState[track].level = Math.max(0, Number(level));
      this.emit("track_updated", { track });
      this.syncActiveTapeMetadata();
    }, { destructive: false });
  }

  setTrackPan(track, pan) {
    return this.transact("set_track_pan", () => {
      this.assertTrack(track);
      this.trackState[track].pan = Math.max(-1, Math.min(1, Number(pan)));
      this.emit("track_updated", { track });
      this.syncActiveTapeMetadata();
    }, { destructive: false });
  }

  setTrackMute(track, mute) {
    return this.transact("set_track_mute", () => {
      this.assertTrack(track);
      this.trackState[track].mute = Boolean(mute);
      this.emit("track_updated", { track });
      this.syncActiveTapeMetadata();
    }, { destructive: false });
  }

  setSpeed(speed) {
    return this.transact("set_speed", () => {
      const value = Number(speed);
      if (!Number.isFinite(value) || value <= 0) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "speed must be positive");
      }
      if (this.dualTape.enabled) {
        this.dualTape.machines.A.speed = value;
        this.dualTape.machines.B.speed = value;
        this.transport.targetSpeed = value;
        this.transport.speed = value;
        this.transport.actualSpeed = value;
        this.emit("dual_tape_changed", {});
        return;
      }
      this.transport.targetSpeed = value;
      if (!this.transport.physicsEnabled) {
        this.transport.speed = value;
        this.transport.actualSpeed = value;
      }
      this.emit("transport_changed", {});
    }, { destructive: false });
  }

  setTapePhysics(enabled, options = {}) {
    return this.transact("set_tape_physics", () => {
      this.transport.physicsEnabled = Boolean(enabled);
      if (options.accelerationPerSample != null) {
        const value = Number(options.accelerationPerSample);
        if (!Number.isFinite(value) || value <= 0) throw new EngineError(ErrorCodes.INVALID_COMMAND, "acceleration must be positive");
        this.transport.accelerationPerSample = value;
      }
      if (options.decelerationPerSample != null) {
        const value = Number(options.decelerationPerSample);
        if (!Number.isFinite(value) || value <= 0) throw new EngineError(ErrorCodes.INVALID_COMMAND, "deceleration must be positive");
        this.transport.decelerationPerSample = value;
      }
      if (!this.transport.physicsEnabled) {
        this.transport.actualSpeed = this.transport.targetSpeed;
        this.transport.speed = this.transport.targetSpeed;
      } else if (!this.transport.isPlaying) {
        this.transport.actualSpeed = 0;
        this.transport.speed = 0;
      }
      this.emit("transport_changed", {});
      return this.transport.physicsEnabled;
    }, { destructive: false });
  }

  setDirection(direction) {
    return this.transact("set_direction", () => {
      const value = Number(direction);
      if (value !== 1 && value !== -1) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "direction must be 1 or -1");
      }
      if (this.dualTape.enabled) {
        this.dualTape.globalDirection = value;
        this.syncDualMachineDirections();
        this.transport.direction = value;
        this.emit("dual_tape_changed", {});
        return;
      }
      this.transport.direction = value;
      this.emit("transport_changed", {});
    }, { destructive: false });
  }

  setDualMode(enabled) {
    return this.transact("set_dual_mode", () => {
      this.dualTape.enabled = Boolean(enabled);
      if (this.dualTape.enabled) {
        this.dualTape.globalDirection = this.transport.direction;
        this.dualTape.machines.A.speed = this.transport.actualSpeed;
        this.dualTape.machines.B.speed = this.transport.actualSpeed;
        this.syncDualMachineDirections();
      }
      this.emit("dual_tape_changed", { enabled: this.dualTape.enabled });
      return this.dualTape.enabled;
    }, { destructive: false });
  }

  machine(machineId) {
    const id = String(machineId || "").toUpperCase();
    const machine = this.dualTape.machines[id];
    if (!machine) throw new EngineError(ErrorCodes.INVALID_COMMAND, `invalid dual tape machine ${machineId}`);
    return machine;
  }

  machineForTrack(track) {
    this.assertTrack(track);
    return track < 2 ? this.machine("A") : this.machine("B");
  }

  setMachinePlay(machineId, playing) {
    return this.transact("set_machine_play", () => {
      const machine = this.machine(machineId);
      machine.isPlaying = Boolean(playing);
      this.emit("dual_tape_changed", { machine: machine.id });
      return machine.isPlaying;
    }, { destructive: false });
  }

  playMachine(machineId) {
    return this.setMachinePlay(machineId, true);
  }

  stopMachine(machineId) {
    return this.transact("stop_machine", () => {
      const machine = this.machine(machineId);
      if (machine.isPlaying) {
        machine.isPlaying = false;
      } else {
        machine.playheadSample = 0;
      }
      this.emit("dual_tape_changed", { machine: machine.id });
      return machine.isPlaying;
    }, { destructive: false });
  }

  seekMachine(machineId, sample) {
    return this.transact("seek_machine", () => {
      const machine = this.machine(machineId);
      this.dualTape.activeMachineId = machine.id;
      machine.playheadSample = this.clampToMachineLoop(machine, Math.trunc(sample));
      machine.startDelaySamples = 0;
      this.emit("dual_tape_changed", { machine: machine.id });
      return machine.playheadSample;
    }, { destructive: false });
  }

  activeEditMachine() {
    if (!this.dualTape.enabled) return null;
    return this.machineForTrack(this.transport.activeTrack);
  }

  editPlayheadSample() {
    const machine = this.activeEditMachine();
    return machine ? machine.playheadSample : this.transport.playheadSample;
  }

  setEditPlayheadSample(sample) {
    const value = this.clampToTape(Math.trunc(sample));
    const machine = this.activeEditMachine();
    if (machine) {
      machine.playheadSample = this.clampToMachineLoop(machine, value);
      this.emit("dual_tape_changed", { machine: machine.id });
      return machine.playheadSample;
    }
    this.transport.playheadSample = this.clampToActiveLoop(value);
    this.emit("transport_changed", {});
    return this.transport.playheadSample;
  }

  syncDualMachineDirections() {
    const globalReverse = this.dualTape.globalDirection < 0;
    for (const machine of [this.dualTape.machines.A, this.dualTape.machines.B]) {
      machine.direction = globalReverse || machine.localDirection < 0 ? -1 : 1;
    }
  }

  setMachineSpeed(machineId, speed) {
    return this.transact("set_machine_speed", () => {
      const machine = this.machine(machineId);
      const value = Number(speed);
      if (!Number.isFinite(value) || value <= 0) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "machine speed must be positive");
      }
      machine.speed = value;
      this.emit("dual_tape_changed", { machine: machine.id });
      return machine.speed;
    }, { destructive: false });
  }

  setMachineDirection(machineId, direction) {
    return this.transact("set_machine_direction", () => {
      const machine = this.machine(machineId);
      const value = Number(direction);
      if (value !== 1 && value !== -1) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "machine direction must be 1 or -1");
      }
      machine.localDirection = value;
      this.syncDualMachineDirections();
      this.emit("dual_tape_changed", { machine: machine.id });
      return machine.direction;
    }, { destructive: false });
  }

  syncMachine(targetMachineId, sourceMachineId) {
    return this.transact("sync_machine", () => {
      const target = this.machine(targetMachineId);
      const source = this.machine(sourceMachineId);
      if (target.id === source.id) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "sync source and target must differ");
      }
      this.dualTape.machines.A.startDelaySamples = 0;
      this.dualTape.machines.B.startDelaySamples = 0;
      target.playheadSample = this.wrapMachineSample(target, source.playheadSample);
      this.dualTape.activeMachineId = target.id;
      this.emit("dual_tape_changed", { machine: target.id });
      return target.playheadSample;
    }, { destructive: false });
  }

  resyncMachine(targetMachineId, sourceMachineId) {
    return this.syncMachine(targetMachineId, sourceMachineId);
  }

  setMachineDrift(targetMachineId, sourceMachineId, offsetSamples) {
    return this.transact("set_machine_drift", () => {
      const target = this.machine(targetMachineId);
      const source = this.machine(sourceMachineId);
      if (target.id === source.id) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "drift source and target must differ");
      }
      const offset = Math.trunc(Number(offsetSamples));
      if (!Number.isFinite(offset)) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "drift offset must be finite");
      }
      const maxSample = this.getTape(this.transport.activeTapeId).lengthSamples - 1;
      let sourceSample = source.playheadSample;
      let targetSample;
      let targetDelaySamples = 0;
      const rawTargetSample = source.playheadSample + offset;
      if (!Number.isFinite(rawTargetSample)) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "drift target playhead is outside tape");
      }
      if (target.loop.enabled) {
        targetSample = this.wrapMachineSample(target, rawTargetSample);
      } else {
        let desiredTarget = rawTargetSample;
        if (desiredTarget < 0) {
          targetDelaySamples = Math.trunc(-desiredTarget);
          desiredTarget = 0;
        } else if (desiredTarget > maxSample) {
          desiredTarget = maxSample;
        }
        sourceSample = Math.trunc(source.playheadSample);
        targetSample = Math.trunc(desiredTarget);
      }
      this.dualTape.drift = {
        enabled: true,
        sourceMachineId: source.id,
        targetMachineId: target.id,
        offsetSamples: offset,
      };
      if (sourceSample !== source.playheadSample) {
        source.playheadSample = sourceSample;
      }
      source.startDelaySamples = 0;
      target.playheadSample = targetSample;
      target.startDelaySamples = targetDelaySamples;
      this.dualTape.activeMachineId = target.id;
      this.emit("dual_tape_changed", { machine: target.id });
      return cloneJson(this.dualTape.drift);
    }, { destructive: false });
  }

  clearMachineDrift() {
    return this.transact("clear_machine_drift", () => {
      this.dualTape.drift = {
        enabled: false,
        sourceMachineId: "A",
        targetMachineId: "B",
        offsetSamples: 0,
      };
      this.dualTape.machines.A.startDelaySamples = 0;
      this.dualTape.machines.B.startDelaySamples = 0;
      this.emit("dual_tape_changed", {});
      return cloneJson(this.dualTape.drift);
    }, { destructive: false });
  }

  setPhase(options = {}) {
    return this.transact("set_phase", () => {
      const current = this.phase || defaultLivePhaseState();
      const next = { ...current };
      if (Object.prototype.hasOwnProperty.call(options, "enabled")) {
        next.enabled = Boolean(options.enabled);
      }
      if (Object.prototype.hasOwnProperty.call(options, "assignment")) {
        const value = String(options.assignment || "normal");
        if (!["normal", "A", "B"].includes(value)) {
          throw new EngineError(ErrorCodes.INVALID_COMMAND, "invalid phase assignment");
        }
        next.assignment = value;
      }
      if (Object.prototype.hasOwnProperty.call(options, "target")) {
        const value = String(options.target || "read_speed");
        if (!["drift", "read_offset", "read_speed"].includes(value)) {
          throw new EngineError(ErrorCodes.INVALID_COMMAND, "invalid phase target");
        }
        next.target = value === "read_offset" ? "drift" : value;
      }
      if (next.assignment === "normal" && next.target === "drift") next.target = "read_speed";
      if (Object.prototype.hasOwnProperty.call(options, "waveform")) {
        const value = String(options.waveform || "triangle");
        if (!["sine", "triangle", "ramp_up", "ramp_down", "square"].includes(value)) {
          throw new EngineError(ErrorCodes.INVALID_COMMAND, "invalid phase waveform");
        }
        next.waveform = value;
      }
      if (Object.prototype.hasOwnProperty.call(options, "valueA")) {
        const value = Number(options.valueA);
        if (!Number.isFinite(value)) throw new EngineError(ErrorCodes.INVALID_COMMAND, "phase valueA must be finite");
        next.valueA = value;
      }
      if (Object.prototype.hasOwnProperty.call(options, "valueB")) {
        const value = Number(options.valueB);
        if (!Number.isFinite(value)) throw new EngineError(ErrorCodes.INVALID_COMMAND, "phase valueB must be finite");
        next.valueB = value;
      }
      if (Object.prototype.hasOwnProperty.call(options, "cycleSamples")) {
        const value = Math.trunc(Number(options.cycleSamples));
        if (!Number.isFinite(value) || value <= 0) throw new EngineError(ErrorCodes.INVALID_COMMAND, "phase cycle must be positive");
        next.cycleSamples = value;
      }
      if (Object.prototype.hasOwnProperty.call(options, "cycleMs")) {
        const value = Number(options.cycleMs);
        if (!Number.isFinite(value) || value <= 0) throw new EngineError(ErrorCodes.INVALID_COMMAND, "phase cycle ms must be positive");
        next.cycleSamples = Math.max(1, Math.round((value * this.sampleRate) / 1000));
      }
      if (Object.prototype.hasOwnProperty.call(options, "syncMode")) {
        const value = String(options.syncMode || "free");
        if (!["free", "loop"].includes(value)) throw new EngineError(ErrorCodes.INVALID_COMMAND, "invalid phase sync mode");
        next.syncMode = value;
      }
      if (Object.prototype.hasOwnProperty.call(options, "rate")) {
        const value = Number(options.rate);
        if (!Number.isFinite(value) || value <= 0) throw new EngineError(ErrorCodes.INVALID_COMMAND, "phase rate must be positive");
        next.rate = value;
      }
      if ((next.syncMode || "free") === "free" &&
          (Object.prototype.hasOwnProperty.call(options, "rate") || Object.prototype.hasOwnProperty.call(options, "syncMode"))) {
        const tapeLength = this.getTape(this.transport.activeTapeId).lengthSamples;
        next.cycleSamples = Math.max(1, Math.round(tapeLength / Math.max(0.01, next.rate)));
      }
      if (Object.prototype.hasOwnProperty.call(options, "depth")) {
        const value = Number(options.depth);
        if (!Number.isFinite(value)) throw new EngineError(ErrorCodes.INVALID_COMMAND, "phase depth must be finite");
        next.depth = Math.max(0, Math.min(1, value));
      }
      this.phase = next;
      this.emit("phase_changed", {});
      return cloneJson(this.phase);
    }, { destructive: false });
  }

  phaseEnable(enabled) {
    return this.setPhase({ enabled });
  }

  phaseAssign(assignment) {
    return this.setPhase({ assignment });
  }

  phaseResetLive() {
    return this.setPhase({});
  }

  setPhaseProcess(options = {}) {
    return this.transact("set_phase_process", () => {
      const phase = this.dualTape.phase || defaultPhaseProcessState();
      const next = { ...phase };
      if (Object.prototype.hasOwnProperty.call(options, "referenceMachineId")) {
        next.referenceMachineId = this.machine(options.referenceMachineId).id;
      }
      if (Object.prototype.hasOwnProperty.call(options, "targetMachineId")) {
        next.targetMachineId = this.machine(options.targetMachineId).id;
      }
      if (next.referenceMachineId === next.targetMachineId) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "phase reference and target must differ");
      }
      if (Object.prototype.hasOwnProperty.call(options, "amountSamples")) {
        const value = Math.trunc(Number(options.amountSamples));
        if (!Number.isFinite(value) || value < 0) {
          throw new EngineError(ErrorCodes.INVALID_COMMAND, "phase amount must be non-negative");
        }
        next.amountSamples = value;
      }
      if (Object.prototype.hasOwnProperty.call(options, "amountMs")) {
        const value = Number(options.amountMs);
        if (!Number.isFinite(value) || value < 0) {
          throw new EngineError(ErrorCodes.INVALID_COMMAND, "phase amount ms must be non-negative");
        }
        next.amountSamples = Math.round((value * this.sampleRate) / 1000);
      }
      if (Object.prototype.hasOwnProperty.call(options, "cycleSamples")) {
        const value = Math.trunc(Number(options.cycleSamples));
        if (!Number.isFinite(value) || value <= 0) {
          throw new EngineError(ErrorCodes.INVALID_COMMAND, "phase cycle must be positive");
        }
        next.cycleSamples = value;
      }
      if (Object.prototype.hasOwnProperty.call(options, "cycleMs")) {
        const value = Number(options.cycleMs);
        if (!Number.isFinite(value) || value <= 0) {
          throw new EngineError(ErrorCodes.INVALID_COMMAND, "phase cycle ms must be positive");
        }
        next.cycleSamples = Math.max(1, Math.round((value * this.sampleRate) / 1000));
      }
      if (Object.prototype.hasOwnProperty.call(options, "direction")) {
        const value = Number(options.direction);
        if (value !== 1 && value !== -1) {
          throw new EngineError(ErrorCodes.INVALID_COMMAND, "phase direction must be 1 or -1");
        }
        next.direction = value;
      }
      if (Object.prototype.hasOwnProperty.call(options, "returnMode")) {
        const value = String(options.returnMode || "off");
        if (!["off", "cycle", "manual"].includes(value)) {
          throw new EngineError(ErrorCodes.INVALID_COMMAND, "invalid phase return mode");
        }
        next.returnMode = value;
      }
      if (Object.prototype.hasOwnProperty.call(options, "returnSamples")) {
        const value = Math.trunc(Number(options.returnSamples));
        if (!Number.isFinite(value) || value <= 0) {
          throw new EngineError(ErrorCodes.INVALID_COMMAND, "phase return must be positive");
        }
        next.returnSamples = value;
      }
      if (Object.prototype.hasOwnProperty.call(options, "returnMs")) {
        const value = Number(options.returnMs);
        if (!Number.isFinite(value) || value <= 0) {
          throw new EngineError(ErrorCodes.INVALID_COMMAND, "phase return ms must be positive");
        }
        next.returnSamples = Math.max(1, Math.round((value * this.sampleRate) / 1000));
      }
      if (Object.prototype.hasOwnProperty.call(options, "enabled")) {
        if (options.enabled && !this.dualTape.enabled) {
          throw new EngineError(ErrorCodes.INVALID_COMMAND, "phase process requires Dual Tape Mode");
        }
        next.enabled = Boolean(options.enabled);
      }
      if (!next.enabled) {
        next.returning = false;
        next.returnElapsedSamples = 0;
        next.returnStartOffsetSamples = 0;
      }
      this.dualTape.phase = next;
      this.emit("dual_tape_changed", {});
      return cloneJson(this.dualTape.phase);
    }, { destructive: false });
  }

  setPhaseEnabled(enabled) {
    return this.setPhaseProcess({ enabled });
  }

  phaseReset() {
    return this.transact("phase_reset", () => {
      const phase = this.dualTape.phase || defaultPhaseProcessState();
      if (!this.dualTape.enabled) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "phase process requires Dual Tape Mode");
      }
      const reference = this.machine(phase.referenceMachineId);
      const target = this.machine(phase.targetMachineId);
      if (reference.id === target.id) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "phase reference and target must differ");
      }
      target.playheadSample = this.wrapMachineSample(target, reference.playheadSample);
      target.startDelaySamples = 0;
      phase.elapsedSamples = 0;
      phase.returning = false;
      phase.returnElapsedSamples = 0;
      phase.returnStartOffsetSamples = 0;
      this.dualTape.activeMachineId = target.id;
      this.dualTape.phase = phase;
      this.emit("dual_tape_changed", { machine: target.id });
      return cloneJson(phase);
    }, { destructive: false });
  }

  phaseResync() {
    return this.transact("phase_resync", () => {
      const phase = this.dualTape.phase || defaultPhaseProcessState();
      if (!this.dualTape.enabled) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "phase process requires Dual Tape Mode");
      }
      const reference = this.machine(phase.referenceMachineId);
      const target = this.machine(phase.targetMachineId);
      phase.returning = true;
      phase.returnElapsedSamples = 0;
      phase.returnStartOffsetSamples = target.playheadSample - reference.playheadSample;
      this.dualTape.phase = phase;
      this.emit("dual_tape_changed", { machine: target.id });
      return cloneJson(phase);
    }, { destructive: false });
  }

  setMachineLoop(machineId, startSample, endSample) {
    return this.transact("set_machine_loop", () => {
      const machine = this.machine(machineId);
      const start = Math.trunc(startSample);
      const end = Math.trunc(endSample);
      if (start < 0 || end <= start || end > this.getTape(this.transport.activeTapeId).lengthSamples) {
        throw new EngineError(ErrorCodes.INVALID_LOOP_RANGE, "invalid machine loop range");
      }
      machine.loop.startSample = start;
      machine.loop.endSample = end;
      this.emit("dual_tape_changed", { machine: machine.id });
      return cloneJson(machine.loop);
    }, { destructive: false });
  }

  machineLoopOn(machineId) {
    return this.transact("machine_loop_on", () => {
      const machine = this.machine(machineId);
      if (machine.loop.endSample <= machine.loop.startSample) {
        throw new EngineError(ErrorCodes.INVALID_LOOP_RANGE, "invalid machine loop range");
      }
      machine.loop.enabled = true;
      if (machine.playheadSample < machine.loop.startSample) {
        machine.playheadSample = machine.loop.startSample;
      } else if (machine.playheadSample > machine.loop.endSample) {
        machine.playheadSample = Math.min(machine.loop.endSample, this.getTape(this.transport.activeTapeId).lengthSamples - 1);
      }
      this.emit("dual_tape_changed", { machine: machine.id });
      return cloneJson(machine.loop);
    }, { destructive: false });
  }

  machineLoopOff(machineId) {
    return this.transact("machine_loop_off", () => {
      const machine = this.machine(machineId);
      machine.loop.enabled = false;
      this.emit("dual_tape_changed", { machine: machine.id });
      return cloneJson(machine.loop);
    }, { destructive: false });
  }

  wrapMachineSample(machine, sample) {
    const p = Math.trunc(sample);
    if (!machine.loop.enabled) return this.clampToTape(p);
    const len = machine.loop.endSample - machine.loop.startSample;
    if (len <= 0) throw new EngineError(ErrorCodes.INVALID_LOOP_RANGE, "invalid machine loop range");
    let offset = (p - machine.loop.startSample) % len;
    if (offset < 0) offset += len;
    return machine.loop.startSample + offset;
  }

  clampToMachineLoop(machine, sample) {
    const p = this.clampToTape(Math.trunc(sample));
    if (!machine.loop.enabled || machine.loop.endSample <= machine.loop.startSample) return p;
    if (p < machine.loop.startSample) return machine.loop.startSample;
    if (p > machine.loop.endSample) return Math.min(machine.loop.endSample, this.getTape(this.transport.activeTapeId).lengthSamples - 1);
    return p;
  }

  phaseSegmentForMachine(machine, maxFrames) {
    const phase = this.dualTape.phase || defaultPhaseProcessState();
    if (!this.dualTape.enabled || !phase.enabled || machine.id !== phase.targetMachineId || maxFrames <= 0) {
      return { frames: maxFrames, speedOffset: 0 };
    }
    const reference = this.machine(phase.referenceMachineId);
    const target = this.machine(phase.targetMachineId);
    if (reference.id === target.id || !reference.isPlaying || !target.isPlaying) {
      return { frames: maxFrames, speedOffset: 0 };
    }
    if (phase.returning) {
      const remaining = Math.max(1, phase.returnSamples - phase.returnElapsedSamples);
      const frames = Math.min(maxFrames, remaining);
      const speedOffset = -phase.returnStartOffsetSamples / remaining;
      phase.returnElapsedSamples += frames;
      if (phase.returnElapsedSamples >= phase.returnSamples) {
        phase.returning = false;
        phase.returnElapsedSamples = 0;
        phase.returnStartOffsetSamples = 0;
        phase.elapsedSamples = 0;
      }
      return { frames, speedOffset };
    }
    const cycleRemaining = Math.max(0, phase.cycleSamples - phase.elapsedSamples);
    if (cycleRemaining <= 0) {
      return { frames: maxFrames, speedOffset: 0 };
    }
    const frames = Math.min(maxFrames, cycleRemaining);
    const speedOffset = phase.direction * (phase.amountSamples / phase.cycleSamples);
    phase.elapsedSamples += frames;
    if (phase.elapsedSamples >= phase.cycleSamples) {
      phase.elapsedSamples = phase.cycleSamples;
      if (phase.returnMode === "cycle") {
        phase.returning = true;
        phase.returnElapsedSamples = 0;
        phase.returnStartOffsetSamples = phase.direction * phase.amountSamples;
      }
    }
    return { frames, speedOffset };
  }

  advanceMachineTransport(machineId, sampleCount = 1) {
    return this.transact("advance_machine_transport", () => {
      const machine = this.machine(machineId);
      const count = Math.max(0, Math.trunc(sampleCount));
      if (!machine.isPlaying || count === 0) return machine.playheadSample;
      let advanceCount = count;
      if (machine.startDelaySamples > 0) {
        const consumedDelay = Math.min(machine.startDelaySamples, count);
        machine.startDelaySamples -= consumedDelay;
        advanceCount -= consumedDelay;
        if (advanceCount === 0) {
          this.emit("dual_tape_changed", { machine: machine.id });
          return machine.playheadSample;
        }
      }
      let remaining = advanceCount;
      while (remaining > 0 && machine.isPlaying) {
        const segment = this.phaseSegmentForMachine(machine, remaining);
        const frames = Math.max(1, Math.min(remaining, Math.trunc(segment.frames)));
        const phaseSpeed = this.livePhaseReadSpeedMultiplier(machine.id, machine.playheadSample);
        const effectiveSpeed = (machine.speed + segment.speedOffset) * phaseSpeed;
        const next = machine.playheadSample + frames * machine.direction * effectiveSpeed;
        if (machine.loop.enabled) {
          machine.playheadSample = this.wrapMachineSample(machine, next);
        } else {
          const clamped = this.clampToTape(next);
          machine.playheadSample = clamped;
          const hitEnd = next >= this.getTape(this.transport.activeTapeId).lengthSamples - 1;
          const hitStart = next <= 0;
          if ((machine.direction >= 0 && hitEnd) || (machine.direction < 0 && hitStart)) {
            machine.isPlaying = false;
            this.emit("dual_machine_stopped", { machine: machine.id, reason: machine.direction >= 0 ? "tape_end" : "tape_start" });
          }
        }
        remaining -= frames;
      }
      this.emit("dual_tape_changed", { machine: machine.id });
      return machine.playheadSample;
    }, { destructive: false });
  }

  advanceDualTransport(sampleCount = 1) {
    return {
      A: this.advanceMachineTransport("A", sampleCount),
      B: this.advanceMachineTransport("B", sampleCount),
    };
  }

  setTrackSolo(track, solo) {
    return this.transact("set_track_solo", () => {
      this.assertTrack(track);
      this.trackState[track].solo = Boolean(solo);
      this.emit("track_updated", { track });
      this.syncActiveTapeMetadata();
    }, { destructive: false });
  }

  setRecordLevel(level) {
    return this.transact("set_record_level", () => {
      const value = Number(level);
      if (!Number.isFinite(value) || value < 0) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "record level must be non-negative");
      }
      this.recordControls.level = value;
      this.emit("record_controls_changed", {});
      return value;
    }, { destructive: false });
  }

  setRecordPan(pan) {
    return this.transact("set_record_pan", () => {
      const value = Number(pan);
      if (!Number.isFinite(value)) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "record pan must be finite");
      }
      this.recordControls.pan = Math.max(-1, Math.min(1, value));
      this.emit("record_controls_changed", {});
      return this.recordControls.pan;
    }, { destructive: false });
  }

  setInputMonitoring(enabled) {
    return this.transact("set_input_monitoring", () => {
      this.recordControls.inputMonitoring = Boolean(enabled);
      this.emit("record_controls_changed", {});
      return this.recordControls.inputMonitoring;
    }, { destructive: false });
  }

  setCountIn({ enabled = true, beats = this.recordControls.countInBeats || 1 } = {}) {
    return this.transact("set_count_in", () => {
      const value = Math.trunc(beats);
      if (value < 0) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "count-in beats must be non-negative");
      }
      this.recordControls.countInEnabled = Boolean(enabled);
      this.recordControls.countInBeats = value;
      if (!this.recordControls.countInEnabled || value === 0) {
        this.recordControls.countInActive = false;
        this.recordControls.countInRemainingSamples = 0;
      }
      this.emit("record_controls_changed", {});
      return cloneJson(this.recordControls);
    }, { destructive: false });
  }

  startCountIn() {
    return this.transact("start_count_in", () => {
      if (!this.recordControls.countInEnabled || this.recordControls.countInBeats <= 0) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "count-in is disabled");
      }
      this.transport.isArmed = true;
      this.recordControls.countInActive = true;
      this.recordControls.countInRemainingSamples = this.gridStepSamples("beat") * this.recordControls.countInBeats;
      this.emit("record_controls_changed", {});
      this.emit("transport_changed", {});
      return this.recordControls.countInRemainingSamples;
    }, { destructive: false });
  }

  advanceCountIn(sampleCount = 1) {
    return this.transact("advance_count_in", () => {
      if (!this.recordControls.countInActive) return 0;
      const amount = Math.max(0, Math.trunc(sampleCount));
      this.recordControls.countInRemainingSamples = Math.max(0, this.recordControls.countInRemainingSamples - amount);
      if (this.recordControls.countInRemainingSamples === 0) {
        this.recordControls.countInActive = false;
        this.emit("count_in_finished", {});
      }
      this.emit("record_controls_changed", {});
      return this.recordControls.countInRemainingSamples;
    }, { destructive: false });
  }

  cancelCountIn() {
    return this.transact("cancel_count_in", () => {
      this.recordControls.countInActive = false;
      this.recordControls.countInRemainingSamples = 0;
      this.emit("record_controls_changed", {});
      return 0;
    }, { destructive: false });
  }

  createTakeInternal(params) {
    if (this.takes.length >= this.maxTakes) {
      throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "take table is full");
    }
    const take = {
      id: this.nextTakeId++,
      active: true,
      tapeId: params.tapeId,
      track: params.track,
      startSample: Math.trunc(params.startSample),
      lengthSamples: Math.trunc(params.lengthSamples),
      sourceId: params.sourceId,
      sourceStartSample: Math.trunc(params.sourceStartSample || 0),
      sourceLengthSamples: Math.trunc(params.sourceLengthSamples || params.lengthSamples),
      gain: params.gain ?? 1,
      pan: params.pan ?? 0,
      fadeInSamples: Math.trunc(params.fadeInSamples || 0),
      fadeOutSamples: Math.trunc(params.fadeOutSamples || 0),
      flags: {},
    };
    this.clampTakeFades(take);
    this.assertTakeValid(take);
    this.assertNoOverlap(take);
    this.takes.push(take);
    this.sortTakes();
    this.emit("take_created", { takeId: take.id });
    return take.id;
  }

  selectTrack(track) {
    return this.transact("select_track", () => {
      this.assertTrack(track);
      this.transport.activeTrack = track;
      if (this.dualTape.enabled) {
        this.dualTape.activeMachineId = this.machineForTrack(track).id;
      }
      this.transport.selectedTakeId = -1;
      this.selection = { mode: SelectionModes.NONE, takeId: -1, track: -1, startSample: 0, endSample: 0 };
      this.emit("transport_changed", {});
    }, { destructive: false });
  }

  seek(sample) {
    return this.transact("seek", () => {
      this.transport.playheadSample = this.clampToActiveLoop(Math.trunc(sample));
      this.emit("transport_changed", {});
      return this.transport.playheadSample;
    }, { destructive: false });
  }

  play() {
    return this.transact("play", () => {
      if (this.dualTape.enabled) {
        this.dualTape.machines.A.isPlaying = true;
        this.dualTape.machines.B.isPlaying = true;
        this.emit("dual_tape_changed", {});
        return true;
      }
      this.transport.isPlaying = true;
      this.emit("transport_changed", {});
      return true;
    }, { destructive: false });
  }

  stop() {
    return this.transact("stop", () => {
      if (this.dualTape.enabled) {
        const anyPlaying = this.dualTape.machines.A.isPlaying || this.dualTape.machines.B.isPlaying;
        if (anyPlaying) {
          this.dualTape.machines.A.isPlaying = false;
          this.dualTape.machines.B.isPlaying = false;
        } else {
          this.dualTape.machines.A.playheadSample = 0;
          this.dualTape.machines.B.playheadSample = 0;
        }
        this.emit("dual_tape_changed", {});
        return false;
      }
      if (this.transport.isPlaying) {
        this.transport.isPlaying = false;
      } else {
        if (this.loop.enabled && this.loop.endSample > this.loop.startSample) {
          this.transport.playheadSample = this.loop.startSample;
        } else {
          this.transport.playheadSample = 0;
        }
      }
      if (this.transport.physicsEnabled) {
        this.transport.targetSpeed = 0;
      }
      this.emit("transport_changed", {});
      return false;
    }, { destructive: false });
  }

  togglePlay() {
    return this.transport.isPlaying ? this.stop() : this.play();
  }

  armOn() {
    return this.transact("arm_on", () => {
      this.transport.isArmed = true;
      this.emit("transport_changed", {});
      return true;
    }, { destructive: false });
  }

  armOff() {
    return this.transact("arm_off", () => {
      this.transport.isArmed = false;
      this.emit("transport_changed", {});
      return false;
    }, { destructive: false });
  }

  jumpToStart() {
    return this.transact("jump_to_start", () => {
      this.transport.playheadSample = 0;
      this.emit("transport_changed", {});
      return this.transport.playheadSample;
    }, { destructive: false });
  }

  jumpToEnd() {
    return this.transact("jump_to_end", () => {
      this.transport.playheadSample = this.clampToTape(this.recordedEndSample());
      this.emit("transport_changed", {});
      return this.transport.playheadSample;
    }, { destructive: false });
  }

  takeBoundaries({ track = null } = {}) {
    const boundaries = new Set();
    for (const take of this.takes) {
      if (!take.active || take.tapeId !== this.transport.activeTapeId) continue;
      if (track != null && take.track !== track) continue;
      boundaries.add(take.startSample);
      boundaries.add(endOf(take));
    }
    return Array.from(boundaries).sort((a, b) => a - b);
  }

  jumpToNextTakeBoundary({ track = null } = {}) {
    return this.transact("jump_to_next_take_boundary", () => {
      if (track != null) this.assertTrack(track);
      const current = this.transport.playheadSample;
      const next = this.takeBoundaries({ track }).find((boundary) => boundary > current);
      if (next == null) return current;
      this.transport.playheadSample = this.clampToTape(next);
      this.emit("transport_changed", {});
      return this.transport.playheadSample;
    }, { destructive: false });
  }

  jumpToPreviousTakeBoundary({ track = null } = {}) {
    return this.transact("jump_to_previous_take_boundary", () => {
      if (track != null) this.assertTrack(track);
      const current = this.transport.playheadSample;
      const boundaries = this.takeBoundaries({ track }).filter((boundary) => boundary < current);
      const previous = boundaries.length ? boundaries[boundaries.length - 1] : null;
      if (previous == null) return current;
      this.transport.playheadSample = this.clampToTape(previous);
      this.emit("transport_changed", {});
      return this.transport.playheadSample;
    }, { destructive: false });
  }

  gridStepSamples(unit = null) {
    const tape = this.getTape(this.transport.activeTapeId);
    const grid = this.ensureTapeMetadata(tape).grid;
    const bpm = Number(grid.bpm || 120);
    const beatSamples = (this.sampleRate * 60) / bpm;
    const mode = unit || grid.grid || "beat";
    if (mode === "bar") return Math.round(beatSamples * Math.max(1, Math.trunc(grid.beatsPerBar || 4)));
    return Math.round(beatSamples);
  }

  gridDivisionStepSamples(denominator = 16) {
    const tape = this.getTape(this.transport.activeTapeId);
    const grid = this.ensureTapeMetadata(tape).grid;
    const bpm = Number(grid.bpm || 120);
    const beatUnit = Math.max(1, Math.trunc(grid.beatUnit || 4));
    const allowed = [1, 2, 4, 8, 16, 32, 64];
    const requested = Math.max(1, Math.trunc(denominator || 16));
    const snapped = allowed.reduce((best, value) => (Math.abs(value - requested) < Math.abs(best - requested) ? value : best), allowed[0]);
    const beatSamples = (this.sampleRate * 60) / bpm;
    const wholeNoteSamples = beatSamples * beatUnit;
    return Math.max(1, Math.round(wholeNoteSamples / snapped));
  }

  jumpByGrid(steps = 1, unit = null) {
    return this.transact("jump_by_grid", () => {
      const step = this.gridStepSamples(unit);
      return this.jumpByGridStepInternal(steps, step);
    }, { destructive: false });
  }

  jumpByGridDivision(steps = 1, denominator = 16) {
    return this.transact("jump_by_grid_division", () => {
      const step = this.gridDivisionStepSamples(denominator);
      return this.jumpByGridStepInternal(steps, step);
    }, { destructive: false });
  }

  jumpByGridStepInternal(steps, step) {
      const count = Math.trunc(steps);
      if (count === 0) return this.editPlayheadSample();
      const playhead = this.editPlayheadSample();
      const line = count > 0 ? Math.floor(playhead / step) : Math.ceil(playhead / step);
      return this.setEditPlayheadSample((line + count) * step);
  }

  scrubTo(sample, { lengthSamples = 1, track = this.transport.activeTrack } = {}) {
    return this.transact("scrub", () => {
      this.assertTrack(track);
      const from = this.transport.playheadSample;
      const to = this.clampToActiveLoop(Math.trunc(sample));
      const len = Math.max(1, Math.trunc(lengthSamples));
      const left = [];
      const right = [];
      for (let i = 0; i < len; i += 1) {
        const t = len === 1 ? 1 : i / (len - 1);
        const pos = from + (to - from) * t;
        const frame = this.readAt(track, pos);
        left.push(frame[0]);
        right.push(frame[1]);
      }
      this.transport.playheadSample = to;
      this.emit("transport_changed", {});
      this.emit("scrubbed", { fromSample: from, toSample: to, lengthSamples: len, track });
      return { fromSample: from, toSample: to, track, left, right };
    }, { destructive: false });
  }

  setLoop(startSample, endSample) {
    return this.transact("set_loop", () => {
      this.setLoopInternal(startSample, endSample);
    }, { destructive: false });
  }

  setLoopInternal(startSample, endSample) {
    const start = Math.trunc(startSample);
    const end = Math.trunc(endSample);
    if (start < 0 || end <= start || end > this.getTape(this.transport.activeTapeId).lengthSamples) {
      throw new EngineError(ErrorCodes.INVALID_LOOP_RANGE, "invalid loop range");
    }
    this.loop.startSample = start;
    this.loop.endSample = end;
    this.emit("loop_changed", {});
    this.syncActiveTapeMetadata();
  }

  loopOn() {
    return this.transact("loop_on", () => {
      if (this.loop.endSample <= this.loop.startSample) {
        throw new EngineError(ErrorCodes.INVALID_LOOP_RANGE, "invalid loop range");
      }
      this.loop.enabled = true;
      if (this.transport.playheadSample < this.loop.startSample) {
        this.transport.playheadSample = this.loop.startSample;
      } else if (this.transport.playheadSample > this.loop.endSample) {
        this.transport.playheadSample = this.loop.endSample;
      }
      this.emit("loop_changed", {});
      this.syncActiveTapeMetadata();
    }, { destructive: false });
  }

  loopOff() {
    return this.transact("loop_off", () => {
      this.loop.enabled = false;
      this.emit("loop_changed", {});
      this.syncActiveTapeMetadata();
    }, { destructive: false });
  }

  loopFromSelectedTake() {
    return this.transact("loop_from_selected_take", () => {
      const take = this.requireSelectedTake();
      this.setLoopInternal(take.startSample, endOf(take));
      return [this.loop.startSample, this.loop.endSample];
    }, { destructive: false });
  }

  selectRange(track, startSample, endSample) {
    return this.transact("select_range", () => {
      this.assertTrack(track);
      const start = Math.trunc(startSample);
      const end = Math.trunc(endSample);
      if (start < 0 || end <= start || end > this.getTape(this.transport.activeTapeId).lengthSamples) {
        throw new EngineError(ErrorCodes.INVALID_SELECTION, "invalid range selection");
      }
      this.transport.selectedTakeId = -1;
      this.selection = {
        mode: SelectionModes.RANGE,
        takeId: -1,
        track,
        startSample: start,
        endSample: end,
      };
      this.emit("selection_updated", { mode: SelectionModes.RANGE });
    }, { destructive: false });
  }

  selectMultiTrackRange(startSample, endSample) {
    return this.transact("select_multi_track_range", () => {
      const start = Math.trunc(startSample);
      const end = Math.trunc(endSample);
      if (start < 0 || end <= start || end > this.getTape(this.transport.activeTapeId).lengthSamples) {
        throw new EngineError(ErrorCodes.INVALID_SELECTION, "invalid multi-track range selection");
      }
      this.transport.selectedTakeId = -1;
      this.selection = {
        mode: SelectionModes.MULTI_TRACK_RANGE,
        takeId: -1,
        track: -1,
        startSample: start,
        endSample: end,
      };
      this.emit("selection_updated", { mode: SelectionModes.MULTI_TRACK_RANGE });
    }, { destructive: false });
  }

  wrapSample(sample) {
    return this.wrapLoopSample(this.loop, sample);
  }

  clampToActiveLoop(sample) {
    const p = this.clampToTape(Math.trunc(sample));
    if (!this.loop.enabled || this.loop.endSample <= this.loop.startSample) return p;
    if (p < this.loop.startSample) return this.loop.startSample;
    if (p > this.loop.endSample) return this.loop.endSample;
    return p;
  }

  wrapLoopSample(loopState, sample) {
    const p = Math.trunc(sample);
    if (!loopState.enabled) return this.clampToTape(p);
    const len = loopState.endSample - loopState.startSample;
    if (len <= 0) throw new EngineError(ErrorCodes.INVALID_LOOP_RANGE, "invalid loop range");
    let offset = (p - loopState.startSample) % len;
    if (offset < 0) offset += len;
    return loopState.startSample + offset;
  }

  advanceTransport(sampleCount = 1) {
    return this.transact("advance_transport", () => {
      const count = Math.max(0, Math.trunc(sampleCount));
      const baseSpeed = this.advanceTapePhysics(count);
      const phaseSpeed = this.dualTape.enabled ? 1 : this.livePhaseReadSpeedMultiplier("normal", this.transport.playheadSample);
      const speed = baseSpeed * phaseSpeed;
      const step = count * this.transport.direction * speed;
      const next = this.transport.playheadSample + step;
      if (this.loop.enabled) {
        this.transport.playheadSample = this.wrapSample(next);
      } else {
        const clamped = this.clampToTape(next);
        this.transport.playheadSample = clamped;
        const hitEnd = next >= this.getTape(this.transport.activeTapeId).lengthSamples - 1;
        const hitStart = next <= 0;
        if ((this.transport.direction >= 0 && hitEnd) || (this.transport.direction < 0 && hitStart)) {
          this.transport.isPlaying = false;
          this.emit("transport_stopped", { reason: this.transport.direction >= 0 ? "tape_end" : "tape_start" });
        }
      }
      this.emit("transport_changed", {});
      return this.transport.playheadSample;
    }, { destructive: false });
  }

  advanceTapePhysics(sampleCount) {
    if (!this.transport.physicsEnabled) return this.transport.speed;
    const target = Math.max(0, Number(this.transport.targetSpeed || 0));
    const actual = Math.max(0, Number(this.transport.actualSpeed || 0));
    const rate = target >= actual ? this.transport.accelerationPerSample : this.transport.decelerationPerSample;
    const maxDelta = rate * Math.max(0, sampleCount);
    const delta = Math.max(-maxDelta, Math.min(maxDelta, target - actual));
    const nextActual = actual + delta;
    const averageSpeed = (actual + nextActual) / 2;
    this.transport.actualSpeed = nextActual;
    this.transport.speed = this.transport.actualSpeed;
    if (!this.transport.isPlaying && this.transport.targetSpeed === 0 && this.transport.actualSpeed === 0) {
      this.emit("transport_stopped", { reason: "tape_decelerated" });
    }
    return averageSpeed;
  }

  selectTake(takeId) {
    return this.transact("select_take", () => {
      return this.selectTakeInternal(takeId);
    }, { destructive: false });
  }

  selectTakeInternal(takeId) {
    const take = this.getTake(takeId);
    this.transport.selectedTakeId = take.id;
    this.selection = {
      mode: SelectionModes.TAKE,
      takeId: take.id,
      track: take.track,
      startSample: take.startSample,
      endSample: endOf(take),
    };
    this.emit("selection_updated", { mode: SelectionModes.TAKE, takeId: take.id });
    return take.id;
  }

  selectTakeUnderPlayhead(track = this.transport.activeTrack) {
    return this.transact("select_take_under_playhead", () => {
      const take = this.findTakeAt(this.transport.activeTapeId, track, this.transport.playheadSample);
      if (!take) {
        this.transport.selectedTakeId = -1;
        this.selection = { mode: SelectionModes.NONE, takeId: -1, track: -1, startSample: 0, endSample: 0 };
        this.emit("selection_updated", { mode: SelectionModes.NONE });
        return -1;
      }
      return this.selectTakeInternal(take.id);
    }, { destructive: false });
  }

  splitAtPlayhead() {
    return this.transact("split", () => {
      const take = this.requireSelectedTake();
      const point = this.editPlayheadSample();
      if (point <= take.startSample || point >= endOf(take)) return [take.id];
      const leftLen = point - take.startSample;
      const rightLen = endOf(take) - point;
      take.active = false;
      const leftId = this.createTakeInternal({
        ...take,
        startSample: take.startSample,
        lengthSamples: leftLen,
        sourceStartSample: take.sourceStartSample,
        sourceLengthSamples: trimSourceLength(take, leftLen),
      });
      const leftSourceLength = sourceLengthOf(this.getTake(leftId));
      const rightId = this.createTakeInternal({
        ...take,
        startSample: point,
        lengthSamples: rightLen,
        sourceStartSample: take.sourceStartSample + leftSourceLength,
        sourceLengthSamples: sourceLengthOf(take) - leftSourceLength,
      });
      this.compactInactiveTakes();
      this.selectTakeInternal(leftId);
      this.emit("take_removed", { takeId: take.id });
      return [leftId, rightId];
    });
  }

  splitSelectionByGrid(unit = null) {
    return this.transact("split_selection_by_grid", () => {
      if (this.selection.mode !== SelectionModes.RANGE) {
        throw new EngineError(ErrorCodes.INVALID_SELECTION, "grid split needs a single-track range selection");
      }
      const step = this.gridStepSamples(unit);
      if (step <= 0) throw new EngineError(ErrorCodes.INVALID_COMMAND, "invalid grid step");
      const track = this.selection.track;
      const start = this.selection.startSample;
      const end = this.selection.endSample;
      const points = [];
      let point = Math.ceil((start + 1) / step) * step;
      while (point < end) {
        points.push(point);
        point += step;
      }
      const created = [];
      for (const splitPoint of points) {
        const take = this.findTakeAt(this.transport.activeTapeId, track, splitPoint);
        if (!take || splitPoint <= take.startSample || splitPoint >= endOf(take)) continue;
        take.active = false;
        const leftLen = splitPoint - take.startSample;
        const rightLen = endOf(take) - splitPoint;
        const leftId = this.createTakeInternal({
          ...take,
          startSample: take.startSample,
          lengthSamples: leftLen,
          sourceStartSample: take.sourceStartSample,
          sourceLengthSamples: trimSourceLength(take, leftLen),
        });
        const leftSourceLength = sourceLengthOf(this.getTake(leftId));
        const rightId = this.createTakeInternal({
          ...take,
          startSample: splitPoint,
          lengthSamples: rightLen,
          sourceStartSample: take.sourceStartSample + leftSourceLength,
          sourceLengthSamples: sourceLengthOf(take) - leftSourceLength,
        });
        created.push(leftId, rightId);
      }
      this.compactInactiveTakes();
      if (!created.length) {
        throw new EngineError(ErrorCodes.INVALID_SELECTION, "no take crosses grid points");
      }
      this.selectTakeInternal(created[0]);
      this.emit("selection_grid_split", { track, startSample: start, endSample: end, points });
      return created;
    });
  }

  liftSelection() {
    return this.transact("lift", () => {
      const selected = this.resolveSelectionToSegments();
      if (!selected.segments.length) {
        throw new EngineError(ErrorCodes.INVALID_SELECTION, "nothing selected");
      }
      const minStart = selected.startSample;
      const maxEnd = selected.endSample;
      this.clipboard = {
        valid: true,
        mode: selected.mode,
        lengthSamples: maxEnd - minStart,
        trackCount: new Set(selected.segments.map((segment) => segment.track)).size,
        entries: selected.segments.map((segment) => ({
          track: segment.track,
          relativeStartSample: segment.startSample - minStart,
          lengthSamples: segment.lengthSamples,
          sourceId: segment.sourceId,
          sourceStartSample: segment.sourceStartSample,
          sourceLengthSamples: segment.sourceLengthSamples,
          gain: segment.gain,
          pan: segment.pan,
          fadeInSamples: segment.fadeInSamples,
          fadeOutSamples: segment.fadeOutSamples,
        })),
        mixer: cloneJson(this.trackState),
      };
      for (const track of selected.tracksToRemove) {
        this.removeRangeOnTrack(this.transport.activeTapeId, track, minStart, maxEnd);
      }
      this.transport.selectedTakeId = -1;
      this.selection = { mode: SelectionModes.NONE, takeId: -1, track: -1, startSample: 0, endSample: 0 };
      this.emit("clipboard_updated", { mode: this.clipboard.mode, length: this.clipboard.lengthSamples });
      return cloneJson(this.clipboard);
    });
  }

  reverseSelection() {
    return this.transact("reverse_selection", () => {
      const selected = this.resolveSelectionToSegments();
      if (selected.mode === ClipboardModes.MULTI_TRACK_RANGE) {
        throw new EngineError(ErrorCodes.INVALID_SELECTION, "reverse selection is single-track only");
      }
      if (!selected.segments.length) {
        throw new EngineError(ErrorCodes.INVALID_SELECTION, "nothing selected");
      }
      const track = selected.tracksToRemove[0];
      const start = selected.startSample;
      const length = selected.endSample - selected.startSample;
      const rendered = this.renderTrack(track, start, length);
      const sourceId = this.createSourceInternal({
        left: rendered.left.slice().reverse(),
        right: rendered.right.slice().reverse(),
        type: "reverse_render",
      });
      this.removeRangeOnTrack(this.transport.activeTapeId, track, start, selected.endSample);
      const takeId = this.createTakeInternal({
        tapeId: this.transport.activeTapeId,
        track,
        startSample: start,
        lengthSamples: length,
        sourceId,
        sourceStartSample: 0,
        sourceLengthSamples: length,
        fadeInSamples: this.editFadeSamples,
        fadeOutSamples: this.editFadeSamples,
      });
      this.selectTakeInternal(takeId);
      this.emit("selection_reversed", { takeId, track, startSample: start, lengthSamples: length });
      return takeId;
    });
  }

  normalizeSelection({ targetPeak = 1 } = {}) {
    return this.transact("normalize_selection", () => {
      const selected = this.resolveSelectionToSegments();
      if (selected.mode === ClipboardModes.MULTI_TRACK_RANGE) {
        throw new EngineError(ErrorCodes.INVALID_SELECTION, "normalize selection is single-track only");
      }
      if (!selected.segments.length) {
        throw new EngineError(ErrorCodes.INVALID_SELECTION, "nothing selected");
      }
      const peakTarget = Number(targetPeak);
      if (!Number.isFinite(peakTarget) || peakTarget <= 0) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "target peak must be positive");
      }
      const track = selected.tracksToRemove[0];
      const start = selected.startSample;
      const length = selected.endSample - selected.startSample;
      const rendered = this.renderTrack(track, start, length);
      let peak = 0;
      for (let i = 0; i < length; i += 1) {
        peak = Math.max(peak, Math.abs(rendered.left[i]), Math.abs(rendered.right[i]));
      }
      if (peak <= 0) {
        throw new EngineError(ErrorCodes.INVALID_SELECTION, "cannot normalize silence");
      }
      const gain = peakTarget / peak;
      const sourceId = this.createSourceInternal({
        left: rendered.left.map((sample) => sample * gain),
        right: rendered.right.map((sample) => sample * gain),
        type: "normalize_render",
      });
      this.removeRangeOnTrack(this.transport.activeTapeId, track, start, selected.endSample);
      const takeId = this.createTakeInternal({
        tapeId: this.transport.activeTapeId,
        track,
        startSample: start,
        lengthSamples: length,
        sourceId,
        sourceStartSample: 0,
        sourceLengthSamples: length,
        fadeInSamples: this.editFadeSamples,
        fadeOutSamples: this.editFadeSamples,
      });
      this.selectTakeInternal(takeId);
      this.emit("selection_normalized", { takeId, track, startSample: start, lengthSamples: length, gain, peak, targetPeak: peakTarget });
      return { takeId, gain, peak, targetPeak: peakTarget };
    });
  }

  dropAtPlayhead({ targetTrack = this.transport.activeTrack, replaceOverlap = true } = {}) {
    return this.transact("drop", () => {
      if (!this.clipboard.valid || !this.clipboard.entries.length) {
        throw new EngineError(ErrorCodes.CLIPBOARD_EMPTY, "clipboard is empty");
      }
      const base = this.editPlayheadSample();
      const created = [];
      const trackOffset = targetTrack - this.clipboard.entries[0].track;
      for (const entry of this.clipboard.entries) {
        const track = this.clipboard.mode === ClipboardModes.SINGLE_TAKE ? targetTrack : entry.track + trackOffset;
        this.assertTrack(track);
        const start = base + entry.relativeStartSample;
        const end = start + entry.lengthSamples;
        if (start < 0 || end > this.getTape(this.transport.activeTapeId).lengthSamples) {
          throw new EngineError(ErrorCodes.INVALID_COMMAND, "drop would exceed tape length");
        }
        if (replaceOverlap) {
          this.removeRangeOnTrack(this.transport.activeTapeId, track, start, end);
        } else if (this.hasOverlap(this.transport.activeTapeId, track, start, end)) {
          throw new EngineError(ErrorCodes.COLLISION_BLOCKED, "drop would overlap existing take");
        }
        created.push(this.createTakeInternal({
          tapeId: this.transport.activeTapeId,
          track,
          startSample: start,
          lengthSamples: entry.lengthSamples,
          sourceId: entry.sourceId,
          sourceStartSample: entry.sourceStartSample,
          sourceLengthSamples: entry.sourceLengthSamples,
          gain: entry.gain,
          pan: entry.pan,
          fadeInSamples: entry.fadeInSamples,
          fadeOutSamples: entry.fadeOutSamples,
        }));
      }
      this.setEditPlayheadSample(base + this.clipboard.lengthSamples);
      this.selectTakeInternal(created[0]);
      return created;
    });
  }

  mergeDropAtPlayhead({ targetTrack = this.transport.activeTrack, replaceOverlap = true } = {}) {
    return this.transact("merge_drop", () => {
      if (!this.clipboard.valid || !this.clipboard.entries.length) {
        throw new EngineError(ErrorCodes.CLIPBOARD_EMPTY, "clipboard is empty");
      }
      this.assertTrack(targetTrack);
      const left = new Array(this.clipboard.lengthSamples).fill(0);
      const right = new Array(this.clipboard.lengthSamples).fill(0);
      const anySolo = this.clipboard.mixer.some((track) => track.solo);
      for (const entry of this.clipboard.entries) {
        const mixer = this.clipboard.mixer[entry.track] || { level: 1, pan: 0, mute: false, solo: false };
        if (mixer.mute || (anySolo && !mixer.solo)) continue;
        const source = this.getSourceAudio(entry.sourceId);
        const pan = panGainsLinear(mixer.level, mixer.pan);
        for (let i = 0; i < entry.lengthSamples; i += 1) {
          const idx = entry.sourceStartSample + sourceOffsetForTapeOffset(entry, i);
          const out = entry.relativeStartSample + i;
          left[out] += sampleArrayAt(source.left, idx) * entry.gain * pan.left;
          right[out] += sampleArrayAt(source.right, idx) * entry.gain * pan.right;
        }
      }
      const base = this.editPlayheadSample();
      if (replaceOverlap) {
        this.removeRangeOnTrack(this.transport.activeTapeId, targetTrack, base, base + this.clipboard.lengthSamples);
      } else if (this.hasOverlap(this.transport.activeTapeId, targetTrack, base, base + this.clipboard.lengthSamples)) {
        throw new EngineError(ErrorCodes.COLLISION_BLOCKED, "merge drop would overlap existing take");
      }
      const sourceId = this.createSourceInternal({ left, right, type: "merge_drop" });
      const takeId = this.createTakeInternal({
        tapeId: this.transport.activeTapeId,
        track: targetTrack,
        startSample: base,
        lengthSamples: this.clipboard.lengthSamples,
        sourceId,
        sourceStartSample: 0,
        sourceLengthSamples: this.clipboard.lengthSamples,
      });
      this.setEditPlayheadSample(base + this.clipboard.lengthSamples);
      this.selectTakeInternal(takeId);
      return takeId;
    });
  }

  bounceToTrack({ targetTrack = this.transport.activeTrack, startSample, lengthSamples, replaceOverlap = true, speedAutomation = null } = {}) {
    return this.transact("bounce", () => {
      this.assertTrack(targetTrack);
      const start = Math.trunc(startSample);
      const len = Math.trunc(lengthSamples);
      if (start < 0 || len <= 0 || start + len > this.getTape(this.transport.activeTapeId).lengthSamples) {
        throw new EngineError(ErrorCodes.INVALID_SELECTION, "invalid bounce range");
      }
      const rendered = speedAutomation
        ? this.renderMixWithSpeedAutomation(start, len, { excludeTracks: [targetTrack], speedAutomation })
        : this.renderMix(start, len, { excludeTracks: [targetTrack] });
      if (replaceOverlap) {
        this.removeRangeOnTrack(this.transport.activeTapeId, targetTrack, start, start + len);
      } else if (this.hasOverlap(this.transport.activeTapeId, targetTrack, start, start + len)) {
        throw new EngineError(ErrorCodes.COLLISION_BLOCKED, "bounce would overlap existing take");
      }
      const sourceId = this.createSourceInternal({ left: rendered.left, right: rendered.right, type: "bounce" });
      const takeId = this.createTakeInternal({
        tapeId: this.transport.activeTapeId,
        track: targetTrack,
        startSample: start,
        lengthSamples: len,
        sourceId,
        sourceStartSample: 0,
        sourceLengthSamples: len,
      });
      this.selectTakeInternal(takeId);
      return takeId;
    });
  }

  beginResample(targetTrack = this.transport.activeTrack, { replaceOverlap = true, readSample = null } = {}) {
    return this.transact("begin_resample", () => {
      this.assertTrack(targetTrack);
      if (this.resample && this.resample.active) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "resample is already active");
      }
      const targetMachine = this.dualTape.enabled ? this.machineForTrack(targetTrack) : null;
      const start = targetMachine ? targetMachine.playheadSample : this.transport.playheadSample;
      const read = readSample == null ? start : Number(readSample);
      if (!Number.isFinite(read)) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "resample read head must be finite");
      }
      this.resample = {
        ...defaultResampleState(),
        active: true,
        targetTrack: Math.trunc(targetTrack),
        targetMachineId: targetMachine ? targetMachine.id : null,
        writeSample: start,
        readSample: read,
        replaceOverlap: Boolean(replaceOverlap),
        startedAtSample: start,
        preCommitCheckpoint: this.captureCheckpoint("resample"),
      };
      this.emit("resample_changed", {});
      return cloneJson(this.resample);
    }, { destructive: false });
  }

  toggleResampleSourceTrack(track) {
    return this.transact("toggle_resample_source", () => {
      this.ensureActiveResample();
      this.assertTrack(track);
      const bit = 1 << track;
      if (track === this.resample.targetTrack) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "resample source cannot be the target track");
      }
      const isEnabled = (this.resample.sourceTrackMask & bit) !== 0;
      if (isEnabled) {
        this.resample.sourceTrackMask &= ~bit;
        if (this.resample.sourceTrackMask === 0) this.resample.sourceMachineId = null;
      } else {
        const sourceMachine = this.dualTape.enabled ? this.machineForTrack(track).id : null;
        if (this.dualTape.enabled && this.resample.sourceMachineId && this.resample.sourceMachineId !== sourceMachine) {
          throw new EngineError(ErrorCodes.INVALID_COMMAND, "resample sources cannot span machines");
        }
        const wasEmpty = this.resample.sourceTrackMask === 0;
        this.resample.sourceTrackMask |= bit;
        if (sourceMachine) {
          this.resample.sourceMachineId = sourceMachine;
          if (wasEmpty) {
            const machine = this.machine(sourceMachine);
            this.resample.readSample = machine.playheadSample;
            this.resample.readSpeed = machine.speed;
            this.resample.readDirection = machine.direction;
          }
        }
      }
      this.emit("resample_changed", {});
      return cloneJson(this.resample);
    }, { destructive: false });
  }

  setResampleReadHead(sample) {
    return this.transact("set_resample_read_head", () => {
      this.ensureActiveResample();
      const value = Number(sample);
      if (!Number.isFinite(value)) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "resample read head must be finite");
      }
      this.resample.readSample = this.clampToTape(value);
      this.emit("resample_changed", {});
      return this.resample.readSample;
    }, { destructive: false });
  }

  setResampleReadSpeed(speed) {
    return this.transact("set_resample_read_speed", () => {
      this.ensureActiveResample();
      const value = Number(speed);
      if (!Number.isFinite(value) || value < 0) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "resample read speed must be non-negative");
      }
      this.resample.readSpeed = value;
      this.emit("resample_changed", {});
      return this.resample.readSpeed;
    }, { destructive: false });
  }

  setResampleReadDirection(direction) {
    return this.transact("set_resample_read_direction", () => {
      this.ensureActiveResample();
      const value = Number(direction);
      if (value !== 1 && value !== -1) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "resample read direction must be 1 or -1");
      }
      this.resample.readDirection = value;
      this.emit("resample_changed", {});
      return this.resample.readDirection;
    }, { destructive: false });
  }

  advanceResample(frames) {
    return this.transact("advance_resample", () => {
      this.ensureActiveResample();
      const len = Math.trunc(frames);
      if (len < 0) throw new EngineError(ErrorCodes.INVALID_COMMAND, "resample frames must be non-negative");
      if (this.resample.sourceTrackMask === 0 && len > 0) {
        throw new EngineError(ErrorCodes.INVALID_SELECTION, "resample needs at least one source track");
      }
      const tape = this.getTape(this.transport.activeTapeId);
      if (this.resample.writeSample + len > tape.lengthSamples) {
        throw new EngineError(ErrorCodes.INVALID_SELECTION, "resample write range exceeds tape");
      }
      for (let i = 0; i < len; i += 1) {
        const frame = this.readResampleSourceAt(this.resample.readSample);
        this.resample.left.push(frame[0]);
        this.resample.right.push(frame[1]);
        const phaseSpeed = this.livePhaseReadSpeedMultiplier("normal", this.resample.readSample);
        this.resample.phaseAssigned = this.phase.enabled && this.phase.assignment === "normal";
        this.resample.readSample = this.advanceResampleReadSample(
          this.resample.readSample + this.resample.readSpeed * phaseSpeed * this.resample.readDirection
        );
        this.resample.writeSample += 1;
        this.resample.elapsedSamples += 1;
      }
      this.emit("resample_changed", {});
      return cloneJson(this.resample);
    }, { destructive: false });
  }

  commitResample() {
    const rollback = this.captureFullState();
    try {
      this.ensureActiveResample();
      const rec = this.resample;
      const len = rec.elapsedSamples;
      if (rec.sourceTrackMask === 0) {
        throw new EngineError(ErrorCodes.INVALID_SELECTION, "resample needs at least one source track");
      }
      if (len <= 0) {
        throw new EngineError(ErrorCodes.INVALID_SELECTION, "resample length is zero");
      }
      const start = Math.trunc(rec.startedAtSample);
      const end = start + len;
      if (rec.replaceOverlap) {
        this.removeRangeOnTrack(this.transport.activeTapeId, rec.targetTrack, start, end);
      } else if (this.hasOverlap(this.transport.activeTapeId, rec.targetTrack, start, end)) {
        throw new EngineError(ErrorCodes.COLLISION_BLOCKED, "resample would overlap existing take");
      }
      const sourceId = this.createSourceInternal({ left: rec.left, right: rec.right, type: "resample" });
      const takeId = this.createTakeInternal({
        tapeId: this.transport.activeTapeId,
        track: rec.targetTrack,
        startSample: start,
        lengthSamples: len,
        sourceId,
        sourceStartSample: 0,
        sourceLengthSamples: len,
      });
      if (rec.targetMachineId) {
        const machine = this.machine(rec.targetMachineId);
        machine.playheadSample = machine.loop.enabled ? this.wrapMachineSample(machine, end) : this.clampToTape(end);
        this.dualTape.activeMachineId = machine.id;
      } else {
        this.transport.playheadSample = this.clampToTape(end);
      }
      const undoCheckpoint = rec.preCommitCheckpoint || this.captureCheckpoint("resample");
      this.resample = defaultResampleState();
      this.selectTakeInternal(takeId);
      this.pushUndo(undoCheckpoint);
      this.redoStack = [];
      this.emit("resample_committed", { takeId });
      this.emit("undo_changed", {});
      this.validateState();
      return takeId;
    } catch (error) {
      this.restoreFullState(rollback);
      if (error instanceof EngineError) {
        this.emitError(error.code, error.message, error.details);
        throw error;
      }
      const wrapped = new EngineError(ErrorCodes.INVALID_COMMAND, error.message);
      this.emitError(wrapped.code, wrapped.message, wrapped.details);
      throw wrapped;
    }
  }

  cancelResample() {
    return this.transact("cancel_resample", () => {
      this.ensureActiveResample();
      this.resample = defaultResampleState();
      this.emit("resample_changed", {});
    }, { destructive: false });
  }

  phasePrint({
    sourceMachineId = "A",
    destinationMachineId = "B",
    destinationTrack = null,
    startSample = null,
    sourceStartSample = null,
    lengthSamples,
    replaceOverlap = true,
    target = "read_offset_ms",
    waveform = "triangle",
    valueA = 0,
    valueB = 0,
    cycleSamples = null,
    cycleMs = null,
    depth = 1,
  } = {}) {
    return this.transact("phase_print", () => {
      if (!this.dualTape.enabled) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "phase print requires Dual Tape Mode");
      }
      const sourceMachine = this.machine(sourceMachineId);
      const destinationMachine = this.machine(destinationMachineId);
      if (sourceMachine.id === destinationMachine.id) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "phase print source and destination must differ");
      }
      if (target !== "read_offset_ms" && target !== "read_speed") {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "unsupported phase print target");
      }
      const allowedWaveforms = ["sine", "triangle", "ramp_up", "ramp_down", "square"];
      if (!allowedWaveforms.includes(waveform)) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "unsupported phase waveform");
      }
      const track = destinationTrack == null ? destinationMachine.tracks[0] : Math.trunc(destinationTrack);
      this.assertTrack(track);
      if (!destinationMachine.tracks.includes(track)) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "phase print destination track must belong to destination machine");
      }
      const start = Math.trunc(startSample == null ? destinationMachine.playheadSample : startSample);
      const sourceStart = Number(sourceStartSample == null ? sourceMachine.playheadSample : sourceStartSample);
      const len = Math.trunc(lengthSamples);
      const tape = this.getTape(this.transport.activeTapeId);
      if (start < 0 || len <= 0 || start + len > tape.lengthSamples) {
        throw new EngineError(ErrorCodes.INVALID_SELECTION, "invalid phase print range");
      }
      const a = Number(valueA);
      const b = Number(valueB);
      const d = Math.max(0, Math.min(1, Number(depth)));
      if (!Number.isFinite(sourceStart) || !Number.isFinite(a) || !Number.isFinite(b) || !Number.isFinite(d)) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "phase print values must be finite");
      }
      const cycle = cycleSamples == null
        ? cycleMs == null
          ? len
          : Math.max(1, Math.round((Number(cycleMs) * this.sampleRate) / 1000))
        : Math.trunc(cycleSamples);
      if (!Number.isFinite(cycle) || cycle <= 0) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "phase print cycle must be positive");
      }
      const valueASamples = Math.round((a * this.sampleRate) / 1000);
      const valueBSamples = Math.round((b * this.sampleRate) / 1000);
      const left = new Array(len).fill(0);
      const right = new Array(len).fill(0);
      let speedReadSample = sourceStart;
      for (let i = 0; i < len; i += 1) {
        let readSample = speedReadSample;
        if (target === "read_offset_ms") {
          const offset = phaseModValue({
            waveform,
            valueA: valueASamples,
            valueB: valueBSamples,
            depth: d,
          }, i, cycle);
          readSample = sourceStart + i * sourceMachine.speed * sourceMachine.direction + offset;
        }
        const frame = this.readMachineAt(sourceMachine.id, readSample);
        left[i] = frame[0];
        right[i] = frame[1];
        if (target === "read_speed") {
          const speedMod = Math.max(0.01, Math.min(8, phaseModValue({
            waveform,
            valueA: a,
            valueB: b,
            depth: d,
          }, i, cycle)));
          speedReadSample += sourceMachine.speed * sourceMachine.direction * speedMod;
        }
      }
      if (replaceOverlap) {
        this.removeRangeOnTrack(this.transport.activeTapeId, track, start, start + len);
      } else if (this.hasOverlap(this.transport.activeTapeId, track, start, start + len)) {
        throw new EngineError(ErrorCodes.COLLISION_BLOCKED, "phase print would overlap existing take");
      }
      const sourceId = this.createSourceInternal({ left, right, type: "phase_print" });
      const takeId = this.createTakeInternal({
        tapeId: this.transport.activeTapeId,
        track,
        startSample: start,
        lengthSamples: len,
        sourceId,
        sourceStartSample: 0,
        sourceLengthSamples: len,
      });
      destinationMachine.playheadSample = destinationMachine.loop.enabled
        ? this.wrapMachineSample(destinationMachine, start + len)
        : this.clampToTape(start + len);
      this.dualTape.activeMachineId = destinationMachine.id;
      this.selectTakeInternal(takeId);
      this.emit("dual_tape_changed", { machine: destinationMachine.id });
      return takeId;
    });
  }

  renderMixWithSpeedAutomation(startSample, lengthSamples, { excludeTracks = [], speedAutomation = [] } = {}) {
    const events = speedAutomation
      .map((event) => ({ atSample: Math.max(0, Math.trunc(event.atSample ?? event.at ?? 0)), speed: Number(event.speed) }))
      .filter((event) => Number.isFinite(event.speed) && event.speed > 0)
      .sort((a, b) => a.atSample - b.atSample);
    if (!events.length || events[0].atSample !== 0) {
      events.unshift({ atSample: 0, speed: this.transport.speed });
    }
    const left = new Array(lengthSamples).fill(0);
    const right = new Array(lengthSamples).fill(0);
    const excluded = new Set(excludeTracks);
    const anySolo = this.trackState.some((track) => track.solo);
    let eventIndex = 0;
    let speed = events[0].speed;
    let tapePosition = startSample;
    for (let i = 0; i < lengthSamples; i += 1) {
      while (eventIndex + 1 < events.length && i >= events[eventIndex + 1].atSample) {
        eventIndex += 1;
        speed = events[eventIndex].speed;
      }
      for (let track = 0; track < TRACKS; track += 1) {
        if (excluded.has(track)) continue;
        const state = this.trackState[track];
        if (state.mute || (anySolo && !state.solo)) continue;
        const frame = this.readAt(track, tapePosition);
        const pan = panGainsLinear(state.level, state.pan);
        left[i] += frame[0] * pan.left;
        right[i] += frame[1] * pan.right;
      }
      tapePosition += speed * this.transport.direction;
    }
    return { left, right };
  }

  slideSelectedTake(deltaSamples) {
    return this.transact("slide", () => {
      const take = this.requireSelectedTake();
      const delta = Math.trunc(deltaSamples);
      const neighbors = this.takes.filter((candidate) =>
        candidate.active &&
        candidate.id !== take.id &&
        candidate.tapeId === take.tapeId &&
        candidate.track === take.track
      );
      let minDelta = -take.startSample;
      let maxDelta = this.getTape(take.tapeId).lengthSamples - endOf(take);
      for (const other of neighbors) {
        if (endOf(other) <= take.startSample) {
          minDelta = Math.max(minDelta, endOf(other) - take.startSample);
        } else if (other.startSample >= endOf(take)) {
          maxDelta = Math.min(maxDelta, other.startSample - endOf(take));
        }
      }
      const applied = Math.max(minDelta, Math.min(maxDelta, delta));
      take.startSample += applied;
      this.selectTakeInternal(take.id);
      this.emit("take_updated", { takeId: take.id });
      return applied;
    });
  }

  joinSelectedTake() {
    return this.transact("join", () => {
      if (this.selection.mode === SelectionModes.RANGE) {
        const selected = this.resolveSelectionToSegments();
        if (!selected.segments.length) {
          throw new EngineError(ErrorCodes.INVALID_SELECTION, "nothing selected to join");
        }
        return this.renderJoinedRange(selected.tracksToRemove[0], selected.startSample, selected.endSample);
      }
      const take = this.requireSelectedTake();
      const candidates = this.takes.filter((candidate) =>
        candidate.active &&
        candidate.id !== take.id &&
        candidate.tapeId === take.tapeId &&
        candidate.track === take.track
      );
      const touching = candidates
        .filter((candidate) => endOf(candidate) === take.startSample || endOf(take) === candidate.startSample)
        .sort((a, b) => Math.abs(a.startSample - take.startSample) - Math.abs(b.startSample - take.startSample));
      if (!touching.length) {
        throw new EngineError(ErrorCodes.INVALID_SELECTION, "no adjacent take to join");
      }
      const other = touching[0];
      const left = other.startSample < take.startSample ? other : take;
      const right = left.id === take.id ? other : take;
      const contiguousSource = left.sourceId === right.sourceId && left.sourceStartSample + sourceLengthOf(left) === right.sourceStartSample;
      if (!contiguousSource) {
        return this.renderJoinedRange(left.track, left.startSample, endOf(right));
      }
      left.lengthSamples += right.lengthSamples;
      left.sourceLengthSamples = sourceLengthOf(left) + sourceLengthOf(right);
      left.fadeOutSamples = right.fadeOutSamples;
      right.active = false;
      this.compactInactiveTakes();
      this.selectTakeInternal(left.id);
      this.emit("take_updated", { takeId: left.id });
      this.emit("take_removed", { takeId: right.id });
      return left.id;
    });
  }

  renderJoinedRange(track, startSample, endSample) {
    this.assertTrack(track);
    const start = Math.trunc(startSample);
    const end = Math.trunc(endSample);
    if (start < 0 || end <= start || end > this.getTape(this.transport.activeTapeId).lengthSamples) {
      throw new EngineError(ErrorCodes.INVALID_SELECTION, "invalid join range");
    }
    const rendered = this.renderTrack(track, start, end - start);
    this.removeRangeOnTrack(this.transport.activeTapeId, track, start, end);
    const sourceId = this.createSourceInternal({ left: rendered.left, right: rendered.right, type: "join_render" });
    const takeId = this.createTakeInternal({
      tapeId: this.transport.activeTapeId,
      track,
      startSample: start,
      lengthSamples: end - start,
      sourceId,
      sourceStartSample: 0,
      sourceLengthSamples: end - start,
      fadeInSamples: this.editFadeSamples,
      fadeOutSamples: this.editFadeSamples,
    });
    this.selectTakeInternal(takeId);
    this.emit("region_joined", { takeId, track, startSample: start, endSample: end });
    return takeId;
  }

  insertBlank({ startSample = this.transport.playheadSample, lengthSamples, updateLoop = true } = {}) {
    return this.transact("insert_blank", () => {
      const start = Math.trunc(startSample);
      const len = Math.trunc(lengthSamples);
      const tape = this.getTape(this.transport.activeTapeId);
      if (start < 0 || start > tape.lengthSamples || len <= 0) {
        throw new EngineError(ErrorCodes.INVALID_SELECTION, "invalid blank insert range");
      }
      const recordedEnd = this.recordedEndSample();
      if (recordedEnd + len > tape.lengthSamples) {
        throw new EngineError(ErrorCodes.COLLISION_BLOCKED, "blank insert would exceed tape length");
      }
      for (let track = 0; track < TRACKS; track += 1) {
        const crossing = this.findTakeAt(this.transport.activeTapeId, track, start);
        if (crossing && start > crossing.startSample && start < endOf(crossing)) {
          crossing.active = false;
          const leftLen = start - crossing.startSample;
          const rightLen = endOf(crossing) - start;
          const leftId = this.createTakeInternal({
            ...crossing,
            startSample: crossing.startSample,
            lengthSamples: leftLen,
            sourceStartSample: crossing.sourceStartSample,
            sourceLengthSamples: trimSourceLength(crossing, leftLen),
          });
          const leftSourceLength = sourceLengthOf(this.getTake(leftId));
          this.createTakeInternal({
            ...crossing,
            startSample: start,
            lengthSamples: rightLen,
            sourceStartSample: crossing.sourceStartSample + leftSourceLength,
            sourceLengthSamples: sourceLengthOf(crossing) - leftSourceLength,
          });
        }
      }
      this.compactInactiveTakes();
      for (const take of this.takes) {
        if (take.active && take.tapeId === this.transport.activeTapeId && take.startSample >= start) {
          take.startSample += len;
        }
      }
      if (updateLoop) {
        if (this.loop.startSample >= start) this.loop.startSample += len;
        if (this.loop.endSample >= start) this.loop.endSample += len;
        this.syncActiveTapeMetadata();
      }
      if (this.transport.playheadSample >= start) {
        this.transport.playheadSample = this.clampToTape(this.transport.playheadSample + len);
      }
      if (this.selection.mode !== SelectionModes.NONE) {
        if (this.selection.startSample >= start) this.selection.startSample += len;
        if (this.selection.endSample >= start) this.selection.endSample += len;
      }
      this.sortTakes();
      this.emit("blank_inserted", { startSample: start, lengthSamples: len });
      return { startSample: start, lengthSamples: len };
    });
  }

  undo() {
    if (!this.undoStack.length) {
      throw new EngineError(ErrorCodes.UNDO_EMPTY, "undo stack is empty");
    }
    const current = this.captureCheckpoint("redo");
    const checkpoint = this.undoStack.pop();
    this.redoStack.push(current);
    this.restoreCheckpoint(checkpoint);
    this.emit("undo_changed", {});
  }

  redo() {
    if (!this.redoStack.length) {
      throw new EngineError(ErrorCodes.REDO_EMPTY, "redo stack is empty");
    }
    const current = this.captureCheckpoint("undo");
    const checkpoint = this.redoStack.pop();
    this.undoStack.push(current);
    this.restoreCheckpoint(checkpoint);
    this.emit("undo_changed", {});
  }

  startRecord({ track = this.transport.activeTrack, startSample = null, muteRecord = false } = {}) {
    return this.transact("start_record", () => {
      this.assertTrack(track);
      if (this.recording) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "recording is already active");
      }
      const dualMachine = this.dualTape.enabled ? this.machineForTrack(track) : null;
      const initialStart = startSample === null || startSample === undefined
        ? dualMachine ? dualMachine.playheadSample : this.transport.playheadSample
        : startSample;
      const start = Math.trunc(initialStart);
      const tape = this.getTape(this.transport.activeTapeId);
      if (start < 0 || start >= tape.lengthSamples) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "record start is outside tape");
      }
      this.recording = {
        tapeId: this.transport.activeTapeId,
        track,
        startSample: start,
        direction: dualMachine ? dualMachine.direction : this.transport.direction,
        speed: dualMachine ? dualMachine.speed : this.transport.speed,
        machineId: dualMachine ? dualMachine.id : null,
        loop: cloneJson(dualMachine ? dualMachine.loop : this.loop),
        muteRecord: Boolean(muteRecord),
        muteRecordRestore: this.trackState.map((trackState) => Boolean(trackState.mute)),
        left: [],
        right: [],
      };
      this.transport.isRecording = true;
      this.transport.recordMode = muteRecord ? "mute" : "normal";
      if (muteRecord) {
        for (let i = 0; i < TRACKS; i += 1) {
          this.trackState[i].mute = i !== track;
          this.emit("track_updated", { track: i });
        }
        this.syncActiveTapeMetadata();
      }
      if (dualMachine) {
        dualMachine.playheadSample = this.recording.startSample;
        this.emit("dual_tape_changed", { machine: dualMachine.id });
      } else {
        this.transport.playheadSample = this.recording.startSample;
      }
      this.emit("transport_changed", {});
    }, { destructive: false });
  }

  recordOn(options = {}) {
    this.startRecord(options);
    this.play();
    return true;
  }

  startMuteRecord(options = {}) {
    return this.startRecord({ ...options, muteRecord: true });
  }

  recordSamples(left, right = left) {
    // Model/test implementation only: the realtime audio path must not use transact/JSON cloning per audio block.
    return this.transact("record_samples", () => {
      if (!this.recording) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "recording is not active");
      }
      const l = Array.from(left || []);
      const r = Array.from(right || left || []);
      if (l.length !== r.length) {
        throw new EngineError(ErrorCodes.UNSUPPORTED_AUDIO_FORMAT, "record input lengths differ");
      }
      const recordGain = panGainsLinear(this.recordControls.level, this.recordControls.pan);
      this.recording.left.push(...l.map((sample) => sample * recordGain.left));
      this.recording.right.push(...r.map((sample) => sample * recordGain.right));
      const tapeAdvance = Math.round(this.recording.left.length * this.recording.speed) * this.recording.direction;
      const next = this.recording.startSample + tapeAdvance;
      if (this.recording.machineId) {
        const machine = this.machine(this.recording.machineId);
        machine.playheadSample = this.recording.loop.enabled ? this.wrapMachineSample({ ...machine, loop: this.recording.loop }, next) : this.clampToTape(next);
        this.emit("dual_tape_changed", { machine: machine.id });
      } else {
        this.transport.playheadSample = this.loop.enabled ? this.wrapSample(next) : this.clampToTape(next);
      }
    }, { destructive: false });
  }

  stopRecord() {
    return this.transact("record", () => {
      if (!this.recording) {
        throw new EngineError(ErrorCodes.INVALID_COMMAND, "recording is not active");
      }
      const rec = this.recording;
      this.recording = null;
      this.transport.isRecording = false;
      this.transport.recordMode = "off";
      if (rec.muteRecord && Array.isArray(rec.muteRecordRestore)) {
        for (let i = 0; i < TRACKS; i += 1) {
          this.trackState[i].mute = Boolean(rec.muteRecordRestore[i]);
          this.emit("track_updated", { track: i });
        }
        this.syncActiveTapeMetadata();
      }
      if (rec.left.length <= 0) {
        throw new EngineError(ErrorCodes.ZERO_LENGTH_TAKE, "recording has no samples");
      }
      const timelineRec = this.recordingToTimeline(rec);
      const created = this.commitRecordedSegments(timelineRec);
      if (!created.length) {
        throw new EngineError(ErrorCodes.ZERO_LENGTH_TAKE, "recording does not cover tape");
      }
      const takeId = created.find((id) => this.takes.some((take) => take.active && take.id === id)) || this.takes[this.takes.length - 1].id;
      const endPlayhead = timelineRec.startSample + timelineRec.lengthSamples * timelineRec.direction;
      if (rec.machineId) {
        const machine = this.machine(rec.machineId);
        machine.playheadSample = rec.loop.enabled ? this.wrapMachineSample({ ...machine, loop: rec.loop }, endPlayhead) : this.clampToTape(endPlayhead);
        this.emit("dual_tape_changed", { machine: machine.id });
      } else {
        this.transport.playheadSample = this.loop.enabled
          ? this.wrapSample(endPlayhead)
          : this.clampToTape(endPlayhead);
      }
      this.selectTakeInternal(takeId);
      return takeId;
    });
  }

  recordOff() {
    const takeId = this.stopRecord();
    this.stop();
    return takeId;
  }

  removeRangeOnTrack(tapeId, track, start, end) {
    const replacement = [];
    const removed = [];
    for (const take of this.takes) {
      if (!take.active || take.tapeId !== tapeId || take.track !== track || !rangesOverlap(start, end, take.startSample, endOf(take))) {
        replacement.push(take);
        continue;
      }
      removed.push(take.id);
      if (take.startSample < start) {
        const leftLen = start - take.startSample;
        const leftSourceLen = trimSourceLength(take, leftLen);
        const leftTake = {
          ...take,
          id: this.nextTakeId++,
          lengthSamples: leftLen,
          sourceLengthSamples: leftSourceLen,
        };
        this.clampTakeFades(leftTake);
        replacement.push(leftTake);
      }
      if (endOf(take) > end) {
        const trim = end - take.startSample;
        const removedSourceLen = trimSourceLength(take, trim);
        const rightLen = endOf(take) - end;
        const rightTake = {
          ...take,
          id: this.nextTakeId++,
          startSample: end,
          lengthSamples: rightLen,
          sourceStartSample: take.sourceStartSample + removedSourceLen,
          sourceLengthSamples: sourceLengthOf(take) - removedSourceLen,
        };
        this.clampTakeFades(rightTake);
        replacement.push(rightTake);
      }
    }
    this.takes = this.sortTakeArray(replacement);
    removed.forEach((takeId) => this.emit("take_removed", { takeId }));
  }

  commitRecordedSegments(rec) {
    const segments = this.splitRecordingIntoTimelineSegments(rec);
    const created = [];
    for (const segment of segments) {
      const existing = this.renderTrack(rec.track, segment.startSample, segment.lengthSamples);
      const hasExisting = existing.left.some((value) => value !== 0) || existing.right.some((value) => value !== 0);
      const renderedLeft = [];
      const renderedRight = [];
      if (hasExisting) {
        const sourceLength = Math.max(1, segment.sourceLengthSamples);
        const sourceToTimeline = segment.lengthSamples / sourceLength;
        for (let i = 0; i < sourceLength; i += 1) {
          const timeline = segment.startSample + i * sourceToTimeline;
          const existingFrame = this.readAtInterpolated(rec.track, timeline);
          renderedLeft.push(existingFrame[0] + sampleArrayAtCubic(segment.left, i));
          renderedRight.push(existingFrame[1] + sampleArrayAtCubic(segment.right, i));
        }
      } else {
        const inputLeft = resampleArray(segment.left, segment.lengthSamples);
        const inputRight = resampleArray(segment.right, segment.lengthSamples);
        for (let i = 0; i < segment.lengthSamples; i += 1) {
          renderedLeft.push(existing.left[i] + inputLeft[i]);
          renderedRight.push(existing.right[i] + inputRight[i]);
        }
      }
      const sourceId = this.createSourceInternal({
        left: hasExisting ? renderedLeft : segment.left,
        right: hasExisting ? renderedRight : segment.right,
        type: hasExisting ? "overdub_render" : "recording",
      });
      if (hasExisting) {
        this.removeRangeOnTrack(rec.tapeId, rec.track, segment.startSample, segment.startSample + segment.lengthSamples);
      }
      created.push(this.createTakeInternal({
        tapeId: rec.tapeId,
        track: rec.track,
        startSample: segment.startSample,
        lengthSamples: segment.lengthSamples,
        sourceId,
        sourceStartSample: 0,
        sourceLengthSamples: segment.sourceLengthSamples,
        fadeInSamples: 0,
        fadeOutSamples: 0,
      }));
    }
    return created;
  }

  recordingToTimeline(rec) {
    const lengthSamples = Math.max(1, Math.round(rec.left.length * rec.speed));
    return {
      tapeId: rec.tapeId,
      track: rec.track,
      startSample: rec.startSample,
      direction: rec.direction,
      speed: rec.speed,
      loop: cloneJson(rec.loop || this.loop),
      machineId: rec.machineId || null,
      lengthSamples,
      sourceLengthSamples: rec.left.length,
      left: rec.left.slice(),
      right: rec.right.slice(),
    };
  }

  splitRecordingIntoTimelineSegments(rec) {
    const loopState = rec.loop || this.loop;
    if (!loopState.enabled) {
      const tape = this.getTape(rec.tapeId);
      if (rec.direction < 0) {
        const left = rec.left.slice().reverse();
        const right = rec.right.slice().reverse();
        let startSample = rec.startSample - rec.lengthSamples + 1;
        let lengthSamples = rec.lengthSamples;
        if (startSample < 0) {
          const trim = -startSample;
          const sourceTrim = Math.round((trim * rec.sourceLengthSamples) / rec.lengthSamples);
          startSample = 0;
          lengthSamples -= trim;
          left.splice(0, sourceTrim);
          right.splice(0, sourceTrim);
        }
        if (!left.length || lengthSamples <= 0) return [];
        return [{
          startSample,
          lengthSamples,
          sourceLengthSamples: left.length,
          left,
          right,
        }];
      }
      const maxLength = tape.lengthSamples - rec.startSample;
      const len = Math.min(rec.lengthSamples, maxLength);
      const sourceLen = Math.max(1, Math.round((len * rec.sourceLengthSamples) / rec.lengthSamples));
      if (len <= 0) return [];
      return [{
        startSample: rec.startSample,
        lengthSamples: len,
        sourceLengthSamples: sourceLen,
        left: rec.left.slice(0, sourceLen),
        right: rec.right.slice(0, sourceLen),
      }];
    }
    const segments = [];
    let cursorTape = 0;
    let cursorSource = 0;
    let timelineSample = this.wrapLoopSample(loopState, rec.startSample);
    while (cursorTape < rec.lengthSamples) {
      if (rec.direction < 0) {
        const untilLoopStart = timelineSample - loopState.startSample + 1;
        const remaining = rec.lengthSamples - cursorTape;
        const len = Math.min(untilLoopStart, remaining);
        const sourceLen = Math.max(1, Math.round((len * rec.sourceLengthSamples) / rec.lengthSamples));
        segments.push({
          startSample: timelineSample - len + 1,
          lengthSamples: len,
          sourceLengthSamples: sourceLen,
          left: rec.left.slice(cursorSource, cursorSource + sourceLen).reverse(),
          right: rec.right.slice(cursorSource, cursorSource + sourceLen).reverse(),
        });
        cursorTape += len;
        cursorSource += sourceLen;
        timelineSample = loopState.endSample - 1;
        continue;
      }
      const untilLoopEnd = loopState.endSample - timelineSample;
      const remaining = rec.lengthSamples - cursorTape;
      const len = Math.min(untilLoopEnd, remaining);
      const sourceLen = Math.max(1, Math.round((len * rec.sourceLengthSamples) / rec.lengthSamples));
      segments.push({
        startSample: timelineSample,
        lengthSamples: len,
        sourceLengthSamples: sourceLen,
        left: rec.left.slice(cursorSource, cursorSource + sourceLen),
        right: rec.right.slice(cursorSource, cursorSource + sourceLen),
      });
      cursorTape += len;
      cursorSource += sourceLen;
      timelineSample = loopState.startSample;
    }
    return segments;
  }

  readAt(track, sample) {
    const take = this.findTakeAt(this.transport.activeTapeId, track, sample);
    if (!take) return [0, 0];
    const source = this.getSourceAudio(take.sourceId);
    const tapeOffset = sample - take.startSample;
    const idx = take.sourceStartSample + sourceOffsetForTapeOffset(take, tapeOffset);
    const fade = this.fadeGainForTake(take, sample);
    return [
      sampleArrayAtCubic(source.left, idx) * take.gain * fade,
      sampleArrayAtCubic(source.right, idx) * take.gain * fade,
    ];
  }

  readMachineAt(machineId, sample) {
    const machine = this.machine(machineId);
    const normalizedSample = machine.loop.enabled
      ? this.wrapMachineSample(machine, sample)
      : this.clampToTape(sample);
    const anySolo = this.trackState.some((track) => track.solo);
    let left = 0;
    let right = 0;
    for (const track of machine.tracks) {
      const state = this.trackState[track];
      if (state.mute || (anySolo && !state.solo)) continue;
      const frame = this.readAtInterpolated(track, normalizedSample);
      const pan = panGainsLinear(state.level, state.pan);
      left += frame[0] * pan.left;
      right += frame[1] * pan.right;
    }
    return [left, right];
  }

  renderTrack(track, startSample, lengthSamples, options = {}) {
    this.assertTrack(track);
    const useLoop = Boolean(options.useLoop);
    const loopState = options.loop || this.loop;
    const left = [];
    const right = [];
    for (let i = 0; i < lengthSamples; i += 1) {
      const step = options.step ?? 1;
      const direction = options.direction ?? 1;
      const pos = startSample + i * step * direction;
      const sample = useLoop ? this.wrapLoopSample(loopState, pos) : pos;
      const frame = options.interpolate ? this.readAt(track, sample) : this.readAt(track, Math.trunc(sample));
      left.push(frame[0]);
      right.push(frame[1]);
    }
    return { left, right };
  }

  readAtInterpolated(track, sample) {
    const s0 = Math.floor(sample);
    const s1 = s0 + 1;
    const frac = sample - s0;
    const a = this.readAt(track, s0);
    const b = this.readAt(track, s1);
    return [
      a[0] + (b[0] - a[0]) * frac,
      a[1] + (b[1] - a[1]) * frac,
    ];
  }

  renderMix(startSample, lengthSamples, options = {}) {
    const left = new Array(lengthSamples).fill(0);
    const right = new Array(lengthSamples).fill(0);
    const excluded = new Set(options.excludeTracks || []);
    const anySolo = this.trackState.some((track) => track.solo);
    for (let track = 0; track < TRACKS; track += 1) {
      if (excluded.has(track)) continue;
      const state = this.trackState[track];
      if (state.mute || (anySolo && !state.solo)) continue;
      const rendered = this.renderTrack(track, startSample, lengthSamples, options);
      const pan = panGainsLinear(state.level, state.pan);
      for (let i = 0; i < lengthSamples; i += 1) {
        left[i] += rendered.left[i] * pan.left;
        right[i] += rendered.right[i] * pan.right;
      }
    }
    return { left, right };
  }

  resampleSourceTracks() {
    const tracks = [];
    const mask = this.resample ? this.resample.sourceTrackMask : 0;
    for (let track = 0; track < TRACKS; track += 1) {
      if ((mask & (1 << track)) !== 0) tracks.push(track);
    }
    return tracks;
  }

  readResampleSourceAt(sample) {
    const leftRight = [0, 0];
    const anySolo = this.trackState.some((track) => track.solo);
    for (const track of this.resampleSourceTracks()) {
      const state = this.trackState[track];
      if (state.mute || (anySolo && !state.solo)) continue;
      let readSample = sample;
      if (this.dualTape.enabled && this.resample.sourceMachineId) {
        const sourceMachine = this.machine(this.resample.sourceMachineId);
        if (sourceMachine.loop.enabled) readSample = this.wrapMachineSample(sourceMachine, readSample);
      } else if (this.loop.enabled) {
        readSample = this.wrapLoopSample(this.loop, readSample);
      }
      const frame = this.readAtInterpolated(track, readSample);
      const pan = panGainsLinear(state.level, state.pan);
      leftRight[0] += frame[0] * pan.left;
      leftRight[1] += frame[1] * pan.right;
    }
    return leftRight;
  }

  advanceResampleReadSample(sample) {
    if (this.dualTape.enabled && this.resample.sourceMachineId) {
      const machine = this.machine(this.resample.sourceMachineId);
      return machine.loop.enabled ? this.wrapMachineSample(machine, sample) : this.clampToTape(sample);
    }
    return this.loop.enabled ? this.wrapLoopSample(this.loop, sample) : this.clampToTape(sample);
  }

  livePhaseReadSpeedMultiplier(assignment, positionSample = 0) {
    const phase = this.phase || defaultLivePhaseState();
    const position = Number(positionSample);
    if (!phase.enabled || phase.assignment !== assignment || !Number.isFinite(position)) return 1;
    if (phase.target !== "read_speed") return 1;
    const cycleSamples = this.livePhaseCycleSamples(assignment);
    const phaseSample = position - this.livePhaseOriginSample(assignment);
    const value = phaseModValue(phase, phaseSample, cycleSamples);
    return Math.max(0.01, Math.min(8, value));
  }

  livePhaseOriginSample(assignment) {
    const phase = this.phase || defaultLivePhaseState();
    if (phase.syncMode !== "loop") return 0;
    if (assignment === "normal") {
      return this.loop && this.loop.enabled && this.loop.endSample > this.loop.startSample ? this.loop.startSample : 0;
    }
    const machine = this.dualTape?.machines?.[assignment];
    return machine && machine.loopEnabled && machine.loopEndSample > machine.loopStartSample ? machine.loopStartSample : 0;
  }

  livePhaseCycleSamples(assignment) {
    const phase = this.phase || defaultLivePhaseState();
    if (phase.syncMode !== "loop") return Math.max(1, phase.cycleSamples);
    let loop = null;
    if (assignment === "normal") {
      loop = this.loop && this.loop.enabled && this.loop.endSample > this.loop.startSample ? this.loop : null;
    } else {
      const machine = this.dualTape?.machines?.[assignment];
      loop = machine && machine.loopEnabled && machine.loopEndSample > machine.loopStartSample
        ? { startSample: machine.loopStartSample, endSample: machine.loopEndSample }
        : null;
    }
    if (!loop) return Math.max(1, phase.cycleSamples);
    return Math.max(1, Math.round((loop.endSample - loop.startSample) / Math.max(0.01, phase.rate)));
  }

  renderMachineMix(machineId, lengthSamples, options = {}) {
    const machine = this.machine(machineId);
    const len = Math.max(0, Math.trunc(lengthSamples));
    const left = new Array(len).fill(0);
    const right = new Array(len).fill(0);
    const anySolo = this.trackState.some((track) => track.solo);
    for (const track of machine.tracks) {
      const state = this.trackState[track];
      if (state.mute || (anySolo && !state.solo)) continue;
      const rendered = this.renderTrack(track, machine.playheadSample, len, {
        step: machine.speed,
        direction: machine.direction,
        useLoop: false,
        loop: machine.loop,
        interpolate: true,
        ...options,
      });
      const pan = panGainsLinear(state.level, state.pan);
      for (let i = 0; i < len; i += 1) {
        left[i] += rendered.left[i] * pan.left;
        right[i] += rendered.right[i] * pan.right;
      }
    }
    return {
      machine: machine.id,
      startSample: machine.playheadSample,
      lengthSamples: len,
      left,
      right,
    };
  }

  renderDualMix(lengthSamples, options = {}) {
    const len = Math.max(0, Math.trunc(lengthSamples));
    const left = new Array(len).fill(0);
    const right = new Array(len).fill(0);
    for (const id of ["A", "B"]) {
      const machine = this.machine(id);
      const rendered = this.renderMachineMix(id, len, {
        useLoop: machine.loop.enabled,
        ...options,
      });
      for (let i = 0; i < len; i += 1) {
        left[i] += rendered.left[i];
        right[i] += rendered.right[i];
      }
    }
    return { lengthSamples: len, left, right };
  }

  exportTrack(track, { startSample = 0, lengthSamples = null, trim = true } = {}) {
    this.assertTrack(track);
    const start = Math.trunc(startSample);
    const len = lengthSamples == null
      ? Math.max(0, (trim ? this.recordedEndSample(track) : this.getTape(this.transport.activeTapeId).lengthSamples) - start)
      : Math.trunc(lengthSamples);
    if (start < 0 || len < 0 || start + len > this.getTape(this.transport.activeTapeId).lengthSamples) {
      throw new EngineError(ErrorCodes.INVALID_SELECTION, "invalid export range");
    }
    return {
      track,
      startSample: start,
      lengthSamples: len,
      ...this.renderTrack(track, start, len),
    };
  }

  exportAllTracks({ startSample = 0, lengthSamples = null, trim = true } = {}) {
    const start = Math.trunc(startSample);
    const commonEnd = trim ? this.recordedEndSample() : this.getTape(this.transport.activeTapeId).lengthSamples;
    const len = lengthSamples == null ? Math.max(0, commonEnd - start) : Math.trunc(lengthSamples);
    if (start < 0 || len < 0 || start + len > this.getTape(this.transport.activeTapeId).lengthSamples) {
      throw new EngineError(ErrorCodes.INVALID_SELECTION, "invalid export range");
    }
    return {
      startSample: start,
      lengthSamples: len,
      tracks: Array.from({ length: TRACKS }, (_, track) => this.exportTrack(track, {
        startSample: start,
        lengthSamples: len,
        trim: false,
      })),
    };
  }

  recordedEndSample(track = null) {
    const activeTakes = this.takes.filter((take) =>
      take.active &&
      take.tapeId === this.transport.activeTapeId &&
      (track == null || take.track === track)
    );
    if (!activeTakes.length) return 0;
    return Math.max(...activeTakes.map((take) => endOf(take)));
  }

  fadeGainForTake(take, sample) {
    let gain = 1;
    const offset = sample - take.startSample;
    if (take.fadeInSamples > 0 && offset < take.fadeInSamples) {
      gain = Math.min(gain, offset / take.fadeInSamples);
    }
    const samplesFromEnd = endOf(take) - sample - 1;
    if (take.fadeOutSamples > 0 && samplesFromEnd < take.fadeOutSamples) {
      gain = Math.min(gain, Math.max(0, samplesFromEnd / take.fadeOutSamples));
    }
    return Math.max(0, Math.min(1, gain));
  }

  findTakeAt(tapeId, track, sample) {
    return this.takes.find((take) =>
      take.active &&
      take.tapeId === tapeId &&
      take.track === track &&
      take.startSample <= sample &&
      sample < endOf(take)
    ) || null;
  }

  resolveSelectionToSegments() {
    if (this.selection.mode === SelectionModes.TAKE) {
      const take = this.getTake(this.selection.takeId);
      return {
        mode: ClipboardModes.SINGLE_TAKE,
        startSample: take.startSample,
        endSample: endOf(take),
        tracksToRemove: [take.track],
        segments: [this.segmentFromTake(take, take.startSample, endOf(take))],
      };
    }
    if (this.selection.mode === SelectionModes.NONE && this.transport.selectedTakeId > 0) {
      const take = this.getTake(this.transport.selectedTakeId);
      return {
        mode: ClipboardModes.SINGLE_TAKE,
        startSample: take.startSample,
        endSample: endOf(take),
        tracksToRemove: [take.track],
        segments: [this.segmentFromTake(take, take.startSample, endOf(take))],
      };
    }
    if (this.selection.mode === SelectionModes.RANGE) {
      const segments = this.segmentsForRange(this.selection.track, this.selection.startSample, this.selection.endSample);
      return {
        mode: ClipboardModes.SINGLE_TRACK_RANGE,
        startSample: this.selection.startSample,
        endSample: this.selection.endSample,
        tracksToRemove: [this.selection.track],
        segments,
      };
    }
    if (this.selection.mode === SelectionModes.MULTI_TRACK_RANGE) {
      const segments = [];
      const tracksToRemove = [];
      for (let track = 0; track < TRACKS; track += 1) {
        const trackSegments = this.segmentsForRange(track, this.selection.startSample, this.selection.endSample);
        if (trackSegments.length) {
          tracksToRemove.push(track);
          segments.push(...trackSegments);
        }
      }
      return {
        mode: ClipboardModes.MULTI_TRACK_RANGE,
        startSample: this.selection.startSample,
        endSample: this.selection.endSample,
        tracksToRemove,
        segments,
      };
    }
    throw new EngineError(ErrorCodes.INVALID_SELECTION, "unsupported selection mode");
  }

  segmentsForRange(track, start, end) {
    this.assertTrack(track);
    const segments = [];
    for (const take of this.takes) {
      if (!take.active || take.tapeId !== this.transport.activeTapeId || take.track !== track) continue;
      const segStart = Math.max(start, take.startSample);
      const segEnd = Math.min(end, endOf(take));
      if (segStart >= segEnd) continue;
      segments.push(this.segmentFromTake(take, segStart, segEnd));
    }
    return segments.sort((a, b) => a.startSample - b.startSample || a.track - b.track);
  }

  segmentFromTake(take, start, end) {
    const trimStart = start - take.startSample;
    const trimEnd = endOf(take) - end;
    const sourceTrimStart = Math.round(sourceOffsetForTapeOffset(take, trimStart));
    const sourceLen = trimSourceLength(take, end - start);
    return {
      track: take.track,
      startSample: start,
      lengthSamples: end - start,
      sourceId: take.sourceId,
      sourceStartSample: take.sourceStartSample + sourceTrimStart,
      sourceLengthSamples: sourceLen,
      gain: take.gain,
      pan: take.pan,
      fadeInSamples: trimStart > 0 ? 0 : take.fadeInSamples,
      fadeOutSamples: trimEnd > 0 ? 0 : take.fadeOutSamples,
    };
  }

  requireSelectedTake() {
    const id = this.selection.takeId > 0 ? this.selection.takeId : this.transport.selectedTakeId;
    if (id <= 0) throw new EngineError(ErrorCodes.INVALID_SELECTION, "no selected take");
    return this.getTake(id);
  }

  getTape(id) {
    const tape = this.tapes.find((item) => item.id === id && item.active);
    if (!tape) throw new EngineError(ErrorCodes.INVALID_TAPE, `invalid tape ${id}`);
    return this.ensureTapeMetadata(tape);
  }

  blankTape(id, overrides = {}) {
    return {
      id,
      active: true,
      style: overrides.style || TapeStyles.STUDIO,
      lengthSamples: this.tapeLengthSamples,
      name: overrides.name || `tape ${id + 1}`,
      loop: defaultLoopState(),
      grid: defaultGridState(this.sampleRate),
      trackState: defaultTrackState(),
      ...overrides,
    };
  }

  ensureTapeMetadata(tape) {
    if (!tape.loop) tape.loop = defaultLoopState();
    if (!tape.grid) tape.grid = defaultGridState(this.sampleRate);
    if (!tape.trackState) tape.trackState = defaultTrackState();
    return tape;
  }

  ensureDualTapeState() {
    const defaults = defaultDualTapeState();
    if (!this.dualTape) this.dualTape = defaults;
    this.dualTape.enabled = Boolean(this.dualTape.enabled);
    this.dualTape.globalDirection = this.dualTape.globalDirection === -1 ? -1 : 1;
    this.dualTape.activeMachineId = this.dualTape.activeMachineId === "B" ? "B" : "A";
    const drift = this.dualTape.drift || {};
    this.dualTape.drift = {
      enabled: Boolean(drift.enabled),
      sourceMachineId: drift.sourceMachineId === "B" ? "B" : "A",
      targetMachineId: drift.targetMachineId === "A" ? "A" : "B",
      offsetSamples: Number.isFinite(Number(drift.offsetSamples)) ? Math.trunc(Number(drift.offsetSamples)) : 0,
    };
    if (this.dualTape.drift.sourceMachineId === this.dualTape.drift.targetMachineId) {
      this.dualTape.drift.sourceMachineId = "A";
      this.dualTape.drift.targetMachineId = "B";
    }
    const phase = this.dualTape.phase || {};
    const returnMode = ["off", "cycle", "manual"].includes(phase.returnMode) ? phase.returnMode : "off";
    this.dualTape.phase = {
      ...defaults.phase,
      ...phase,
      enabled: Boolean(phase.enabled),
      referenceMachineId: phase.referenceMachineId === "B" ? "B" : "A",
      targetMachineId: phase.targetMachineId === "A" ? "A" : "B",
      amountSamples: Number.isFinite(Number(phase.amountSamples)) ? Math.max(0, Math.trunc(Number(phase.amountSamples))) : 0,
      cycleSamples: Number.isFinite(Number(phase.cycleSamples)) ? Math.max(1, Math.trunc(Number(phase.cycleSamples))) : 1,
      direction: phase.direction === -1 ? -1 : 1,
      returnMode,
      returnSamples: Number.isFinite(Number(phase.returnSamples)) ? Math.max(1, Math.trunc(Number(phase.returnSamples))) : 1,
      elapsedSamples: Number.isFinite(Number(phase.elapsedSamples)) ? Math.max(0, Math.trunc(Number(phase.elapsedSamples))) : 0,
      returning: Boolean(phase.returning),
      returnElapsedSamples: Number.isFinite(Number(phase.returnElapsedSamples)) ? Math.max(0, Math.trunc(Number(phase.returnElapsedSamples))) : 0,
      returnStartOffsetSamples: Number.isFinite(Number(phase.returnStartOffsetSamples)) ? Number(phase.returnStartOffsetSamples) : 0,
    };
    if (this.dualTape.phase.referenceMachineId === this.dualTape.phase.targetMachineId) {
      this.dualTape.phase.referenceMachineId = "A";
      this.dualTape.phase.targetMachineId = "B";
    }
    for (const id of ["A", "B"]) {
      const existing = this.dualTape.machines && this.dualTape.machines[id] ? this.dualTape.machines[id] : {};
      this.dualTape.machines = this.dualTape.machines || {};
      this.dualTape.machines[id] = {
        ...defaults.machines[id],
        ...existing,
        id,
        tracks: defaults.machines[id].tracks.slice(),
        startDelaySamples: Number.isFinite(Number(existing.startDelaySamples)) ? Math.max(0, Math.trunc(Number(existing.startDelaySamples))) : 0,
        localDirection: existing.localDirection == null ? existing.direction === -1 ? -1 : 1 : existing.localDirection === -1 ? -1 : 1,
        loop: {
          ...defaultLoopState(),
          ...(existing.loop || {}),
        },
      };
    }
    this.syncDualMachineDirections();
    return this.dualTape;
  }

  ensureResampleState() {
    const current = this.resample || {};
    this.resample = {
      ...defaultResampleState(),
      ...current,
      active: Boolean(current.active),
      targetTrack: Number.isFinite(Number(current.targetTrack)) ? Math.trunc(Number(current.targetTrack)) : -1,
      targetMachineId: current.targetMachineId === "A" || current.targetMachineId === "B" ? current.targetMachineId : null,
      sourceTrackMask: Number.isFinite(Number(current.sourceTrackMask)) ? Math.trunc(Number(current.sourceTrackMask)) & 0xf : 0,
      sourceMachineId: current.sourceMachineId === "A" || current.sourceMachineId === "B" ? current.sourceMachineId : null,
      writeSample: Number.isFinite(Number(current.writeSample)) ? Number(current.writeSample) : 0,
      readSample: Number.isFinite(Number(current.readSample)) ? Number(current.readSample) : 0,
      readSpeed: Number.isFinite(Number(current.readSpeed)) ? Math.max(0, Number(current.readSpeed)) : 1,
      readDirection: current.readDirection === -1 ? -1 : 1,
      phaseAssigned: Boolean(current.phaseAssigned),
      replaceOverlap: current.replaceOverlap == null ? true : Boolean(current.replaceOverlap),
      startedAtSample: Number.isFinite(Number(current.startedAtSample)) ? Number(current.startedAtSample) : 0,
      elapsedSamples: Number.isFinite(Number(current.elapsedSamples)) ? Math.max(0, Math.trunc(Number(current.elapsedSamples))) : 0,
      left: Array.isArray(current.left) ? current.left.slice() : [],
      right: Array.isArray(current.right) ? current.right.slice() : [],
      preCommitCheckpoint: current.preCommitCheckpoint || null,
    };
    return this.resample;
  }

  ensureLivePhaseState() {
    const current = this.phase || {};
    const assignment = ["normal", "A", "B"].includes(current.assignment) ? current.assignment : "normal";
    let target = ["drift", "read_offset", "read_speed"].includes(current.target) ? current.target : "read_speed";
    if (target === "read_offset") target = "drift";
    if (assignment === "normal" && target === "drift") target = "read_speed";
    const waveform = ["sine", "triangle", "ramp_up", "ramp_down", "square"].includes(current.waveform) ? current.waveform : "triangle";
    const syncMode = ["free", "loop"].includes(current.syncMode) ? current.syncMode : "free";
    this.phase = {
      ...defaultLivePhaseState(),
      ...current,
      enabled: Boolean(current.enabled),
      assignment,
      target,
      waveform,
      valueA: Number.isFinite(Number(current.valueA)) ? Number(current.valueA) : 1,
      valueB: Number.isFinite(Number(current.valueB)) ? Number(current.valueB) : 1,
      cycleSamples: Number.isFinite(Number(current.cycleSamples)) ? Math.max(1, Math.trunc(Number(current.cycleSamples))) : 1,
      syncMode,
      rate: Number.isFinite(Number(current.rate)) ? Math.max(0.01, Number(current.rate)) : 0.125,
      depth: Number.isFinite(Number(current.depth)) ? Math.max(0, Math.min(1, Number(current.depth))) : 1,
    };
    return this.phase;
  }

  syncRuntimeFromTape(tapeId) {
    const tape = this.ensureTapeMetadata(this.getTape(tapeId));
    this.loop = cloneJson(tape.loop);
    this.trackState = cloneJson(tape.trackState);
  }

  syncActiveTapeMetadata() {
    const tape = this.ensureTapeMetadata(this.getTape(this.transport.activeTapeId));
    tape.loop = cloneJson(this.loop);
    tape.trackState = cloneJson(this.trackState);
  }

  eraseTapeContent(tapeId) {
    this.takes = this.takes.filter((take) => take.tapeId !== tapeId);
    this.sortTakes();
  }

  getSource(id) {
    const source = this.sources.find((item) => item.id === id && item.active);
    if (!source) throw new EngineError(ErrorCodes.INVALID_SOURCE_ID, `invalid source ${id}`);
    return source;
  }

  getSourceAudio(id) {
    this.getSource(id);
    const audio = this.sourceAudio.get(id);
    if (!audio) throw new EngineError(ErrorCodes.INVALID_SOURCE_ID, `missing source audio ${id}`);
    return audio;
  }

  getTake(id) {
    const take = this.takes.find((item) => item.id === id && item.active);
    if (!take) throw new EngineError(ErrorCodes.INVALID_TAKE_ID, `invalid take ${id}`);
    return take;
  }

  assertTrack(track) {
    if (!Number.isInteger(track) || track < 0 || track >= TRACKS) {
      throw new EngineError(ErrorCodes.INVALID_TRACK, `invalid track ${track}`);
    }
  }

  assertTakeValid(take) {
    this.getTape(take.tapeId);
    this.assertTrack(take.track);
    const source = this.getSource(take.sourceId);
    if (!Number.isInteger(take.startSample) || take.startSample < 0) {
      throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "take start must be a non-negative integer");
    }
    if (!Number.isInteger(take.lengthSamples) || take.lengthSamples <= 0) {
      throw new EngineError(ErrorCodes.ZERO_LENGTH_TAKE, "take length must be positive");
    }
    if (take.startSample + take.lengthSamples > this.getTape(take.tapeId).lengthSamples) {
      throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "take exceeds tape length");
    }
    if (!Number.isInteger(sourceLengthOf(take)) || sourceLengthOf(take) <= 0) {
      throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "take source length must be positive");
    }
    if (take.sourceStartSample < 0 || take.sourceStartSample + sourceLengthOf(take) > source.lengthSamples) {
      throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "take reads outside source");
    }
    if (take.fadeInSamples < 0 || take.fadeOutSamples < 0) {
      throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "take fades must be non-negative");
    }
    if (take.fadeInSamples > Math.floor(take.lengthSamples / 2) || take.fadeOutSamples > Math.floor(take.lengthSamples / 2)) {
      throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "take fades exceed half take length");
    }
  }

  clampTakeFades(take) {
    const maxFade = Math.floor(take.lengthSamples / 2);
    take.fadeInSamples = Math.max(0, Math.min(maxFade, Math.trunc(take.fadeInSamples || 0)));
    take.fadeOutSamples = Math.max(0, Math.min(maxFade, Math.trunc(take.fadeOutSamples || 0)));
  }

  assertNoOverlap(take) {
    if (this.hasOverlap(take.tapeId, take.track, take.startSample, endOf(take), take.id)) {
      throw new EngineError(ErrorCodes.OVERLAP_DETECTED, "take overlaps existing take");
    }
  }

  hasOverlap(tapeId, track, start, end, ignoreTakeId = -1) {
    return this.takes.some((take) =>
      take.active &&
      take.id !== ignoreTakeId &&
      take.tapeId === tapeId &&
      take.track === track &&
      rangesOverlap(start, end, take.startSample, endOf(take))
    );
  }

  validateState() {
    this.ensureDualTapeState();
    this.ensureLivePhaseState();
    this.ensureResampleState();
    for (const source of this.sources.filter((item) => item.active)) {
      const audio = this.sourceAudio.get(source.id);
      if (!audio) {
        throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, `source ${source.id} has no audio`);
      }
      if (!Array.isArray(audio.left) || !Array.isArray(audio.right) || audio.left.length !== source.lengthSamples || audio.right.length !== source.lengthSamples) {
        throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, `source ${source.id} audio length mismatch`);
      }
    }
    for (const take of this.takes.filter((item) => item.active)) {
      this.assertTakeValid(take);
      this.assertNoOverlap(take);
    }
    if (this.loop.enabled && this.loop.startSample >= this.loop.endSample) {
      throw new EngineError(ErrorCodes.INVALID_LOOP_RANGE, "loop start must be before loop end");
    }
    if (!Number.isFinite(this.recordControls.level) || this.recordControls.level < 0) {
      throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "record level must be non-negative");
    }
    if (!Number.isFinite(this.recordControls.pan) || this.recordControls.pan < -1 || this.recordControls.pan > 1) {
      throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "record pan must be between -1 and 1");
    }
    if (this.recordControls.countInRemainingSamples < 0) {
      throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "count-in remaining samples must be non-negative");
    }
    if (!["off", "normal", "mute"].includes(this.transport.recordMode || "off")) {
      throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "record mode is invalid");
    }
    if (!this.transport.isRecording && (this.transport.recordMode || "off") !== "off") {
      throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "record mode must be off when not recording");
    }
    const livePhase = this.phase || defaultLivePhaseState();
    if (!["normal", "A", "B"].includes(livePhase.assignment)) {
      throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "phase assignment is invalid");
    }
    if (!["drift", "read_speed"].includes(livePhase.target)) {
      throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "phase target is invalid");
    }
    if (!Number.isFinite(livePhase.cycleSamples) || livePhase.cycleSamples <= 0) {
      throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "phase cycle must be positive");
    }
    if (!["free", "loop"].includes(livePhase.syncMode || "free")) {
      throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "phase sync mode is invalid");
    }
    if (!Number.isFinite(livePhase.rate) || livePhase.rate <= 0) {
      throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "phase rate must be positive");
    }
    if (!Number.isFinite(livePhase.depth) || livePhase.depth < 0 || livePhase.depth > 1) {
      throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "phase depth must be between 0 and 1");
    }
    const phase = this.dualTape.phase || defaultPhaseProcessState();
    if (phase.enabled && !this.dualTape.enabled) {
      throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "phase process requires Dual Tape Mode");
    }
    if (!this.dualTape.machines[phase.referenceMachineId] || !this.dualTape.machines[phase.targetMachineId] || phase.referenceMachineId === phase.targetMachineId) {
      throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "phase process machine relationship is invalid");
    }
    if (!Number.isFinite(phase.amountSamples) || phase.amountSamples < 0) {
      throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "phase amount must be non-negative");
    }
    if (!Number.isFinite(phase.cycleSamples) || phase.cycleSamples <= 0) {
      throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "phase cycle must be positive");
    }
    if (phase.direction !== 1 && phase.direction !== -1) {
      throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "phase direction is invalid");
    }
    if (!["off", "cycle", "manual"].includes(phase.returnMode)) {
      throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "phase return mode is invalid");
    }
    if (!Number.isFinite(phase.returnSamples) || phase.returnSamples <= 0) {
      throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "phase return must be positive");
    }
    for (const id of ["A", "B"]) {
      const machine = this.dualTape.machines[id];
      if (!Number.isFinite(machine.playheadSample) || machine.playheadSample < 0 || machine.playheadSample >= this.getTape(this.transport.activeTapeId).lengthSamples) {
        throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, `dual machine ${id} playhead is outside tape`);
      }
      if (machine.direction !== 1 && machine.direction !== -1) {
        throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, `dual machine ${id} direction is invalid`);
      }
      if (!Number.isFinite(machine.speed) || machine.speed <= 0) {
        throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, `dual machine ${id} speed must be positive`);
      }
      if (machine.loop.enabled && machine.loop.startSample >= machine.loop.endSample) {
        throw new EngineError(ErrorCodes.INVALID_LOOP_RANGE, `dual machine ${id} loop start must be before loop end`);
      }
    }
    if (this.resample.active) {
      this.assertTrack(this.resample.targetTrack);
      if (this.resample.sourceTrackMask & (1 << this.resample.targetTrack)) {
        throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "resample target cannot also be a source");
      }
      if (this.resample.left.length !== this.resample.right.length || this.resample.left.length !== this.resample.elapsedSamples) {
        throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "resample audio length mismatch");
      }
      if (this.dualTape.enabled) {
        const targetMachineId = this.machineForTrack(this.resample.targetTrack).id;
        if (this.resample.targetMachineId !== targetMachineId) {
          throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "resample target machine does not match target track");
        }
        const sourceMachines = new Set(this.resampleSourceTracks().map((track) => this.machineForTrack(track).id));
        if (sourceMachines.size > 1) {
          throw new EngineError(ErrorCodes.STATE_INVARIANT_FAILED, "resample sources cannot span machines");
        }
      }
    }
    return true;
  }

  compactInactiveTakes() {
    this.takes = this.takes.filter((take) => take.active);
    this.sortTakes();
  }

  sortTakeArray(takes) {
    return takes.slice().sort((a, b) =>
      a.tapeId - b.tapeId ||
      a.track - b.track ||
      a.startSample - b.startSample ||
      a.id - b.id
    );
  }

  sortTakes() {
    this.takes = this.sortTakeArray(this.takes);
  }

  clampToTape(sample) {
    return Math.max(0, Math.min(this.getTape(this.transport.activeTapeId).lengthSamples - 1, sample));
  }

  emit(type, payload) {
    this.events.push({ type, ...payload });
  }

  emitError(code, message, details = {}) {
    this.errors.push({ code, message, details });
    this.emit("error", { code });
  }

  ensureActiveResample() {
    if (!this.resample || !this.resample.active) {
      throw new EngineError(ErrorCodes.INVALID_COMMAND, "resample is not active");
    }
  }

  pushUndo(checkpoint) {
    this.undoStack.push(checkpoint);
    while (this.undoStack.length > this.undoLevels) this.undoStack.shift();
  }

  captureCheckpoint(commandType) {
    return {
      checkpointId: this.nextCheckpointId++,
      commandType,
      state: this.captureSerializableState(),
    };
  }

  restoreCheckpoint(checkpoint) {
    this.restoreSerializableState(checkpoint.state);
  }

  captureFullState() {
    return {
      serializable: this.captureSerializableState(),
      events: cloneJson(this.events),
      errors: cloneJson(this.errors),
    };
  }

  restoreFullState(state) {
    this.restoreSerializableState(state.serializable);
    this.events = state.events;
    this.errors = state.errors;
  }

  captureSerializableState() {
    return {
      sampleRate: this.sampleRate,
      nextTakeId: this.nextTakeId,
      nextSourceId: this.nextSourceId,
      nextCheckpointId: this.nextCheckpointId,
      tapes: cloneJson(this.tapes),
      takes: cloneJson(this.takes),
      sources: cloneJson(this.sources),
      sourceAudio: Array.from(this.sourceAudio.entries()).map(([sourceId, audio]) => ({
        sourceId,
        left: audio.left.slice(),
        right: audio.right.slice(),
      })),
      transport: cloneJson(this.transport),
      loop: cloneJson(this.loop),
      selection: cloneJson(this.selection),
      clipboard: cloneJson(this.clipboard),
      trackState: cloneJson(this.trackState),
      recordControls: cloneJson(this.recordControls),
      dualTape: cloneJson(this.dualTape),
      phase: cloneJson(this.phase),
      resample: cloneJson(this.resample),
      recording: cloneJson(this.recording),
    };
  }

  restoreSerializableState(state) {
    this.sampleRate = state.sampleRate;
    this.nextTakeId = state.nextTakeId;
    this.nextSourceId = state.nextSourceId;
    this.nextCheckpointId = state.nextCheckpointId;
    this.tapes = cloneJson(state.tapes);
    this.takes = cloneJson(state.takes);
    this.sources = cloneJson(state.sources);
    this.sourceAudio = new Map((state.sourceAudio || []).map((entry) => [
      entry.sourceId,
      { left: entry.left.slice(), right: entry.right.slice() },
    ]));
    this.transport = cloneJson(state.transport);
    if (!this.transport.recordMode) {
      this.transport.recordMode = this.transport.isRecording ? "normal" : "off";
    }
    this.loop = cloneJson(state.loop);
    this.selection = cloneJson(state.selection);
    this.clipboard = cloneJson(state.clipboard);
    this.trackState = cloneJson(state.trackState);
    this.recordControls = cloneJson(state.recordControls || defaultRecordControls());
    this.dualTape = cloneJson(state.dualTape || defaultDualTapeState());
    this.ensureDualTapeState();
    this.phase = cloneJson(state.phase || defaultLivePhaseState());
    this.ensureLivePhaseState();
    this.resample = cloneJson(state.resample || defaultResampleState());
    this.ensureResampleState();
    this.recording = cloneJson(state.recording);
  }

  serializeProject({ includeUndo = false } = {}) {
    const project = {
      format: "useless_taper_project",
      version: 1,
      state: this.captureSerializableState(),
    };
    if (includeUndo) {
      project.undoStack = cloneJson(this.undoStack);
      project.redoStack = cloneJson(this.redoStack);
    }
    return project;
  }

  restoreProject(project) {
    return this.transact("restore_project", () => {
      if (!project || project.format !== "useless_taper_project" || project.version !== 1 || !project.state) {
        throw new EngineError(ErrorCodes.IMPORT_FAILED, "unsupported project format");
      }
      this.restoreSerializableState(project.state);
      this.undoStack = cloneJson(project.undoStack || []);
      this.redoStack = cloneJson(project.redoStack || []);
      this.events = [];
      this.errors = [];
      this.validateState();
      this.emit("project_restored", {});
    }, { destructive: false });
  }

  snapshot() {
    return {
      transport: cloneJson(this.transport),
      dualTape: cloneJson(this.dualTape),
      phase: cloneJson(this.phase),
      resample: cloneJson(this.resample),
      recordControls: cloneJson(this.recordControls),
      loop: cloneJson(this.loop),
      selection: cloneJson(this.selection),
      clipboard: {
        valid: this.clipboard.valid,
        mode: this.clipboard.mode,
        lengthSamples: this.clipboard.lengthSamples,
        trackCount: this.clipboard.trackCount,
      },
      tapes: cloneJson(this.tapes),
      tracks: cloneJson(this.trackState),
      takes: cloneJson(this.takes),
      sources: this.sources.map((source) => ({
        id: source.id,
        active: source.active,
        lengthSamples: source.lengthSamples,
        channels: source.channels,
        type: source.type,
        sampleRate: source.sampleRate,
        flags: source.flags,
      })),
      undo: {
        canUndo: this.undoStack.length > 0,
        canRedo: this.redoStack.length > 0,
        depth: this.undoStack.length,
      },
      events: cloneJson(this.events),
      errors: cloneJson(this.errors),
    };
  }
}

module.exports = { UselessTaperEngine };
