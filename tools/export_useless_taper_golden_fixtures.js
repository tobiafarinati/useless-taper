"use strict";

const fs = require("fs");
const path = require("path");
const { UselessTaperEngine } = require("../src/useless_taper_engine");

function makeEngine() {
  return new UselessTaperEngine({ sampleRate: 48000, tapeLengthSamples: 48000 * 60, undoLevels: 7 });
}

function sourceArrays(length, offset = 0) {
  return {
    left: Array.from({ length }, (_, i) => offset + i),
    right: Array.from({ length }, (_, i) => -(offset + i)),
  };
}

function cycleTone(length, cycles, amp = 0.5, phase = 0) {
  return Array.from({ length }, (_, i) => {
    const angle = phase + (Math.PI * 2 * cycles * i) / length;
    return Number((Math.sin(angle) * amp).toFixed(9));
  });
}

function pulseTrain(length, every, amp = 0.8) {
  return Array.from({ length }, (_, i) => (i % every === 0 ? amp : 0));
}

function roundBuffer(buffer) {
  return {
    left: buffer.left.map((value) => Number(value.toFixed(9))),
    right: buffer.right.map((value) => Number(value.toFixed(9))),
  };
}

function buildCase(name, setup) {
  const engine = makeEngine();

  function addSource(length, offset = 0, audioOverride = null) {
    const audio = audioOverride || sourceArrays(length, offset);
    const id = engine.createSource({ ...audio, type: "golden_fixture" });
    return id;
  }

  function addTake(params) {
    const id = engine.createTake(params);
    return id;
  }

  const expectations = setup({ engine, addSource, addTake });
  const snapshot = engine.snapshot();
  const sources = snapshot.sources.map((source) => {
    const audio = engine.sourceAudio.get(source.id);
    return { id: source.id, left: audio.left, right: audio.right };
  });
  return {
    name,
    engine: {
      sampleRate: engine.sampleRate,
      tapeLengthSamples: engine.tapeLengthSamples,
    },
    sources,
    takes: snapshot.takes,
    tracks: snapshot.tracks,
    loop: snapshot.loop,
    transport: snapshot.transport,
    dualTape: snapshot.dualTape,
    expectations,
  };
}

