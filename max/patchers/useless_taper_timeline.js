autowatch = 1;
outlets = 1;

mgraphics.init();
mgraphics.relative_coords = 0;
mgraphics.autofill = 0;

var playheadSample = 0;
var activeTrack = 0;
var transportPlaying = false;
var transportRecording = false;
var transportRecordMode = 0;
var transportDirection = 1;
var transportSpeed = 1;
var transportActualSpeed = 1;
var takes = [];
var waveforms = {};
var waveformViews = {};
var waveformRequests = {};
var recordingPreview = null;
var tapeLengthSamples = 48000 * 10 * 60;
var viewStartSample = 0;
var viewLengthSamples = 48000 * 10;
var viewEndSample = viewStartSample + viewLengthSamples;
var recordingAutoFitPadding = 0.08;
var recordingAutoFitLead = 0.18;
var autoViewStartSample = viewStartSample;
var autoViewLengthSamples = viewLengthSamples;
var autoViewTask = null;
var autoViewTaskRunning = false;
var scrubDown = false;
var resampleScrubDown = false;
var uiControlValues = {};
var machineScrubKey = "";
var loopEnabled = false;
var loopStartSample = 0;
var loopEndSample = 0;
var dualEnabled = false;
var activeMachineKey = "A";
var dualDrift = { enabled: false, sourceMachineKey: "A", targetMachineKey: "B", offsetSamples: 0, offsetMs: 0 };
var phasePrintView = {
  sourceMachineKey: "A",
  destinationMachineKey: "B",
  waveform: "triangle",
  valueAMs: 0,
  valueBMs: 100,
  cycleMs: 8000,
  depth: 1,
  active: false,
  elapsedMs: 0,
  startedAtMs: 0,
  readSample: 0,
  writeSample: 0
};
var machines = {
  A: { playheadSample: 0, isPlaying: false, direction: 1, speed: 1, loopEnabled: false, loopStartSample: 0, loopEndSample: 0, tracks: [0, 1] },
  B: { playheadSample: 0, isPlaying: false, direction: 1, speed: 1, loopEnabled: false, loopStartSample: 0, loopEndSample: 0, tracks: [2, 3] }
};
var gridBpm = 120;
var gridBeatsPerBar = 4;
var gridBeatUnit = 4;
var gridMode = 0;
var currentGridDivision = 16;
var loopDragActive = false;
var loopDragMode = "";
var loopDragStartSample = 0;
var loopDragBaseStart = 0;
var loopDragBaseEnd = 0;
var loopDragMachineKey = "";
var regionDragActive = false;
var regionDragPending = false;
var regionDragPendingToggleOff = false;
var regionDragTakeId = 0;
var regionDragStartX = 0;
var regionDragStartSample = 0;
var regionDragLastDelta = 0;
var transferMode = 0;
var transferTargetTrack = 0;
var transferSourceMask = 0;
var transferPhase = 0;
var transferSourceTracksSelectable = false;
var transferActive = false;
var resampleRuntime = {
  active: false,
  targetTrack: -1,
  targetMachineKey: "",
  sourceMask: 0,
  sourceMachineKey: "",
  writeSample: 0,
  readSample: 0,
  readSpeed: 1,
  readDirection: 1,
  phaseAssigned: false,
  replaceOverlap: true,
  elapsedSamples: 0,
  capturing: false
};
var livePhase = {
  enabled: false,
  assignment: "normal",
  target: "read_speed",
  waveform: "triangle",
  valueA: 1,
  valueB: 1,
  cycleMs: 1,
  depth: 1,
  cycleSamples: 1,
  syncMode: "free",
  rate: 0.125
};
var analogModules = {
  color: false,
  transportPhysics: false,
  wowFlutter: false,
  generationLoss: false,
  noiseWear: false,
  wowFlutterSeed: 0,
  noiseWearSeed: 0
};
var trackMixers = [
  { level: 1, pan: 0, mute: false, solo: false },
  { level: 1, pan: 0, mute: false, solo: false },
  { level: 1, pan: 0, mute: false, solo: false },
  { level: 1, pan: 0, mute: false, solo: false }
];
var uiControlRegistry = {};
registerUiControl("reverse-live", "transport.direction", "stateful");
registerUiControl("reverse-toggle", "transport.direction", "stateful");
registerUiControl("play-live", "transport.playing", "stateful");
registerUiControl("stop-live", "transport.stopped", "stateful");
registerUiControl("rec-start-live", "transport.record", "stateful");
registerUiControl("mute-record-live", "transport.mute_record", "stateful");
registerUiControl("speed_offset", "transport.speed", "stateful");
registerUiControl("dual-enable-live", "dual.enabled", "stateful");
registerUiControl("dual-a-play-live", "machine.A.playing", "stateful");
registerUiControl("dual-b-play-live", "machine.B.playing", "stateful");
registerUiControl("dual-a-rev-live", "machine.A.direction", "stateful");
registerUiControl("dual-b-rev-live", "machine.B.direction", "stateful");
registerUiControl("dual-a-speed-dial", "machine.A.speed", "stateful");
registerUiControl("dual-b-speed-dial", "machine.B.speed", "stateful");
registerUiControl("dual-drift-a-ms-dial", "dual.drift.B_to_A_ms", "stateful");
registerUiControl("dual-drift-b-ms-dial", "dual.drift.A_to_B_ms", "stateful");
registerUiControl("grid_division_dial", "grid.division", "stateful");
registerUiControl("phase-enable-live", "phase.enabled", "stateful");
registerUiControl("phase-print-value-a-live", "phase.valueA", "stateful");
registerUiControl("phase-print-value-b-live", "phase.valueB", "stateful");
registerUiControl("phase-print-cycle-live", "phase.rate", "stateful");
registerUiControl("resample-live", "resample.active", "stateful");
registerUiControl("analog-color-live", "analog.color", "stateful");
registerUiControl("analog-transport-live", "analog.transport", "stateful");
registerUiControl("analog-wow-flutter-live", "analog.wow_flutter", "stateful");
registerUiControl("analog-generation-live", "analog.generation", "stateful");
registerUiControl("analog-noise-wear-live", "analog.noise_wear", "stateful");
for (var uiTrackIndex = 0; uiTrackIndex < 4; ++uiTrackIndex) {
  registerUiControl("t" + (uiTrackIndex + 1) + "_level", "mixer." + uiTrackIndex + ".level", "stateful");
  registerUiControl("t" + (uiTrackIndex + 1) + "_pan", "mixer." + uiTrackIndex + ".pan", "stateful");
  registerUiControl("track" + (uiTrackIndex + 1) + "-mute-toggle", "mixer." + uiTrackIndex + ".mute", "stateful");
  registerUiControl("track" + (uiTrackIndex + 1) + "-mute-toggle-live", "mixer." + uiTrackIndex + ".mute", "stateful");
  registerUiControl("track" + (uiTrackIndex + 1) + "-solo-toggle-live", "mixer." + uiTrackIndex + ".solo", "stateful");
}
// Inlined for Max runtime stability. Keep the adapter source files in sync when editing this block.
function toggleTrackMute(track) {
  var index = Math.max(0, Math.min(3, Math.floor(Number(track) || 0)));
  trackMixers[index].mute = !trackMixers[index].mute;
  syncMixerControls(index);
  outlet(0, "track_mute", index, trackMixers[index].mute ? 1 : 0);
}

function toggleTrackSolo(track) {
  var index = Math.max(0, Math.min(3, Math.floor(Number(track) || 0)));
  trackMixers[index].solo = !trackMixers[index].solo;
  syncMixerControls(index);
  outlet(0, "track_solo", index, trackMixers[index].solo ? 1 : 0);
}

function adjustTrackPan(track, direction) {
  adjustTrackPanByAmount(track, direction * 0.05);
}

function adjustTrackPanFine(track, direction) {
  adjustTrackPanByAmount(track, direction * 0.01);
}

function adjustTrackPanByAmount(track, amount) {
  var index = Math.max(0, Math.min(3, Math.floor(Number(track) || 0)));
  var next = Math.max(-1, Math.min(1, trackMixers[index].pan + amount));
  trackMixers[index].pan = next;
  syncMixerControls(index);
  outlet(0, "track_pan", index, next);
}

function adjustTrackLevel(track, direction) {
  adjustTrackLevelByAmount(track, direction * 0.05);
}

function adjustTrackLevelFine(track, direction) {
  adjustTrackLevelByAmount(track, direction * 0.01);
}

function adjustTrackLevelByAmount(track, amount) {
  var index = Math.max(0, Math.min(3, Math.floor(Number(track) || 0)));
  var next = Math.max(0, Math.min(2, trackMixers[index].level + amount));
  trackMixers[index].level = next;
  syncMixerControls(index);
  outlet(0, "track_level", index, next);
}

function syncMixerControls(track) {
  var index = Math.max(0, Math.min(3, Math.floor(Number(track) || 0)));
  var mixerState = trackMixers[index];
  var prefix = "t" + (index + 1);
  syncUiControl(prefix + "_level", mixerState.level);
  syncUiControl(prefix + "_pan", mixerState.pan);
  syncUiControl("track" + (index + 1) + "-mute-toggle", mixerState.mute ? 1 : 0);
  syncUiControl("track" + (index + 1) + "-mute-toggle-live", mixerState.mute ? 1 : 0);
  syncUiControl("track" + (index + 1) + "-solo-toggle-live", mixerState.solo ? 1 : 0);
}

var KEY_MOD_CMD = 256;
var KEY_MOD_SHIFT = 512;
var KEY_MOD_ALT = 2048;
var KEY_MOD_CTRL = 4096;
var KEY_SPACE_CODES = [32, 49];
var KEY_ENTER_CODES = [3, 36, 76];
var KEY_TAB_CODES = [9, 48];
var KEY_LEFT_CODES = [28, 123, 63234];
var KEY_RIGHT_CODES = [29, 124, 63235];
var KEY_UP_CODES = [30, 126, 63232];
var KEY_DOWN_CODES = [31, 125, 63233];
var KEY_DIGIT_CODES = [29, 18, 19, 20, 21, 23, 22, 26, 28, 25];
var KEY_LETTER_CODES = {
  a: 0, s: 1, d: 2, f: 3, h: 4, g: 5, z: 6, x: 7, c: 8, v: 9,
  b: 11, q: 12, w: 13, e: 14, r: 15, y: 16, t: 17, o: 31, u: 32,
  i: 34, p: 35, l: 37, j: 38, k: 40, n: 45, m: 46
};
var keyboardScrubDown = false;
var keyboardScrubDirection = 0;
var keyboardScrubModifiers = 0;
var keyboardLeftDown = false;
var keyboardRightDown = false;
var keyboardSlowDown = false;
var keyboardTrackHeld = [-1, -1, -1, -1];
var keyboardTrackPrefix = -1;
var keyboardSpeedDirection = 0;
var keyboardSpeedTask = null;
var keyboardSpeedTaskRunning = false;
var keyboardEncoderKind = "";
var keyboardEncoderTrack = -1;
var keyboardLoopModifier = "";
var keyboardLoopModifierUsed = false;
var uselessTaperInputHost = null;

function configureInputAdapterHost(host) {
  uselessTaperInputHost = host || null;
}

function inputAdapterHost() {
  return uselessTaperInputHost || {};
}

function inputAdapterSend() {
  var host = inputAdapterHost();
  if (host.send) {
    return host.send.apply(host, arguments);
  }
  if (typeof outlet === "function") {
    return sendInputAdapterOutlet(arguments);
  }
  return undefined;
}

function sendInputAdapterOutlet(args) {
  switch (args.length) {
    case 0:
      return undefined;
    case 1:
      return outlet(0, args[0]);
    case 2:
      return outlet(0, args[0], args[1]);
    case 3:
      return outlet(0, args[0], args[1], args[2]);
    case 4:
      return outlet(0, args[0], args[1], args[2], args[3]);
    case 5:
      return outlet(0, args[0], args[1], args[2], args[3], args[4]);
  }
  return outlet(0, args[0], args[1], args[2], args[3], args[4], args[5]);
}

function inputAdapterCall(name, fallback) {
  var host = inputAdapterHost();
  var args = Array.prototype.slice.call(arguments, 2);
  if (host[name]) {
    return host[name].apply(host, args);
  }
  if (fallback) {
    return fallback.apply(this, args);
  }
  return undefined;
}

function inputCommand(type, options) {
  var command = options || {};
  command.type = type;
  return command;
}

function inputEvent(phase, key, modifiers, modifiers2) {
  return {
    phase: phase || "press",
    key: key,
    modifiers: modifiers || 0,
    nativeCode: modifiers2 || 0
  };
}

function inputModifierBits(modifiers) {
  if (modifiers && typeof modifiers === "object") {
    var bits = Number(modifiers.value) || 0;
    if (modifiers.shift) {
      bits |= KEY_MOD_SHIFT;
    }
    if (modifiers.cmd || modifiers.command) {
      bits |= KEY_MOD_CMD;
    }
    if (modifiers.alt || modifiers.option) {
      bits |= KEY_MOD_ALT;
    }
    if (modifiers.ctrl || modifiers.control) {
      bits |= KEY_MOD_CTRL;
    }
    return bits;
  }
  return modifiers || 0;
}

function nativeModifierBits(mod1, shift, opt, mod2) {
  var bits = 0;
  if (Number(mod1) !== 0) {
    bits |= KEY_MOD_CMD;
  }
  if (Number(shift) !== 0) {
    bits |= KEY_MOD_SHIFT;
  }
  if (Number(opt) !== 0) {
    bits |= KEY_MOD_ALT;
  }
  if (Number(mod2) !== 0) {
    bits |= KEY_MOD_CTRL;
  }
  return bits;
}

function normalizeInputEvent(event) {
  var input = event || {};
  var phase = String(input.phase || input.kind || "press").toLowerCase();
  if (phase === "keydown") {
    phase = "press";
  } else if (phase === "keyup") {
    phase = "release";
  }
  if (input.command) {
    return {
      phase: phase,
      command: inputCommand(input.command, input.options || input)
    };
  }
  if (input.control) {
    return {
      phase: phase,
      control: String(input.control),
      direction: input.direction !== undefined ? input.direction : input.delta,
      options: input.options || input
    };
  }
  return {
    phase: phase,
    keyEvent: normalizeKeyEvent(
      input.key,
      inputModifierBits(input.modifiers),
      input.nativeCode !== undefined ? input.nativeCode : input.modifiers2
    )
  };
}

function handleInputEvent(event) {
  var input = normalizeInputEvent(event);
  if (input.command) {
    return handleInputCommand(input.command);
  }
  if (input.control) {
    if (input.phase === "release" || input.phase === "end") {
      return releaseInputContinuous(input.control, input.direction, input.options);
    }
    if (input.phase === "hold" || input.phase === "start" || input.options.continuous) {
      return startInputContinuous(input.control, input.direction, input.options);
    }
    return handleInputEncoder(input.control, input.direction, input.options);
  }
  if (input.phase === "release") {
    return handleTimelineKeyRelease(input.keyEvent);
  }
  return handleTimelineKeyPress(input.keyEvent);
}

function handleInputCommand(command) {
  var host = inputAdapterHost();
  if (host.handleCommand) {
    return host.handleCommand(command);
  }
  return legacyInputAdapterHandleCommand(command);
}

function emitInputCommand(command) {
  return handleInputCommand(command);
}

