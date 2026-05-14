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
  const sources = [];
  const sourceIds = [];

  function addSource(length, offset = 0, audioOverride = null) {
    const audio = audioOverride || sourceArrays(length, offset);
    const id = engine.createSource({ ...audio, type: "golden_fixture" });
    sourceIds.push(id);
    sources.push({ id, ...audio });
    return id;
  }

  const takes = [];
  function addTake(params) {
    const id = engine.createTake(params);
    const take = engine.snapshot().takes.find((item) => item.id === id);
    takes.push(take);
    return id;
  }

  const expectations = setup({ engine, addSource, addTake, sourceIds });
  return {
    name,
    engine: {
      sampleRate: engine.sampleRate,
      tapeLengthSamples: engine.tapeLengthSamples,
    },
    sources,
    takes,
    tracks: engine.snapshot().tracks,
    loop: engine.snapshot().loop,
    transport: engine.snapshot().transport,
    dualTape: engine.snapshot().dualTape,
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
