autowatch = 1;
outlets = 1;

mgraphics.init();
mgraphics.relative_coords = 0;
mgraphics.autofill = 0;

var playheadSample = 0;
var activeTrack = 0;
var takes = [];
var waveforms = {};
var waveformViews = {};
var waveformRequests = {};
var recordingPreview = null;
var tapeLengthSamples = 48000 * 10 * 60;
var viewStartSample = 0;
var viewLengthSamples = 48000 * 10;
var viewEndSample = viewStartSample + viewLengthSamples;
var scrubDown = false;
var machineScrubKey = "";
var loopEnabled = false;
var loopStartSample = 0;
var loopEndSample = 0;
var dualEnabled = false;
var activeMachineKey = "A";
var dualDrift = { enabled: false, sourceMachineKey: "A", targetMachineKey: "B", offsetSamples: 0 };
var phasePrintView = {
  sourceMachineKey: "A",
  destinationMachineKey: "B",
  waveform: "triangle",
  valueAMs: 0,
  valueBMs: 100,
  cycleMs: 8000,
  depth: 1,
  active: false,
  startedAtMs: 0
};
var phaseProcess = {
  enabled: false,
  referenceMachineKey: "A",
  targetMachineKey: "B",
  amountSamples: 0,
  cycleSamples: 1,
  direction: 1,
  returnMode: "off",
  returnSamples: 1,
  elapsedSamples: 0,
  returning: false,
  returnElapsedSamples: 0,
  returnStartOffsetSamples: 0
};
var phasePreviewStartedAtMs = 0;
var machines = {
  A: { playheadSample: 0, isPlaying: false, direction: 1, speed: 1, loopEnabled: false, loopStartSample: 0, loopEndSample: 0, tracks: [0, 1] },
  B: { playheadSample: 0, isPlaying: false, direction: 1, speed: 1, loopEnabled: false, loopStartSample: 0, loopEndSample: 0, tracks: [2, 3] }
};
var gridBpm = 120;
var gridBeatsPerBar = 4;
var gridBeatUnit = 4;
var gridMode = 0;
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
var trackMixers = [
  { level: 1, pan: 0, mute: false, solo: false },
  { level: 1, pan: 0, mute: false, solo: false },
  { level: 1, pan: 0, mute: false, solo: false },
  { level: 1, pan: 0, mute: false, solo: false }
];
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
  loop: [0.58, 0.39, 0.19, 0.62],
  grid: [0.62, 0.62, 0.62, 1],
  playhead: [0.62, 0.62, 0.62, 1],
  machineA: [0.30, 0.62, 0.95, 1],
  machineB: [0.25, 0.74, 0.48, 1],
  transferTarget: [0.98, 0.36, 0.20, 1],
  transferSource: [0.28, 0.58, 0.95, 1]
};

function transport(playhead, track, selected, playing, recording, direction, speed, count) {
  playheadSample = Number(playhead) || 0;
  activeTrack = Number(track) || 0;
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
  mgraphics.redraw();
}
function dual_drift(enabled, sourceMachineId, targetMachineId, offsetSamples) {
  var sourceKey = String(sourceMachineId || "").toUpperCase();
  var targetKey = String(targetMachineId || "").toUpperCase();
  dualDrift = {
    enabled: Number(enabled) !== 0,
    sourceMachineKey: sourceKey === "B" ? "B" : "A",
    targetMachineKey: targetKey === "A" ? "A" : "B",
    offsetSamples: parseInt(Number(offsetSamples) || 0, 10) || 0
  };
  mgraphics.redraw();
}
function phase(enabled, referenceMachineId, targetMachineId, amountSamples, cycleSamples, direction, returnMode, returnSamples, elapsedSamples, returning, returnElapsedSamples, returnStartOffsetSamples) {
  var referenceKey = String(referenceMachineId || "").toUpperCase();
  var targetKey = String(targetMachineId || "").toUpperCase();
  var mode = String(returnMode || "off").toLowerCase();
  var isEnabled = Number(enabled) !== 0;
  if (isEnabled && !phaseProcess.enabled) {
    phasePreviewStartedAtMs = (new Date()).getTime();
  }
  if (!isEnabled) {
    phasePreviewStartedAtMs = 0;
  }
  phaseProcess = {
    enabled: isEnabled,
    referenceMachineKey: referenceKey === "B" ? "B" : "A",
    targetMachineKey: targetKey === "A" ? "A" : "B",
    amountSamples: Math.max(0, Number(amountSamples) || 0),
    cycleSamples: Math.max(1, Number(cycleSamples) || 1),
    direction: Number(direction) < 0 ? -1 : 1,
    returnMode: mode === "cycle" || mode === "manual" ? mode : "off",
    returnSamples: Math.max(1, Number(returnSamples) || 1),
    elapsedSamples: Math.max(0, Number(elapsedSamples) || 0),
    returning: Number(returning) !== 0,
    returnElapsedSamples: Math.max(0, Number(returnElapsedSamples) || 0),
    returnStartOffsetSamples: Number(returnStartOffsetSamples) || 0
  };
  mgraphics.redraw();
}
function phase_print_view(sourceMachineId, destinationMachineId, waveform, valueAMs, valueBMs, cycleMs, depth, active) {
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
    startedAtMs: startedAtMs
  };
  mgraphics.redraw();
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
  mgraphics.redraw();
}
function grid(bpm, beatsPerBar, beatUnit, mode) {
  gridBpm = Math.max(1, Number(bpm) || 120);
  gridBeatsPerBar = Math.max(1, Math.floor(Number(beatsPerBar) || 4));
  gridBeatUnit = Math.max(1, Math.floor(Number(beatUnit) || 4));
  gridMode = Math.max(0, Math.min(2, Math.floor(Number(mode) || 0)));
  mgraphics.redraw();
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
  mgraphics.redraw();
}