function handleInputEncoder(control, direction, options) {
  var opts = options || {};
  var amount = Number(opts.amount);
  var step = Number(opts.step);
  var delta = Number(direction) < 0 ? -1 : 1;
  if (control === "speed") {
    if (opts.discrete || opts.semitone) {
      return handleInputCommand(inputCommand("transport.speed_semitone", { direction: delta }));
    }
    return handleInputCommand(inputCommand("transport.speed_adjust", {
      direction: delta,
      step: isFinite(step) && step > 0 ? step : 0.015
    }));
  }
  if (control === "pan") {
    return handleInputCommand(inputCommand("track.pan_adjust", {
      track: inputTrackFromOptions(opts),
      amount: isFinite(amount) && amount !== 0 ? amount : delta * 0.01
    }));
  }
  if (control === "level") {
    return handleInputCommand(inputCommand("track.level_adjust", {
      track: inputTrackFromOptions(opts),
      amount: isFinite(amount) && amount !== 0 ? amount : delta * 0.01
    }));
  }
  return 0;
}

function startInputContinuous(control, direction, options) {
  var opts = options || {};
  var delta = Number(direction) < 0 ? -1 : 1;
  if (control === "speed") {
    startKeyboardEncoderAdjust("speed", -1, delta);
    return 1;
  }
  if (control === "pan") {
    startKeyboardEncoderAdjust("pan", inputTrackFromOptions(opts), delta);
    return 1;
  }
  if (control === "level") {
    startKeyboardEncoderAdjust("level", inputTrackFromOptions(opts), delta);
    return 1;
  }
  if (control === "shuttle" || control === "navigation") {
    pressKeyboardArrow(delta, opts.modifiers || keyboardModifierState(0, 0));
    return 1;
  }
  return 0;
}

function releaseInputContinuous(control, direction, options) {
  var delta = Number(direction);
  if (control === "speed" || control === "pan" || control === "level") {
    stopKeyboardSpeedAdjust();
    return 1;
  }
  if (control === "shuttle" || control === "navigation") {
    if (delta === -1 || delta === 1) {
      releaseKeyboardArrow(delta);
    } else if (keyboardScrubDown) {
      stopKeyboardScrub();
    }
    return 1;
  }
  return 0;
}

function handleInputTrackChord(track, pressed) {
  var index = inputTrackFromOptions({ track: track });
  if (pressed) {
    keyboardTrackHeld[index] = index;
    keyboardTrackPrefix = index;
    return handleInputCommand(inputCommand("track.select", { track: index }));
  }
  keyboardTrackHeld[index] = -1;
  if (keyboardTrackPrefix === index && !anyTrackKeyHeld()) {
    keyboardTrackPrefix = -1;
  }
  return 1;
}

function legacyInputAdapterHandleCommand(command) {
  if (!command || !command.type) {
    return 0;
  }

  switch (command.type) {
    case "transport.play_stop":
      inputAdapterSend(inputAdapterCall("isTransportActive", function() {
        return false;
      }) ? "stop" : "play");
      return 1;
    case "transport.record_toggle":
      inputAdapterSend("record");
      return 1;
    case "transport.mute_record_toggle":
      inputAdapterSend("mute_record");
      return 1;
    case "transport.reverse_toggle":
      inputAdapterCall("toggleTransportReverse", null);
      return 1;
    case "transport.speed_adjust":
      inputAdapterCall("adjustTransportSpeed", null, command.direction, command.step);
      return 1;
    case "transport.speed_semitone":
      inputAdapterCall("adjustTransportSpeedSemitone", null, command.direction);
      return 1;
    case "navigation.grid_jump":
      inputAdapterSend("jump_grid", command.direction, command.gridDenominator || inputAdapterGridDivision());
      return 1;
    case "loop.toggle":
      inputAdapterSend("loop_toggle");
      return 1;
    case "loop.nudge":
      inputAdapterSend("loop_nudge", command.target || "move", command.direction, command.gridDenominator || inputAdapterGridDivision());
      return 1;
    case "navigation.keyboard_shuttle_begin":
      inputAdapterSend("keyboard_shuttle", command.direction, command.speed || 1.0);
      return 1;
    case "navigation.keyboard_shuttle_end":
      inputAdapterSend("keyboard_shuttle_end");
      return 1;
    case "track.select":
      inputAdapterSend("track", command.track);
      return 1;
    case "track.pan_adjust":
      inputAdapterCall("adjustTrackPanByAmount", null, command.track, command.amount);
      return 1;
    case "track.level_adjust":
      inputAdapterCall("adjustTrackLevelByAmount", null, command.track, command.amount);
      return 1;
    case "track.mute_toggle":
      inputAdapterCall("toggleTrackMute", null, command.track);
      return 1;
    case "track.solo_toggle":
      inputAdapterCall("toggleTrackSolo", null, command.track);
      return 1;
    case "edit.split":
      inputAdapterSend("split");
      return 1;
    case "edit.split_grid":
      inputAdapterSend("split_grid", command.gridDenominator || inputAdapterGridDivision());
      return 1;
    case "edit.lift":
      inputAdapterSend("lift");
      return 1;
    case "edit.drop":
      inputAdapterSend("drop");
      return 1;
    case "edit.merge_drop":
      inputAdapterSend("merge_drop");
      return 1;
    case "edit.join":
      inputAdapterSend("join");
      return 1;
    case "edit.normalize_region":
      inputAdapterSend("normalize_region", command.target || 1.0);
      return 1;
    case "edit.reverse_region":
      inputAdapterSend("reverse_region");
      return 1;
    case "edit.bounce":
      inputAdapterSend("bounce");
      return 1;
    case "selection.toggle_region_under_playhead":
      inputAdapterSend("toggle_region_under_playhead");
      return 1;
    case "host.import_dialog":
      inputAdapterCall("triggerImportDialog", null);
      return 1;
  }

  return 0;
}

function inputTrackFromOptions(options) {
  var opts = options || {};
  var track = opts.track !== undefined ? opts.track : activeKeyboardTrack();
  return Math.max(0, Math.min(3, Math.floor(Number(track) || 0)));
}

function inputAdapterGridDivision() {
  return inputAdapterCall("gridDivision", function() {
    return 16;
  });
}

function handleTimelineKey(key, modifiers, modifiers2) {
  return handleInputEvent(inputEvent("press", key, modifiers, modifiers2));
}

function handleTimelineKeyRelease(event) {
  if (event.horizontal !== 0) {
    stopKeyboardSpeedAdjust();
    releaseKeyboardArrow(event.horizontal);
    return 1;
  }
  if (event.vertical !== 0) {
    stopKeyboardSpeedAdjust();
    return 1;
  }
  var releasedTrack = trackNumberForEvent(event);
  if (releasedTrack >= 0) {
    return handleInputTrackChord(releasedTrack, false);
  }
  if (event.letter === "z") {
    return updateKeyboardSlowModifier(false);
  }
  if (!event.isEnter && !event.isTab && !event.isSpace &&
      (event.letter === "q" || event.letter === "w" || event.letter === "e")) {
    return releaseKeyboardLoopModifier(event.letter);
  }
  return 0;
}

function handleTimelineKeyPress(event) {
  var track = activeKeyboardTrack();

  if (event.horizontal !== 0) {
    if (keyboardLoopModifier) {
      keyboardLoopModifierUsed = true;
      emitInputCommand(inputCommand("loop.nudge", {
        target: keyboardLoopNudgeTarget(keyboardLoopModifier),
        direction: event.horizontal,
        gridDenominator: inputAdapterGridDivision()
      }));
      return 1;
    }
    if (track >= 0) {
      if (keyboardScrubDown) {
        stopKeyboardScrub();
      }
      if (event.modifiers.shift) {
        stopKeyboardSpeedAdjust();
        emitInputCommand(inputCommand("track.pan_adjust", { track: track, amount: event.horizontal * 0.01 }));
      } else {
        startInputContinuous("pan", event.horizontal, { track: track });
      }
      return 1;
    }
    if (event.modifiers.shift) {
      if (keyboardScrubDown) {
        stopKeyboardScrub();
      }
      emitInputCommand(inputCommand("navigation.grid_jump", {
        direction: event.horizontal,
        gridDenominator: inputAdapterGridDivision()
      }));
      return 1;
    }
    startInputContinuous("shuttle", event.horizontal, { modifiers: event.modifiers });
    return 1;
  }

  if (event.vertical !== 0) {
    if (track >= 0) {
      if (event.modifiers.shift) {
        stopKeyboardSpeedAdjust();
        emitInputCommand(inputCommand("track.level_adjust", { track: track, amount: event.vertical * 0.01 }));
      } else {
        startInputContinuous("level", event.vertical, { track: track });
      }
    } else if (event.modifiers.shift) {
      stopKeyboardSpeedAdjust();
      emitInputCommand(inputCommand("transport.speed_semitone", { direction: event.vertical }));
    } else {
      startInputContinuous("speed", event.vertical);
    }
    return 1;
  }

  var numberTrack = trackNumberForEvent(event);
  if (numberTrack >= 0) {
    return handleInputTrackChord(numberTrack, true);
  }

  if (event.letter === "z") {
    return updateKeyboardSlowModifier(true);
  }

  if (!event.isEnter && !event.isTab && !event.isSpace &&
      (event.letter === "q" || event.letter === "w" || event.letter === "e")) {
    keyboardLoopModifier = event.letter;
    keyboardLoopModifierUsed = false;
    return 1;
  }

  if (event.modifiers.cmd && event.letter === "i") {
    emitInputCommand(inputCommand("host.import_dialog"));
    return 1;
  }

  if (event.isSpace) {
    emitInputCommand(inputCommand("transport.play_stop"));
    return 1;
  }

  if (event.isTab) {
    emitInputCommand(inputCommand("selection.toggle_region_under_playhead"));
    return 1;
  }

  if (event.isEnter) {
    emitInputCommand(inputCommand(event.modifiers.shift ? "transport.mute_record_toggle" : "transport.record_toggle"));
    return 1;
  }

  if (event.letter === "s") {
    if (track >= 0) {
      emitInputCommand(inputCommand("track.solo_toggle", { track: track }));
    } else if (event.modifiers.shift) {
      emitInputCommand(inputCommand("edit.split_grid", { gridDenominator: inputAdapterGridDivision() }));
    } else {
      emitInputCommand(inputCommand("edit.split"));
    }
    return 1;
  }
  if (event.letter === "m") {
    if (track >= 0) {
      emitInputCommand(inputCommand("track.mute_toggle", { track: track }));
    } else {
      emitInputCommand(inputCommand("edit.merge_drop"));
    }
    return 1;
  }
  if (event.letter === "l") {
    emitInputCommand(inputCommand("edit.lift"));
    return 1;
  }
  if (event.letter === "d") {
    emitInputCommand(inputCommand("edit.drop"));
    return 1;
  }
  if (event.letter === "j") {
    emitInputCommand(inputCommand("edit.join"));
    return 1;
  }
  if (event.letter === "n") {
    emitInputCommand(inputCommand("edit.normalize_region", { target: 1.0 }));
    return 1;
  }
  if (event.letter === "b") {
    emitInputCommand(inputCommand("edit.bounce"));
    return 1;
  }
  if (event.letter === "r") {
    if (event.modifiers.shift) {
      emitInputCommand(inputCommand("edit.reverse_region"));
    } else {
      emitInputCommand(inputCommand("transport.reverse_toggle"));
    }
    return 1;
  }

  return 0;
}

function keyboardLoopNudgeTarget(letter) {
  if (letter === "w") {
    return "start";
  }
  if (letter === "e") {
    return "end";
  }
  return "move";
}

function releaseKeyboardLoopModifier(letter) {
  if (keyboardLoopModifier !== letter) {
    return 0;
  }
  var used = keyboardLoopModifierUsed;
  keyboardLoopModifier = "";
  keyboardLoopModifierUsed = false;
  if (letter === "q" && !used) {
    emitInputCommand(inputCommand("loop.toggle"));
  }
  return 1;
}

function keyboardModifierState(modifiers, modifiers2) {
  var aText = String(modifiers || "").toLowerCase();
  var bText = String(modifiers2 || "").toLowerCase();
  var aNumber = Number(modifiers) || 0;
  var bits = aNumber;
  return {
    value: bits,
    shift: aText.indexOf("shift") >= 0 || bText.indexOf("shift") >= 0 ||
           (bits & KEY_MOD_SHIFT) !== 0 || (bits & 1) !== 0,
    cmd: aText.indexOf("cmd") >= 0 || aText.indexOf("command") >= 0 || aText.indexOf("ctrl") >= 0 ||
         bText.indexOf("cmd") >= 0 || bText.indexOf("command") >= 0 || bText.indexOf("ctrl") >= 0 ||
         (bits & KEY_MOD_CMD) !== 0 || (bits & KEY_MOD_CTRL) !== 0,
    alt: aText.indexOf("alt") >= 0 || aText.indexOf("option") >= 0 ||
         bText.indexOf("alt") >= 0 || bText.indexOf("option") >= 0 ||
         (bits & KEY_MOD_ALT) !== 0 || (bits & 4) !== 0
  };
}

function stopKeyboardScrub() {
  keyboardScrubDown = false;
  keyboardScrubDirection = 0;
  keyboardLeftDown = false;
  keyboardRightDown = false;
  emitInputCommand(inputCommand("navigation.keyboard_shuttle_end"));
}

function startKeyboardEncoderAdjust(kind, track, direction) {
  keyboardEncoderKind = kind;
  keyboardEncoderTrack = Math.max(-1, Math.min(3, Math.floor(Number(track) || 0)));
  keyboardSpeedDirection = direction < 0 ? -1 : 1;
  applyKeyboardEncoderContinuousStep();
  if (keyboardSpeedTask === null) {
    keyboardSpeedTask = inputAdapterCall("createTask", function(fn, owner) {
      if (typeof Task === "function") {
        return new Task(fn, owner);
      }
      return {
        interval: 0,
        repeat: function() {},
        cancel: function() {}
      };
    }, keyboardSpeedTick, this);
  }
  keyboardSpeedTask.interval = 16;
  if (!keyboardSpeedTaskRunning) {
    keyboardSpeedTaskRunning = true;
    keyboardSpeedTask.repeat();
  }
}

function stopKeyboardSpeedAdjust() {
  keyboardSpeedDirection = 0;
  keyboardEncoderKind = "";
  keyboardEncoderTrack = -1;
  if (keyboardSpeedTask !== null) {
    keyboardSpeedTask.cancel();
  }
  keyboardSpeedTaskRunning = false;
}

function keyboardSpeedTick() {
  if (keyboardSpeedDirection === 0) {
    stopKeyboardSpeedAdjust();
    return;
  }
  applyKeyboardEncoderContinuousStep();
}

function applyKeyboardEncoderContinuousStep() {
  if (keyboardEncoderKind === "pan") {
    emitInputCommand(inputCommand("track.pan_adjust", {
      track: keyboardEncoderTrack,
      amount: keyboardSpeedDirection * 0.01
    }));
  } else if (keyboardEncoderKind === "level") {
    emitInputCommand(inputCommand("track.level_adjust", {
      track: keyboardEncoderTrack,
      amount: keyboardSpeedDirection * 0.01
    }));
  } else {
    emitInputCommand(inputCommand("transport.speed_adjust", { direction: keyboardSpeedDirection, step: 0.015 }));
  }
}

