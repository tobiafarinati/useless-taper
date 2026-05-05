"use strict";

const assert = require("assert");
const { UselessTaperEngine, ErrorCodes } = require("../src/useless_taper_engine");

const EXPECTED_ERROR_CODES = new Set([
  ErrorCodes.CLIPBOARD_EMPTY,
  ErrorCodes.COLLISION_BLOCKED,
  ErrorCodes.INVALID_COMMAND,
  ErrorCodes.INVALID_LOOP_RANGE,
  ErrorCodes.INVALID_SELECTION,
  ErrorCodes.INVALID_SOURCE_ID,
  ErrorCodes.INVALID_TAKE_ID,
  ErrorCodes.JOIN_NOT_POSSIBLE,
  ErrorCodes.NOTHING_SELECTED,
  ErrorCodes.OVERLAP_DETECTED,
  ErrorCodes.REDO_EMPTY,
  ErrorCodes.SOURCE_POOL_FULL,
  ErrorCodes.UNDO_EMPTY,
  ErrorCodes.ZERO_LENGTH_TAKE,
]);

function mulberry32(seed) {
  let value = seed >>> 0;
  return () => {
    value += 0x6d2b79f5;
    let t = value;
    t = Math.imul(t ^ (t >>> 15), t | 1);
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}

function makeRng(seed) {
  const random = mulberry32(seed);
  return {
    float: () => random(),
    int: (min, max) => min + Math.floor(random() * (max - min + 1)),
    chance: (p) => random() < p,
    pick: (items) => items[Math.floor(random() * items.length)],
  };
}

function makeEngine() {
  return new UselessTaperEngine({ sampleRate: 100, tapeLengthSamples: 400, undoLevels: 7, maxSources: 128, maxTakes: 128 });
}

function makeSource(engine, rng, len = rng.int(4, 32)) {
  const offset = rng.int(-20, 20);
  const left = Array.from({ length: len }, (_, i) => Number((offset + Math.sin(i / 3) + i * 0.1).toFixed(6)));
  const right = Array.from({ length: len }, (_, i) => Number((-offset + Math.cos(i / 5) - i * 0.05).toFixed(6)));
  return engine.createSource({ left, right, type: "fuzz" });
}

function activeTakes(engine) {
  return engine.snapshot().takes;
}

function takesOnTrack(engine, track) {
  return activeTakes(engine).filter((take) => take.track === track);
}

function nonOverlappingStart(engine, rng, track, length) {
  const tapeLength = engine.tapeLengthSamples;
  for (let attempt = 0; attempt < 40; attempt += 1) {
    const start = rng.int(0, Math.max(0, tapeLength - length));
    const overlaps = takesOnTrack(engine, track).some((take) =>
      start < take.startSample + take.lengthSamples && start + length > take.startSample
    );
    if (!overlaps) return start;
  }
  return null;
}

function assertSnapshotProperties(engine) {
  const snap = engine.snapshot();
  assert.strictEqual(snap.takes.length, activeTakes(engine).length);

  const sourceIds = new Set(snap.sources.map((source) => source.id));
  const byTrack = new Map();

  for (const take of snap.takes) {
    assert.ok(sourceIds.has(take.sourceId), `take ${take.id} references missing source ${take.sourceId}`);
    assert.ok(Number.isInteger(take.startSample) && take.startSample >= 0);
    assert.ok(Number.isInteger(take.lengthSamples) && take.lengthSamples > 0);
    assert.ok(take.startSample + take.lengthSamples <= engine.tapeLengthSamples);
    assert.ok(Number.isInteger(take.sourceStartSample) && take.sourceStartSample >= 0);
    assert.ok(Number.isInteger(take.sourceLengthSamples) && take.sourceLengthSamples > 0);

    const source = snap.sources.find((item) => item.id === take.sourceId);
    assert.ok(take.sourceStartSample + take.sourceLengthSamples <= source.lengthSamples);

    const key = `${take.tapeId}:${take.track}`;
    if (!byTrack.has(key)) byTrack.set(key, []);
    byTrack.get(key).push(take);
  }

  for (const takes of byTrack.values()) {
    takes.sort((a, b) => a.startSample - b.startSample || a.id - b.id);
    for (let i = 1; i < takes.length; i += 1) {
      assert.ok(
        takes[i - 1].startSample + takes[i - 1].lengthSamples <= takes[i].startSample,
        `overlap between takes ${takes[i - 1].id} and ${takes[i].id}`
      );
    }
  }

  for (let i = 1; i < snap.takes.length; i += 1) {
    const prev = snap.takes[i - 1];
    const next = snap.takes[i];
    assert.ok(
      prev.tapeId < next.tapeId ||
        (prev.tapeId === next.tapeId && prev.track < next.track) ||
        (prev.tapeId === next.tapeId && prev.track === next.track && prev.startSample < next.startSample) ||
        (prev.tapeId === next.tapeId && prev.track === next.track && prev.startSample === next.startSample && prev.id < next.id),
      "snapshot takes are not stably sorted"
    );
  }

  const mix = engine.renderMix(0, 16);
  assert.strictEqual(mix.left.length, 16);
  assert.strictEqual(mix.right.length, 16);
  for (const value of [...mix.left, ...mix.right]) {
    assert.ok(Number.isFinite(value), "render produced non-finite sample");
  }
}

function maybeSerializeRoundTrip(engine, step) {
  if (step % 25 !== 0) return;
  const before = engine.renderMix(0, 32);
  const restored = new UselessTaperEngine({ sampleRate: 100, tapeLengthSamples: 400 });
  restored.restoreProject(engine.serializeProject());
  const after = restored.renderMix(0, 32);
  assert.deepStrictEqual(after, before);
}

function applyRandomOperation(engine, rng) {
  const op = rng.pick([
    "create_take",
    "split",
    "lift",
    "drop",
    "join",
    "record",
    "overdub",
    "undo",
    "redo",
    "loop",
    "switch_tape",
    "erase_tape",
  ]);

  if (op === "create_take") {
    const track = rng.int(0, 3);
    const len = rng.int(4, 24);
    const start = nonOverlappingStart(engine, rng, track, len);
    if (start == null) return;
    const sourceId = makeSource(engine, rng, rng.int(len, len + 12));
    engine.createTake({ track, startSample: start, lengthSamples: len, sourceId, sourceStartSample: 0, sourceLengthSamples: len });
    return;
  }

  if (op === "split") {
    const takes = activeTakes(engine).filter((take) => take.lengthSamples > 2);
    if (!takes.length) return;
    const take = rng.pick(takes);
    engine.selectTake(take.id);
    engine.seek(rng.int(take.startSample + 1, take.startSample + take.lengthSamples - 1));
    engine.splitAtPlayhead();
    return;
  }

  if (op === "lift") {
    const takes = activeTakes(engine);
    if (!takes.length) return;
    engine.selectTake(rng.pick(takes).id);
    engine.liftSelection();
    return;
  }

  if (op === "drop") {
    const start = rng.int(0, engine.tapeLengthSamples - 1);
    engine.seek(start);
    engine.dropAtPlayhead({ replaceOverlap: rng.chance(0.7) });
    return;
  }

  if (op === "join") {
    const takes = activeTakes(engine);
    if (!takes.length) return;
    engine.selectTake(rng.pick(takes).id);
    engine.joinSelectedTake();
    return;
  }

  if (op === "record" || op === "overdub") {
    const track = rng.int(0, 3);
    const len = rng.int(2, 16);
    const start = op === "record"
      ? (nonOverlappingStart(engine, rng, track, len) ?? rng.int(0, engine.tapeLengthSamples - len))
      : rng.int(0, engine.tapeLengthSamples - len);
    const left = Array.from({ length: len }, (_, i) => Number((rng.int(-3, 3) + i / 10).toFixed(6)));
    const right = Array.from({ length: len }, (_, i) => Number((rng.int(-3, 3) - i / 10).toFixed(6)));
    engine.startRecord({ track, startSample: start });
    engine.recordSamples(left, right);
    engine.stopRecord();
    return;
  }

  if (op === "undo") {
    engine.undo();
    return;
  }

  if (op === "redo") {
    engine.redo();
    return;
  }

  if (op === "loop") {
    const start = rng.int(0, 300);
    const end = rng.int(start + 2, 400);
    engine.setLoop(start, end);
    if (rng.chance(0.5)) engine.loopOn();
    else engine.loopOff();
    return;
  }

  if (op === "switch_tape") {
    engine.selectTape(rng.int(0, 3));
    return;
  }

  if (op === "erase_tape") {
    engine.eraseTape(rng.int(0, 3));
  }
}

function runSequence(seed, steps) {
  const rng = makeRng(seed);
  const engine = makeEngine();

  for (let step = 0; step < steps; step += 1) {
    try {
      applyRandomOperation(engine, rng);
    } catch (error) {
      if (!EXPECTED_ERROR_CODES.has(error.code)) {
        error.message = `seed ${seed} step ${step}: ${error.message}`;
        throw error;
      }
    }
    assertSnapshotProperties(engine);
    maybeSerializeRoundTrip(engine, step);
  }
}

const seeds = [1, 2, 3, 4, 5, 11, 23, 42, 99, 1234];
const steps = 160;

for (const seed of seeds) {
  runSequence(seed, steps);
  console.log(`ok fuzz seed ${seed} - ${steps} steps`);
}

console.log(`# ${seeds.length}/${seeds.length} fuzz sequences passed`);