function onclick(x, y) {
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

  if (scrubDown) {
    selectTrackAtY(y, metrics);
    seekFromX(x, metrics, true);
    return;
  }

  if (isTimelinePoint(x, y, metrics)) {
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
  var sample = sampleFromX(x, metrics);
  outlet(0, scrub ? "scrub" : "seek", sample);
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
  var ratio = Math.max(0, Math.min(1, (x - metrics.timelineX) / metrics.timelineW));
  return Math.round(viewStartSample + ratio * viewLengthSamples);
}

function updateLoopDrag(x, metrics) {
  var sample = sampleFromX(x, metrics);
  if (loopDragMachineKey) {
    outlet(0, "loop_edit_update", sample);
    return;
  }
  outlet(0, "loop_edit_update", sample);
}

function updateMachineLoopDrag(key, sample) {
  outlet(0, "loop_edit_update", sample);
}

function startLoopDrag(x, metrics) {
  var sample = sampleFromX(x, metrics);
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
  var sample = sampleFromX(x, metrics);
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
  requestVisibleWaveforms();
}

function zoomView(x, metrics, factor) {
  var before = sampleFromX(x, metrics);
  var ratio = Math.max(0, Math.min(1, (x - metrics.timelineX) / metrics.timelineW));
  viewLengthSamples = Math.round(Math.max(2048, Math.min(tapeLengthSamples, viewLengthSamples * factor)));
  viewStartSample = clampViewStart(Math.round(before - ratio * viewLengthSamples));
  viewEndSample = viewStartSample + viewLengthSamples;
  requestVisibleWaveforms();
}

function clampViewStart(start) {
  return Math.max(0, Math.min(Math.max(0, tapeLengthSamples - viewLengthSamples), start));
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
    setColor(loopEnabled ? colors.loop : colors.labelDim);
    var knobSize = metrics.loopBarHeight;
    var knobX = loopEnabled ? timelineX - 8 - knobSize : pad + 2;
    fillCircle(knobX + knobSize * 0.5, pad + knobSize * 0.5, knobSize * 0.5);

    drawGrid(metrics);

    if (loopEnabled && loopEndSample > loopStartSample) {
      var loopRect = clipRectToTimeline({
        x: xFromSample(loopStartSample, metrics),
        y: pad,
        w: ((loopEndSample - loopStartSample) / viewLengthSamples) * timelineW,
        h: metrics.loopBarHeight
      }, metrics);
      if (loopRect.w > 0) {
        setColor(colors.loop);
        fillRoundedRect(loopRect.x, loopRect.y, Math.max(2, loopRect.w), loopRect.h, 4);
      }
    }
  }

  for (var lane = 0; lane < lanes; lane++) {
    var y = laneYForTrack(lane, metrics);
    var isActive = lane === activeTrack;
    setColor(isActive ? colors.laneActive : colors.panel);
    fillRoundedRect(pad, y, timelineX - pad - 4, laneHeight, 6);

    setColor(isActive ? colors.laneActive : colors.panel);
    fillRoundedRect(timelineX, y, timelineW, laneHeight, 6);

    if (dualEnabled) {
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

  if (!dualEnabled && playheadSample >= viewStartSample && playheadSample <= viewEndSample) {
    var px = xFromSample(playheadSample, metrics);
    setColor(colors.playhead);
    mgraphics.set_line_width(2);
    mgraphics.move_to(px, pad);
    mgraphics.line_to(px, height - pad);
    mgraphics.stroke();
  }

  if (dualEnabled) {
    drawDualMachineLoop("A", metrics);
    drawDualMachineLoop("B", metrics);
    drawPhasePrintView(metrics);
    drawPhaseProcess(metrics);
    drawDualMachinePlayhead("A", metrics);
    drawDualMachinePlayhead("B", metrics);
  }

}

function drawDualMachineBar(key, bar, metrics) {
  var machineState = machines[key] || {};
  var loopColor = machineLoopColor(key);
  var isActiveMachine = activeMachineKey === key;
  setColor(isActiveMachine ? [loopColor[0], loopColor[1], loopColor[2], 0.14] : colors.panel);
  fillRoundedRect(metrics.pad, bar.y, metrics.timelineX - metrics.pad - 4, bar.h, 4);
  fillRoundedRect(metrics.timelineX, bar.y, metrics.timelineW, bar.h, 4);

  setColor(machineState.loopEnabled ? loopColor : colors.labelDim);
  var knobSize = bar.h;
  var knobX = machineState.loopEnabled ? metrics.timelineX - 8 - knobSize : metrics.pad + 2;
  fillCircle(knobX + knobSize * 0.5, bar.y + knobSize * 0.5, knobSize * 0.5);

  drawDualGridInBar(bar.y, bar.h, metrics);

  if (machineState.loopEnabled && machineState.loopEndSample > machineState.loopStartSample) {
    var loopRect = clipRectToTimeline({
      x: xFromSample(machineState.loopStartSample, metrics),
      y: bar.y,
      w: ((machineState.loopEndSample - machineState.loopStartSample) / viewLengthSamples) * metrics.timelineW,
      h: bar.h
    }, metrics);
    if (loopRect.w > 0) {
      setColor([loopColor[0], loopColor[1], loopColor[2], 0.95]);
      mgraphics.set_line_width(1.5);
      mgraphics.move_to(loopRect.x, loopRect.y + loopRect.h * 0.5);
      mgraphics.line_to(loopRect.x + Math.max(2, loopRect.w), loopRect.y + loopRect.h * 0.5);
      mgraphics.stroke();
    }
  }
}

function drawPhaseProcess(metrics) {
  if (!phaseProcess.enabled) {
    return;
  }
  var source = machines[phaseProcess.referenceMachineKey] || machines.A;
  var target = machines[phaseProcess.targetMachineKey] || machines.B;
  var referenceX = xFromSample(source.playheadSample || 0, metrics);
  var targetX = xFromSample(target.playheadSample || 0, metrics);
  var midY = (metrics.machineBarA.y + metrics.machineBarB.y + metrics.machineBarB.h) * 0.5;
  var color = machineColor(phaseProcess.targetMachineKey);
  setColor([color[0], color[1], color[2], 0.24]);
  mgraphics.set_line_width(5);
  mgraphics.move_to(referenceX, midY);
  mgraphics.line_to(targetX, midY);
  mgraphics.stroke();

  setColor(color);
  mgraphics.set_line_width(1.5);
  mgraphics.move_to(referenceX, midY);
  mgraphics.line_to(targetX, midY);
  mgraphics.stroke();

  var progress = phaseProcess.returning
    ? Math.min(1, phaseProcess.returnElapsedSamples / Math.max(1, phaseProcess.returnSamples))
    : Math.min(1, phaseProcess.elapsedSamples / Math.max(1, phaseProcess.cycleSamples));
  var progressW = Math.max(2, metrics.timelineW * progress);
  var y = metrics.machineBarB.y - 4;
  setColor([color[0], color[1], color[2], 0.72]);
  fillRoundedRect(metrics.timelineX, y, progressW, 3, 1.5);

  mgraphics.select_font_face("Arial");
  mgraphics.set_font_size(9);
  var label = "PHASE " + phaseProcess.referenceMachineKey + ">" + phaseProcess.targetMachineKey +
    (phaseProcess.returning ? " RETURN" : phaseProcess.direction < 0 ? " SLOW" : " FAST");
  setColor(colors.cream);
  mgraphics.move_to(metrics.pad + 2, metrics.machineBarB.y - 3);
  mgraphics.show_text(label);
}

function drawPhasePrintView(metrics) {
  var color = machineColor(phasePrintView.destinationMachineKey);
  var x = metrics.timelineX;
  var w = metrics.timelineW;
  var y = Math.max(metrics.pad + metrics.loopBarHeight + 1, metrics.machineBarB.y - 15);
  var h = 10;
  var cycleMs = Math.max(1, phasePrintView.cycleMs);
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
  mgraphics.set_line_width(2);
  mgraphics.move_to(markerX, y - 1);
  mgraphics.line_to(markerX, y + h + 1);
  mgraphics.stroke();
}

function phasePrintPhase() {
  if (!phasePrintView.active && !phaseProcess.enabled) {
    return 0;
  }
  var startedAt = phasePrintView.active ? phasePrintView.startedAtMs : phasePreviewStartedAtMs;
  var elapsed = (new Date()).getTime() - (startedAt || (new Date()).getTime());
  return (elapsed % Math.max(1, phasePrintView.cycleMs)) / Math.max(1, phasePrintView.cycleMs);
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
  mgraphics.set_line_width(machineState.isPlaying ? 3 : 2);
  mgraphics.move_to(x, y1);
  mgraphics.line_to(x, y2);
  mgraphics.stroke();
}

function drawTransferTrackOutline(lane, x, y, w, h) {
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

function drawDashedVertical(x, y1, y2, color) {
  var metrics = layoutMetrics();
  if (x < metrics.timelineX || x > metrics.timelineX + metrics.timelineW) {
    return;
  }
  mgraphics.set_source_rgba(color[0], color[1], color[2], 0.75);
  mgraphics.set_line_width(1);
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