function keyboardTransportSpeed(modifiers) {
  return inputAdapterCall("keyboardTransportSpeed", function() {
    return 6.0;
  }, modifiers);
}

function startKeyboardShuttle(direction, modifiers) {
  keyboardScrubDirection = direction;
  keyboardScrubModifiers = modifiers;
  keyboardScrubDown = true;
  emitInputCommand(inputCommand("navigation.keyboard_shuttle_begin", {
    direction: direction,
    speed: keyboardTransportSpeed(modifiers)
  }));
}

function pressKeyboardArrow(direction, modifiers) {
  if (direction < 0) {
    keyboardLeftDown = true;
  } else {
    keyboardRightDown = true;
  }
  keyboardScrubModifiers = keyboardSlowModifierState(modifiers || keyboardModifierState(0, 0));
  if (keyboardScrubDown && keyboardScrubDirection === direction) {
    emitInputCommand(inputCommand("navigation.keyboard_shuttle_begin", {
      direction: direction,
      speed: keyboardTransportSpeed(keyboardScrubModifiers)
    }));
    return;
  }
  startKeyboardShuttle(direction, keyboardScrubModifiers);
}

function releaseKeyboardArrow(releasedDirection) {
  if (releasedDirection < 0) {
    keyboardLeftDown = false;
  } else {
    keyboardRightDown = false;
  }

  if (keyboardLeftDown && !keyboardRightDown) {
    startKeyboardShuttle(-1, keyboardScrubModifiers);
    return;
  }
  if (keyboardRightDown && !keyboardLeftDown) {
    startKeyboardShuttle(1, keyboardScrubModifiers);
    return;
  }
  if (keyboardScrubDown) {
    keyboardScrubDown = false;
    keyboardScrubDirection = 0;
    emitInputCommand(inputCommand("navigation.keyboard_shuttle_end"));
  }
}

function currentKeyboardArrowDirection() {
  if (keyboardLeftDown && !keyboardRightDown) {
    return -1;
  }
  if (keyboardRightDown && !keyboardLeftDown) {
    return 1;
  }
  return keyboardScrubDown ? keyboardScrubDirection : 0;
}

function keyboardSlowModifierState(modifiers, preserveInputSlow) {
  var state = modifiers && typeof modifiers === "object" ? modifiers : keyboardModifierState(modifiers, 0);
  var preserve = preserveInputSlow !== false;
  var slowState = {
    value: state.value || 0,
    shift: !!state.shift,
    cmd: !!state.cmd,
    alt: !!state.alt,
    slow: keyboardSlowDown || (preserve && !!state.slow)
  };
  return slowState;
}

function updateKeyboardSlowModifier(isDown) {
  keyboardSlowDown = Number(isDown) !== 0;
  if (!keyboardScrubDown) {
    return 1;
  }
  var direction = currentKeyboardArrowDirection();
  if (direction === 0) {
    return 1;
  }
  keyboardScrubModifiers = keyboardSlowModifierState(keyboardScrubModifiers, false);
  startKeyboardShuttle(direction, keyboardScrubModifiers);
  return 1;
}

function normalizeKeyEvent(key, modifiers, modifiers2) {
  return {
    key: key,
    code: Number(key),
    fallbackCode: Number(modifiers2),
    text: String(key || "").toLowerCase(),
    modifiers: keyboardModifierState(modifiers, modifiers2),
    horizontal: horizontalArrowDirection(key, modifiers2),
    vertical: verticalArrowDirection(key, modifiers2),
    letter: letterForKey(key),
    isSpace: keyMatchesCodes(key, KEY_SPACE_CODES) || String(key || "").toLowerCase() === "space",
    isTab: keyMatchesCodes(key, KEY_TAB_CODES) || String(key || "").toLowerCase() === "tab",
    isEnter: keyMatchesCodes(key, KEY_ENTER_CODES) || String(key || "").toLowerCase() === "enter" ||
             String(key || "").toLowerCase() === "return"
  };
}

function keyMatchesCodes(key, codes) {
  var code = Number(key);
  for (var i = 0; i < codes.length; i++) {
    if (codes[i] === code) {
      return true;
    }
  }
  return false;
}

function isHorizontalArrowKey(key) {
  return isLeftArrowKey(key) || isRightArrowKey(key);
}

function horizontalArrowDirection(key, fallbackKey) {
  if (isLeftArrowKey(key) || isLeftArrowKey(fallbackKey)) {
    return -1;
  }
  if (isRightArrowKey(key) || isRightArrowKey(fallbackKey)) {
    return 1;
  }
  return 0;
}

function verticalArrowDirection(key, fallbackKey) {
  if (isUpArrowKey(key) || isUpArrowKey(fallbackKey)) {
    return 1;
  }
  if (isDownArrowKey(key) || isDownArrowKey(fallbackKey)) {
    return -1;
  }
  return 0;
}

function isLeftArrowKey(key) {
  var value = String(key).toLowerCase();
  var code = Number(key);
  return value === "left" || value === "arrowleft" || value === "leftarrow" ||
         KEY_LEFT_CODES.indexOf(code) >= 0;
}

function isRightArrowKey(key) {
  var value = String(key).toLowerCase();
  var code = Number(key);
  return value === "right" || value === "arrowright" || value === "rightarrow" ||
         KEY_RIGHT_CODES.indexOf(code) >= 0;
}

function isUpArrowKey(key) {
  var value = String(key).toLowerCase();
  var code = Number(key);
  return value === "up" || value === "arrowup" || value === "uparrow" ||
         KEY_UP_CODES.indexOf(code) >= 0;
}

function isDownArrowKey(key) {
  var value = String(key).toLowerCase();
  var code = Number(key);
  return value === "down" || value === "arrowdown" || value === "downarrow" ||
         KEY_DOWN_CODES.indexOf(code) >= 0;
}

function letterForKey(key) {
  var text = String(key || "").toLowerCase();
  if (text.length === 1 && text >= "a" && text <= "z") {
    return text;
  }
  var code = Number(key);
  for (var letter in KEY_LETTER_CODES) {
    if (KEY_LETTER_CODES[letter] === code) {
      return letter;
    }
  }
  if (code >= 65 && code <= 90) {
    return String.fromCharCode(code + 32);
  }
  if (code >= 97 && code <= 122) {
    return String.fromCharCode(code);
  }
  return "";
}

function trackNumberForEvent(event) {
  var text = event.text;
  if (typeof event.key === "string" && text.length === 1 && text >= "1" && text <= "4") {
    return Number(text) - 1;
  }
  var code = event.code;
  for (var track = 0; track < 4; track++) {
    if (KEY_DIGIT_CODES[track + 1] === code) {
      return track;
    }
  }
  return -1;
}

function activeKeyboardTrack() {
  if (keyboardTrackPrefix >= 0) {
    return keyboardTrackPrefix;
  }
  for (var i = 0; i < keyboardTrackHeld.length; i++) {
    if (keyboardTrackHeld[i] >= 0) {
      return i;
    }
  }
  return -1;
}

function anyTrackKeyHeld() {
  for (var i = 0; i < keyboardTrackHeld.length; i++) {
    if (keyboardTrackHeld[i] >= 0) {
      return true;
    }
  }
  return false;
}

configureInputAdapterHost({
  handleCommand: handleMaxInputCommand,
  gridDivision: function() {
    return currentGridDivision;
  },
  keyboardTransportSpeed: function(modifiers) {
    var state = modifiers && typeof modifiers === "object" ? modifiers : keyboardModifierState(modifiers, 0);
    if (state.slow) {
      return 1.0;
    }
    if (state.alt) {
      return 1.0;
    }
    if (state.cmd) {
      return 12.0;
    }
    return 6.0;
  },
  createTask: function(fn, owner) {
    return new Task(fn, owner);
  }
});
var playheadHitPixels = 7;
var colors = {
  bg: [0.0, 0.0, 0.0, 1],
  panel: [0.08, 0.075, 0.065, 1],
  lane: [0.12, 0.105, 0.09, 1],
  laneActive: [0.16, 0.16, 0.16, 1],
  label: [0.78, 0.78, 0.70, 1],
  labelDim: [0.42, 0.46, 0.50, 1],
  cream: [0.80, 0.80, 0.72, 1],
  take: [0.73, 0.74, 0.67, 1],
  takeSelected: [0.73, 0.74, 0.67, 1],
  takeMuted: [0.635, 0.639, 0.647, 1],
  takeStroke: [0.73, 0.74, 0.67, 0],
  selectedStroke: [0.98, 0.36, 0.20, 1],
  waveform: [0.0, 0.0, 0.0, 1],
  loop: [0.98, 0.36, 0.20, 1],
  grid: [0.62, 0.62, 0.62, 1],
  playhead: [0.62, 0.62, 0.62, 1],
  resampleOutline: [0.62, 0.62, 0.62, 1],
  sourceHead: [1.0, 0.78, 0.12, 1],
  machineA: [0.30, 0.62, 0.95, 1],
  machineB: [0.25, 0.74, 0.48, 1],
  transferTarget: [0.98, 0.36, 0.20, 1],
  transferSource: [0.28, 0.58, 0.95, 1],
  sourceArm: [1.0, 0.78, 0.12, 1]
};

function transport(playhead, track, selected, playing, recording, direction, speed, count, recordMode, desiredSpeed) {
  playheadSample = Number(playhead) || 0;
  activeTrack = Number(track) || 0;
  transportPlaying = Number(playing) !== 0;
  transportRecording = Number(recording) !== 0;
  var incomingRecordMode = Number(recordMode);
  transportRecordMode = transportRecording ? Math.max(0, Math.floor(isFinite(incomingRecordMode) ? incomingRecordMode : 1)) : 0;
  transportDirection = Number(direction) < 0 ? -1 : 1;
  transportActualSpeed = Math.max(0, Number(speed) || 0);
  transportSpeed = Math.max(0.01, Number(desiredSpeed) || Number(speed) || 1);
  syncTransportControls();
  if (Number(recording) === 0) {
    recordingPreview = null;
  }
  mgraphics.redraw();
}

function snapshot_begin() {
  takes = [];
  waveforms = {};
  waveformViews = {};
}

function take(id, tapeId, track, start, length, sourceId, sourceStart, sourceLength, selected) {
  takes.push({
    id: Number(id) || 0,
    track: Number(track) || 0,
    start: Number(start) || 0,
    length: Math.max(0, Number(length) || 0),
    selected: Number(selected) !== 0
  });
  mgraphics.redraw();
}

function waveform(id, count) {
  var takeId = Number(id) || 0;
  var binCount = Math.max(0, Number(count) || 0);
  var peaks = [];
  for (var i = 0; i < binCount; i++) {
    peaks.push(Math.max(0, Math.min(1, Number(arguments[2 + i]) || 0)));
  }
  if (takeId > 0) {
    waveforms[takeId] = peaks;
  }
  mgraphics.redraw();
}

function waveform_view(id, start, length, count) {
  var takeId = Number(id) || 0;
  var binCount = Math.max(0, Number(count) || 0);
  var peaks = [];
  for (var i = 0; i < binCount; i++) {
    peaks.push(Math.max(0, Math.min(1, Number(arguments[4 + i]) || 0)));
  }
  if (takeId > 0 && binCount > 0) {
    waveformViews[takeId] = {
      start: Number(start) || 0,
      length: Math.max(1, Number(length) || 1),
      peaks: peaks
    };
  }
  mgraphics.redraw();
}

function recording(track, start, length, count) {
  var binCount = Math.max(0, Number(count) || 0);
  var peaks = [];
  for (var i = 0; i < binCount; i++) {
    peaks.push(Math.max(0, Math.min(1, Number(arguments[4 + i]) || 0)));
  }
  recordingPreview = {
    id: -1,
    track: Number(track) || 0,
    start: Number(start) || 0,
    length: Math.max(0, Number(length) || 0),
    selected: false,
    waveform: peaks
  };
  autoFitRecordingPreview(recordingPreview);
  mgraphics.redraw();
}

function snapshot_done() {
  requestVisibleWaveforms();
  mgraphics.redraw();
}

function loop(enabled, start, end) {
  loopEnabled = Number(enabled) !== 0;
  loopStartSample = Math.max(0, Number(start) || 0);
  loopEndSample = Math.max(loopStartSample, Number(end) || 0);
  mgraphics.redraw();
}
function dual(enabled, activeMachineId) {
  dualEnabled = Number(enabled) !== 0;
  var key = String(activeMachineId || "").toUpperCase();
  if (key === "A" || key === "B") {
    activeMachineKey = key;
  }
  syncUiControl("dual-enable-live", dualEnabled ? 1 : 0);
  mgraphics.redraw();
}
function dual_drift(enabled, sourceMachineId, targetMachineId, offsetSamples, offsetMs) {
  var sourceKey = String(sourceMachineId || "").toUpperCase();
  var targetKey = String(targetMachineId || "").toUpperCase();
  var sampleOffset = parseInt(Number(offsetSamples) || 0, 10) || 0;
  dualDrift = {
    enabled: Number(enabled) !== 0,
    sourceMachineKey: sourceKey === "B" ? "B" : "A",
    targetMachineKey: targetKey === "A" ? "A" : "B",
    offsetSamples: sampleOffset,
    offsetMs: Number(offsetMs) || 0
  };
  syncDualDriftControls();
  mgraphics.redraw();
}

function phase() {
  // Compatibility shim for older installed externals that may still emit the
  // removed diagnostic Phase Process snapshot message.
}