const cases = [
  buildCase("empty_engine", ({ engine }) => ({
    snapshotTakeCount: engine.snapshot().takes.length,
    renderMix: { startSample: 0, lengthSamples: 4, ...roundBuffer(engine.renderMix(0, 4)) },
  })),

  buildCase("single_take_gap_silence", ({ engine, addSource, addTake }) => {
    const sourceId = addSource(100, 10);
    addTake({ track: 0, startSample: 10, lengthSamples: 50, sourceId, sourceStartSample: 0 });
    return {
      readAt: [
        { track: 0, sample: 9, value: engine.readAt(0, 9) },
        { track: 0, sample: 10, value: engine.readAt(0, 10) },
        { track: 0, sample: 59, value: engine.readAt(0, 59) },
        { track: 0, sample: 60, value: engine.readAt(0, 60) },
      ],
      renderTrack: { track: 0, startSample: 8, lengthSamples: 6, ...roundBuffer(engine.renderTrack(0, 8, 6)) },
    };
  }),

  buildCase("multitrack_mute_mix", ({ engine, addSource, addTake }) => {
    const sourceA = addSource(8);
    const sourceB = addSource(8, 100);
    addTake({ track: 0, startSample: 0, lengthSamples: 8, sourceId: sourceA });
    addTake({ track: 1, startSample: 0, lengthSamples: 8, sourceId: sourceB });
    engine.setTrackMute(1, true);
    return {
      renderMix: { startSample: 0, lengthSamples: 4, ...roundBuffer(engine.renderMix(0, 4)) },
    };
  }),

  buildCase("source_tape_time_mapping", ({ engine, addSource, addTake }) => {
    const sourceId = addSource(8, 10);
    addTake({ track: 0, startSample: 0, lengthSamples: 4, sourceId, sourceStartSample: 0, sourceLengthSamples: 8 });
    return {
      renderTrack: { track: 0, startSample: 0, lengthSamples: 4, ...roundBuffer(engine.renderTrack(0, 0, 4)) },
    };
  }),

  buildCase("loop_wrap_transport", ({ engine }) => {
    engine.seek(95);
    engine.setLoop(90, 100);
    engine.loopOn();
    engine.advanceTransport(8);
    return {
      playheadSample: engine.snapshot().transport.playheadSample,
    };
  }),

  buildCase("musical_phrase_level_pan_mix", ({ engine, addSource, addTake }) => {
    const toneA = {
      left: cycleTone(32, 2, 0.6),
      right: cycleTone(32, 2, 0.45, Math.PI / 8),
    };
    const toneB = {
      left: pulseTrain(32, 8, 0.7),
      right: pulseTrain(32, 8, -0.35),
    };
    const sourceA = addSource(32, 0, toneA);
    const sourceB = addSource(32, 0, toneB);
    addTake({ track: 0, startSample: 0, lengthSamples: 32, sourceId: sourceA });
    addTake({ track: 1, startSample: 4, lengthSamples: 24, sourceId: sourceB, sourceStartSample: 4, sourceLengthSamples: 24 });
    engine.setTrackLevel(0, 0.75);
    engine.setTrackPan(0, -0.25);
    engine.setTrackLevel(1, 0.5);
    engine.setTrackPan(1, 0.5);
    return {
      renderMix: { startSample: 0, lengthSamples: 16, ...roundBuffer(engine.renderMix(0, 16)) },
    };
  }),

  buildCase("dual_tape_independent_machine_mix", ({ engine, addSource, addTake }) => {
    const sourceA = addSource(16, 0);
    const sourceB = addSource(16, 100);
    addTake({ track: 0, startSample: 0, lengthSamples: 16, sourceId: sourceA });
    addTake({ track: 2, startSample: 0, lengthSamples: 16, sourceId: sourceB });
    engine.setDualMode(true);
    engine.seekMachine("A", 0);
    engine.seekMachine("B", 4);
    return {
      renderDualMix: { lengthSamples: 6, ...roundBuffer(engine.renderDualMix(6)) },
    };
  }),

  buildCase("dual_tape_reverse_and_loop_mix", ({ engine, addSource, addTake }) => {
    const sourceA = addSource(16, 0);
    const sourceB = addSource(16, 50);
    addTake({ track: 0, startSample: 0, lengthSamples: 16, sourceId: sourceA });
    addTake({ track: 2, startSample: 0, lengthSamples: 16, sourceId: sourceB });
    engine.setDualMode(true);
    engine.seekMachine("A", 3);
    engine.setMachineDirection("A", -1);
    engine.setMachineLoop("B", 0, 4);
    engine.machineLoopOn("B");
    engine.seekMachine("B", 2);
    return {
      renderDualMix: { lengthSamples: 6, ...roundBuffer(engine.renderDualMix(6)) },
    };
  }),

  buildCase("dual_tape_phase_forward_advance", ({ engine }) => {
    engine.setDualMode(true);
    engine.seekMachine("A", 1000);
    engine.seekMachine("B", 1000);
    engine.setPhaseProcess({
      referenceMachineId: "A",
      targetMachineId: "B",
      amountSamples: 480,
      cycleSamples: 4800,
      direction: 1,
      returnMode: "off",
      returnSamples: 2400,
      enabled: true,
    });
    engine.playMachine("A");
    engine.playMachine("B");
    return {
      advanceDualTransport: {
        frames: 7200,
        machinePlayheads: { A: 8200, B: 8680 },
        phase: { elapsedSamples: 4800, returning: false },
      },
    };
  }),

  buildCase("dual_tape_phase_return_cycle_advance", ({ engine }) => {
    engine.setDualMode(true);
    engine.seekMachine("A", 1000);
    engine.seekMachine("B", 1000);
    engine.setPhaseProcess({
      referenceMachineId: "A",
      targetMachineId: "B",
      amountSamples: 480,
      cycleSamples: 4800,
      direction: 1,
      returnMode: "cycle",
      returnSamples: 2400,
      enabled: true,
    });
    engine.playMachine("A");
    engine.playMachine("B");
    return {
      advanceDualTransport: {
        frames: 8400,
        machinePlayheads: { A: 9400, B: 9520 },
        phase: { elapsedSamples: 1200, returning: false },
      },
    };
  }),

  buildCase("resample_normal_speed", ({ engine, addSource, addTake }) => {
    const sourceId = addSource(16, 0);
    addTake({ track: 0, startSample: 0, lengthSamples: 16, sourceId });
    engine.seek(4);
    engine.beginResample(2);
    engine.toggleResampleSourceTrack(0);
    engine.setResampleReadHead(0);
    engine.advanceResample(6);
    engine.commitResample();
    return {
      resample: {
        targetTrack: 2,
        sourceTrackMask: 1,
        startedAtSample: 4,
        lengthSamples: 6,
        readSpeed: 1,
        readDirection: 1,
      },
      renderTrack: { track: 2, startSample: 4, lengthSamples: 6, ...roundBuffer(engine.renderTrack(2, 4, 6)) },
    };
  }),

  buildCase("resample_reverse_source", ({ engine, addSource, addTake }) => {
    const sourceId = addSource(16, 0);
    addTake({ track: 0, startSample: 0, lengthSamples: 16, sourceId });
    engine.seek(3);
    engine.beginResample(1);
    engine.toggleResampleSourceTrack(0);
    engine.setResampleReadHead(8);
    engine.setResampleReadDirection(-1);
    engine.advanceResample(5);
    engine.commitResample();
    return {
      resample: {
        targetTrack: 1,
        sourceTrackMask: 1,
        startedAtSample: 3,
        lengthSamples: 5,
        readSpeed: 1,
        readDirection: -1,
      },
      renderTrack: { track: 1, startSample: 3, lengthSamples: 5, ...roundBuffer(engine.renderTrack(1, 3, 5)) },
    };
  }),

  buildCase("resample_source_seek_discontinuity", ({ engine, addSource, addTake }) => {
    const sourceId = addSource(24, 0);
    addTake({ track: 0, startSample: 0, lengthSamples: 24, sourceId });
    engine.beginResample(1);
    engine.toggleResampleSourceTrack(0);
    engine.setResampleReadHead(0);
    engine.advanceResample(3);
    engine.setResampleReadHead(12);
    engine.advanceResample(3);
    engine.commitResample();
    return {
      resample: {
        targetTrack: 1,
        sourceTrackMask: 1,
        startedAtSample: 0,
        lengthSamples: 6,
        discontinuityAt: 3,
      },
      renderTrack: { track: 1, startSample: 0, lengthSamples: 6, ...roundBuffer(engine.renderTrack(1, 0, 6)) },
    };
  }),

  buildCase("phase_normal_resample_capture", ({ engine, addSource, addTake }) => {
    const sourceId = addSource(24, 0);
    addTake({ track: 0, startSample: 0, lengthSamples: 24, sourceId });
    engine.setPhase({
      enabled: true,
      assignment: "normal",
      target: "read_speed",
      waveform: "square",
      valueA: 2,
      valueB: 2,
      cycleSamples: 8,
    });
    engine.beginResample(1);
    engine.toggleResampleSourceTrack(0);
    engine.setResampleReadHead(0);
    engine.advanceResample(6);
    engine.commitResample();
    return {
      phase: {
        assignment: "normal",
        target: "read_speed",
        valueA: 2,
        valueB: 2,
        elapsedSamples: 6,
      },
      resample: {
        targetTrack: 1,
        sourceTrackMask: 1,
        startedAtSample: 0,
        lengthSamples: 6,
        phaseAssigned: true,
      },
      renderTrack: { track: 1, startSample: 0, lengthSamples: 6, ...roundBuffer(engine.renderTrack(1, 0, 6)) },
    };
  }),

  buildCase("resample_dual_a_to_b", ({ engine, addSource, addTake }) => {
    const sourceId = addSource(32, 0);
    addTake({ track: 0, startSample: 0, lengthSamples: 32, sourceId });
    engine.setDualMode(true);
    engine.seekMachine("A", 10);
    engine.seekMachine("B", 20);
    engine.setMachineSpeed("A", 2);
    engine.setMachineDirection("A", -1);
    engine.beginResample(3);
    engine.toggleResampleSourceTrack(0);
    engine.advanceResample(4);
    engine.commitResample();
    return {
      resample: {
        targetTrack: 3,
        targetMachineId: "B",
        sourceTrackMask: 1,
        sourceMachineId: "A",
        startedAtSample: 20,
        lengthSamples: 4,
      },
      renderTrack: { track: 3, startSample: 20, lengthSamples: 4, ...roundBuffer(engine.renderTrack(3, 20, 4)) },
    };
  }),

  buildCase("resample_dual_b_to_a_edge_preserve", ({ engine, addSource, addTake }) => {
    const sourceB = addSource(8, 200);
    const oldA = addSource(10, 50);
    addTake({ track: 2, startSample: 0, lengthSamples: 8, sourceId: sourceB });
    addTake({ track: 0, startSample: 5, lengthSamples: 10, sourceId: oldA });
    engine.setDualMode(true);
    engine.seekMachine("A", 7);
    engine.seekMachine("B", 0);
    engine.beginResample(0);
    engine.toggleResampleSourceTrack(2);
    engine.advanceResample(4);
    engine.commitResample();
    return {
      resample: {
        targetTrack: 0,
        targetMachineId: "A",
        sourceTrackMask: 4,
        sourceMachineId: "B",
        startedAtSample: 7,
        lengthSamples: 4,
      },
      renderTrack: { track: 0, startSample: 5, lengthSamples: 8, ...roundBuffer(engine.renderTrack(0, 5, 8)) },
    };
  }),

  buildCase("dual_tape_phase_print_a_to_b", ({ engine, addSource, addTake }) => {
    const sourceA = addSource(32, 0);
    const oldB = addSource(12, 900);
    addTake({ track: 0, startSample: 0, lengthSamples: 32, sourceId: sourceA });
    addTake({ track: 2, startSample: 0, lengthSamples: 12, sourceId: oldB });
    engine.setDualMode(true);
    engine.seekMachine("A", 0);
    engine.seekMachine("B", 2);
    engine.phasePrint({
      sourceMachineId: "A",
      destinationMachineId: "B",
      startSample: 2,
      lengthSamples: 8,
      waveform: "triangle",
      valueA: 0,
      valueB: 3,
      cycleSamples: 8,
    });
    return {
      phasePrint: {
        sourceMachineId: "A",
        destinationMachineId: "B",
        destinationTrack: 2,
        startSample: 2,
        lengthSamples: 8,
        waveform: "triangle",
        valueA: 0,
        valueB: 3,
        cycleSamples: 8,
      },
      renderTrack: { track: 2, startSample: 0, lengthSamples: 12, ...roundBuffer(engine.renderTrack(2, 0, 12)) },
    };
  }),

  buildCase("dual_tape_phase_print_b_to_a", ({ engine, addSource, addTake }) => {
    const sourceB = addSource(32, 100);
    const oldA = addSource(10, -50);
    addTake({ track: 2, startSample: 0, lengthSamples: 32, sourceId: sourceB });
    addTake({ track: 0, startSample: 0, lengthSamples: 10, sourceId: oldA });
    engine.setDualMode(true);
    engine.seekMachine("B", 0);
    engine.seekMachine("A", 1);
    engine.phasePrint({
      sourceMachineId: "B",
      destinationMachineId: "A",
      startSample: 1,
      lengthSamples: 6,
      waveform: "ramp_up",
      valueA: 0,
      valueB: 4,
      cycleSamples: 6,
    });
    return {
      phasePrint: {
        sourceMachineId: "B",
        destinationMachineId: "A",
        destinationTrack: 0,
        startSample: 1,
        lengthSamples: 6,
        waveform: "ramp_up",
        valueA: 0,
        valueB: 4,
        cycleSamples: 6,
      },
      renderTrack: { track: 0, startSample: 0, lengthSamples: 10, ...roundBuffer(engine.renderTrack(0, 0, 10)) },
    };
  }),

  buildCase("dual_tape_phase_print_read_speed", ({ engine, addSource, addTake }) => {
    const sourceA = addSource(32, 0);
    addTake({ track: 0, startSample: 0, lengthSamples: 32, sourceId: sourceA });
    engine.setDualMode(true);
    engine.seekMachine("A", 0);
    engine.seekMachine("B", 0);
    engine.phasePrint({
      sourceMachineId: "A",
      destinationMachineId: "B",
      startSample: 0,
      lengthSamples: 8,
      target: "read_speed",
      waveform: "triangle",
      valueA: 0.75,
      valueB: 1.25,
      cycleSamples: 8,
    });
    return {
      phasePrint: {
        sourceMachineId: "A",
        destinationMachineId: "B",
        destinationTrack: 2,
        startSample: 0,
        lengthSamples: 8,
        target: "read_speed",
        waveform: "triangle",
        valueA: 0.75,
        valueB: 1.25,
        cycleSamples: 8,
      },
      renderTrack: { track: 2, startSample: 0, lengthSamples: 8, ...roundBuffer(engine.renderTrack(2, 0, 8)) },
    };
  }),
];

const output = {
  schemaVersion: 1,
  generatedBy: "tools/export_useless_taper_golden_fixtures.js",
  note: "Golden fixtures from the JS oracle for C++ parity tests.",
  cases,
};

const outputPath = process.argv[2] || path.join(__dirname, "..", "fixtures", "useless_taper_core_golden.json");
fs.mkdirSync(path.dirname(outputPath), { recursive: true });
fs.writeFileSync(outputPath, `${JSON.stringify(output, null, 2)}\n`);
console.log(`wrote ${cases.length} golden fixture cases to ${outputPath}`);