function phase_print_view(sourceMachineId, destinationMachineId, waveform, valueAMs, valueBMs, cycleMs, depth, active, elapsedMs, readSample, writeSample) {
  var sourceKey = String(sourceMachineId || "").toUpperCase();
  var destinationKey = String(destinationMachineId || "").toUpperCase();
  var shape = String(waveform || "triangle").toLowerCase();
  var isActive = Number(active) !== 0;
  var startedAtMs = phasePrintView.startedAtMs || 0;
  if (isActive && !phasePrintView.active) {
    startedAtMs = (new Date()).getTime();
  }
  phasePrintView = {
    sourceMachineKey: sourceKey === "B" ? "B" : "A",
    destinationMachineKey: destinationKey === "A" ? "A" : "B",
    waveform: shape,
    valueAMs: Number(valueAMs) || 0,
    valueBMs: Number(valueBMs) || 0,
    cycleMs: Math.max(1, Number(cycleMs) || 1),
    depth: Math.max(0, Math.min(1, Number(depth) || 0)),
    active: isActive,
    elapsedMs: Math.max(0, Number(elapsedMs) || 0),
    startedAtMs: startedAtMs,
    readSample: Number(readSample) || 0,
    writeSample: Number(writeSample) || 0
  };
  mgraphics.redraw();
}
function live_phase(enabled, assignment, target, waveform, valueA, valueB, cycleMs, depth, cycleSamples, syncMode, rate) {
  var assign = String(assignment || "normal");
  var phaseTarget = String(target || "read_speed");
  var sync = String(syncMode || "free").toLowerCase();
  livePhase = {
    enabled: Number(enabled) !== 0,
    assignment: assign,
    target: phaseTarget,
    waveform: String(waveform || "triangle"),
    valueA: Number(valueA) || 0,
    valueB: Number(valueB) || 0,
    cycleMs: Math.max(1, Number(cycleMs) || 1),
    depth: Math.max(0, Math.min(1, Number(depth) || 0)),
    cycleSamples: Math.max(1, Number(cycleSamples) || 1),
    syncMode: sync === "loop" ? "loop" : "free",
    rate: Math.max(0.01, Number(rate) || 0.125)
  };
  syncLivePhaseControls();
  mgraphics.redraw();
}
function resample_runtime(active, targetTrack, targetMachineId, sourceMask, sourceMachineId, writeSample, readSample, readSpeed, readDirection, phaseAssigned, replaceOverlap, elapsedSamples, capturing) {
  var targetKey = String(targetMachineId || "").toUpperCase();
  var sourceKey = String(sourceMachineId || "").toUpperCase();
  resampleRuntime = {
    active: Number(active) !== 0,
    targetTrack: Math.max(-1, Math.floor(Number(targetTrack) || 0)),
    targetMachineKey: targetKey === "A" || targetKey === "B" ? targetKey : "",
    sourceMask: Math.max(0, Math.floor(Number(sourceMask) || 0)),
    sourceMachineKey: sourceKey === "A" || sourceKey === "B" ? sourceKey : "",
    writeSample: Number(writeSample) || 0,
    readSample: Number(readSample) || 0,
    readSpeed: Number(readSpeed) || 0,
    readDirection: Number(readDirection) < 0 ? -1 : 1,
    phaseAssigned: Number(phaseAssigned) !== 0,
    replaceOverlap: Number(replaceOverlap) !== 0,
    elapsedSamples: Math.max(0, Number(elapsedSamples) || 0),
    capturing: Number(capturing) !== 0
  };
  syncUiControl("resample-live", resampleRuntime.active ? 1 : 0);
  syncTransportControls();
  mgraphics.redraw();
}
function analog_modules(color, transportPhysics, wowFlutter, generationLoss, noiseWear, wowFlutterSeed, noiseWearSeed) {
  analogModules = {
    color: Number(color) !== 0,
    transportPhysics: Number(transportPhysics) !== 0,
    wowFlutter: Number(wowFlutter) !== 0,
    generationLoss: Number(generationLoss) !== 0,
    noiseWear: Number(noiseWear) !== 0,
    wowFlutterSeed: Math.max(0, Math.floor(Number(wowFlutterSeed) || 0)),
    noiseWearSeed: Math.max(0, Math.floor(Number(noiseWearSeed) || 0))
  };
  syncUiControl("analog-color-live", analogModules.color ? 1 : 0);
  syncUiControl("analog-transport-live", analogModules.transportPhysics ? 1 : 0);
  syncUiControl("analog-wow-flutter-live", analogModules.wowFlutter ? 1 : 0);
  syncUiControl("analog-generation-live", analogModules.generationLoss ? 1 : 0);
  syncUiControl("analog-noise-wear-live", analogModules.noiseWear ? 1 : 0);
}
function machine(id, playhead, playing, direction, speed, machineLoopEnabled, loopStart, loopEnd, trackA, trackB) {
  var key = String(id || "").toUpperCase();
  if (key !== "A" && key !== "B") {
    return;
  }
  machines[key] = {
    playheadSample: Number(playhead) || 0,
    isPlaying: Number(playing) !== 0,
    direction: Number(direction) < 0 ? -1 : 1,
    speed: Math.max(0, Number(speed) || 0),
    loopEnabled: Number(machineLoopEnabled) !== 0,
    loopStartSample: Math.max(0, Number(loopStart) || 0),
    loopEndSample: Math.max(0, Number(loopEnd) || 0),
    tracks: [Math.max(0, Math.floor(Number(trackA) || 0)), Math.max(0, Math.floor(Number(trackB) || 0))]
  };
  syncMachineControls(key);
  mgraphics.redraw();
}
function grid(bpm, beatsPerBar, beatUnit, mode) {
  gridBpm = Math.max(1, Number(bpm) || 120);
  gridBeatsPerBar = Math.max(1, Math.floor(Number(beatsPerBar) || 4));
  gridBeatUnit = Math.max(1, Math.floor(Number(beatUnit) || 4));
  gridMode = Math.max(0, Math.min(2, Math.floor(Number(mode) || 0)));
  mgraphics.redraw();
}

function grid_division(denominator) {
  currentGridDivision = Math.max(1, Math.floor(Number(denominator) || 16));
  syncUiControl("grid_division_dial", gridDivisionDialIndex(currentGridDivision));
}
function transfer(mode, target, sourceMask, phase, sourceTracksSelectable, active) {
  transferMode = Number(mode) || 0;
  transferTargetTrack = Number(target) || 0;
  transferSourceMask = Number(sourceMask) || 0;
  transferPhase = Number(phase) || 0;
  transferSourceTracksSelectable = Number(sourceTracksSelectable) !== 0;
  transferActive = Number(active) !== 0;
  mgraphics.redraw();
}
function undo() {}
function clipboard() {}
function mixer(track, level, pan, mute, solo) {
  var index = Math.max(0, Math.min(3, Math.floor(Number(track) || 0)));
  trackMixers[index] = {
    level: Math.max(0, Number(level) || 0),
    pan: Math.max(-1, Math.min(1, Number(pan) || 0)),
    mute: Number(mute) !== 0,
    solo: Number(solo) !== 0
  };
  syncMixerControls(index);
  mgraphics.redraw();
}

function onclick(x, y) {
  claimKeyboardFocus();
  var metrics = layoutMetrics();
  if (dualEnabled) {
    var machineLoopToggle = machineLoopToggleAtPoint(x, y, metrics);
    if (machineLoopToggle) {
      toggleMachineLoop(machineLoopToggle);
      return;
    }

    var machineLoopBar = machineLoopBarAtPoint(x, y, metrics);
    if (machineLoopBar) {
      startMachineLoopDrag(machineLoopBar, x, metrics);
      return;
    }
  }

  if (isLoopTogglePoint(x, y, metrics)) {
    toggleLoop();
    return;
  }

  if (isLoopPoint(x, y, metrics)) {
    startLoopDrag(x, metrics);
    return;
  }

  if (resampleReadHeadAtPoint(x, y, metrics)) {
    resampleScrubDown = true;
    scrubResampleFromX(x, metrics);
    return;
  }

  if (dualEnabled) {
    var hitMachine = machinePlayheadAtPoint(x, y, metrics);
    if (hitMachine) {
      machineScrubKey = hitMachine;
      seekMachineFromX(hitMachine, x, y, metrics);
      return;
    }
  }

  if (isPlayheadPoint(x, y, metrics)) {
    scrubDown = true;
    selectTrackAtY(y, metrics);
    seekFromX(x, metrics, true);
    return;
  }

  if (resampleRuntime.active && resampleRuntime.capturing && isTimelinePoint(x, y, metrics) && isResampleSourceLaneAtPoint(y, metrics)) {
    resampleScrubDown = true;
    scrubResampleFromX(x, metrics);
    return;
  }

  var take = takeAtPoint(x, y, metrics);
  if (take) {
    var takeId = take.id;
    outlet(0, "take_click", takeId);
    regionDragPending = true;
    regionDragPendingToggleOff = false;
    regionDragTakeId = takeId;
    regionDragActive = false;
    regionDragStartX = x;
    regionDragStartSample = sampleFromX(x, metrics);
    regionDragLastDelta = 0;
    return;
  }

  if (x >= metrics.pad && x < metrics.timelineX && y >= metrics.lanesY && y <= metrics.height - metrics.pad) {
    var lane = trackAtY(y, metrics);
    if (lane >= 0 && lane < 4) {
      outlet(0, "track", lane);
    }
    return;
  }

  if (isTimelinePoint(x, y, metrics)) {
    if (resampleRuntime.active && resampleRuntime.capturing && isResampleSourceLaneAtPoint(y, metrics)) {
      resampleScrubDown = true;
      scrubResampleFromX(x, metrics);
      return;
    }
    if (dualEnabled) {
      var timelineMachine = machineAtTimelinePoint(y, metrics);
      if (timelineMachine) {
        machineScrubKey = timelineMachine;
        seekMachineFromX(timelineMachine, x, y, metrics);
        return;
      }
    }
    scrubDown = true;
    selectTrackAtY(y, metrics);
    seekFromX(x, metrics, true);
  }
}

function ondrag(x, y, button) {
  claimKeyboardFocus();
  var metrics = layoutMetrics();
  if (button === 0) {
    endRegionDrag();
    endLoopDrag();
    endScrub();
    return;
  }

  if (regionDragPending || regionDragActive) {
    updateRegionDrag(x, metrics);
    return;
  }

  if (loopDragActive) {
    updateLoopDrag(x, metrics);
    return;
  }

  if (machineScrubKey) {
    seekMachineFromX(machineScrubKey, x, y, metrics);
    return;
  }

  if (resampleScrubDown) {
    scrubResampleFromX(x, metrics);
    return;
  }

  if (scrubDown) {
    selectTrackAtY(y, metrics);
    seekFromX(x, metrics, true);
    return;
  }

  if (isTimelinePoint(x, y, metrics)) {
    if (resampleRuntime.active && resampleRuntime.capturing && isResampleSourceLaneAtPoint(y, metrics)) {
      resampleScrubDown = true;
      scrubResampleFromX(x, metrics);
      return;
    }
    if (dualEnabled) {
      var dragMachine = machineAtTimelinePoint(y, metrics);
      if (dragMachine) {
        machineScrubKey = dragMachine;
        seekMachineFromX(dragMachine, x, y, metrics);
        return;
      }
    }
    scrubDown = true;
    selectTrackAtY(y, metrics);
    seekFromX(x, metrics, true);
  }
}

function onkeydown(key, textcharacter, updown, mod1, shift, caps, opt, mod2) {
  if (arguments.length >= 8) {
    return handleNativeKeydown(key, textcharacter, mod1, shift, opt, mod2);
  }
  return handleTimelineKey(key, textcharacter, updown);
}

function keydown(key, modifiers, modifiers2) {
  return handleTimelineKey(key, modifiers, modifiers2);
}

function timeline_key(key, modifiers, modifiers2) {
  return handleTimelineKey(key, modifiers, modifiers2);
}

function onkeyup(key) {
  return handleInputEvent(inputEvent("release", key, 0, 0));
}

function keyup(key) {
  return onkeyup(key);
}

function timeline_keyup(key) {
  return onkeyup(key);
}

function loadbang() {
}

function handleNativeKeydown(keycode, textcharacter, mod1, shift, opt, mod2) {
  var modifiers = nativeModifierBits(mod1, shift, opt, mod2);
  if (textcharacter === "q" || textcharacter === "Q" ||
      textcharacter === "w" || textcharacter === "W" ||
      textcharacter === "e" || textcharacter === "E") {
    return handleTimelineKey(textcharacter, modifiers, keycode) ? 1 : 0;
  }
  var handled = handleTimelineKey(keycode, modifiers, keycode);
  if (!handled && textcharacter) {
    handled = handleTimelineKey(textcharacter, modifiers, keycode);
  }
  return handled ? 1 : 0;
}

function handleMaxInputCommand(command) {
  if (!command || !command.type) {
    return 0;
  }
  switch (command.type) {
    case "transport.play_stop":
      sendInputAdapterOutlet([transportPlaying || transportRecording || dualMachinesPlaying() ? "stop" : "play"]);
      return 1;
    case "transport.record_toggle":
      sendInputAdapterOutlet(["record"]);
      return 1;
    case "transport.mute_record_toggle":
      sendInputAdapterOutlet(["mute_record"]);
      return 1;
    case "transport.reverse_toggle":
      if (resampleRuntime.active) {
        resampleRuntime.readDirection = resampleRuntime.readDirection < 0 ? 1 : -1;
        syncTransportControls();
        sendInputAdapterOutlet(["reverse", resampleRuntime.readDirection < 0 ? 1 : 0]);
        return 1;
      }
      transportDirection = transportDirection > 0 ? -1 : 1;
      syncTransportControls();
      sendInputAdapterOutlet(["reverse", transportDirection < 0 ? 1 : 0]);
      return 1;
    case "transport.speed_adjust":
      adjustTransportSpeed(command.direction, command.step);
      return 1;
    case "transport.speed_semitone":
      adjustTransportSpeedSemitone(command.direction);
      return 1;
    case "navigation.grid_jump":
      sendInputAdapterOutlet(["jump_grid", command.direction, command.gridDenominator || currentGridDivision]);
      return 1;
    case "loop.toggle":
      sendInputAdapterOutlet(["loop_toggle"]);
      return 1;
    case "loop.nudge":
      sendInputAdapterOutlet(["loop_nudge", command.target || "move", command.direction, command.gridDenominator || currentGridDivision]);
      return 1;
    case "navigation.keyboard_shuttle_begin":
      sendInputAdapterOutlet(["keyboard_shuttle", command.direction, command.speed || 1.0]);
      return 1;
    case "navigation.keyboard_shuttle_end":
      sendInputAdapterOutlet(["keyboard_shuttle_end"]);
      return 1;
    case "track.select":
      sendInputAdapterOutlet(["track", command.track]);
      return 1;
    case "track.pan_adjust":
      adjustTrackPanByAmount(command.track, command.amount);
      return 1;
    case "track.level_adjust":
      adjustTrackLevelByAmount(command.track, command.amount);
      return 1;
    case "track.mute_toggle":
      toggleTrackMute(command.track);
      return 1;
    case "track.solo_toggle":
      toggleTrackSolo(command.track);
      return 1;
    case "edit.split":
      sendInputAdapterOutlet(["split"]);
      return 1;
    case "edit.split_grid":
      sendInputAdapterOutlet(["split_grid", command.gridDenominator || currentGridDivision]);
      return 1;
    case "edit.lift":
      sendInputAdapterOutlet(["lift"]);
      return 1;
    case "edit.drop":
      sendInputAdapterOutlet(["drop"]);
      return 1;
    case "edit.merge_drop":
      sendInputAdapterOutlet(["merge_drop"]);
      return 1;
    case "edit.join":
      sendInputAdapterOutlet(["join"]);
      return 1;
    case "edit.normalize_region":
      sendInputAdapterOutlet(["normalize_region", command.target || 1.0]);
      return 1;
    case "edit.reverse_region":
      sendInputAdapterOutlet(["reverse_region"]);
      return 1;
    case "edit.bounce":
      sendInputAdapterOutlet(["bounce"]);
      return 1;
    case "selection.toggle_region_under_playhead":
      sendInputAdapterOutlet(["toggle_region_under_playhead"]);
      return 1;
    case "host.import_dialog":
      triggerImportDialog();
      return 1;
  }
  return 0;
}

function adjustTransportSpeed(direction, step) {
  var amount = Number(step) > 0 ? Number(step) : 0.125;
  if (resampleRuntime.active) {
    var resampleNext = Math.max(0, Math.min(4, resampleRuntime.readSpeed + direction * amount));
    resampleRuntime.readSpeed = resampleNext;
    syncTransportControls();
    outlet(0, "resample_read_speed", resampleNext);
    return;
  }
  var next = Math.max(0.125, Math.min(4, transportSpeed + direction * amount));
  transportSpeed = next;
  syncTransportControls();
  outlet(0, "speed", next);
}

function adjustTransportSpeedSemitone(direction) {
  var ratio = Math.pow(2, 1 / 12);
  if (resampleRuntime.active) {
    var current = Math.max(0, Number(resampleRuntime.readSpeed) || 0);
    var resampleNext = direction > 0 ? current * ratio : current / ratio;
    resampleRuntime.readSpeed = Math.max(0, Math.min(4, resampleNext));
    syncTransportControls();
    outlet(0, "resample_read_speed", resampleRuntime.readSpeed);
    return;
  }
  var next = direction > 0 ? transportSpeed * ratio : transportSpeed / ratio;
  transportSpeed = Math.max(0.125, Math.min(4, next));
  syncTransportControls();
  outlet(0, "speed", transportSpeed);
}

function adjustTransportSpeedFine(direction) {
  var ratio = Math.pow(2, 1 / 48);
  if (resampleRuntime.active) {
    var current = Math.max(0, Number(resampleRuntime.readSpeed) || 0);
    var resampleNext = direction > 0 ? current * ratio : current / ratio;
    resampleRuntime.readSpeed = Math.max(0, Math.min(4, resampleNext));
    syncTransportControls();
    outlet(0, "resample_read_speed", resampleRuntime.readSpeed);
    return;
  }
  var next = direction > 0 ? transportSpeed * ratio : transportSpeed / ratio;
  transportSpeed = Math.max(0.125, Math.min(4, next));
  syncTransportControls();
  outlet(0, "speed", transportSpeed);
}

function syncTransportControls() {
  var displayDirection = resampleRuntime.active ? resampleRuntime.readDirection : transportDirection;
  var displaySpeed = resampleRuntime.active ? resampleRuntime.readSpeed : transportSpeed;
  syncUiControl("reverse-live", displayDirection < 0 ? 1 : 0);
  syncUiControl("reverse-toggle", displayDirection < 0 ? 1 : 0);
  syncUiControl("play-live", transportPlaying || dualMachinesPlaying() ? 1 : 0);
  syncUiControl("stop-live", 0);
  syncUiControl("rec-start-live", transportRecording && transportRecordMode === 1 ? 1 : 0);
  syncUiControl("mute-record-live", transportRecording && transportRecordMode === 2 ? 1 : 0);
  syncUiControl("speed_offset", speedOffsetFromSpeed(displaySpeed));
}

function dualMachinesPlaying() {
  return dualEnabled && ((machines.A && machines.A.isPlaying) || (machines.B && machines.B.isPlaying));
}

function syncMachineControls(key) {
  var machine = machines[key];
  if (!machine) {
    return;
  }
  var prefix = key === "A" ? "dual-a" : "dual-b";
  syncUiControl(prefix + "-play-live", machine.isPlaying ? 1 : 0);
  syncUiControl(prefix + "-rev-live", machine.direction < 0 ? 1 : 0);
  syncUiControl(prefix + "-speed-dial", speedOffsetFromSpeed(machine.speed));
}

function syncDualDriftControls() {
  var aMs = 0;
  var bMs = 0;
  if (dualDrift.enabled && dualDrift.sourceMachineKey === "A" && dualDrift.targetMachineKey === "B") {
    bMs = dualDrift.offsetMs;
  } else if (dualDrift.enabled && dualDrift.sourceMachineKey === "B" && dualDrift.targetMachineKey === "A") {
    aMs = dualDrift.offsetMs;
  }
  syncUiControl("dual-drift-a-ms-dial", aMs);
  syncUiControl("dual-drift-b-ms-dial", bMs);
}

function syncLivePhaseControls() {
  syncUiControl("phase-enable-live", livePhase.enabled ? 1 : 0);
  syncUiControl("phase-print-value-a-live", livePhase.valueA);
  syncUiControl("phase-print-value-b-live", livePhase.valueB);
  syncUiControl("phase-print-cycle-live", livePhase.rate);
}

function gridDivisionDialIndex(denominator) {
  var value = Math.max(1, Math.floor(Number(denominator) || 16));
  var index = Math.round(Math.log(value) / Math.log(2));
  return Math.max(0, Math.min(12, index));
}

function registerUiControl(name, owner, kind) {
  uiControlRegistry[name] = { owner: owner, kind: kind || "stateful" };
}

function syncUiControl(name, value) {
  if (!uiControlRegistry[name]) {
    return;
  }
  setPatcherControl(name, value);
}

function speedOffsetFromSpeed(speed) {
  var value = Math.max(0.125, Math.min(4, Number(speed) || 1));
  if (value < 1) {
    return Math.max(-100, Math.min(0, ((value - 1) / 0.75) * 100));
  }
  return Math.max(0, Math.min(100, ((value - 1) / 3) * 100));
}

function setPatcherControl(name, value) {
  var numeric = Math.round((Number(value) || 0) * 1000000) / 1000000;
  if (uiControlValues[name] === numeric) {
    return;
  }
  uiControlValues[name] = numeric;
  try {
    var control = this.patcher.getnamed(name);
    if (control) {
      control.message("set", numeric);
    }
  } catch (err) {
  }
}

function triggerImportDialog() {
  try {
    var dialog = this.patcher.getnamed("import-dialog");
    if (dialog) {
      dialog.message("bang");
      return;
    }
  } catch (err) {
  }
}

function claimKeyboardFocus() {
}

function onmouseup() {
  endRegionDrag();
  endLoopDrag();
  endScrub();
}

function onwheel(x, y, scrollx, scrolly) {
  var metrics = layoutMetrics();
  if (!isTimelineOrLoopPoint(x, y, metrics)) {
    return;
  }

  var sx = Number(scrollx) || 0;
  var sy = Number(scrolly) || 0;
  var absX = Math.abs(sx);
  var absY = Math.abs(sy);

  if (absX >= absY && absX > 0) {
    panView(-sx * viewLengthSamples * 0.07);
  } else if (absY > 0) {
    zoomView(x, metrics, Math.exp(-sy * 0.05));
  }

  mgraphics.redraw();
}

function endRegionDrag() {
  var wasActive = regionDragActive;
  var releasedTakeId = regionDragTakeId;
  regionDragActive = false;
  regionDragPending = false;
  regionDragPendingToggleOff = false;
  regionDragTakeId = 0;
  regionDragLastDelta = 0;
  if (wasActive) {
    outlet(0, "slide_end");
  }
  if (releasedTakeId > 0) {
    outlet(0, "take_release", releasedTakeId, wasActive ? 1 : 0);
  }
}

function endLoopDrag() {
  if (!loopDragActive) {
    return;
  }
  loopDragActive = false;
  loopDragMode = "";
  loopDragMachineKey = "";
  outlet(0, "loop_edit_end");
}

function endScrub() {
  if (resampleScrubDown) {
    resampleScrubDown = false;
    outlet(0, "scrub_end");
    return;
  }
  if (machineScrubKey) {
    machineScrubKey = "";
    outlet(0, "scrub_end");
    return;
  }
  if (!scrubDown) {
    return;
  }
  scrubDown = false;
  outlet(0, "scrub_end");
}

function isTimelinePoint(x, y, metrics) {
  return x >= metrics.timelineX && x <= metrics.timelineX + metrics.timelineW && y >= metrics.lanesY && y <= metrics.height - metrics.pad;
}

function isTimelineOrLoopPoint(x, y, metrics) {
  return x >= metrics.timelineX && x <= metrics.timelineX + metrics.timelineW && y >= metrics.pad && y <= metrics.height - metrics.pad;
}

function isLoopPoint(x, y, metrics) {
  return x >= metrics.timelineX && x <= metrics.timelineX + metrics.timelineW && y >= metrics.pad && y <= metrics.pad + metrics.loopBarHeight;
}

function isLoopTogglePoint(x, y, metrics) {
  return x >= metrics.pad && x < metrics.timelineX - 4 && y >= metrics.pad && y <= metrics.pad + metrics.loopBarHeight;
}

function machineLoopBarAtPoint(x, y, metrics) {
  if (x < metrics.timelineX || x > metrics.timelineX + metrics.timelineW) {
    return "";
  }
  if (y >= metrics.machineBarA.y && y <= metrics.machineBarA.y + metrics.machineBarA.h) {
    return "A";
  }
  if (y >= metrics.machineBarB.y && y <= metrics.machineBarB.y + metrics.machineBarB.h) {
    return "B";
  }
  return "";
}

function machineLoopToggleAtPoint(x, y, metrics) {
  if (x < metrics.pad || x >= metrics.timelineX - 4) {
    return "";
  }
  if (y >= metrics.machineBarA.y && y <= metrics.machineBarA.y + metrics.machineBarA.h) {
    return "A";
  }
  if (y >= metrics.machineBarB.y && y <= metrics.machineBarB.y + metrics.machineBarB.h) {
    return "B";
  }
  return "";
}

function isPlayheadPoint(x, y, metrics) {
  if (dualEnabled) {
    return false;
  }
  if (!isTimelinePoint(x, y, metrics)) {
    return false;
  }
  if (playheadSample < viewStartSample || playheadSample > viewEndSample) {
    return false;
  }
  return Math.abs(x - xFromSample(playheadSample, metrics)) <= playheadHitPixels;
}

function resampleReadHeadAtPoint(x, y, metrics) {
  if (!resampleRuntime.active || !resampleRuntime.capturing || !isTimelinePoint(x, y, metrics)) {
    return false;
  }
  if (!isResampleSourceLaneAtPoint(y, metrics)) {
    return false;
  }
  if (resampleRuntime.readSample < viewStartSample || resampleRuntime.readSample > viewEndSample) {
    return false;
  }
  return Math.abs(x - xFromSample(resampleRuntime.readSample, metrics)) <= Math.max(18, playheadHitPixels);
}

function isResampleSourceLaneAtPoint(y, metrics) {
  var lane = trackAtY(y, metrics);
  return lane >= 0 && (resampleSourceMask() & (1 << lane)) !== 0;
}

function toggleLoop() {
  outlet(0, "loop_toggle");
}

function toggleMachineLoop(key) {
  outlet(0, "machine_loop_toggle", key);
}

function takeAtPoint(x, y, metrics) {
  for (var i = takes.length - 1; i >= 0; i--) {
    var rect = takeRect(takes[i], metrics);
    if (x >= rect.x && x <= rect.x + rect.w && y >= rect.y && y <= rect.y + rect.h) {
      return takes[i];
    }
  }
  return null;
}

function seekFromX(x, metrics, scrub) {
  var sample = scrub ? sampleFromXExact(x, metrics) : sampleFromX(x, metrics);
  outlet(0, scrub ? "scrub" : "seek", sample);
}

function scrubResampleFromX(x, metrics) {
  outlet(0, "scrub", sampleFromXExact(x, metrics));
}

function selectTrackAtY(y, metrics) {
  var lane = trackAtY(y, metrics);
  if (lane >= 0 && lane < 4 && activeTrack !== lane) {
    outlet(0, "track", lane);
  }
}

function defaultTrackForMachine(key) {
  var tracks = machineTracks(key);
  return tracks.length > 0 ? tracks[0] : 0;
}

function machineTracks(key) {
  var machineState = machines[key] || {};
  if (machineState.tracks && machineState.tracks.length >= 2) {
    return machineState.tracks;
  }
  return key === "B" ? [2, 3] : [0, 1];
}

function machineKeyForTrack(track) {
  var machineKeys = ["A", "B"];
  for (var i = 0; i < machineKeys.length; i++) {
    var key = machineKeys[i];
    var tracks = machineTracks(key);
    if (track === tracks[0] || track === tracks[1]) {
      return key;
    }
  }
  return "";
}

function machineColor(key) {
  return key === "B" ? colors.machineB : colors.machineA;
}

function activeTrackForMachinePoint(key, y, metrics) {
  var lane = trackAtY(y, metrics);
  var tracks = machineTracks(key);
  if (lane === tracks[0] || lane === tracks[1]) {
    return lane;
  }
  return defaultTrackForMachine(key);
}

function seekMachineFromX(key, x, y, metrics) {
  var sample = sampleFromX(x, metrics);
  if (!machines[key]) {
    return;
  }
  var track = activeTrackForMachinePoint(key, y, metrics);
  if (activeTrack !== track) {
    outlet(0, "track", track);
  }
  outlet(0, "machine_seek", key, sample);
}

function machineAtTimelinePoint(y, metrics) {
  if (dualEnabled) {
    if (y >= metrics.machineBarA.y && y <= metrics.machineBarA.y + metrics.machineBarA.h) {
      return "A";
    }
    if (y >= metrics.machineBarB.y && y <= metrics.machineBarB.y + metrics.machineBarB.h) {
      return "B";
    }
  }
  var lane = trackAtY(y, metrics);
  return machineKeyForTrack(lane);
}

function trackAtY(y, metrics) {
  for (var lane = 0; lane < metrics.lanes; lane++) {
    var laneY = laneYForTrack(lane, metrics);
    if (y >= laneY && y <= laneY + metrics.laneHeight) {
      return lane;
    }
  }
  return -1;
}

function machinePlayheadAtPoint(x, y, metrics) {
  if (!isTimelinePoint(x, y, metrics)) {
    return "";
  }
  var key = machineAtTimelinePoint(y, metrics);
  if (!key || !machines[key]) {
    return "";
  }
  var sample = machines[key].playheadSample;
  if (sample < viewStartSample || sample > viewEndSample) {
    return "";
  }
  return Math.abs(x - xFromSample(sample, metrics)) <= playheadHitPixels ? key : "";
}

function sampleFromX(x, metrics) {
  return Math.round(sampleFromXExact(x, metrics));
}

function sampleFromXExact(x, metrics) {
  var ratio = Math.max(0, Math.min(1, (x - metrics.timelineX) / metrics.timelineW));
  return viewStartSample + ratio * viewLengthSamples;
}

function snappedLoopSampleFromX(x, metrics) {
  return snapSampleToVisibleGrid(sampleFromXExact(x, metrics), metrics);
}

function snapSampleToVisibleGrid(sample, metrics) {
  var step = visibleGridStepSamples(metrics);
  var snapped = step > 0 ? Math.round(sample / step) * step : Math.round(sample);
  return Math.max(0, Math.min(tapeLengthSamples, Math.round(snapped)));
}

function visibleGridStepSamples(metrics) {
  if (gridBpm <= 0) {
    return 1;
  }
  var beatSamples = (48000 * 60) / gridBpm;
  var barSamples = beatSamples * Math.max(1, gridBeatsPerBar);
  if (beatSamples <= 0 || barSamples <= 0) {
    return 1;
  }
  var minGridPixels = 24;
  var barPixels = (barSamples / viewLengthSamples) * metrics.timelineW;
  if (barPixels < minGridPixels) {
    var multipliers = [1, 2, 5, 10, 20, 50, 100, 200];
    for (var i = 0; i < multipliers.length; i++) {
      if (barPixels * multipliers[i] >= minGridPixels) {
        return barSamples * multipliers[i];
      }
    }
    return barSamples * multipliers[multipliers.length - 1];
  }

  var wholeSamples = beatSamples * Math.max(1, gridBeatUnit);
  var denominators = [64, 32, 16, 8, 4, 2, 1];
  for (var d = 0; d < denominators.length; d++) {
    var candidateStep = wholeSamples / denominators[d];
    if ((candidateStep / viewLengthSamples) * metrics.timelineW >= 12) {
      return candidateStep;
    }
  }

  if ((beatSamples / viewLengthSamples) * metrics.timelineW >= 16) {
    return beatSamples;
  }
  return barSamples;
}

function keyboardScrubSample() {
  if (resampleRuntime.active && resampleRuntime.capturing) {
    return resampleRuntime.readSample;
  }
  return playheadSample;
}

function keyboardNudgeSamples(modifiers) {
  var metrics = layoutMetrics();
  var base = Math.max(1, viewLengthSamples / Math.max(1, metrics.timelineW));
  var modText = String(modifiers || "").toLowerCase();
  var modNumber = Number(modifiers) || 0;
  var fast = modText.indexOf("shift") >= 0 || (modNumber & 1) !== 0;
  var slow = modText.indexOf("alt") >= 0 || modText.indexOf("option") >= 0 || (modNumber & 4) !== 0;
  if (fast) {
    return gridDivisionSamples();
  }
  if (slow) {
    return Math.max(1, base * 0.25);
  }
  return base;
}

function gridDivisionSamples() {
  var denominator = Math.max(1, currentGridDivision);
  if (denominator === 1) {
    return Math.max(1, ((48000 * 60) / Math.max(1, gridBpm)) * Math.max(1, gridBeatsPerBar));
  }
  var beatSamples = (48000 * 60) / Math.max(1, gridBpm);
  var wholeSamples = beatSamples * Math.max(1, gridBeatUnit);
  return Math.max(1, wholeSamples / denominator);
}

function updateLoopDrag(x, metrics) {
  var sample = snappedLoopSampleFromX(x, metrics);
  if (loopDragMachineKey) {
    outlet(0, "loop_edit_update", sample);
    return;
  }
  outlet(0, "loop_edit_update", sample);
}

function updateMachineLoopDrag(key, sample) {
  outlet(0, "loop_edit_update", snapSampleToVisibleGrid(sample, layoutMetrics()));
}

function startLoopDrag(x, metrics) {
  var sample = snappedLoopSampleFromX(x, metrics);
  var handle = Math.max(8, metrics.timelineW * 0.02);
  var startX = xFromSample(loopStartSample, metrics);
  var endX = xFromSample(loopEndSample, metrics);
  loopDragActive = true;
  loopDragStartSample = sample;
  loopDragBaseStart = loopStartSample;
  loopDragBaseEnd = loopEndSample;

  if (loopEndSample > loopStartSample && Math.abs(x - startX) <= handle) {
    loopDragMode = "start";
  } else if (loopEndSample > loopStartSample && Math.abs(x - endX) <= handle) {
    loopDragMode = "end";
  } else if (loopEndSample > loopStartSample && x > startX && x < endX) {
    loopDragMode = "move";
  } else {
    loopDragMode = "new";
  }
  outlet(0, "loop_edit_begin", loopDragMode === "move" ? 1 : loopDragMode === "start" ? 2 : loopDragMode === "end" ? 3 : 0, sample);
}

function startMachineLoopDrag(key, x, metrics) {
  var machine = machines[key];
  if (!machine) {
    return;
  }
  var sample = snappedLoopSampleFromX(x, metrics);
  var handle = Math.max(8, metrics.timelineW * 0.02);
  var startX = xFromSample(machine.loopStartSample, metrics);
  var endX = xFromSample(machine.loopEndSample, metrics);
  loopDragActive = true;
  loopDragMachineKey = key;
  loopDragStartSample = sample;
  loopDragBaseStart = machine.loopStartSample;
  loopDragBaseEnd = machine.loopEndSample;

  if (machine.loopEndSample > machine.loopStartSample && Math.abs(x - startX) <= handle) {
    loopDragMode = "start";
  } else if (machine.loopEndSample > machine.loopStartSample && Math.abs(x - endX) <= handle) {
    loopDragMode = "end";
  } else if (machine.loopEndSample > machine.loopStartSample && x > startX && x < endX) {
    loopDragMode = "move";
  } else {
    loopDragMode = "new";
  }
  outlet(0, "machine_loop_edit_begin", key, loopDragMode === "move" ? 1 : loopDragMode === "start" ? 2 : loopDragMode === "end" ? 3 : 0, sample);
}

function xFromSample(sample, metrics) {
  return metrics.timelineX + ((sample - viewStartSample) / viewLengthSamples) * metrics.timelineW;
}

function panView(deltaSamples) {
  viewStartSample = clampViewStart(Math.round(viewStartSample + deltaSamples));
  viewEndSample = viewStartSample + viewLengthSamples;
  syncAutoViewToCurrent();
  requestVisibleWaveforms();
}

function zoomView(x, metrics, factor) {
  var before = sampleFromX(x, metrics);
  var ratio = Math.max(0, Math.min(1, (x - metrics.timelineX) / metrics.timelineW));
  viewLengthSamples = Math.round(Math.max(2048, Math.min(tapeLengthSamples, viewLengthSamples * factor)));
  viewStartSample = clampViewStart(Math.round(before - ratio * viewLengthSamples));
  viewEndSample = viewStartSample + viewLengthSamples;
  syncAutoViewToCurrent();
  requestVisibleWaveforms();
}

function autoFitRecordingPreview(preview) {
  if (!preview || preview.length <= 0) {
    return;
  }

  var start = Math.max(0, Number(preview.start) || 0);
  var end = Math.max(start + 1, Math.min(tapeLengthSamples, start + Math.max(1, Number(preview.length) || 1)));
  var oldStart = autoViewStartSample;
  var oldLength = autoViewLengthSamples;
  var padding = Math.max(0, Math.min(0.25, recordingAutoFitPadding));
  var lead = Math.max(padding, Math.min(0.35, recordingAutoFitLead));
  var range = Math.max(1, end - start);
  var desiredLength = oldLength;
  var desiredStart = oldStart;

  if (start >= oldStart && start <= oldStart + oldLength) {
    desiredLength = Math.max(desiredLength, Math.ceil((end - oldStart) / Math.max(0.1, 1.0 - lead)));
    desiredStart = oldStart;
  } else {
    desiredLength = Math.max(desiredLength, Math.ceil(range / Math.max(0.1, 1.0 - padding - lead)));
    desiredStart = Math.round(start - desiredLength * padding);
  }

  desiredLength = Math.round(Math.max(2048, Math.min(tapeLengthSamples, desiredLength)));
  desiredStart = clampViewStartWithLength(desiredStart, desiredLength);
  if (end > desiredStart + desiredLength) {
    desiredStart = clampViewStartWithLength(Math.ceil(end - desiredLength), desiredLength);
  }
  if (start < desiredStart) {
    desiredStart = clampViewStartWithLength(Math.floor(start), desiredLength);
  }

  autoViewStartSample = desiredStart;
  autoViewLengthSamples = desiredLength;
  startAutoViewTask();
}

function syncAutoViewToCurrent() {
  autoViewStartSample = viewStartSample;
  autoViewLengthSamples = viewLengthSamples;
}

function startAutoViewTask() {
  if (autoViewTask === null) {
    autoViewTask = new Task(autoViewTick, this);
  }
  autoViewTask.interval = 16;
  if (!autoViewTaskRunning) {
    autoViewTaskRunning = true;
    autoViewTask.repeat();
  }
}

function stopAutoViewTask() {
  if (autoViewTask !== null) {
    autoViewTask.cancel();
  }
  autoViewTaskRunning = false;
}

function autoViewTick() {
  var startDelta = autoViewStartSample - viewStartSample;
  var lengthDelta = autoViewLengthSamples - viewLengthSamples;
  var startDone = Math.abs(startDelta) < 0.5;
  var lengthDone = Math.abs(lengthDelta) < 0.5;

  if (startDone && lengthDone) {
    viewStartSample = Math.round(autoViewStartSample);
    viewLengthSamples = Math.round(autoViewLengthSamples);
    viewEndSample = viewStartSample + viewLengthSamples;
    stopAutoViewTask();
    requestVisibleWaveforms();
    mgraphics.redraw();
    return;
  }

  var smoothing = 0.075;
  viewStartSample = clampViewStartWithLength(viewStartSample + startDelta * smoothing, viewLengthSamples);
  viewLengthSamples = Math.max(2048, Math.min(tapeLengthSamples, viewLengthSamples + lengthDelta * smoothing));
  viewStartSample = clampViewStart(viewStartSample);
  viewEndSample = viewStartSample + viewLengthSamples;
  requestVisibleWaveforms();
  mgraphics.redraw();
}

function clampViewStart(start) {
  return clampViewStartWithLength(start, viewLengthSamples);
}

function clampViewStartWithLength(start, length) {
  return Math.max(0, Math.min(Math.max(0, tapeLengthSamples - length), start));
}

function updateRegionDrag(x, metrics) {
  if (Math.abs(x - regionDragStartX) < 3 && !regionDragActive) {
    return;
  }
  if (!regionDragActive) {
    outlet(0, "slide_begin");
  }
  regionDragActive = true;
  var delta = sampleFromX(x, metrics) - regionDragStartSample;
  if (delta !== regionDragLastDelta) {
    outlet(0, "slide", delta - regionDragLastDelta);
    regionDragLastDelta = delta;
  }
}

function requestVisibleWaveforms() {
  var metrics = layoutMetrics();
  for (var i = 0; i < takes.length; i++) {
    var item = takes[i];
    var rect = takeRect(item, metrics);
    var clipped = clipRectToTimeline(rect, metrics);
    if (clipped.w <= 2 || item.length <= 0) {
      continue;
    }

    var visibleStart = Math.max(viewStartSample, item.start);
    var visibleEnd = Math.min(viewEndSample, item.start + item.length);
    var visibleLength = Math.max(1, Math.round(visibleEnd - visibleStart));
    var bins = Math.max(32, Math.min(1024, Math.ceil(clipped.w)));
    var signature = [Math.round(visibleStart), visibleLength, bins].join(":");
    if (waveformRequests[item.id] === signature) {
      continue;
    }
    waveformRequests[item.id] = signature;
    outlet(0, "request_waveform", item.id, Math.round(visibleStart), visibleLength, bins);
  }
}

function paint() {
  var metrics = layoutMetrics();
  var width = metrics.width;
  var height = metrics.height;
  var pad = metrics.pad;
  var laneGap = metrics.laneGap;
  var lanes = metrics.lanes;
  var laneHeight = metrics.laneHeight;
  var timelineX = metrics.timelineX;
  var timelineW = metrics.timelineW;
  viewEndSample = viewStartSample + viewLengthSamples;

  setColor(colors.bg);
  fillRoundedRect(0, 0, width, height, 8);

  setColor(colors.panel);
  fillRoundedRect(pad, pad, timelineX - pad - 4, metrics.loopBarHeight, 4);
  fillRoundedRect(timelineX, pad, timelineW, metrics.loopBarHeight, 4);

  if (dualEnabled) {
    drawDualMachineBar("A", metrics.machineBarA, metrics);
  } else {
    drawNormalLoopBar(metrics);
  }

  for (var lane = 0; lane < lanes; lane++) {
    var y = laneYForTrack(lane, metrics);
    var isActive = lane === activeTrack;
    setColor(isActive ? colors.laneActive : colors.panel);
    fillRoundedRect(pad, y, timelineX - pad - 4, laneHeight, 6);

    setColor(isActive ? colors.laneActive : colors.panel);
    fillRoundedRect(timelineX, y, timelineW, laneHeight, 6);

    if (resampleTrackLabelDisabled(lane)) {
      setColor(colors.labelDim);
    } else if (dualEnabled) {
      setColor(machineColor(machineKeyForTrack(lane)));
    } else {
      setColor(isActive ? colors.playhead : colors.labelDim);
    }
    mgraphics.select_font_face("Arial");
    mgraphics.set_font_size(10);
    var label = "T" + (lane + 1);
    var labelWidth = mgraphics.text_measure(label)[0];
    mgraphics.move_to(pad + (timelineX - pad - 4 - labelWidth) * 0.5, y + laneHeight * 0.58);
    mgraphics.show_text(label);

    drawTransferTrackOutline(lane, pad, y, timelineX - pad - 4, laneHeight);
  }

  if (dualEnabled) {
    drawDualMachineBar("B", metrics.machineBarB, metrics);
  }

  var selectedOutlines = [];
  var anySolo = false;
  for (var soloIndex = 0; soloIndex < trackMixers.length; soloIndex++) {
    if (trackMixers[soloIndex].solo) {
      anySolo = true;
      break;
    }
  }
  for (var j = 0; j < takes.length; j++) {
    var item = takes[j];
    var rect = takeRect(item, metrics);
    var clipped = clipRectToTimeline(rect, metrics);
    if (clipped.w <= 0) {
      continue;
    }
    var selected = item.selected;
    var trackMixer = trackMixers[Math.max(0, Math.min(3, item.track))] || {};
    var muted = trackMixer.mute || (anySolo && !trackMixer.solo);

    setColor(muted ? colors.takeMuted : selected ? colors.takeSelected : colors.take);
    fillRoundedRect(clipped.x, clipped.y, clipped.w, clipped.h, 5);
    var waveformData = waveformForDrawing(item, clipped);
    drawWaveform(waveformData.item, rect, clipped, waveformData.peaks, metrics, selected ? 2 : 0);

    if (selected) {
      var selectedMachineKey = machineKeyForTrack(item.track);
      selectedOutlines.push({
        x: clipped.x,
        y: clipped.y,
        w: clipped.w,
        h: clipped.h,
        color: dualEnabled ? machineColor(selectedMachineKey) : colors.selectedStroke
      });
    }
  }

  if (recordingPreview && recordingPreview.length > 0) {
    var recordingRect = takeRect(recordingPreview, metrics);
    var clippedRecording = clipRectToTimeline(recordingRect, metrics);
    if (clippedRecording.w > 0) {
      setColor(colors.take);
      fillRoundedRect(clippedRecording.x, clippedRecording.y, clippedRecording.w, clippedRecording.h, 5);
      drawWaveform(recordingPreview, recordingRect, clippedRecording, recordingPreview.waveform || [], metrics, 0);
    }
  }

  for (var outlineIndex = 0; outlineIndex < selectedOutlines.length; outlineIndex++) {
    var outline = selectedOutlines[outlineIndex];
    setColor(outline.color || colors.selectedStroke);
    mgraphics.set_line_width(2);
    strokeRoundedRect(outline.x, outline.y, outline.w, outline.h, 5);
  }

  if (!dualEnabled && loopEnabled && loopEndSample > loopStartSample) {
    var lineStartX = xFromSample(loopStartSample, metrics);
    var lineEndX = xFromSample(loopEndSample, metrics);
    drawDashedVertical(lineStartX, metrics.lanesY, height - pad, colors.loop);
    drawDashedVertical(lineEndX, metrics.lanesY, height - pad, colors.loop);
  }

  if (!dualEnabled && !resampleRuntime.active && playheadSample >= viewStartSample && playheadSample <= viewEndSample) {
    var px = xFromSample(playheadSample, metrics);
    setColor(colors.playhead);
    mgraphics.set_line_width(1);
    mgraphics.move_to(px, pad);
    mgraphics.line_to(px, height - pad);
    mgraphics.stroke();
  }

  drawResampleHeads(metrics);

  if (!resampleRuntime.active || resampleRuntime.capturing) {
    drawLivePhaseView(metrics);
  }

  if (dualEnabled) {
    drawDualMachineLoop("A", metrics);
    drawDualMachineLoop("B", metrics);
    if (!resampleRuntime.active) {
      drawDualMachinePlayhead("A", metrics);
      drawDualMachinePlayhead("B", metrics);
    }
  }

}

function drawResampleHeads(metrics) {
  if (!resampleRuntime.active || !resampleRuntime.capturing) {
    return;
  }
  drawTrackHeadMarker(resampleRuntime.writeSample, resampleRuntime.targetTrack, colors.resampleOutline, metrics, "W", 1);
  var sourceMask = resampleSourceMask();
  for (var lane = 0; lane < 4; lane++) {
    if ((sourceMask & (1 << lane)) !== 0) {
      drawTrackHeadMarker(resampleRuntime.readSample, lane, colors.resampleOutline, metrics, "R", 1);
    }
  }
}

function drawTrackHeadMarker(sample, track, color, metrics, label, width) {
  if (track < 0 || track >= 4 || sample < viewStartSample || sample > viewEndSample) {
    return;
  }
  var px = xFromSample(sample, metrics);
  var y = laneYForTrack(track, metrics);
  var top = y + 2;
  var bottom = y + metrics.laneHeight - 2;
  setColor(color);
  mgraphics.set_line_width(width);
  mgraphics.move_to(px, top);
  mgraphics.line_to(px, bottom);
  mgraphics.stroke();
  mgraphics.select_font_face("Arial");
  mgraphics.set_font_size(9);
  mgraphics.move_to(px + 4, Math.max(top + 9, y + 11));
  mgraphics.show_text(label);
}

function drawNormalLoopBar(metrics) {
  setColor(colors.panel);
  fillRoundedRect(metrics.pad, metrics.pad, metrics.timelineX - metrics.pad - 4, metrics.loopBarHeight, 4);
  fillRoundedRect(metrics.timelineX, metrics.pad, metrics.timelineW, metrics.loopBarHeight, 4);

  setColor(loopEnabled ? colors.loop : colors.labelDim);
  var knobSize = metrics.loopBarHeight;
  var knobX = loopEnabled ? metrics.timelineX - 8 - knobSize : metrics.pad + 2;
  fillCircle(knobX + knobSize * 0.5, metrics.pad + knobSize * 0.5, knobSize * 0.5);

  if (loopEnabled && loopEndSample > loopStartSample) {
    var loopRect = clipRectToTimeline({
      x: xFromSample(loopStartSample, metrics),
      y: metrics.pad,
      w: ((loopEndSample - loopStartSample) / viewLengthSamples) * metrics.timelineW,
      h: metrics.loopBarHeight
    }, metrics);
    if (loopRect.w > 0) {
      setColor([colors.loop[0], colors.loop[1], colors.loop[2], 0.95]);
      mgraphics.set_line_width(2);
      mgraphics.move_to(loopRect.x, loopRect.y + loopRect.h * 0.5);
      mgraphics.line_to(loopRect.x + Math.max(2, loopRect.w), loopRect.y + loopRect.h * 0.5);
      mgraphics.stroke();
    }
  }

  drawDualGridInBar(metrics.pad, metrics.loopBarHeight, metrics);
}

function drawDualMachineBar(key, bar, metrics) {
  var machineState = machines[key] || {};
  var loopColor = machineLoopColor(key);
  setColor(colors.panel);
  fillRoundedRect(metrics.pad, bar.y, metrics.timelineX - metrics.pad - 4, bar.h, 4);
  fillRoundedRect(metrics.timelineX, bar.y, metrics.timelineW, bar.h, 4);

  setColor(machineState.loopEnabled ? loopColor : colors.labelDim);
  var knobSize = bar.h;
  var knobX = machineState.loopEnabled ? metrics.timelineX - 8 - knobSize : metrics.pad + 2;
  fillCircle(knobX + knobSize * 0.5, bar.y + knobSize * 0.5, knobSize * 0.5);

  if (machineState.loopEnabled && machineState.loopEndSample > machineState.loopStartSample) {
    var loopRect = clipRectToTimeline({
      x: xFromSample(machineState.loopStartSample, metrics),
      y: bar.y,
      w: ((machineState.loopEndSample - machineState.loopStartSample) / viewLengthSamples) * metrics.timelineW,
      h: bar.h
    }, metrics);
    if (loopRect.w > 0) {
      setColor([loopColor[0], loopColor[1], loopColor[2], 0.95]);
      mgraphics.set_line_width(2);
      mgraphics.move_to(loopRect.x, loopRect.y + loopRect.h * 0.5);
      mgraphics.line_to(loopRect.x + Math.max(2, loopRect.w), loopRect.y + loopRect.h * 0.5);
      mgraphics.stroke();
    }
  }

  drawDualGridInBar(bar.y, bar.h, metrics);
}

function drawLivePhaseView(metrics) {
  if (!livePhase.enabled) {
    return;
  }
  var assignment = String(livePhase.assignment || "normal").toUpperCase();
  var color = phaseColorForAssignment(assignment);
  var h = 14;
  var y = phaseViewYForAssignment(assignment, metrics, h);
  var range = livePhaseDrawRange(assignment, metrics);
  var cycleSamples = livePhaseCycleSamplesForView(assignment);
  var centerValue = (livePhase.valueA + livePhase.valueB) * 0.5;
  var centerNorm = normalizePhaseValue(centerValue);

  setColor([color[0], color[1], color[2], 0.22]);
  mgraphics.set_line_width(1);
  var centerY = y + h - 2 - centerNorm * (h - 4);
  mgraphics.move_to(range.x, centerY);
  mgraphics.line_to(range.x + range.w, centerY);
  mgraphics.stroke();

  setColor([color[0], color[1], color[2], 0.86]);
  mgraphics.set_line_width(1.5);
  mgraphics.new_path();
  var columns = Math.max(80, Math.floor(range.w));
  for (var i = 0; i <= columns; i++) {
    var px = range.x + (range.w * i) / columns;
    var sample = viewStartSample + ((px - metrics.timelineX) / metrics.timelineW) * viewLengthSamples;
    var phase = livePhasePhaseAtSample(sample, range.startSample, cycleSamples);
    var value = livePhaseModValue(phase);
    var py = y + h - 2 - normalizePhaseValue(value) * (h - 4);
    if (i === 0) {
      mgraphics.move_to(px, py);
    } else {
      mgraphics.line_to(px, py);
    }
  }
  mgraphics.stroke();
}

function phaseColorForAssignment(assignment) {
  if (assignment === "B") {
    return colors.machineB;
  }
  if (assignment === "A") {
    return colors.machineA;
  }
  return colors.selectedStroke;
}

function livePhaseModValue(phase) {
  return livePhase.valueA + (livePhase.valueB - livePhase.valueA) * phaseWaveValue(livePhase.waveform, phase);
}

function normalizePhaseValue(value) {
  return Math.max(0, Math.min(1, value / 4));
}

function livePhaseDrawRange(assignment, metrics) {
  var loop = livePhaseLoopRange(assignment);
  if (livePhase.syncMode === "loop" && loop && loop.end > loop.start) {
    var x1 = Math.max(metrics.timelineX, xFromSample(loop.start, metrics));
    var x2 = Math.min(metrics.timelineX + metrics.timelineW, xFromSample(loop.end, metrics));
    if (x2 > x1) {
      return { x: x1, w: x2 - x1, startSample: loop.start, endSample: loop.end };
    }
  }
  return { x: metrics.timelineX, w: metrics.timelineW, startSample: viewStartSample, endSample: viewEndSample };
}

function livePhaseCycleSamplesForView(assignment) {
  if (livePhase.syncMode === "loop") {
    var loop = livePhaseLoopRange(assignment);
    if (loop && loop.end > loop.start) {
      return Math.max(1, (loop.end - loop.start) / Math.max(0.01, livePhase.rate));
    }
  }
  return Math.max(1, livePhase.cycleSamples);
}

function livePhaseLoopRange(assignment) {
  if (assignment === "A" || assignment === "B") {
    var machine = machines[assignment];
    if (machine && machine.loopEnabled && machine.loopEndSample > machine.loopStartSample) {
      return { start: machine.loopStartSample, end: machine.loopEndSample };
    }
    return null;
  }
  if (loopEnabled && loopEndSample > loopStartSample) {
    return { start: loopStartSample, end: loopEndSample };
  }
  return null;
}

function livePhasePhaseAtSample(sample, startSample, cycleSamples) {
  return (sample - startSample) / Math.max(1, cycleSamples);
}

function drawPhasePrintView(metrics) {
  var color = machineColor(phasePrintView.destinationMachineKey);
  var sourceColor = machineColor(phasePrintView.sourceMachineKey);
  var x = metrics.timelineX;
  var w = metrics.timelineW;
  var y = Math.max(metrics.pad + metrics.loopBarHeight + 1, metrics.machineBarB.y - 15);
  var h = 10;
  var phase = phasePrintPhase();
  var markerValue = phaseWaveValue(phasePrintView.waveform, phase);
  var markerX = x + markerValue * w;

  setColor([color[0], color[1], color[2], 0.86]);
  mgraphics.set_line_width(1);
  mgraphics.new_path();
  for (var i = 0; i <= 80; i++) {
    var p = i / 80;
    var value = phaseWaveValue(phasePrintView.waveform, p);
    var px = x + p * w;
    var py = y + h - 2 - value * (h - 4);
    if (i === 0) {
      mgraphics.move_to(px, py);
    } else {
      mgraphics.line_to(px, py);
    }
  }
  mgraphics.stroke();

  setColor(colors.cream);
  mgraphics.set_line_width(1);
  mgraphics.move_to(markerX, y - 1);
  mgraphics.line_to(markerX, y + h + 1);
  mgraphics.stroke();

  if (phasePrintView.active) {
    drawPhaseVirtualHead(phasePrintView.readSample, sourceColor, metrics, y + h + 5, "R");
    drawPhaseVirtualHead(phasePrintView.writeSample, color, metrics, y + h + 14, "W");
  }
}

function drawPhaseVirtualHead(sample, color, metrics, top, label) {
  if (sample < viewStartSample || sample > viewEndSample) {
    return;
  }
  var px = xFromSample(sample, metrics);
  setColor(color);
  mgraphics.set_line_width(1);
  mgraphics.move_to(px, top);
  mgraphics.line_to(px, metrics.lanesY + metrics.lanesH);
  mgraphics.stroke();
  mgraphics.select_font_face("Arial");
  mgraphics.set_font_size(8);
  mgraphics.move_to(px + 3, top + 6);
  mgraphics.show_text(label);
}

function phasePrintPhase() {
  if (!phasePrintView.active) {
    return 0;
  }
  var elapsed = phasePrintElapsedMs();
  return (elapsed % Math.max(1, phasePrintView.cycleMs)) / Math.max(1, phasePrintView.cycleMs);
}

function phasePrintElapsedMs() {
  if (!phasePrintView.active) {
    return 0;
  }
  if (phasePrintView.elapsedMs) {
    return phasePrintView.elapsedMs;
  }
  var startedAt = phasePrintView.startedAtMs;
  return (new Date()).getTime() - (startedAt || (new Date()).getTime());
}

function phaseWaveValue(waveform, phase) {
  var p = phase - Math.floor(phase);
  if (waveform === "sine") {
    return (1 - Math.cos(p * Math.PI * 2)) * 0.5;
  }
  if (waveform === "ramp_up" || waveform === "ramp") {
    return p;
  }
  if (waveform === "ramp_down") {
    return 1 - p;
  }
  if (waveform === "square") {
    return p < 0.5 ? 0 : 1;
  }
  return p < 0.5 ? p * 2 : (1 - p) * 2;
}

function drawDualGridInBar(y, h, metrics) {
  if (gridBpm <= 0) {
    return;
  }
  var beatSamples = (48000 * 60) / gridBpm;
  var barSamples = beatSamples * Math.max(1, gridBeatsPerBar);
  if (barSamples <= 0) {
    return;
  }
  var step = barSamples;
  var minGridPixels = 24;
  var barPixels = (barSamples / viewLengthSamples) * metrics.timelineW;
  if (barPixels < minGridPixels) {
    var multipliers = [1, 2, 5, 10, 20, 50, 100, 200];
    step = barSamples * multipliers[multipliers.length - 1];
    for (var i = 0; i < multipliers.length; i++) {
      if (barPixels * multipliers[i] >= minGridPixels) {
        step = barSamples * multipliers[i];
        break;
      }
    }
  }
  var first = Math.ceil(viewStartSample / step) * step;
  drawDualGridStepInBar(first, step, y, h, h, 1.3, metrics);
  if (barPixels >= minGridPixels && (beatSamples / viewLengthSamples) * metrics.timelineW >= 16) {
    drawDualGridStepInBar(Math.ceil(viewStartSample / beatSamples) * beatSamples, beatSamples, y, h, h * 0.68, 1, metrics);
  }

  var wholeSamples = beatSamples * Math.max(1, gridBeatUnit);
  var denominators = [64, 32, 16, 8, 4, 2, 1];
  var denominator = 0;
  for (var d = 0; d < denominators.length; d++) {
    var candidate = denominators[d];
    var candidateStep = wholeSamples / candidate;
    if ((candidateStep / viewLengthSamples) * metrics.timelineW >= 12) {
      denominator = candidate;
      break;
    }
  }
  if (denominator > 1) {
    var fineStep = wholeSamples / denominator;
    drawDualGridStepInBar(Math.ceil(viewStartSample / fineStep) * fineStep, fineStep, y, h, h * 0.38, 0.8, metrics);
  }
}

function drawDualGridStepInBar(first, step, y, h, lineHeight, lineWidth, metrics) {
  if (step <= 0) {
    return;
  }
  setColor(colors.grid);
  mgraphics.set_line_width(lineWidth);
  for (var sample = first; sample <= viewEndSample; sample += step) {
    var x = xFromSample(sample, metrics);
    mgraphics.move_to(x, y + h - lineHeight);
    mgraphics.line_to(x, y + h);
  }
  mgraphics.stroke();
}

function drawDualMachineLoop(key, metrics) {
  var machineState = machines[key] || {};
  if (!machineState.loopEnabled || machineState.loopEndSample <= machineState.loopStartSample) {
    return;
  }
  var tracks = machineTracks(key);
  var startLane = Math.min(tracks[0], tracks[1]);
  var endLane = Math.max(tracks[0], tracks[1]);
  var y1 = laneYForTrack(startLane, metrics);
  var y2 = laneYForTrack(endLane, metrics) + metrics.laneHeight;
  var color = machineLoopColor(key);
  drawDashedVertical(xFromSample(machineState.loopStartSample, metrics), y1, y2, color);
  drawDashedVertical(xFromSample(machineState.loopEndSample, metrics), y1, y2, color);
}

function machineLoopColor(key) {
  var base = machineColor(key);
  return [base[0], base[1], base[2], colors.loop[3]];
}

function drawDualMachinePlayhead(key, metrics) {
  var machineState = machines[key] || {};
  var sample = machineState.playheadSample;
  if (sample < viewStartSample || sample > viewEndSample) {
    return;
  }
  var tracks = machineTracks(key);
  var startLane = Math.min(tracks[0], tracks[1]);
  var endLane = Math.max(tracks[0], tracks[1]);
  var x = xFromSample(sample, metrics);
  var machineBar = key === "A" ? metrics.machineBarA : metrics.machineBarB;
  var y1 = machineBar && machineBar.h > 0 ? machineBar.y : laneYForTrack(startLane, metrics);
  var y2 = laneYForTrack(endLane, metrics) + metrics.laneHeight;
  var color = machineColor(key);

  setColor(color);
  mgraphics.set_line_width(1);
  mgraphics.move_to(x, y1);
  mgraphics.line_to(x, y2);
  mgraphics.stroke();
}

function drawTransferTrackOutline(lane, x, y, w, h) {
  if (resampleRuntime.active) {
    var sourceMask = resampleSourceMask();
    if (lane === resampleRuntime.targetTrack) {
      setColor(resampleOutlineColorForLane(lane));
      mgraphics.set_line_width(2);
      strokeRoundedRect(x + 1, y + 1, w - 2, h - 2, 5);
      return;
    }
    if ((sourceMask & (1 << lane)) !== 0) {
      setColor(resampleOutlineColorForLane(lane));
      mgraphics.set_line_width(1.25);
      strokeRoundedRect(x + 1, y + 1, w - 2, h - 2, 5);
      return;
    }
    if (!resampleRuntime.capturing && resampleSourceEligible(lane)) {
      var blinkOn = Math.floor(new Date().getTime() / 260) % 2 === 0;
      if (blinkOn) {
        setColor(resampleOutlineColorForLane(lane));
        mgraphics.set_line_width(1.25);
        strokeRoundedRect(x + 1, y + 1, w - 2, h - 2, 5);
      }
      return;
    }
    if (!resampleSourceEligible(lane)) {
      return;
    }
    return;
  }
  if (!transferActive) {
    return;
  }
  var isTarget = lane === transferTargetTrack;
  var isSource = (transferSourceMask & (1 << lane)) !== 0;
  var isSelectableSource = !isTarget && transferSourceTracksSelectable;
  var blinkOn = Math.floor(new Date().getTime() / 260) % 2 === 0;

  if (isTarget) {
    setColor(colors.transferTarget);
    mgraphics.set_line_width(2);
    strokeRoundedRect(x + 1, y + 1, w - 2, h - 2, 6);
    return;
  }

  if (isSource || (isSelectableSource && blinkOn)) {
    setColor(colors.transferSource);
    mgraphics.set_line_width(isSource ? 2 : 1.5);
    strokeRoundedRect(x + 1, y + 1, w - 2, h - 2, 6);
  }
}

function resampleOutlineColorForLane(lane) {
  return dualEnabled ? machineColor(machineKeyForTrack(lane)) : colors.resampleOutline;
}

function resampleSourceEligible(lane) {
  if (!resampleRuntime.active || lane === resampleRuntime.targetTrack) {
    return false;
  }
  if (!trackHasAudibleTake(lane)) {
    return false;
  }
  if (!dualEnabled || resampleSourceMask() === 0) {
    return true;
  }
  var existingKey = resampleRuntime.sourceMachineKey;
  return !existingKey || machineKeyForTrack(lane) === existingKey;
}

function trackHasAudibleTake(lane) {
  for (var i = 0; i < takes.length; i++) {
    var item = takes[i];
    if (item.track !== lane || item.length <= 0) {
      continue;
    }
    var view = waveformViews[item.id];
    var peaks = waveforms[item.id] || (view && view.peaks ? view.peaks : []);
    if (peaks.length > 0 && maxPeak(peaks) >= 0.015) {
      return true;
    }
  }
  return false;
}

function resampleTrackLabelDisabled(lane) {
  if (!resampleRuntime.active || lane === resampleRuntime.targetTrack) {
    return false;
  }
  if ((resampleSourceMask() & (1 << lane)) !== 0) {
    return false;
  }
  return !resampleSourceEligible(lane);
}

function resampleSourceMask() {
  var mask = Math.max(0, Math.floor(Number(resampleRuntime.sourceMask) || 0));
  var targetValue = Number(resampleRuntime.targetTrack);
  var target = isFinite(targetValue) ? Math.floor(targetValue) : -1;
  if (target >= 0 && target < 4) {
    mask &= ~(1 << target);
  }
  return mask;
}

function phaseViewYForAssignment(assignment, metrics, h) {
  if (assignment === "A") {
    return laneYForTrack(1, metrics) + metrics.laneHeight - h - 3;
  }
  if (assignment === "B") {
    return laneYForTrack(3, metrics) + metrics.laneHeight - h - 3;
  }
  return laneYForTrack(metrics.lanes - 1, metrics) + metrics.laneHeight - h - 3;
}

function drawGrid(metrics) {
  if (gridBpm <= 0) {
    return;
  }
  var beatSamples = (48000 * 60) / gridBpm;
  var barSamples = beatSamples * Math.max(1, gridBeatsPerBar);
  var wholeSamples = beatSamples * Math.max(1, gridBeatUnit);
  if (beatSamples <= 0 || barSamples <= 0 || wholeSamples <= 0) {
    return;
  }
  var barPixels = (barSamples / viewLengthSamples) * metrics.timelineW;
  var minGridPixels = 24;
  if (barPixels < minGridPixels) {
    var barMultipliers = [1, 2, 5, 10, 20, 50, 100, 200];
    var multiplier = barMultipliers[barMultipliers.length - 1];
    for (var m = 0; m < barMultipliers.length; m++) {
      if (barPixels * barMultipliers[m] >= minGridPixels) {
        multiplier = barMultipliers[m];
        break;
      }
    }
    drawGridStep(metrics, barSamples * multiplier, metrics.loopBarHeight, 1.3);
    return;
  }

  drawGridStep(metrics, barSamples, metrics.loopBarHeight, 1.3);
  if ((beatSamples / viewLengthSamples) * metrics.timelineW >= 16) {
    drawGridStep(metrics, beatSamples, metrics.loopBarHeight * 0.68, 1);
  }

  var denominators = [64, 32, 16, 8, 4, 2, 1];
  var denominator = 0;
  for (var i = 0; i < denominators.length; i++) {
    var candidate = denominators[i];
    var candidateStep = wholeSamples / candidate;
    if ((candidateStep / viewLengthSamples) * metrics.timelineW >= 12) {
      denominator = candidate;
      break;
    }
  }
  if (denominator <= 1) {
    return;
  }
  var step = wholeSamples / denominator;
  drawGridStep(metrics, step, metrics.loopBarHeight * 0.38, 0.8);
}

function drawGridStep(metrics, step, lineHeight, lineWidth) {
  if (step <= 0) {
    return;
  }
  var first = Math.ceil(viewStartSample / step) * step;
  for (var sample = first; sample <= viewEndSample; sample += step) {
    var x = xFromSample(sample, metrics);
    var y2 = metrics.pad + metrics.loopBarHeight;
    var y1 = y2 - lineHeight;
    setColor(colors.grid);
    mgraphics.set_line_width(lineWidth);
    mgraphics.move_to(x, y1);
    mgraphics.line_to(x, y2);
    mgraphics.stroke();
  }
}

function takeRect(item, metrics) {
  var timelineX = metrics.timelineX;
  var timelineW = metrics.timelineW;
  var laneHeight = metrics.laneHeight;
  var startX = timelineX + ((item.start - viewStartSample) / viewLengthSamples) * timelineW;
  var endX = timelineX + ((item.start + item.length - viewStartSample) / viewLengthSamples) * timelineW;
  return {
    x: startX,
    y: laneYForTrack(item.track, metrics),
    w: Math.max(2, endX - startX),
    h: Math.max(2, laneHeight)
  };
}

function laneYForTrack(track, metrics) {
  var index = Math.max(0, Math.min(metrics.lanes - 1, Math.floor(Number(track) || 0)));
  if (metrics.laneYs && metrics.laneYs.length > index) {
    return metrics.laneYs[index];
  }
  return metrics.lanesY + index * (metrics.laneHeight + metrics.laneGap);
}

function clipRectToTimeline(rect, metrics) {
  var minX = metrics.timelineX;
  var maxX = metrics.timelineX + metrics.timelineW;
  var x1 = Math.max(minX, rect.x);
  var x2 = Math.min(maxX, rect.x + rect.w);
  return {
    x: x1,
    y: rect.y,
    w: x2 - x1,
    h: rect.h
  };
}

function drawWaveform(item, rect, clipped, peaks, metrics, outlineWidth) {
  if (!peaks || peaks.length <= 0 || clipped.w <= 0 || clipped.h <= 0 || item.length <= 0) {
    drawWaveformBaseline(clipped, outlineWidth);
    return;
  }
  var columns = Math.max(2, Math.min(220, Math.floor(clipped.w)));
  var midY = clipped.y + clipped.h * 0.5;
  var inset = Math.max(0, (Number(outlineWidth) || 0) * 0.5);
  var amp = Math.max(1, clipped.h * 0.5 - inset);
  var top = [];
  var bottom = [];

  for (var i = 0; i <= columns; i++) {
    var x = clipped.x + (clipped.w * i) / columns;
    var sample = viewStartSample + ((x - metrics.timelineX) / metrics.timelineW) * viewLengthSamples;
    var ratio = Math.max(0, Math.min(1, (sample - item.start) / item.length));
    var peak = peakAt(peaks, ratio);
    var shaped = Math.pow(Math.max(0, Math.min(1, peak)), 0.72);
    top.push([x, midY - shaped * amp]);
    bottom.push([x, midY + shaped * amp]);
  }

  setColor(colors.waveform);
  mgraphics.new_path();
  mgraphics.move_to(top[0][0], top[0][1]);
  for (var t = 1; t < top.length; t++) {
    mgraphics.line_to(top[t][0], top[t][1]);
  }
  for (var b = bottom.length - 1; b >= 0; b--) {
    mgraphics.line_to(bottom[b][0], bottom[b][1]);
  }
  mgraphics.close_path();
  mgraphics.fill();

  if (maxPeak(peaks) < 0.015) {
    drawWaveformBaseline(clipped, outlineWidth);
  }
}

function waveformForDrawing(item, clipped) {
  var view = waveformViews[item.id];
  if (!view || !view.peaks || view.peaks.length <= 0 || view.length <= 0) {
    return { item: item, peaks: waveforms[item.id] || [] };
  }

  var clippedStart = sampleFromClippedX(clipped.x);
  var clippedEnd = sampleFromClippedX(clipped.x + clipped.w);
  if (clippedStart < view.start - 2 || clippedEnd > view.start + view.length + 2) {
    return { item: item, peaks: waveforms[item.id] || [] };
  }
  return {
    item: {
      id: item.id,
      track: item.track,
      start: view.start,
      length: view.length,
      selected: item.selected
    },
    peaks: view.peaks
  };
}

function sampleFromClippedX(x) {
  var metrics = layoutMetrics();
  var ratio = Math.max(0, Math.min(1, (x - metrics.timelineX) / metrics.timelineW));
  return viewStartSample + ratio * viewLengthSamples;
}

function drawWaveformBaseline(rect, outlineWidth) {
  setColor(colors.waveform);
  mgraphics.set_line_width(1);
  var y = rect.y + rect.h * 0.5;
  mgraphics.move_to(rect.x, y);
  mgraphics.line_to(rect.x + rect.w, y);
  mgraphics.stroke();
}

function peakAt(peaks, ratio) {
  if (peaks.length <= 0) {
    return 0;
  }
  var pos = ratio * (peaks.length - 1);
  var i0 = Math.floor(pos);
  var i1 = Math.min(peaks.length - 1, i0 + 1);
  var frac = pos - i0;
  return peaks[i0] + (peaks[i1] - peaks[i0]) * frac;
}

function maxPeak(peaks) {
  var peak = 0;
  for (var i = 0; i < peaks.length; i++) {
    peak = Math.max(peak, peaks[i]);
  }
  return peak;
}

function fillRoundedRect(x, y, w, h, r) {
  roundedRectPath(x, y, w, h, r);
  mgraphics.fill();
}

function strokeRoundedRect(x, y, w, h, r) {
  roundedRectPath(x, y, w, h, r);
  mgraphics.stroke();
}

function fillCircle(cx, cy, radius) {
  mgraphics.new_path();
  mgraphics.arc(cx, cy, radius, 0, Math.PI * 2);
  mgraphics.fill();
}

function drawDashedVertical(x, y1, y2, color, lineWidth) {
  var metrics = layoutMetrics();
  if (x < metrics.timelineX || x > metrics.timelineX + metrics.timelineW) {
    return;
  }
  mgraphics.set_source_rgba(color[0], color[1], color[2], 0.75);
  mgraphics.set_line_width(Number(lineWidth) || 1);
  for (var y = y1; y < y2; y += 8) {
    mgraphics.move_to(x, y);
    mgraphics.line_to(x, Math.min(y + 4, y2));
  }
  mgraphics.stroke();
}

function setColor(color) {
  mgraphics.set_source_rgba(color[0], color[1], color[2], color[3]);
}

function roundedRectPath(x, y, w, h, r) {
  var radius = Math.max(0, Math.min(r, w * 0.5, h * 0.5));
  var c = radius * 0.55228475;
  mgraphics.new_path();
  mgraphics.move_to(x + radius, y);
  mgraphics.line_to(x + w - radius, y);
  mgraphics.curve_to(x + w - radius + c, y, x + w, y + radius - c, x + w, y + radius);
  mgraphics.line_to(x + w, y + h - radius);
  mgraphics.curve_to(x + w, y + h - radius + c, x + w - radius + c, y + h, x + w - radius, y + h);
  mgraphics.line_to(x + radius, y + h);
  mgraphics.curve_to(x + radius - c, y + h, x, y + h - radius + c, x, y + h - radius);
  mgraphics.line_to(x, y + radius);
  mgraphics.curve_to(x, y + radius - c, x + radius - c, y, x + radius, y);
  mgraphics.close_path();
}

function layoutMetrics() {
  var rect = box.rect;
  var width = Math.max(1, rect[2] - rect[0]);
  var height = Math.max(1, rect[3] - rect[1]);
  var pad = 10;
  var labelWidth = 34;
  var laneGap = 4;
  var lanes = 4;
  var loopBarHeight = 8;
  var loopGap = 7;
  var lanesY = pad + loopBarHeight + loopGap;
  var machineBarHeight = dualEnabled ? loopBarHeight : 0;
  var machineGap = dualEnabled ? loopGap : 0;
  var laneHeight = dualEnabled
    ? (height - lanesY - pad - machineBarHeight - laneGap * 2 - machineGap * 2) / lanes
    : (height - lanesY - pad - laneGap * (lanes - 1)) / lanes;
  laneHeight = Math.max(8, laneHeight);
  var timelineX = pad + labelWidth;
  var laneYs = [];
  var machineBarA = { y: 0, h: machineBarHeight };
  var machineBarB = { y: 0, h: machineBarHeight };
  if (dualEnabled) {
    machineBarA.y = pad;
    machineBarA.h = loopBarHeight;
    laneYs[0] = lanesY;
    laneYs[1] = laneYs[0] + laneHeight + laneGap;
    machineBarB.y = laneYs[1] + laneHeight + machineGap;
    laneYs[2] = machineBarB.y + machineBarHeight + machineGap;
    laneYs[3] = height - pad - laneHeight;
  }
  return {
    width: width,
    height: height,
    pad: pad,
    loopBarHeight: loopBarHeight,
    lanesY: lanesY,
    laneGap: laneGap,
    lanes: lanes,
    laneHeight: laneHeight,
    laneYs: laneYs,
    machineBarA: machineBarA,
    machineBarB: machineBarB,
    timelineX: timelineX,
    timelineW: Math.max(1, width - timelineX - pad)
  };
}
