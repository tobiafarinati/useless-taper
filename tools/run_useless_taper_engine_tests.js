"use strict";

const assert = require("assert");
const { UselessTaperEngine, ErrorCodes } = require("../src/useless_taper_engine");

const tests = [];
function test(name, fn) {
  tests.push({ name, fn });
}

function makeEngine() {
  return new UselessTaperEngine({ sampleRate: 48000, tapeLengthSamples: 48000 * 60, undoLevels: 7 });
}

function source(engine, len = 1000, offset = 0) {
  const left = Array.from({ length: len }, (_, i) => i + offset);
  const right = Array.from({ length: len }, (_, i) => -(i + offset));
  return engine.createSource({ left, right, type: "test" });
}

function constantSource(engine, len, leftValue, rightValue = leftValue) {
  return engine.createSource({
    left: Array.from({ length: len }, () => leftValue),
    right: Array.from({ length: len }, () => rightValue),
    type: "constant",
  });
}

function assertArrayClose(actual, expected, epsilon = 1e-9) {
  assert.strictEqual(actual.length, expected.length);
  for (let i = 0; i < expected.length; i += 1) {
    assert.ok(Math.abs(actual[i] - expected[i]) <= epsilon, `index ${i}: expected ${expected[i]}, got ${actual[i]}`);
  }
}

test("creates source and take", () => {
  const engine = makeEngine();
  const sid = source(engine, 100);
  const tid = engine.createTake({ startSample: 10, lengthSamples: 50, sourceId: sid });
  assert.strictEqual(tid, 1);
  assert.strictEqual(engine.snapshot().takes.length, 1);
  assert.deepStrictEqual(engine.readAt(0, 10), [0, 0]);
  assert.deepStrictEqual(engine.readAt(0, 59), [49, -49]);
  assert.deepStrictEqual(engine.readAt(0, 60), [0, 0]);
});

test("rejects same-track overlap", () => {
  const engine = makeEngine();
  const sid = source(engine, 100);
  engine.createTake({ startSample: 0, lengthSamples: 50, sourceId: sid });
  assert.throws(
    () => engine.createTake({ startSample: 25, lengthSamples: 10, sourceId: sid }),
    (err) => err.code === ErrorCodes.OVERLAP_DETECTED
  );
  assert.strictEqual(engine.snapshot().takes.length, 1);
});

test("allows overlap on different tracks", () => {
  const engine = makeEngine();
  const sid = source(engine, 100);
  engine.createTake({ track: 0, startSample: 0, lengthSamples: 50, sourceId: sid });
  engine.createTake({ track: 1, startSample: 25, lengthSamples: 50, sourceId: sid });
  assert.strictEqual(engine.snapshot().takes.length, 2);
});

test("split at playhead creates two source-contiguous takes", () => {
  const engine = makeEngine();
  const sid = source(engine, 100);
  const tid = engine.createTake({ startSample: 0, lengthSamples: 100, sourceId: sid });
  engine.selectTake(tid);
  engine.seek(40);
  const [left, right] = engine.splitAtPlayhead();
  const takes = engine.snapshot().takes.sort((a, b) => a.startSample - b.startSample);
  assert.strictEqual(takes.length, 2);
  assert.deepStrictEqual([takes[0].id, takes[1].id], [left, right]);
  assert.strictEqual(takes[0].lengthSamples, 40);
  assert.strictEqual(takes[1].startSample, 40);
  assert.strictEqual(takes[1].sourceStartSample, 40);
});

test("splitSelectionByGrid splits selected range at beat or bar markers without moving audio", () => {
  const engine = new UselessTaperEngine({ sampleRate: 100, tapeLengthSamples: 2000 });
  const sid = source(engine, 200);
  engine.createTake({ track: 0, startSample: 0, lengthSamples: 200, sourceId: sid });
  engine.setTapeGrid(0, { bpm: 120, beatsPerBar: 2, grid: "beat" });
  engine.selectRange(0, 20, 130);
  engine.splitSelectionByGrid("bar");
  const takes = engine.snapshot().takes;
  assert.deepStrictEqual(takes.map((take) => [take.startSample, take.lengthSamples, take.sourceStartSample]), [
    [0, 100, 0],
    [100, 100, 100],
  ]);
  assertArrayClose(engine.renderTrack(0, 95, 10).left, [95, 96, 97, 98, 99, 100, 101, 102, 103, 104]);
});

test("split at boundaries is no-op", () => {
  const engine = makeEngine();
  const sid = source(engine, 100);
  const tid = engine.createTake({ startSample: 10, lengthSamples: 50, sourceId: sid });
  engine.selectTake(tid);
  engine.seek(10);
  const result = engine.splitAtPlayhead();
  assert.deepStrictEqual(result, [tid]);
  assert.strictEqual(engine.snapshot().takes.length, 1);
});

test("lift selected take removes it and preserves clipboard", () => {
  const engine = makeEngine();
  const sid = source(engine, 100);
  const tid = engine.createTake({ startSample: 20, lengthSamples: 40, sourceId: sid, sourceStartSample: 10 });
  engine.selectTake(tid);
  const clip = engine.liftSelection();
  assert.strictEqual(engine.snapshot().takes.length, 0);
  assert.strictEqual(clip.valid, true);
  assert.strictEqual(clip.entries[0].relativeStartSample, 0);
  assert.strictEqual(clip.entries[0].sourceStartSample, 10);
});

test("drop clipboard creates take and advances playhead", () => {
  const engine = makeEngine();
  const sid = source(engine, 100);
  const tid = engine.createTake({ startSample: 20, lengthSamples: 40, sourceId: sid });
  engine.selectTake(tid);
  engine.liftSelection();
  engine.seek(100);
  const [created] = engine.dropAtPlayhead();
  const take = engine.getTake(created);
  assert.strictEqual(take.startSample, 100);
  assert.strictEqual(take.lengthSamples, 40);
  assert.strictEqual(engine.snapshot().transport.playheadSample, 140);
  assert.strictEqual(engine.snapshot().clipboard.valid, true);
});

test("drop overlap replaces only overlapped span and preserves surrounding take pieces", () => {
  const engine = makeEngine();
  const sid = source(engine, 300);
  const base = engine.createTake({ startSample: 100, lengthSamples: 100, sourceId: sid, sourceStartSample: 0 });
  const clip = engine.createTake({ startSample: 0, lengthSamples: 40, sourceId: sid, sourceStartSample: 200 });
  engine.selectTake(clip);
  engine.liftSelection();
  engine.seek(130);
  engine.dropAtPlayhead();
  const takes = engine.snapshot().takes.sort((a, b) => a.startSample - b.startSample);
  assert.strictEqual(takes.length, 3);
  assert.deepStrictEqual(takes.map((t) => [t.startSample, t.lengthSamples]), [[100, 30], [130, 40], [170, 30]]);
  assert.ok(!takes.some((t) => t.id === base));
});

test("drop can refuse overlap without changing clipboard or takes", () => {
  const engine = makeEngine();
  const sid = source(engine, 300);
  engine.createTake({ startSample: 100, lengthSamples: 100, sourceId: sid, sourceStartSample: 0 });
  const clip = engine.createTake({ startSample: 0, lengthSamples: 40, sourceId: sid, sourceStartSample: 200 });
  engine.selectTake(clip);
  engine.liftSelection();
  engine.seek(130);
  assert.throws(
    () => engine.dropAtPlayhead({ replaceOverlap: false }),
    (err) => err.code === ErrorCodes.COLLISION_BLOCKED
  );
  const snap = engine.snapshot();
  assert.strictEqual(snap.clipboard.valid, true);
  assert.deepStrictEqual(snap.takes.map((t) => [t.startSample, t.lengthSamples]), [[100, 100]]);
});

test("slide clamps at neighboring takes", () => {
  const engine = makeEngine();
  const sid = source(engine, 500);
  engine.createTake({ startSample: 0, lengthSamples: 100, sourceId: sid, sourceStartSample: 0 });
  const middle = engine.createTake({ startSample: 150, lengthSamples: 50, sourceId: sid, sourceStartSample: 150 });
  engine.createTake({ startSample: 230, lengthSamples: 50, sourceId: sid, sourceStartSample: 230 });
  engine.selectTake(middle);
  const appliedRight = engine.slideSelectedTake(1000);
  assert.strictEqual(appliedRight, 30);
  assert.strictEqual(engine.getTake(middle).startSample, 180);
  const appliedLeft = engine.slideSelectedTake(-1000);
  assert.strictEqual(appliedLeft, -80);
  assert.strictEqual(engine.getTake(middle).startSample, 100);
});

test("join adjacent source-contiguous takes", () => {
  const engine = makeEngine();
  const sid = source(engine, 100);
  const a = engine.createTake({ startSample: 0, lengthSamples: 40, sourceId: sid, sourceStartSample: 0 });
  engine.createTake({ startSample: 40, lengthSamples: 60, sourceId: sid, sourceStartSample: 40 });
  engine.selectTake(a);
  const joined = engine.joinSelectedTake();
  const take = engine.getTake(joined);
  assert.strictEqual(engine.snapshot().takes.length, 1);
  assert.strictEqual(take.lengthSamples, 100);
});

test("joinSelectedTake renders adjacent non-contiguous takes with the same button", () => {
  const engine = makeEngine();
  const a = source(engine, 2);
  const b = source(engine, 2, 100);
  const first = engine.createTake({ startSample: 0, lengthSamples: 2, sourceId: a });
  engine.createTake({ startSample: 2, lengthSamples: 2, sourceId: b });
  engine.selectTake(first);
  const joined = engine.joinSelectedTake();
  const take = engine.getTake(joined);
  assert.deepStrictEqual([take.startSample, take.lengthSamples, take.sourceLengthSamples], [0, 4, 4]);
  assertArrayClose(engine.renderTrack(0, 0, 4).left, [0, 1, 100, 101]);
});

test("joinSelectedTake joins selected region into one rendered take", () => {
  const engine = makeEngine();
  const a = constantSource(engine, 2, 1);
  const b = constantSource(engine, 2, 2);
  engine.createTake({ track: 0, startSample: 10, lengthSamples: 2, sourceId: a });
  engine.createTake({ track: 0, startSample: 14, lengthSamples: 2, sourceId: b });
  engine.selectRange(0, 10, 16);
  const joined = engine.joinSelectedTake();
  const take = engine.getTake(joined);
  assert.deepStrictEqual([take.startSample, take.lengthSamples, take.sourceLengthSamples], [10, 6, 6]);
  assertArrayClose(engine.renderTrack(0, 10, 6).left, [1, 1, 0, 0, 2, 2]);
});

test("undo and redo restore metadata state", () => {
  const engine = makeEngine();
  const sid = source(engine, 100);
  const tid = engine.createTake({ startSample: 0, lengthSamples: 100, sourceId: sid });
  engine.selectTake(tid);
  engine.seek(40);
  engine.splitAtPlayhead();
  assert.strictEqual(engine.snapshot().takes.length, 2);
  engine.undo();
  assert.strictEqual(engine.snapshot().takes.length, 1);
  assert.strictEqual(engine.snapshot().takes[0].id, tid);
  engine.redo();
  assert.strictEqual(engine.snapshot().takes.length, 2);
});

test("undo restores lifted take and redo removes it again", () => {
  const engine = makeEngine();
  const sid = source(engine, 100);
  const tid = engine.createTake({ startSample: 10, lengthSamples: 50, sourceId: sid });
  engine.selectTake(tid);
  engine.liftSelection();
  assert.strictEqual(engine.snapshot().takes.length, 0);
  engine.undo();
  assert.strictEqual(engine.snapshot().takes.length, 1);
  assert.strictEqual(engine.snapshot().takes[0].id, tid);
  engine.redo();
  assert.strictEqual(engine.snapshot().takes.length, 0);
});

test("undo restores state before drop replace", () => {
  const engine = makeEngine();
  const sid = source(engine, 300);
  const base = engine.createTake({ startSample: 100, lengthSamples: 100, sourceId: sid, sourceStartSample: 0 });
  const clip = engine.createTake({ startSample: 0, lengthSamples: 40, sourceId: sid, sourceStartSample: 200 });
  engine.selectTake(clip);
  engine.liftSelection();
  engine.seek(130);
  engine.dropAtPlayhead();
  assert.strictEqual(engine.snapshot().takes.length, 3);
  engine.undo();
  const takes = engine.snapshot().takes;
  assert.strictEqual(takes.length, 1);
  assert.strictEqual(takes[0].id, base);
  assert.strictEqual(takes[0].startSample, 100);
  assert.strictEqual(takes[0].lengthSamples, 100);
});

test("redo is invalidated by new destructive command", () => {
  const engine = makeEngine();
  const sid = source(engine, 200);
  const tid = engine.createTake({ startSample: 0, lengthSamples: 100, sourceId: sid });
  engine.selectTake(tid);
  engine.seek(40);
  engine.splitAtPlayhead();
  engine.undo();
  const current = engine.snapshot().takes[0].id;
  engine.selectTake(current);
  engine.seek(60);
  engine.splitAtPlayhead();
  assert.strictEqual(engine.snapshot().undo.canRedo, false);
});

test("transaction rollback keeps state after invalid command", () => {
  const engine = makeEngine();
  const sid = source(engine, 100);
  engine.createTake({ startSample: 0, lengthSamples: 50, sourceId: sid });
  assert.throws(
    () => engine.createTake({ startSample: 10, lengthSamples: 10, sourceId: 999 }),
    (err) => err.code === ErrorCodes.INVALID_SOURCE_ID
  );
  assert.strictEqual(engine.snapshot().takes.length, 1);
  assert.strictEqual(engine.snapshot().errors.length, 1);
});

test("rejects take that reads outside source", () => {
  const engine = makeEngine();
  const sid = source(engine, 20);
  assert.throws(
    () => engine.createTake({ startSample: 0, lengthSamples: 30, sourceId: sid }),
    (err) => err.code === ErrorCodes.STATE_INVARIANT_FAILED
  );
  assert.strictEqual(engine.snapshot().takes.length, 0);
});

test("source pool full emits normal error", () => {
  const engine = new UselessTaperEngine({ maxSources: 1 });
  source(engine, 10);
  assert.throws(() => source(engine, 10), (err) => err.code === ErrorCodes.SOURCE_POOL_FULL);
});

test("snapshot is render-ready and does not expose source audio arrays", () => {
  const engine = makeEngine();
  const sid = source(engine, 10);
  engine.createTake({ startSample: 0, lengthSamples: 10, sourceId: sid });
  const snap = engine.snapshot();
  assert.strictEqual(snap.sources[0].lengthSamples, 10);
  assert.strictEqual(Object.prototype.hasOwnProperty.call(snap.sources[0], "left"), false);
  assert.strictEqual(snap.takes[0].sourceId, sid);
});

test("renderTrack outputs silence over gaps and exact source samples under takes", () => {
  const engine = makeEngine();
  const sid = source(engine, 10);
  engine.createTake({ startSample: 5, lengthSamples: 5, sourceId: sid, sourceStartSample: 2 });
  const rendered = engine.renderTrack(0, 0, 12);
  assertArrayClose(rendered.left, [0, 0, 0, 0, 0, 2, 3, 4, 5, 6, 0, 0]);
  assertArrayClose(rendered.right, [0, 0, 0, 0, 0, -2, -3, -4, -5, -6, 0, 0]);
});

test("renderTrack applies take fade in and fade out deterministically", () => {
  const engine = makeEngine();
  const sid = constantSource(engine, 10, 1, 1);
  engine.createTake({ startSample: 0, lengthSamples: 10, sourceId: sid, fadeInSamples: 4, fadeOutSamples: 4 });
  const rendered = engine.renderTrack(0, 0, 10);
  assertArrayClose(rendered.left, [0, 0.25, 0.5, 0.75, 1, 1, 0.75, 0.5, 0.25, 0]);
});

test("renderMix sums tracks and applies level pan mute and solo", () => {
  const engine = makeEngine();
  const a = constantSource(engine, 4, 1, 1);
  const b = constantSource(engine, 4, 2, 2);
  engine.createTake({ track: 0, startSample: 0, lengthSamples: 4, sourceId: a });
  engine.createTake({ track: 1, startSample: 0, lengthSamples: 4, sourceId: b });
  engine.setTrackLevel(0, 0.5);
  engine.setTrackPan(0, -1);
  engine.setTrackLevel(1, 1);
  engine.setTrackPan(1, 1);
  let mix = engine.renderMix(0, 4);
  assertArrayClose(mix.left, [0.5, 0.5, 0.5, 0.5]);
  assertArrayClose(mix.right, [2, 2, 2, 2]);
  engine.setTrackMute(1, true);
  mix = engine.renderMix(0, 2);
  assertArrayClose(mix.left, [0.5, 0.5]);
  assertArrayClose(mix.right, [0, 0]);
  engine.setTrackMute(1, false);
  engine.setTrackSolo(1, true);
  mix = engine.renderMix(0, 2);
  assertArrayClose(mix.left, [0, 0]);
  assertArrayClose(mix.right, [2, 2]);
});

test("playback after split lift and drop follows take metadata exactly", () => {
  const engine = makeEngine();
  const sid = source(engine, 240);
  const tid = engine.createTake({ startSample: 0, lengthSamples: 200, sourceId: sid });
  engine.selectTake(tid);
  engine.seek(40);
  const [, right] = engine.splitAtPlayhead();
  engine.selectTake(right);
  engine.liftSelection();
  engine.seek(120);
  engine.dropAtPlayhead();
  const before = engine.renderTrack(0, 35, 10);
  assertArrayClose(before.left, [35, 36, 37, 38, 39, 0, 0, 0, 0, 0]);
  const boundary = engine.renderTrack(0, 120, 2);
  assertArrayClose(boundary.left, [40, 41]);
  const interior = engine.renderTrack(0, 205, 5);
  assertArrayClose(interior.left, [125, 126, 127, 128, 129]);
});

test("record simulation creates source and take at playhead", () => {
  const engine = makeEngine();
  engine.seek(200);
  engine.startRecord();
  engine.recordSamples([0.1, 0.2, 0.3], [0.4, 0.5, 0.6]);
  const takeId = engine.stopRecord();
  const take = engine.getTake(takeId);
  assert.strictEqual(take.startSample, 200);
  assert.strictEqual(take.lengthSamples, 3);
  assert.strictEqual(engine.snapshot().sources.length, 1);
  const rendered = engine.renderTrack(0, 198, 7);
  assertArrayClose(rendered.left, [0, 0, 0.1, 0.2, 0.3, 0, 0]);
  assertArrayClose(rendered.right, [0, 0, 0.4, 0.5, 0.6, 0, 0]);
});

test("record simulation can receive multiple chunks", () => {
  const engine = makeEngine();
  engine.startRecord({ startSample: 10 });
  engine.recordSamples([1, 2]);
  engine.recordSamples([3, 4]);
  engine.stopRecord();
  const rendered = engine.renderTrack(0, 10, 4);
  assertArrayClose(rendered.left, [1, 2, 3, 4]);
  assertArrayClose(rendered.right, [1, 2, 3, 4]);
});

test("record level and pan are printed into recorded source audio", () => {
  const engine = makeEngine();
  engine.setRecordLevel(2);
  engine.setRecordPan(0.5);
  engine.startRecord({ startSample: 10 });
  engine.recordSamples([1, 1], [1, 1]);
  engine.stopRecord();
  const rendered = engine.renderTrack(0, 10, 2);
  assertArrayClose(rendered.left, [1, 1]);
  assertArrayClose(rendered.right, [2, 2]);
  const snap = engine.snapshot();
  assert.strictEqual(snap.recordControls.level, 2);
  assert.strictEqual(snap.recordControls.pan, 0.5);
});

test("record controls validate and clamp without undo checkpoints", () => {
  const engine = makeEngine();
  assert.strictEqual(engine.setRecordLevel(1.5), 1.5);
  assert.strictEqual(engine.setRecordPan(2), 1);
  assert.strictEqual(engine.setRecordPan(-2), -1);
  assert.throws(() => engine.setRecordLevel(-1), (err) => err.code === ErrorCodes.INVALID_COMMAND);
  const snap = engine.snapshot();
  assert.strictEqual(snap.recordControls.level, 1.5);
  assert.strictEqual(snap.recordControls.pan, -1);
  assert.strictEqual(snap.undo.canUndo, false);
});

test("undo removes recorded take and source reference from snapshot", () => {
  const engine = makeEngine();
  engine.startRecord({ startSample: 0 });
  engine.recordSamples([1, 2, 3]);
  engine.stopRecord();
  assert.strictEqual(engine.snapshot().takes.length, 1);
  assert.strictEqual(engine.snapshot().sources.length, 1);
  engine.undo();
  assert.strictEqual(engine.snapshot().takes.length, 0);
  assert.strictEqual(engine.snapshot().sources.length, 0);
});

test("overdub over full take renders old plus input into a new take", () => {
  const engine = makeEngine();
  const sid = constantSource(engine, 4, 10, 20);
  const original = engine.createTake({ startSample: 0, lengthSamples: 4, sourceId: sid });
  engine.startRecord({ startSample: 0 });
  engine.recordSamples([1, 2, 3, 4], [4, 3, 2, 1]);
  const overdub = engine.stopRecord();
  const takes = engine.snapshot().takes;
  assert.strictEqual(takes.length, 1);
  assert.strictEqual(takes[0].id, overdub);
  assert.ok(!takes.some((take) => take.id === original));
  const rendered = engine.renderTrack(0, 0, 4);
  assertArrayClose(rendered.left, [11, 12, 13, 14]);
  assertArrayClose(rendered.right, [24, 23, 22, 21]);
});

test("overdub in middle splits original take around rendered region", () => {
  const engine = makeEngine();
  const sid = source(engine, 10);
  engine.createTake({ startSample: 0, lengthSamples: 10, sourceId: sid });
  engine.startRecord({ startSample: 3 });
  engine.recordSamples([100, 100, 100], [200, 200, 200]);
  engine.stopRecord();
  const takes = engine.snapshot().takes.sort((a, b) => a.startSample - b.startSample);
  assert.deepStrictEqual(takes.map((take) => [take.startSample, take.lengthSamples]), [[0, 3], [3, 3], [6, 4]]);
  const rendered = engine.renderTrack(0, 0, 10);
  assertArrayClose(rendered.left, [0, 1, 2, 103, 104, 105, 6, 7, 8, 9]);
  const rightPiece = engine.renderTrack(0, 7, 2);
  assertArrayClose(rightPiece.left, [7, 8]);
});

test("overdub across two takes and a gap renders exact timeline old plus input", () => {
  const engine = makeEngine();
  const sidA = constantSource(engine, 4, 1, 10);
  const sidB = constantSource(engine, 4, 2, 20);
  engine.createTake({ startSample: 0, lengthSamples: 4, sourceId: sidA });
  engine.createTake({ startSample: 6, lengthSamples: 4, sourceId: sidB });
  engine.startRecord({ startSample: 2 });
  engine.recordSamples([10, 10, 10, 10, 10, 10], [100, 100, 100, 100, 100, 100]);
  engine.stopRecord();
  const takes = engine.snapshot().takes.sort((a, b) => a.startSample - b.startSample);
  assert.deepStrictEqual(takes.map((take) => [take.startSample, take.lengthSamples]), [[0, 2], [2, 6], [8, 2]]);
  const rendered = engine.renderTrack(0, 0, 10);
  assertArrayClose(rendered.left, [1, 1, 11, 11, 10, 10, 12, 12, 2, 2]);
  assertArrayClose(rendered.right, [10, 10, 110, 110, 100, 100, 120, 120, 20, 20]);
});

test("half-speed overdub preserves continuous source mapping", () => {
  const engine = makeEngine();
  const sid = source(engine, 8);
  engine.createTake({ startSample: 10, lengthSamples: 8, sourceId: sid });
  engine.setSpeed(0.5);
  engine.startRecord({ startSample: 10 });
  engine.recordSamples([100, 101, 102, 103]);
  const overdubId = engine.stopRecord();
  const overdub = engine.snapshot().takes.find((take) => take.id === overdubId);
  assert.deepStrictEqual([overdub.startSample, overdub.lengthSamples, overdub.sourceLengthSamples], [10, 2, 4]);
  assertArrayClose(engine.renderTrack(0, 10, 4, { step: 0.5, interpolate: true }).left, [100, 101.5, 103, 104.5]);
});

test("overdub undo restores original take layout and audio", () => {
  const engine = makeEngine();
  const sid = source(engine, 10);
  const original = engine.createTake({ startSample: 0, lengthSamples: 10, sourceId: sid });
  engine.startRecord({ startSample: 3 });
  engine.recordSamples([100, 100, 100]);
  engine.stopRecord();
  assert.strictEqual(engine.snapshot().takes.length, 3);
  engine.undo();
  const snap = engine.snapshot();
  assert.strictEqual(snap.takes.length, 1);
  assert.strictEqual(snap.takes[0].id, original);
  const rendered = engine.renderTrack(0, 0, 10);
  assertArrayClose(rendered.left, [0, 1, 2, 3, 4, 5, 6, 7, 8, 9]);
});

test("loop range validates and loop-from-selected-take sets markers", () => {
  const engine = makeEngine();
  const sid = source(engine, 100);
  const tid = engine.createTake({ startSample: 20, lengthSamples: 30, sourceId: sid });
  engine.selectTake(tid);
  assert.throws(() => engine.setLoop(50, 20), (err) => err.code === ErrorCodes.INVALID_LOOP_RANGE);
  const range = engine.loopFromSelectedTake();
  assert.deepStrictEqual(range, [20, 50]);
  engine.loopOn();
  assert.strictEqual(engine.snapshot().loop.enabled, true);
});

test("advanceTransport wraps inside enabled loop", () => {
  const engine = makeEngine();
  engine.setLoop(10, 20);
  engine.loopOn();
  engine.seek(18);
  assert.strictEqual(engine.advanceTransport(5), 13);
  engine.transport.direction = -1;
  assert.strictEqual(engine.advanceTransport(5), 18);
});

test("renderTrack can render through loop boundary", () => {
  const engine = makeEngine();
  const sid = source(engine, 20);
  engine.createTake({ startSample: 10, lengthSamples: 10, sourceId: sid, sourceStartSample: 10 });
  engine.setLoop(10, 20);
  engine.loopOn();
  const rendered = engine.renderTrack(0, 17, 6, { useLoop: true });
  assertArrayClose(rendered.left, [17, 18, 19, 10, 11, 12]);
});

test("loop record wraps and overdubs earlier pass in same recording", () => {
  const engine = makeEngine();
  engine.setLoop(10, 14);
  engine.loopOn();
  engine.startRecord({ startSample: 12 });
  engine.recordSamples([1, 2, 3, 4, 5, 6]);
  engine.stopRecord();
  const takes = engine.snapshot().takes.sort((a, b) => a.startSample - b.startSample);
  assert.deepStrictEqual(takes.map((take) => [take.startSample, take.lengthSamples]), [[10, 4]]);
  const rendered = engine.renderTrack(0, 10, 4);
  assertArrayClose(rendered.left, [3, 4, 6, 8]);
});

test("loop record second pass overdubs earlier loop pass", () => {
  const engine = makeEngine();
  engine.setLoop(10, 14);
  engine.loopOn();
  engine.startRecord({ startSample: 10 });
  engine.recordSamples([1, 1, 1, 1]);
  engine.stopRecord();
  engine.startRecord({ startSample: 12 });
  engine.recordSamples([2, 2, 2, 2]);
  engine.stopRecord();
  const rendered = engine.renderTrack(0, 10, 4);
  assertArrayClose(rendered.left, [3, 3, 3, 3]);
});

test("undo loop record restores previous loop tape state", () => {
  const engine = makeEngine();
  engine.setLoop(10, 14);
  engine.loopOn();
  engine.startRecord({ startSample: 10 });
  engine.recordSamples([1, 1, 1, 1]);
  engine.stopRecord();
  engine.startRecord({ startSample: 12 });
  engine.recordSamples([2, 2, 2, 2]);
  engine.stopRecord();
  engine.undo();
  const rendered = engine.renderTrack(0, 10, 4);
  assertArrayClose(rendered.left, [1, 1, 1, 1]);
});

test("transport speed and direction advance playhead", () => {
  const engine = makeEngine();
  engine.seek(100);
  engine.setSpeed(2);
  engine.setDirection(1);
  assert.strictEqual(engine.advanceTransport(5), 110);
  engine.setDirection(-1);
  assert.strictEqual(engine.advanceTransport(3), 104);
  assert.throws(() => engine.setSpeed(0), (err) => err.code === ErrorCodes.INVALID_COMMAND);
  assert.throws(() => engine.setDirection(0), (err) => err.code === ErrorCodes.INVALID_COMMAND);
});

test("tape physics ramps actual speed when enabled and snaps when disabled", () => {
  const engine = makeEngine();
  engine.seek(100);
  engine.setTapePhysics(true, { accelerationPerSample: 0.1, decelerationPerSample: 0.2 });
  engine.setSpeed(2);
  assert.strictEqual(engine.advanceTransport(5), 101.25);
  assert.strictEqual(engine.snapshot().transport.actualSpeed, 0.5);
  assert.strictEqual(engine.advanceTransport(5), 105);
  assert.strictEqual(engine.snapshot().transport.actualSpeed, 1);
  engine.stop();
  assert.strictEqual(engine.advanceTransport(5), 107.5);
  assert.strictEqual(engine.snapshot().transport.actualSpeed, 0);
  engine.setTapePhysics(false);
  engine.setSpeed(2);
  assert.strictEqual(engine.advanceTransport(5), 117.5);
});

test("Phase live read-speed changes normal playhead motion without writing audio", () => {
  const engine = makeEngine();
  engine.setPhase({
    enabled: true,
    assignment: "normal",
    target: "read_speed",
    waveform: "sine",
    valueA: 1,
    valueB: 1,
    syncMode: "free",
    rate: 4,
  });
  assert.strictEqual(engine.snapshot().phase.cycleSamples, engine.snapshot().tapes[0].lengthSamples / 4);
  engine.seek(100);
  engine.setPhase({
    enabled: true,
    assignment: "normal",
    target: "read_speed",
    waveform: "square",
    valueA: 2,
    valueB: 2,
    cycleSamples: 8,
  });
  assert.strictEqual(engine.advanceTransport(5), 110);
  engine.phaseEnable(false);
  assert.strictEqual(engine.snapshot().transport.playheadSample, 110);
  assert.strictEqual(engine.advanceTransport(5), 115);
});

test("scrubTo returns audio under the moved playhead", () => {
  const engine = makeEngine();
  const sid = source(engine, 20);
  engine.createTake({ track: 0, startSample: 0, lengthSamples: 20, sourceId: sid });
  engine.seek(2);
  const scrub = engine.scrubTo(6, { lengthSamples: 5 });
  assert.deepStrictEqual([scrub.fromSample, scrub.toSample, scrub.track], [2, 6, 0]);
  assertArrayClose(scrub.left, [2, 3, 4, 5, 6]);
  assert.strictEqual(engine.snapshot().transport.playheadSample, 6);
});

test("renderTrack supports varispeed step greater than one", () => {
  const engine = makeEngine();
  const sid = source(engine, 20);
  engine.createTake({ startSample: 0, lengthSamples: 20, sourceId: sid });
  const rendered = engine.renderTrack(0, 0, 5, { step: 2 });
  assertArrayClose(rendered.left, [0, 2, 4, 6, 8]);
});

test("renderTrack supports interpolated half speed", () => {
  const engine = makeEngine();
  const sid = source(engine, 20);
  engine.createTake({ startSample: 0, lengthSamples: 20, sourceId: sid });
  const rendered = engine.renderTrack(0, 0, 5, { step: 0.5, interpolate: true });
  assertArrayClose(rendered.left, [0, 0.5, 1, 1.5, 2]);
});

test("renderTrack supports reverse direction", () => {
  const engine = makeEngine();
  const sid = source(engine, 20);
  engine.createTake({ startSample: 0, lengthSamples: 20, sourceId: sid });
  const rendered = engine.renderTrack(0, 5, 6, { direction: -1 });
  assertArrayClose(rendered.left, [5, 4, 3, 2, 1, 0]);
});

test("reverse record writes input backward onto timeline", () => {
  const engine = makeEngine();
  engine.setDirection(-1);
  engine.startRecord({ startSample: 10 });
  engine.recordSamples([1, 2, 3, 4]);
  engine.stopRecord();
  const takes = engine.snapshot().takes;
  assert.deepStrictEqual(takes.map((take) => [take.startSample, take.lengthSamples]), [[7, 4]]);
  const rendered = engine.renderTrack(0, 7, 4);
  assertArrayClose(rendered.left, [4, 3, 2, 1]);
});

test("reverse loop record wraps at loop start", () => {
  const engine = makeEngine();
  engine.setLoop(10, 14);
  engine.loopOn();
  engine.setDirection(-1);
  engine.startRecord({ startSample: 11 });
  engine.recordSamples([1, 2, 3, 4]);
  engine.stopRecord();
  const rendered = engine.renderTrack(0, 10, 4);
  assertArrayClose(rendered.left, [2, 1, 4, 3]);
});

test("reverseSelection reverses selected take in place and undo restores it", () => {
  const engine = makeEngine();
  const sid = source(engine, 5);
  const takeId = engine.createTake({ track: 0, startSample: 10, lengthSamples: 5, sourceId: sid });
  engine.selectTake(takeId);
  const reversedId = engine.reverseSelection();
  assert.notStrictEqual(reversedId, takeId);
  assertArrayClose(engine.renderTrack(0, 10, 5).left, [4, 3, 2, 1, 0]);
  let snap = engine.snapshot();
  assert.strictEqual(snap.takes.length, 1);
  assert.strictEqual(snap.takes[0].startSample, 10);
  assert.strictEqual(snap.takes[0].lengthSamples, 5);
  assert.strictEqual(snap.takes[0].sourceLengthSamples, 5);
  engine.undo();
  snap = engine.snapshot();
  assert.strictEqual(snap.takes.length, 1);
  assertArrayClose(engine.renderTrack(0, 10, 5).left, [0, 1, 2, 3, 4]);
});

test("reverseSelection reverses selected range and preserves surrounding pieces", () => {
  const engine = makeEngine();
  const sid = source(engine, 10);
  engine.createTake({ track: 0, startSample: 10, lengthSamples: 10, sourceId: sid });
  engine.selectRange(0, 13, 17);
  engine.reverseSelection();
  const rendered = engine.renderTrack(0, 10, 10);
  assertArrayClose(rendered.left, [0, 1, 2, 6, 5, 4, 3, 7, 8, 9]);
  const takes = engine.snapshot().takes.sort((a, b) => a.startSample - b.startSample);
  assert.deepStrictEqual(takes.map((take) => [take.startSample, take.lengthSamples]), [[10, 3], [13, 4], [17, 3]]);
});

test("reverseSelection rejects multitrack range without changing tape", () => {
  const engine = makeEngine();
  const a = constantSource(engine, 4, 1);
  const b = constantSource(engine, 4, 2);
  engine.createTake({ track: 0, startSample: 10, lengthSamples: 4, sourceId: a });
  engine.createTake({ track: 1, startSample: 10, lengthSamples: 4, sourceId: b });
  engine.selectMultiTrackRange(10, 14);
  assert.throws(() => engine.reverseSelection(), (err) => err.code === ErrorCodes.INVALID_SELECTION);
  assertArrayClose(engine.renderTrack(0, 10, 4).left, [1, 1, 1, 1]);
  assertArrayClose(engine.renderTrack(1, 10, 4).left, [2, 2, 2, 2]);
});

test("normalizeSelection normalizes selected take and undo restores it", () => {
  const engine = makeEngine();
  const sid = engine.createSource({ left: [0.25, -0.5, 0.1], right: [0.1, 0.2, -0.25] });
  const takeId = engine.createTake({ track: 0, startSample: 10, lengthSamples: 3, sourceId: sid });
  engine.selectTake(takeId);
  const result = engine.normalizeSelection();
  assert.strictEqual(result.peak, 0.5);
  assert.strictEqual(result.gain, 2);
  assertArrayClose(engine.renderTrack(0, 10, 3).left, [0.5, -1, 0.2]);
  assertArrayClose(engine.renderTrack(0, 10, 3).right, [0.2, 0.4, -0.5]);
  engine.undo();
  assertArrayClose(engine.renderTrack(0, 10, 3).left, [0.25, -0.5, 0.1]);
});

test("normalizeSelection supports target peak and preserves surrounding range pieces", () => {
  const engine = makeEngine();
  const sid = engine.createSource({ left: [1, 2, 4, 2, 1], right: [1, 1, 1, 1, 1] });
  engine.createTake({ track: 0, startSample: 10, lengthSamples: 5, sourceId: sid });
  engine.selectRange(0, 11, 14);
  const result = engine.normalizeSelection({ targetPeak: 0.5 });
  assert.strictEqual(result.peak, 4);
  assert.strictEqual(result.gain, 0.125);
  assertArrayClose(engine.renderTrack(0, 10, 5).left, [1, 0.25, 0.5, 0.25, 1]);
  const takes = engine.snapshot().takes.sort((a, b) => a.startSample - b.startSample);
  assert.deepStrictEqual(takes.map((take) => [take.startSample, take.lengthSamples]), [[10, 1], [11, 3], [14, 1]]);
});

test("normalizeSelection rejects silence and multitrack range without changing tape", () => {
  const engine = makeEngine();
  const silence = constantSource(engine, 4, 0);
  const other = constantSource(engine, 4, 1);
  engine.createTake({ track: 0, startSample: 10, lengthSamples: 4, sourceId: silence });
  engine.createTake({ track: 1, startSample: 10, lengthSamples: 4, sourceId: other });
  engine.selectTakeUnderPlayhead(0);
  assert.throws(() => engine.normalizeSelection(), (err) => err.code === ErrorCodes.INVALID_SELECTION);
  engine.selectMultiTrackRange(10, 14);
  assert.throws(() => engine.normalizeSelection(), (err) => err.code === ErrorCodes.INVALID_SELECTION);
  assertArrayClose(engine.renderTrack(0, 10, 4).left, [0, 0, 0, 0]);
  assertArrayClose(engine.renderTrack(1, 10, 4).left, [1, 1, 1, 1]);
});

test("region lift inside one take trims source offsets and removes selected time", () => {
  const engine = makeEngine();
  const sid = source(engine, 20);
  engine.createTake({ startSample: 0, lengthSamples: 20, sourceId: sid });
  engine.selectRange(0, 5, 10);
  const clip = engine.liftSelection();
  assert.strictEqual(clip.mode, "single_track_range");
  assert.strictEqual(clip.lengthSamples, 5);
  assert.strictEqual(clip.entries[0].sourceStartSample, 5);
  const takes = engine.snapshot().takes.sort((a, b) => a.startSample - b.startSample);
  assert.deepStrictEqual(takes.map((take) => [take.startSample, take.lengthSamples, take.sourceStartSample]), [[0, 5, 0], [10, 10, 10]]);
  engine.seek(30);
  engine.dropAtPlayhead();
  const dropped = engine.renderTrack(0, 30, 5);
  assertArrayClose(dropped.left, [5, 6, 7, 8, 9]);
});

test("region lift across gap copies only actual take segments but preserves range length", () => {
  const engine = makeEngine();
  const a = constantSource(engine, 4, 1);
  const b = constantSource(engine, 4, 2);
  engine.createTake({ startSample: 0, lengthSamples: 4, sourceId: a });
  engine.createTake({ startSample: 8, lengthSamples: 4, sourceId: b });
  engine.selectRange(0, 2, 10);
  const clip = engine.liftSelection();
  assert.strictEqual(clip.lengthSamples, 8);
  assert.deepStrictEqual(clip.entries.map((entry) => [entry.relativeStartSample, entry.lengthSamples]), [[0, 2], [6, 2]]);
  engine.seek(20);
  engine.dropAtPlayhead();
  const rendered = engine.renderTrack(0, 20, 8);
  assertArrayClose(rendered.left, [1, 1, 0, 0, 0, 0, 2, 2]);
});

test("lift all copies multiple tracks with relative offsets", () => {
  const engine = makeEngine();
  const a = constantSource(engine, 4, 1);
  const b = constantSource(engine, 4, 2);
  engine.createTake({ track: 0, startSample: 10, lengthSamples: 4, sourceId: a });
  engine.createTake({ track: 2, startSample: 12, lengthSamples: 4, sourceId: b });
  engine.selectMultiTrackRange(10, 16);
  const clip = engine.liftSelection();
  assert.strictEqual(clip.mode, "multi_track_range");
  assert.strictEqual(clip.trackCount, 2);
  assert.deepStrictEqual(clip.entries.map((entry) => [entry.track, entry.relativeStartSample, entry.lengthSamples]), [[0, 0, 4], [2, 2, 4]]);
  assert.strictEqual(engine.renderTrack(0, 10, 6).left.reduce((sum, value) => sum + value, 0), 0);
  assert.strictEqual(engine.renderTrack(2, 10, 6).left.reduce((sum, value) => sum + value, 0), 0);
});

test("drop all preserves multitrack relative offsets", () => {
  const engine = makeEngine();
  const a = constantSource(engine, 4, 1);
  const b = constantSource(engine, 4, 2);
  engine.createTake({ track: 0, startSample: 10, lengthSamples: 4, sourceId: a });
  engine.createTake({ track: 2, startSample: 12, lengthSamples: 4, sourceId: b });
  engine.selectMultiTrackRange(10, 16);
  engine.liftSelection();
  engine.seek(30);
  engine.dropAtPlayhead({ targetTrack: 0 });
  assertArrayClose(engine.renderTrack(0, 30, 6).left, [1, 1, 1, 1, 0, 0]);
  assertArrayClose(engine.renderTrack(2, 30, 6).left, [0, 0, 2, 2, 2, 2]);
});

test("undo restores region lift all state", () => {
  const engine = makeEngine();
  const a = constantSource(engine, 4, 1);
  const b = constantSource(engine, 4, 2);
  engine.createTake({ track: 0, startSample: 10, lengthSamples: 4, sourceId: a });
  engine.createTake({ track: 2, startSample: 12, lengthSamples: 4, sourceId: b });
  engine.selectMultiTrackRange(10, 16);
  engine.liftSelection();
  engine.undo();
  assertArrayClose(engine.renderTrack(0, 10, 4).left, [1, 1, 1, 1]);
  assertArrayClose(engine.renderTrack(2, 12, 4).left, [2, 2, 2, 2]);
});

test("merge drop renders multitrack clipboard using clipboard mixer state", () => {
  const engine = makeEngine();
  const a = constantSource(engine, 4, 1, 1);
  const b = constantSource(engine, 4, 2, 2);
  engine.createTake({ track: 0, startSample: 10, lengthSamples: 4, sourceId: a });
  engine.createTake({ track: 1, startSample: 10, lengthSamples: 4, sourceId: b });
  engine.setTrackLevel(0, 0.5);
  engine.setTrackPan(0, -1);
  engine.setTrackLevel(1, 1);
  engine.setTrackPan(1, 1);
  engine.selectMultiTrackRange(10, 14);
  engine.liftSelection();
  engine.setTrackLevel(0, 0);
  engine.setTrackLevel(1, 0);
  engine.seek(30);
  engine.mergeDropAtPlayhead({ targetTrack: 3 });
  assertArrayClose(engine.renderTrack(3, 30, 4).left, [0.5, 0.5, 0.5, 0.5]);
  assertArrayClose(engine.renderTrack(3, 30, 4).right, [2, 2, 2, 2]);
});

test("merge drop preserves gaps from clipboard range", () => {
  const engine = makeEngine();
  const a = constantSource(engine, 2, 1);
  const b = constantSource(engine, 2, 2);
  engine.createTake({ track: 0, startSample: 10, lengthSamples: 2, sourceId: a });
  engine.createTake({ track: 0, startSample: 14, lengthSamples: 2, sourceId: b });
  engine.selectRange(0, 10, 16);
  engine.liftSelection();
  engine.seek(30);
  engine.mergeDropAtPlayhead({ targetTrack: 1 });
  assertArrayClose(engine.renderTrack(1, 30, 6).left, [1, 1, 0, 0, 2, 2]);
});

test("bounce renders current mix to target track", () => {
  const engine = makeEngine();
  const a = constantSource(engine, 4, 1, 1);
  const b = constantSource(engine, 4, 2, 2);
  engine.createTake({ track: 0, startSample: 0, lengthSamples: 4, sourceId: a });
  engine.createTake({ track: 1, startSample: 0, lengthSamples: 4, sourceId: b });
  engine.setTrackLevel(0, 0.5);
  engine.setTrackPan(0, -1);
  engine.setTrackLevel(1, 1);
  engine.setTrackPan(1, 1);
  const takeId = engine.bounceToTrack({ targetTrack: 2, startSample: 0, lengthSamples: 4 });
  assert.ok(takeId > 0);
  assertArrayClose(engine.renderTrack(2, 0, 4).left, [0.5, 0.5, 0.5, 0.5]);
  assertArrayClose(engine.renderTrack(2, 0, 4).right, [2, 2, 2, 2]);
});

test("bounce replace removes existing target span and undo restores it", () => {
  const engine = makeEngine();
  const a = constantSource(engine, 4, 1);
  const old = constantSource(engine, 4, 9);
  engine.createTake({ track: 0, startSample: 0, lengthSamples: 4, sourceId: a });
  engine.createTake({ track: 2, startSample: 0, lengthSamples: 4, sourceId: old });
  engine.bounceToTrack({ targetTrack: 2, startSample: 0, lengthSamples: 4 });
  assertArrayClose(engine.renderTrack(2, 0, 4).left, [1, 1, 1, 1]);
  engine.undo();
  assertArrayClose(engine.renderTrack(2, 0, 4).left, [9, 9, 9, 9]);
});

test("bounce can print live speed changes onto destination track", () => {
  const engine = makeEngine();
  const sid = source(engine, 20);
  engine.createTake({ track: 0, startSample: 0, lengthSamples: 20, sourceId: sid });
  engine.bounceToTrack({
    targetTrack: 1,
    startSample: 0,
    lengthSamples: 6,
    speedAutomation: [
      { atSample: 0, speed: 1 },
      { atSample: 3, speed: 2 },
    ],
  });
  assertArrayClose(engine.renderTrack(1, 0, 6).left, [0, 1, 2, 3, 5, 7]);
});

test("Resample runtime keeps target write-head stable while source read-head follows speed", () => {
  const engine = makeEngine();
  const sid = source(engine, 20);
  engine.createTake({ track: 0, startSample: 0, lengthSamples: 20, sourceId: sid });
  engine.seek(10);
  engine.beginResample(2);
  engine.toggleResampleSourceTrack(0);
  engine.setResampleReadHead(0);
  engine.setResampleReadSpeed(2);
  engine.advanceResample(4);
  let snap = engine.snapshot();
  assert.strictEqual(snap.resample.writeSample, 14);
  assert.strictEqual(snap.resample.readSample, 8);
  const takeId = engine.commitResample();
  assert.ok(takeId > 0);
  assertArrayClose(engine.renderTrack(2, 10, 4).left, [0, 2, 4, 6]);
  assert.strictEqual(engine.snapshot().resample.active, false);
});

test("Resample reverse prints source reverse without reversing target timeline", () => {
  const engine = makeEngine();
  const sid = source(engine, 20);
  engine.createTake({ track: 0, startSample: 0, lengthSamples: 20, sourceId: sid });
  engine.seek(5);
  engine.beginResample(1);
  engine.toggleResampleSourceTrack(0);
  engine.setResampleReadHead(8);
  engine.setResampleReadDirection(-1);
  engine.advanceResample(4);
  engine.commitResample();
  assertArrayClose(engine.renderTrack(1, 5, 4).left, [8, 7, 6, 5]);
  assert.strictEqual(engine.snapshot().transport.playheadSample, 9);
});

test("Resample source seek during capture prints discontinuity", () => {
  const engine = makeEngine();
  const sid = source(engine, 20);
  engine.createTake({ track: 0, startSample: 0, lengthSamples: 20, sourceId: sid });
  engine.beginResample(1);
  engine.toggleResampleSourceTrack(0);
  engine.setResampleReadHead(0);
  engine.advanceResample(2);
  engine.setResampleReadHead(10);
  engine.advanceResample(3);
  engine.commitResample();
  assertArrayClose(engine.renderTrack(1, 0, 5).left, [0, 1, 10, 11, 12]);
});

test("Resample rejects target as source and cancel exits without mutation", () => {
  const engine = makeEngine();
  const sid = source(engine, 10);
  engine.createTake({ track: 0, startSample: 0, lengthSamples: 10, sourceId: sid });
  engine.beginResample(1);
  assert.throws(
    () => engine.toggleResampleSourceTrack(1),
    (err) => err.code === ErrorCodes.INVALID_COMMAND
  );
  engine.toggleResampleSourceTrack(0);
  engine.advanceResample(3);
  engine.cancelResample();
  assert.strictEqual(engine.snapshot().resample.active, false);
  assert.strictEqual(engine.snapshot().takes.length, 1);
  assertArrayClose(engine.renderTrack(1, 0, 3).left, [0, 0, 0]);
});

test("Normal Resample captures Phase read-speed while target write-head stays stable", () => {
  const engine = makeEngine();
  const sid = source(engine, 20);
  engine.createTake({ track: 0, startSample: 0, lengthSamples: 20, sourceId: sid });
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
  engine.advanceResample(4);
  const snap = engine.snapshot();
  assert.strictEqual(snap.resample.writeSample, 4);
  assert.strictEqual(snap.resample.readSample, 8);
  assert.strictEqual(snap.resample.phaseAssigned, true);
  engine.commitResample();
  assertArrayClose(engine.renderTrack(1, 0, 4).left, [0, 2, 4, 6]);
});

test("Resample replaces only committed target overlap and undo redo restore layouts", () => {
  const engine = makeEngine();
  const sid = constantSource(engine, 4, 1);
  const old = source(engine, 12, 100);
  engine.createTake({ track: 0, startSample: 0, lengthSamples: 4, sourceId: sid });
  engine.createTake({ track: 2, startSample: 8, lengthSamples: 12, sourceId: old });
  engine.seek(10);
  engine.beginResample(2);
  engine.toggleResampleSourceTrack(0);
  engine.setResampleReadHead(0);
  engine.advanceResample(4);
  engine.commitResample();
  let takes = engine.snapshot().takes.filter((take) => take.track === 2).sort((a, b) => a.startSample - b.startSample);
  assert.deepStrictEqual(takes.map((take) => [take.startSample, take.lengthSamples]), [[8, 2], [10, 4], [14, 6]]);
  assertArrayClose(engine.renderTrack(2, 8, 8).left, [100, 101, 1, 1, 1, 1, 106, 107]);
  engine.undo();
  assertArrayClose(engine.renderTrack(2, 8, 8).left, [100, 101, 102, 103, 104, 105, 106, 107]);
  assert.strictEqual(engine.snapshot().resample.active, false);
  engine.redo();
  assertArrayClose(engine.renderTrack(2, 8, 8).left, [100, 101, 1, 1, 1, 1, 106, 107]);
});

test("Dual Machine Resample derives target machine from target track and rejects mixed source machines", () => {
  const engine = makeEngine();
  engine.setDualMode(true);
  engine.beginResample(3);
  let snap = engine.snapshot();
  assert.strictEqual(snap.resample.targetMachineId, "B");
  engine.toggleResampleSourceTrack(0);
  snap = engine.snapshot();
  assert.strictEqual(snap.resample.sourceMachineId, "A");
  assert.throws(
    () => engine.toggleResampleSourceTrack(2),
    (err) => err.code === ErrorCodes.INVALID_COMMAND
  );
});

test("Dual Machine Resample captures A speed and reverse into B target track", () => {
  const engine = makeEngine();
  const sid = source(engine, 40);
  engine.createTake({ track: 0, startSample: 0, lengthSamples: 40, sourceId: sid });
  engine.setDualMode(true);
  engine.seekMachine("A", 10);
  engine.seekMachine("B", 20);
  engine.setMachineSpeed("A", 2);
  engine.setMachineDirection("A", -1);
  engine.beginResample(3);
  engine.toggleResampleSourceTrack(0);
  engine.advanceResample(4);
  engine.commitResample();
  assertArrayClose(engine.renderTrack(3, 20, 4).left, [10, 8, 6, 4]);
  const snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.activeMachineId, "B");
  assert.strictEqual(snap.dualTape.machines.B.playheadSample, 24);
});

test("Dual Machine B to A Resample preserves target edge material", () => {
  const engine = makeEngine();
  const src = constantSource(engine, 4, 3);
  const old = source(engine, 10, 50);
  engine.createTake({ track: 2, startSample: 0, lengthSamples: 4, sourceId: src });
  engine.createTake({ track: 0, startSample: 5, lengthSamples: 10, sourceId: old });
  engine.setDualMode(true);
  engine.seekMachine("A", 7);
  engine.seekMachine("B", 0);
  engine.beginResample(0);
  engine.toggleResampleSourceTrack(2);
  engine.advanceResample(4);
  engine.commitResample();
  const takes = engine.snapshot().takes.filter((take) => take.track === 0).sort((a, b) => a.startSample - b.startSample);
  assert.deepStrictEqual(takes.map((take) => [take.startSample, take.lengthSamples]), [[5, 2], [7, 4], [11, 4]]);
  assertArrayClose(engine.renderTrack(0, 5, 8).left, [50, 51, 3, 3, 3, 3, 56, 57]);
});

test("removeRangeOnTrack removes a whole take", () => {
  const engine = makeEngine();
  const sid = source(engine, 10);
  engine.createTake({ startSample: 10, lengthSamples: 10, sourceId: sid });
  engine.removeRangeOnTrack(0, 0, 10, 20);
  engine.validateState();
  assert.deepStrictEqual(engine.snapshot().takes, []);
});

test("removeRangeOnTrack cuts the left edge and preserves source offset", () => {
  const engine = makeEngine();
  const sid = source(engine, 10);
  engine.createTake({ startSample: 10, lengthSamples: 10, sourceId: sid });
  engine.removeRangeOnTrack(0, 0, 10, 14);
  engine.validateState();
  const takes = engine.snapshot().takes;
  assert.deepStrictEqual(takes.map((take) => [take.startSample, take.lengthSamples, take.sourceStartSample]), [[14, 6, 4]]);
  assertArrayClose(engine.renderTrack(0, 14, 3).left, [4, 5, 6]);
});

test("removeRangeOnTrack cuts the right edge", () => {
  const engine = makeEngine();
  const sid = source(engine, 10);
  engine.createTake({ startSample: 10, lengthSamples: 10, sourceId: sid });
  engine.removeRangeOnTrack(0, 0, 16, 20);
  engine.validateState();
  const takes = engine.snapshot().takes;
  assert.deepStrictEqual(takes.map((take) => [take.startSample, take.lengthSamples, take.sourceStartSample]), [[10, 6, 0]]);
  assertArrayClose(engine.renderTrack(0, 10, 6).left, [0, 1, 2, 3, 4, 5]);
});

test("removeRangeOnTrack cuts the middle into two source-contiguous pieces", () => {
  const engine = makeEngine();
  const sid = source(engine, 10);
  engine.createTake({ startSample: 10, lengthSamples: 10, sourceId: sid });
  engine.removeRangeOnTrack(0, 0, 13, 17);
  engine.validateState();
  const takes = engine.snapshot().takes.sort((a, b) => a.startSample - b.startSample);
  assert.deepStrictEqual(takes.map((take) => [take.startSample, take.lengthSamples, take.sourceStartSample]), [[10, 3, 0], [17, 3, 7]]);
  assertArrayClose(engine.renderTrack(0, 10, 10).left, [0, 1, 2, 0, 0, 0, 0, 7, 8, 9]);
});

test("removeRangeOnTrack crosses multiple takes and gaps", () => {
  const engine = makeEngine();
  const a = source(engine, 6);
  const b = source(engine, 6, 100);
  engine.createTake({ startSample: 10, lengthSamples: 6, sourceId: a });
  engine.createTake({ startSample: 20, lengthSamples: 6, sourceId: b });
  engine.removeRangeOnTrack(0, 0, 12, 24);
  engine.validateState();
  const takes = engine.snapshot().takes.sort((x, y) => x.startSample - y.startSample);
  assert.deepStrictEqual(takes.map((take) => [take.startSample, take.lengthSamples, take.sourceStartSample]), [[10, 2, 0], [24, 2, 4]]);
  assertArrayClose(engine.renderTrack(0, 10, 16).left, [0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 104, 105]);
});

test("reverse record near tape start clamps instead of creating negative take", () => {
  const engine = makeEngine();
  engine.setDirection(-1);
  engine.startRecord({ startSample: 2 });
  engine.recordSamples([1, 2, 3, 4, 5]);
  engine.stopRecord();
  const takes = engine.snapshot().takes;
  assert.deepStrictEqual(takes.map((take) => [take.startSample, take.lengthSamples]), [[0, 3]]);
  assertArrayClose(engine.renderTrack(0, 0, 3).left, [3, 2, 1]);
});

test("varispeed recording writes stretched audio onto tape timeline", () => {
  const engine = makeEngine();
  engine.setSpeed(2);
  engine.startRecord({ startSample: 10 });
  engine.recordSamples([1, 1, 1, 1]);
  engine.stopRecord();
  const takes = engine.snapshot().takes;
  assert.deepStrictEqual(takes.map((take) => [take.startSample, take.lengthSamples, take.sourceLengthSamples]), [[10, 8, 4]]);
  assertArrayClose(engine.renderTrack(0, 10, 8).left, [1, 1, 1, 1, 1, 1, 1, 1]);
});

test("2x tape recording plays normally at 2x and slow at normal speed", () => {
  const engine = makeEngine();
  engine.setSpeed(2);
  engine.startRecord({ startSample: 10 });
  engine.recordSamples([0, 1, 2, 3]);
  engine.stopRecord();
  assertArrayClose(engine.renderTrack(0, 10, 4, { step: 2, interpolate: true }).left, [0, 1, 2, 3]);
  assertArrayClose(engine.renderTrack(0, 10, 8, { interpolate: true }).left, [0, 0.5, 1, 1.5, 2, 2.5, 3, 3]);
});

test("half-speed tape recording plays normally at half speed", () => {
  const engine = makeEngine();
  engine.setSpeed(0.5);
  engine.startRecord({ startSample: 10 });
  engine.recordSamples([0, 1, 2, 3]);
  engine.stopRecord();
  const takes = engine.snapshot().takes;
  assert.deepStrictEqual(takes.map((take) => [take.startSample, take.lengthSamples, take.sourceLengthSamples]), [[10, 2, 4]]);
  assertArrayClose(engine.renderTrack(0, 10, 4, { step: 0.5, interpolate: true }).left, [0, 1, 2, 3]);
});

test("serialize and restore project preserves rendered audio exactly", () => {
  const engine = makeEngine();
  const a = source(engine, 10);
  const b = constantSource(engine, 4, 2, 3);
  engine.createTake({ track: 0, startSample: 5, lengthSamples: 6, sourceId: a, sourceStartSample: 2 });
  engine.createTake({ track: 1, startSample: 8, lengthSamples: 4, sourceId: b });
  engine.setTrackLevel(1, 0.5);
  engine.setTrackPan(1, 1);
  engine.setLoop(5, 12);
  engine.loopOn();
  const before = engine.renderMix(0, 16);
  const project = engine.serializeProject();
  const restored = makeEngine();
  restored.restoreProject(project);
  const after = restored.renderMix(0, 16);
  assertArrayClose(after.left, before.left);
  assertArrayClose(after.right, before.right);
  assert.deepStrictEqual(restored.snapshot().loop, engine.snapshot().loop);
});

test("serialize and restore preserves multi-tape state and rendered destructive edits", () => {
  const engine = new UselessTaperEngine({ sampleRate: 100, tapeLengthSamples: 2000 });
  const sid = source(engine, 200);
  const takeId = engine.createTake({ tapeId: 0, track: 0, startSample: 10, lengthSamples: 100, sourceId: sid, sourceStartSample: 0, sourceLengthSamples: 200 });
  engine.selectTake(takeId);
  engine.reverseSelection();
  engine.setLoop(10, 110);
  engine.loopOn();
  engine.setTrackLevel(0, 0.4);
  engine.setTapeGrid(0, { bpm: 90, beatsPerBar: 5, grid: "bar" });

  engine.selectTape(1);
  const sid2 = engine.createSource({ left: [0.25, -0.5, 0.125], right: [0.125, 0.25, -0.25] });
  const take2 = engine.createTake({ track: 2, startSample: 20, lengthSamples: 3, sourceId: sid2 });
  engine.selectTake(take2);
  engine.normalizeSelection({ targetPeak: 0.75 });
  engine.setLoop(20, 23);
  engine.loopOn();
  engine.setTrackPan(2, 1);
  engine.setTapeGrid(1, { bpm: 150, beatsPerBar: 3, grid: "beat" });

  const beforeTape1 = engine.renderTrack(2, 20, 3);
  engine.selectTape(0);
  const beforeTape0 = engine.renderTrack(0, 10, 4);
  const project = engine.serializeProject();

  const restored = new UselessTaperEngine({ sampleRate: 100, tapeLengthSamples: 2000 });
  restored.restoreProject(project);
  assertArrayClose(restored.renderTrack(0, 10, 4).left, beforeTape0.left);
  assert.deepStrictEqual(restored.snapshot().loop, { enabled: true, startSample: 10, endSample: 110 });
  assert.strictEqual(restored.snapshot().tracks[0].level, 0.4);
  restored.selectTape(1);
  assertArrayClose(restored.renderTrack(2, 20, 3).left, beforeTape1.left);
  assert.deepStrictEqual(restored.snapshot().loop, { enabled: true, startSample: 20, endSample: 23 });
  assert.strictEqual(restored.snapshot().tracks[2].pan, 1);
  assert.strictEqual(restored.gridStepSamples(), 40);
});

test("restoreProject rejects unsupported project without changing state", () => {
  const engine = makeEngine();
  const sid = source(engine, 4);
  engine.createTake({ startSample: 0, lengthSamples: 4, sourceId: sid });
  assert.throws(() => engine.restoreProject({ format: "wrong", version: 1 }), (err) => err.code === ErrorCodes.IMPORT_FAILED);
  assertArrayClose(engine.renderTrack(0, 0, 4).left, [0, 1, 2, 3]);
});

test("importAudioToTrack creates source and take", () => {
  const engine = makeEngine();
  const takeId = engine.importAudioToTrack({
    track: 2,
    startSample: 10,
    left: [1, 2, 3],
    right: [4, 5, 6],
  });
  assert.ok(takeId > 0);
  assertArrayClose(engine.renderTrack(2, 10, 3).left, [1, 2, 3]);
  assertArrayClose(engine.renderTrack(2, 10, 3).right, [4, 5, 6]);
});

test("importAudioToTrack can replace overlapped destination span and undo", () => {
  const engine = makeEngine();
  const sid = constantSource(engine, 8, 9);
  engine.createTake({ track: 0, startSample: 10, lengthSamples: 8, sourceId: sid });
  engine.importAudioToTrack({ track: 0, startSample: 12, left: [1, 2, 3], replaceOverlap: true });
  assertArrayClose(engine.renderTrack(0, 10, 8).left, [9, 9, 1, 2, 3, 9, 9, 9]);
  engine.undo();
  assertArrayClose(engine.renderTrack(0, 10, 8).left, [9, 9, 9, 9, 9, 9, 9, 9]);
});

test("importAudioToTrack can refuse overlap without changing tape", () => {
  const engine = makeEngine();
  const sid = constantSource(engine, 4, 9);
  engine.createTake({ track: 0, startSample: 10, lengthSamples: 4, sourceId: sid });
  assert.throws(
    () => engine.importAudioToTrack({ track: 0, startSample: 12, left: [1, 2], replaceOverlap: false }),
    (err) => err.code === ErrorCodes.COLLISION_BLOCKED
  );
  assertArrayClose(engine.renderTrack(0, 10, 4).left, [9, 9, 9, 9]);
});

test("exportTrack trims to recorded content on that track", () => {
  const engine = makeEngine();
  const sid = constantSource(engine, 3, 7);
  engine.createTake({ track: 1, startSample: 5, lengthSamples: 3, sourceId: sid });
  const exported = engine.exportTrack(1);
  assert.strictEqual(exported.lengthSamples, 8);
  assertArrayClose(exported.left, [0, 0, 0, 0, 0, 7, 7, 7]);
});

test("exportAllTracks uses common trimmed tape length for alignment", () => {
  const engine = makeEngine();
  const a = constantSource(engine, 2, 1);
  const b = constantSource(engine, 2, 2);
  engine.createTake({ track: 0, startSample: 3, lengthSamples: 2, sourceId: a });
  engine.createTake({ track: 3, startSample: 8, lengthSamples: 2, sourceId: b });
  const exported = engine.exportAllTracks();
  assert.strictEqual(exported.lengthSamples, 10);
  assert.strictEqual(exported.tracks.length, 4);
  assertArrayClose(exported.tracks[0].left, [0, 0, 0, 1, 1, 0, 0, 0, 0, 0]);
  assertArrayClose(exported.tracks[3].left, [0, 0, 0, 0, 0, 0, 0, 0, 2, 2]);
});

test("take snapshots are sorted by tape track start and id", () => {
  const engine = makeEngine();
  const sid = constantSource(engine, 4, 1);
  engine.createTake({ track: 2, startSample: 20, lengthSamples: 2, sourceId: sid });
  engine.createTake({ track: 0, startSample: 10, lengthSamples: 2, sourceId: sid });
  engine.createTake({ track: 0, startSample: 4, lengthSamples: 2, sourceId: sid });
  assert.deepStrictEqual(engine.snapshot().takes.map((take) => [take.track, take.startSample]), [[0, 4], [0, 10], [2, 20]]);
});

test("restoreProject rejects missing source audio", () => {
  const engine = makeEngine();
  const sid = source(engine, 4);
  engine.createTake({ startSample: 0, lengthSamples: 4, sourceId: sid });
  const project = engine.serializeProject();
  project.state.sourceAudio = [];
  const restored = makeEngine();
  assert.throws(() => restored.restoreProject(project), (err) => err.code === ErrorCodes.STATE_INVARIANT_FAILED);
  assert.deepStrictEqual(restored.snapshot().takes, []);
});

test("split preserves 2-to-1 source tape mapping", () => {
  const engine = makeEngine();
  const sid = source(engine, 200);
  const takeId = engine.createTake({ startSample: 0, lengthSamples: 100, sourceId: sid, sourceStartSample: 0, sourceLengthSamples: 200 });
  engine.selectTake(takeId);
  engine.seek(25);
  engine.splitAtPlayhead();
  const takes = engine.snapshot().takes;
  assert.deepStrictEqual(
    takes.map((take) => [take.startSample, take.lengthSamples, take.sourceStartSample, take.sourceLengthSamples]),
    [[0, 25, 0, 50], [25, 75, 50, 150]]
  );
});

test("remove middle preserves 2-to-1 source tape mapping", () => {
  const engine = makeEngine();
  const sid = source(engine, 200);
  engine.createTake({ startSample: 0, lengthSamples: 100, sourceId: sid, sourceStartSample: 0, sourceLengthSamples: 200 });
  engine.removeRangeOnTrack(0, 0, 30, 40);
  engine.validateState();
  const takes = engine.snapshot().takes;
  assert.deepStrictEqual(
    takes.map((take) => [take.startSample, take.lengthSamples, take.sourceStartSample, take.sourceLengthSamples]),
    [[0, 30, 0, 60], [40, 60, 80, 120]]
  );
  assertArrayClose(engine.renderTrack(0, 0, 3, { interpolate: true }).left, [0, 2, 4]);
  assertArrayClose(engine.renderTrack(0, 40, 3, { interpolate: true }).left, [80, 82, 84]);
});

test("region lift preserves 2-to-1 source tape mapping", () => {
  const engine = makeEngine();
  const sid = source(engine, 200);
  engine.createTake({ startSample: 0, lengthSamples: 100, sourceId: sid, sourceStartSample: 0, sourceLengthSamples: 200 });
  engine.selectRange(0, 25, 50);
  const clip = engine.liftSelection();
  assert.deepStrictEqual(
    clip.entries.map((entry) => [entry.relativeStartSample, entry.lengthSamples, entry.sourceStartSample, entry.sourceLengthSamples]),
    [[0, 25, 50, 50]]
  );
});

test("drop preserves varispeed source tape mapping", () => {
  const engine = makeEngine();
  const sid = source(engine, 200);
  const takeId = engine.createTake({ startSample: 0, lengthSamples: 100, sourceId: sid, sourceStartSample: 0, sourceLengthSamples: 200 });
  engine.selectTake(takeId);
  engine.liftSelection();
  engine.seek(200);
  engine.dropAtPlayhead();
  const take = engine.snapshot().takes[0];
  assert.deepStrictEqual([take.startSample, take.lengthSamples, take.sourceStartSample, take.sourceLengthSamples], [200, 100, 0, 200]);
  assertArrayClose(engine.renderTrack(0, 200, 3, { interpolate: true }).left, [0, 2, 4]);
});

test("split and join reconstruct varispeed take mapping", () => {
  const engine = makeEngine();
  const sid = source(engine, 200);
  const takeId = engine.createTake({ startSample: 0, lengthSamples: 100, sourceId: sid, sourceStartSample: 0, sourceLengthSamples: 200 });
  engine.selectTake(takeId);
  engine.seek(25);
  const [left] = engine.splitAtPlayhead();
  engine.selectTake(left);
  const joined = engine.joinSelectedTake();
  const take = engine.getTake(joined);
  assert.deepStrictEqual([take.startSample, take.lengthSamples, take.sourceStartSample, take.sourceLengthSamples], [0, 100, 0, 200]);
});

test("merge drop reads varispeed clipboard through source tape mapping", () => {
  const engine = makeEngine();
  const sid = source(engine, 200);
  const takeId = engine.createTake({ startSample: 0, lengthSamples: 100, sourceId: sid, sourceStartSample: 0, sourceLengthSamples: 200 });
  engine.selectTake(takeId);
  engine.liftSelection();
  engine.seek(200);
  engine.mergeDropAtPlayhead({ targetTrack: 1 });
  const rendered = engine.renderTrack(1, 200, 5);
  assertArrayClose(rendered.left, [0, 2, 4, 6, 8]);
});

test("overdub over varispeed take flattens rendered segment to 1-to-1", () => {
  const engine = makeEngine();
  const sid = source(engine, 200);
  engine.createTake({ startSample: 0, lengthSamples: 100, sourceId: sid, sourceStartSample: 0, sourceLengthSamples: 200 });
  engine.startRecord({ startSample: 10 });
  engine.recordSamples([1, 1, 1, 1]);
  engine.stopRecord();
  const takes = engine.snapshot().takes.sort((a, b) => a.startSample - b.startSample);
  const rendered = takes.find((take) => take.startSample === 10);
  assert.deepStrictEqual([rendered.lengthSamples, rendered.sourceLengthSamples], [4, 4]);
  assertArrayClose(engine.renderTrack(0, 10, 4).left, [21, 23, 25, 27]);
});

test("reverseSelection renders varispeed take to 1-to-1 reversed source", () => {
  const engine = makeEngine();
  const sid = source(engine, 200);
  const takeId = engine.createTake({ startSample: 0, lengthSamples: 100, sourceId: sid, sourceStartSample: 0, sourceLengthSamples: 200 });
  engine.selectTake(takeId);
  engine.reverseSelection();
  const take = engine.snapshot().takes[0];
  assert.deepStrictEqual([take.startSample, take.lengthSamples, take.sourceStartSample, take.sourceLengthSamples], [0, 100, 0, 100]);
  assertArrayClose(engine.renderTrack(0, 0, 4).left, [198, 196, 194, 192]);
});

test("reverseSelection renders varispeed range and preserves surrounding mappings", () => {
  const engine = makeEngine();
  const sid = source(engine, 200);
  engine.createTake({ startSample: 0, lengthSamples: 100, sourceId: sid, sourceStartSample: 0, sourceLengthSamples: 200 });
  engine.selectRange(0, 25, 50);
  engine.reverseSelection();
  const takes = engine.snapshot().takes;
  assert.deepStrictEqual(
    takes.map((take) => [take.startSample, take.lengthSamples, take.sourceStartSample, take.sourceLengthSamples]),
    [[0, 25, 0, 50], [25, 25, 0, 25], [50, 50, 100, 100]]
  );
  assertArrayClose(engine.renderTrack(0, 25, 4).left, [98, 96, 94, 92]);
});

test("normalizeSelection renders varispeed range to 1-to-1 and preserves surrounding mappings", () => {
  const engine = makeEngine();
  const sid = source(engine, 200);
  engine.createTake({ startSample: 0, lengthSamples: 100, sourceId: sid, sourceStartSample: 0, sourceLengthSamples: 200 });
  engine.selectRange(0, 25, 50);
  const result = engine.normalizeSelection({ targetPeak: 0.5 });
  assert.strictEqual(result.peak, 98);
  const takes = engine.snapshot().takes;
  assert.deepStrictEqual(
    takes.map((take) => [take.startSample, take.lengthSamples, take.sourceStartSample, take.sourceLengthSamples]),
    [[0, 25, 0, 50], [25, 25, 0, 25], [50, 50, 100, 100]]
  );
  assertArrayClose(engine.renderTrack(0, 25, 4).left, [25 / 98, 26 / 98, 27 / 98, 28 / 98]);
});

test("selectTape isolates takes and restores per-tape loop and mixer state", () => {
  const engine = makeEngine();
  const sid = constantSource(engine, 4, 1);
  engine.createTake({ track: 0, startSample: 10, lengthSamples: 4, sourceId: sid });
  engine.setLoop(10, 14);
  engine.loopOn();
  engine.setTrackLevel(0, 0.25);
  engine.selectTape(1);
  assert.strictEqual(engine.snapshot().takes.length, 1);
  assertArrayClose(engine.renderTrack(0, 10, 4).left, [0, 0, 0, 0]);
  assert.deepStrictEqual(engine.snapshot().loop, { enabled: false, startSample: 0, endSample: 0 });
  assert.strictEqual(engine.snapshot().tracks[0].level, 1);
  const sid2 = constantSource(engine, 4, 2);
  engine.createTake({ track: 0, startSample: 20, lengthSamples: 4, sourceId: sid2 });
  engine.setLoop(20, 24);
  engine.loopOn();
  engine.setTrackLevel(0, 0.75);
  engine.selectTape(0);
  assertArrayClose(engine.renderTrack(0, 10, 4).left, [1, 1, 1, 1]);
  assert.deepStrictEqual(engine.snapshot().loop, { enabled: true, startSample: 10, endSample: 14 });
  assert.strictEqual(engine.snapshot().tracks[0].level, 0.25);
  engine.selectTape(1);
  assertArrayClose(engine.renderTrack(0, 20, 4).left, [2, 2, 2, 2]);
  assert.deepStrictEqual(engine.snapshot().loop, { enabled: true, startSample: 20, endSample: 24 });
  assert.strictEqual(engine.snapshot().tracks[0].level, 0.75);
});

test("selectTape preserves independent loop mixer and grid state exactly", () => {
  const engine = new UselessTaperEngine({ sampleRate: 100, tapeLengthSamples: 2000 });
  engine.setLoop(10, 20);
  engine.loopOn();
  engine.setTrackMute(0, true);
  engine.setTrackPan(1, -0.5);
  engine.setTapeGrid(0, { bpm: 90, beatsPerBar: 5, grid: "bar" });
  engine.selectTape(1);
  engine.setLoop(100, 140);
  engine.loopOn();
  engine.setTrackSolo(2, true);
  engine.setTrackLevel(2, 0.3);
  engine.setTapeGrid(1, { bpm: 150, beatsPerBar: 3, grid: "beat" });

  engine.selectTape(0);
  let snap = engine.snapshot();
  assert.deepStrictEqual(snap.loop, { enabled: true, startSample: 10, endSample: 20 });
  assert.strictEqual(snap.tracks[0].mute, true);
  assert.strictEqual(snap.tracks[1].pan, -0.5);
  assert.deepStrictEqual([snap.tapes[0].grid.bpm, snap.tapes[0].grid.beatsPerBar, snap.tapes[0].grid.grid], [90, 5, "bar"]);
  assert.strictEqual(engine.gridStepSamples(), 333);

  engine.selectTape(1);
  snap = engine.snapshot();
  assert.deepStrictEqual(snap.loop, { enabled: true, startSample: 100, endSample: 140 });
  assert.strictEqual(snap.tracks[2].solo, true);
  assert.strictEqual(snap.tracks[2].level, 0.3);
  assert.deepStrictEqual([snap.tapes[1].grid.bpm, snap.tapes[1].grid.beatsPerBar, snap.tapes[1].grid.grid], [150, 3, "beat"]);
  assert.strictEqual(engine.gridStepSamples(), 40);
});

test("selectTape clears clipboard and does not create undo checkpoint", () => {
  const engine = makeEngine();
  const sid = source(engine, 4);
  const takeId = engine.createTake({ track: 0, startSample: 10, lengthSamples: 4, sourceId: sid });
  engine.selectTake(takeId);
  engine.liftSelection();
  assert.strictEqual(engine.snapshot().clipboard.valid, true);
  engine.undo();
  assert.strictEqual(engine.snapshot().undo.canRedo, true);
  engine.selectTape(1);
  const snap = engine.snapshot();
  assert.strictEqual(snap.clipboard.valid, false);
  assert.strictEqual(snap.undo.canRedo, true);
});

test("renameTape setTapeStyle and setTapeGrid persist per tape", () => {
  const engine = makeEngine();
  engine.renameTape(1, "sketch");
  engine.setTapeStyle(1, "vintage_4_track");
  engine.setTapeGrid(1, { bpm: 96, beatsPerBar: 3, grid: "bar" });
  let tape = engine.snapshot().tapes[1];
  assert.strictEqual(tape.name, "sketch");
  assert.strictEqual(tape.style, "vintage_4_track");
  assert.deepStrictEqual([tape.grid.bpm, tape.grid.beatsPerBar, tape.grid.grid], [96, 3, "bar"]);
  assert.throws(() => engine.renameTape(1, "  "), (err) => err.code === ErrorCodes.INVALID_COMMAND);
  assert.throws(() => engine.setTapeStyle(1, "bad"), (err) => err.code === ErrorCodes.INVALID_COMMAND);
  tape = engine.snapshot().tapes[1];
  assert.strictEqual(tape.name, "sketch");
});

test("eraseTape clears only the selected tape and undo restores it", () => {
  const engine = makeEngine();
  const a = constantSource(engine, 4, 1);
  const b = constantSource(engine, 4, 2);
  engine.createTake({ tapeId: 0, track: 0, startSample: 10, lengthSamples: 4, sourceId: a });
  engine.createTake({ tapeId: 1, track: 0, startSample: 10, lengthSamples: 4, sourceId: b });
  engine.eraseTape(1);
  assert.strictEqual(engine.snapshot().takes.filter((take) => take.tapeId === 1).length, 0);
  assert.strictEqual(engine.snapshot().takes.filter((take) => take.tapeId === 0).length, 1);
  engine.undo();
  assert.strictEqual(engine.snapshot().takes.filter((take) => take.tapeId === 1).length, 1);
});

test("newTape resets tape metadata and content with undo", () => {
  const engine = makeEngine();
  const sid = constantSource(engine, 4, 1);
  engine.createTake({ tapeId: 0, track: 0, startSample: 10, lengthSamples: 4, sourceId: sid });
  engine.renameTape(0, "old");
  engine.setTapeStyle(0, "vintage_4_track");
  engine.setLoop(10, 14);
  engine.loopOn();
  engine.newTape(0, { name: "fresh" });
  let snap = engine.snapshot();
  assert.strictEqual(snap.tapes[0].name, "fresh");
  assert.strictEqual(snap.tapes[0].style, "studio_4_track");
  assert.deepStrictEqual(snap.loop, { enabled: false, startSample: 0, endSample: 0 });
  assert.strictEqual(snap.takes.filter((take) => take.tapeId === 0).length, 0);
  engine.undo();
  snap = engine.snapshot();
  assert.strictEqual(snap.tapes[0].name, "old");
  assert.strictEqual(snap.tapes[0].style, "vintage_4_track");
  assert.deepStrictEqual(snap.loop, { enabled: true, startSample: 10, endSample: 14 });
  assert.strictEqual(snap.takes.filter((take) => take.tapeId === 0).length, 1);
});

test("insertBlank splits crossing takes and shifts all tracks after splice", () => {
  const engine = new UselessTaperEngine({ sampleRate: 100, tapeLengthSamples: 1000 });
  const a = source(engine, 10);
  const b = source(engine, 10, 100);
  engine.createTake({ track: 0, startSample: 10, lengthSamples: 10, sourceId: a });
  engine.createTake({ track: 1, startSample: 20, lengthSamples: 10, sourceId: b });
  engine.setLoop(12, 24);
  engine.loopOn();
  engine.seek(15);
  engine.insertBlank({ lengthSamples: 5 });
  const takes = engine.snapshot().takes.map((take) => [take.track, take.startSample, take.lengthSamples, take.sourceStartSample]);
  assert.deepStrictEqual(takes, [
    [0, 10, 5, 0],
    [0, 20, 5, 5],
    [1, 25, 10, 0],
  ]);
  assertArrayClose(engine.renderTrack(0, 10, 15).left, [0, 1, 2, 3, 4, 0, 0, 0, 0, 0, 5, 6, 7, 8, 9]);
  assertArrayClose(engine.renderTrack(1, 25, 3).left, [100, 101, 102]);
  assert.deepStrictEqual(engine.snapshot().loop, { enabled: true, startSample: 12, endSample: 29 });
  assert.strictEqual(engine.snapshot().transport.playheadSample, 20);
  engine.undo();
  assertArrayClose(engine.renderTrack(0, 10, 10).left, [0, 1, 2, 3, 4, 5, 6, 7, 8, 9]);
  assertArrayClose(engine.renderTrack(1, 20, 3).left, [100, 101, 102]);
});

test("insertBlank at boundary shifts later takes and rejects tape overflow", () => {
  const engine = new UselessTaperEngine({ sampleRate: 100, tapeLengthSamples: 40 });
  const a = constantSource(engine, 5, 1);
  const b = constantSource(engine, 5, 2);
  engine.createTake({ track: 0, startSample: 5, lengthSamples: 5, sourceId: a });
  engine.createTake({ track: 0, startSample: 20, lengthSamples: 5, sourceId: b });
  engine.insertBlank({ startSample: 10, lengthSamples: 5 });
  assert.deepStrictEqual(engine.snapshot().takes.map((take) => [take.startSample, take.lengthSamples]), [[5, 5], [25, 5]]);
  assert.throws(() => engine.insertBlank({ startSample: 10, lengthSamples: 20 }), (err) => err.code === ErrorCodes.COLLISION_BLOCKED);
  assert.deepStrictEqual(engine.snapshot().takes.map((take) => [take.startSample, take.lengthSamples]), [[5, 5], [25, 5]]);
});

test("jumpToStart and jumpToEnd move playhead to tape boundaries of content", () => {
  const engine = makeEngine();
  const sid = constantSource(engine, 4, 1);
  engine.createTake({ track: 0, startSample: 10, lengthSamples: 4, sourceId: sid });
  engine.seek(100);
  assert.strictEqual(engine.jumpToStart(), 0);
  assert.strictEqual(engine.jumpToEnd(), 14);
  engine.selectTape(1);
  assert.strictEqual(engine.jumpToEnd(), 0);
});

test("jumpToNextTakeBoundary and previous navigate tape cuts", () => {
  const engine = makeEngine();
  const sid = constantSource(engine, 4, 1);
  engine.createTake({ track: 0, startSample: 10, lengthSamples: 4, sourceId: sid });
  engine.createTake({ track: 1, startSample: 30, lengthSamples: 4, sourceId: sid });
  const undoDepth = engine.snapshot().undo.depth;
  engine.seek(0);
  assert.strictEqual(engine.jumpToNextTakeBoundary(), 10);
  assert.strictEqual(engine.jumpToNextTakeBoundary(), 14);
  assert.strictEqual(engine.jumpToNextTakeBoundary(), 30);
  assert.strictEqual(engine.jumpToPreviousTakeBoundary(), 14);
  engine.seek(0);
  assert.strictEqual(engine.jumpToNextTakeBoundary({ track: 1 }), 30);
  assert.strictEqual(engine.jumpToPreviousTakeBoundary({ track: 1 }), 30);
  assert.strictEqual(engine.snapshot().undo.depth, undoDepth);
});

test("play stop and togglePlay update transport without undo checkpoints", () => {
  const engine = makeEngine();
  assert.strictEqual(engine.play(), true);
  assert.strictEqual(engine.snapshot().transport.isPlaying, true);
  assert.strictEqual(engine.togglePlay(), false);
  assert.strictEqual(engine.snapshot().transport.isPlaying, false);
  assert.strictEqual(engine.togglePlay(), true);
  assert.strictEqual(engine.stop(), false);
  const snap = engine.snapshot();
  assert.strictEqual(snap.transport.isPlaying, false);
  assert.strictEqual(snap.undo.canUndo, false);
});

test("armOn and armOff update armed transport state without undo checkpoints", () => {
  const engine = makeEngine();
  assert.strictEqual(engine.armOn(), true);
  assert.strictEqual(engine.snapshot().transport.isArmed, true);
  assert.strictEqual(engine.armOff(), false);
  const snap = engine.snapshot();
  assert.strictEqual(snap.transport.isArmed, false);
  assert.strictEqual(snap.undo.canUndo, false);
});

test("input monitoring and count-in are engine state only", () => {
  const engine = new UselessTaperEngine({ sampleRate: 100, tapeLengthSamples: 2000 });
  assert.strictEqual(engine.setInputMonitoring(true), true);
  engine.setTapeGrid(0, { bpm: 120, grid: "beat" });
  engine.setCountIn({ enabled: true, beats: 2 });
  assert.strictEqual(engine.startCountIn(), 100);
  let snap = engine.snapshot();
  assert.strictEqual(snap.recordControls.inputMonitoring, true);
  assert.strictEqual(snap.recordControls.countInActive, true);
  assert.strictEqual(snap.transport.isArmed, true);
  assert.strictEqual(engine.advanceCountIn(40), 60);
  assert.strictEqual(engine.advanceCountIn(60), 0);
  snap = engine.snapshot();
  assert.strictEqual(snap.recordControls.countInActive, false);
  assert.strictEqual(snap.recordControls.countInRemainingSamples, 0);
  assert.ok(snap.events.some((event) => event.type === "count_in_finished"));
  assert.strictEqual(snap.takes.length, 0);
  assert.strictEqual(snap.sources.length, 0);
});

test("cancelCountIn clears count-in state without recording audio", () => {
  const engine = new UselessTaperEngine({ sampleRate: 100, tapeLengthSamples: 2000 });
  engine.setCountIn({ enabled: true, beats: 1 });
  engine.startCountIn();
  assert.strictEqual(engine.cancelCountIn(), 0);
  const snap = engine.snapshot();
  assert.strictEqual(snap.recordControls.countInActive, false);
  assert.strictEqual(snap.recordControls.countInRemainingSamples, 0);
  assert.strictEqual(snap.takes.length, 0);
  assert.strictEqual(snap.undo.canUndo, false);
});

test("recordOn and recordOff wrap startRecord and stopRecord transport behavior", () => {
  const engine = makeEngine();
  engine.seek(10);
  assert.strictEqual(engine.recordOn(), true);
  let snap = engine.snapshot();
  assert.strictEqual(snap.transport.isPlaying, true);
  assert.strictEqual(snap.transport.isRecording, true);
  engine.recordSamples([1, 2, 3], [4, 5, 6]);
  const takeId = engine.recordOff();
  snap = engine.snapshot();
  assert.strictEqual(snap.transport.isPlaying, false);
  assert.strictEqual(snap.transport.isRecording, false);
  assert.strictEqual(snap.takes.find((take) => take.id === takeId).startSample, 10);
  assert.strictEqual(snap.undo.canUndo, true);
});

test("advanceTransport stops at tape end when loop is disabled", () => {
  const engine = new UselessTaperEngine({ sampleRate: 10, tapeLengthSamples: 20 });
  engine.transport.isPlaying = true;
  engine.seek(18);
  const pos = engine.advanceTransport(10);
  assert.strictEqual(pos, 19);
  assert.strictEqual(engine.snapshot().transport.isPlaying, false);
  assert.ok(engine.snapshot().events.some((event) => event.type === "transport_stopped" && event.reason === "tape_end"));
});

test("advanceTransport wraps instead of stopping when loop is enabled", () => {
  const engine = makeEngine();
  engine.setLoop(10, 20);
  engine.loopOn();
  engine.transport.isPlaying = true;
  engine.seek(18);
  assert.strictEqual(engine.advanceTransport(5), 13);
  assert.strictEqual(engine.snapshot().transport.isPlaying, true);
  assert.ok(!engine.snapshot().events.some((event) => event.type === "transport_stopped"));
});

test("jumpByGrid moves by beat and bar using tape grid metadata", () => {
  const engine = new UselessTaperEngine({ sampleRate: 100, tapeLengthSamples: 2000 });
  engine.setTapeGrid(0, { bpm: 120, beatsPerBar: 3, grid: "beat" });
  assert.strictEqual(engine.gridStepSamples("beat"), 50);
  assert.strictEqual(engine.gridStepSamples("bar"), 150);
  assert.strictEqual(engine.jumpByGrid(2, "beat"), 100);
  assert.strictEqual(engine.jumpByGrid(1, "bar"), 150);
  assert.strictEqual(engine.jumpByGrid(-1, "beat"), 100);
  engine.seek(125);
  assert.strictEqual(engine.jumpByGrid(1, "beat"), 150);
  engine.seek(125);
  assert.strictEqual(engine.jumpByGrid(-1, "beat"), 100);
  engine.seek(62);
  assert.strictEqual(engine.jumpByGridDivision(1, 8), 75);
  engine.seek(62);
  assert.strictEqual(engine.jumpByGridDivision(-1, 8), 50);
});

test("jumpByGrid uses per-tape grid metadata", () => {
  const engine = new UselessTaperEngine({ sampleRate: 100, tapeLengthSamples: 2000 });
  engine.setTapeGrid(0, { bpm: 120, grid: "beat" });
  engine.setTapeGrid(1, { bpm: 60, grid: "beat" });
  assert.strictEqual(engine.gridStepSamples(), 50);
  engine.selectTape(1);
  assert.strictEqual(engine.gridStepSamples(), 100);
  assert.strictEqual(engine.jumpByGrid(1), 100);
});

test("Dual Tape Mode v0 is opt-in and preserves normal transport behavior", () => {
  const engine = new UselessTaperEngine({ sampleRate: 10, tapeLengthSamples: 100 });
  engine.seek(10);
  engine.play();
  assert.strictEqual(engine.advanceTransport(5), 15);
  assert.strictEqual(engine.snapshot().dualTape.enabled, false);
  engine.setDualMode(true);
  assert.strictEqual(engine.snapshot().dualTape.enabled, true);
  assert.strictEqual(engine.advanceTransport(5), 20);
  assert.strictEqual(engine.snapshot().transport.playheadSample, 20);
});

test("Dual Tape Mode v0 advances Machine A and B playheads independently", () => {
  const engine = new UselessTaperEngine({ sampleRate: 10, tapeLengthSamples: 100 });
  engine.setDualMode(true);
  engine.seekMachine("A", 0);
  engine.seekMachine("B", 50);
  engine.playMachine("A");
  assert.strictEqual(engine.advanceMachineTransport("A", 10), 10);
  assert.strictEqual(engine.snapshot().dualTape.machines.B.playheadSample, 50);
  engine.playMachine("B");
  engine.setMachineDirection("B", -1);
  assert.strictEqual(engine.advanceMachineTransport("B", 7), 43);
  const snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 10);
  assert.strictEqual(snap.dualTape.machines.B.playheadSample, 43);
});

test("Phase assigned to Machine A does not affect Machine B", () => {
  const engine = new UselessTaperEngine({ sampleRate: 10, tapeLengthSamples: 100 });
  engine.setDualMode(true);
  engine.seekMachine("A", 10);
  engine.seekMachine("B", 10);
  engine.playMachine("A");
  engine.playMachine("B");
  engine.setPhase({
    enabled: true,
    assignment: "A",
    target: "read_speed",
    waveform: "square",
    valueA: 2,
    valueB: 2,
    cycleSamples: 8,
  });
  engine.advanceMachineTransport("A", 5);
  engine.advanceMachineTransport("B", 5);
  const snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 20);
  assert.strictEqual(snap.dualTape.machines.B.playheadSample, 15);
});

test("Phase assigned to Machine B does not affect Machine A", () => {
  const engine = new UselessTaperEngine({ sampleRate: 10, tapeLengthSamples: 100 });
  engine.setDualMode(true);
  engine.seekMachine("A", 10);
  engine.seekMachine("B", 10);
  engine.playMachine("A");
  engine.playMachine("B");
  engine.setPhase({
    enabled: true,
    assignment: "B",
    target: "read_speed",
    waveform: "square",
    valueA: 0.5,
    valueB: 0.5,
    cycleSamples: 8,
  });
  engine.advanceMachineTransport("A", 6);
  engine.advanceMachineTransport("B", 6);
  const snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 16);
  assert.strictEqual(snap.dualTape.machines.B.playheadSample, 13);
});

test("Phase target is speed in normal and allows drift only for dual assignments", () => {
  const engine = new UselessTaperEngine({ sampleRate: 10, tapeLengthSamples: 100 });
  engine.setPhase({ enabled: true, assignment: "normal", target: "drift" });
  assert.strictEqual(engine.snapshot().phase.target, "read_speed");
  engine.setDualMode(true);
  engine.setPhase({ enabled: true, assignment: "B", target: "drift" });
  assert.strictEqual(engine.snapshot().phase.target, "drift");
});

test("Dual Tape Mode v0 supports different machine speeds and directions", () => {
  const engine = new UselessTaperEngine({ sampleRate: 10, tapeLengthSamples: 100 });
  engine.setDualMode(true);
  engine.setMachineSpeed("A", 2);
  engine.setMachineSpeed("B", 0.5);
  engine.setMachineDirection("B", -1);
  engine.seekMachine("A", 0);
  engine.seekMachine("B", 20);
  engine.playMachine("A");
  engine.playMachine("B");
  engine.advanceDualTransport(4);
  const snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 8);
  assert.strictEqual(snap.dualTape.machines.B.playheadSample, 18);
});

test("Dual Tape Mode global transport controls both machines", () => {
  const engine = new UselessTaperEngine({ sampleRate: 10, tapeLengthSamples: 100 });
  engine.setDualMode(true);
  engine.stopMachine("A");
  engine.stopMachine("B");
  assert.strictEqual(engine.play(), true);
  let snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.isPlaying, true);
  assert.strictEqual(snap.dualTape.machines.B.isPlaying, true);
  engine.setSpeed(2);
  snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.speed, 2);
  assert.strictEqual(snap.dualTape.machines.B.speed, 2);
  engine.setDirection(-1);
  snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.direction, -1);
  assert.strictEqual(snap.dualTape.machines.B.direction, -1);
  assert.strictEqual(engine.stop(), false);
  snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.isPlaying, false);
  assert.strictEqual(snap.dualTape.machines.B.isPlaying, false);
  engine.seekMachine("A", 20);
  engine.seekMachine("B", 30);
  assert.strictEqual(engine.stop(), false);
  snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 0);
  assert.strictEqual(snap.dualTape.machines.B.playheadSample, 0);
});

test("Dual Tape Mode specific stop rewinds a stopped machine on second press", () => {
  const engine = new UselessTaperEngine({ sampleRate: 10, tapeLengthSamples: 100 });
  engine.setDualMode(true);
  engine.seekMachine("A", 25);
  engine.playMachine("A");
  assert.strictEqual(engine.stopMachine("A"), false);
  let snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.isPlaying, false);
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 25);
  assert.strictEqual(engine.stopMachine("A"), false);
  snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 0);
});

test("Dual Tape Mode inherits normal transport direction and speed when enabled", () => {
  const engine = new UselessTaperEngine({ sampleRate: 10, tapeLengthSamples: 100 });
  engine.setDualMode(true);
  engine.setDirection(1);
  engine.setMachineDirection("A", 1);
  engine.setMachineDirection("B", 1);
  engine.setDualMode(false);
  engine.setDirection(-1);
  engine.setSpeed(2);
  engine.setDualMode(true);
  const snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.direction, -1);
  assert.strictEqual(snap.dualTape.machines.B.direction, -1);
  assert.strictEqual(snap.dualTape.machines.A.speed, 2);
  assert.strictEqual(snap.dualTape.machines.B.speed, 2);
});

test("Dual Tape Mode keeps per-machine reverse active when global reverse turns off", () => {
  const engine = new UselessTaperEngine({ sampleRate: 10, tapeLengthSamples: 100 });
  engine.setDualMode(true);
  engine.setMachineDirection("B", -1);
  engine.setDirection(-1);
  let snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.direction, -1);
  assert.strictEqual(snap.dualTape.machines.B.direction, -1);
  engine.setDirection(1);
  snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.direction, 1);
  assert.strictEqual(snap.dualTape.machines.B.direction, -1);
});

test("Dual Tape Mode edit commands use the visible machine playhead", () => {
  const engine = new UselessTaperEngine({ sampleRate: 100, tapeLengthSamples: 2000 });
  const sid = source(engine, 200);
  const splitId = engine.createTake({ track: 2, startSample: 190, lengthSamples: 100, sourceId: sid });
  engine.setTapeGrid(0, { bpm: 120, grid: "beat" });
  engine.setDualMode(true);
  engine.selectTrack(2);
  engine.seek(10);
  engine.seekMachine("B", 210);
  engine.seekMachine("A", 110);

  assert.strictEqual(engine.jumpByGrid(1, "beat"), 250);
  let snap = engine.snapshot();
  assert.strictEqual(snap.transport.playheadSample, 10);
  assert.strictEqual(snap.dualTape.activeMachineId, "A");
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 110);
  assert.strictEqual(snap.dualTape.machines.B.playheadSample, 250);

  engine.selectTake(splitId);
  const [, rightId] = engine.splitAtPlayhead();
  snap = engine.snapshot();
  const right = snap.takes.find((take) => take.id === rightId);
  assert.strictEqual(right.startSample, 250);

  engine.selectTake(rightId);
  engine.liftSelection();
  engine.seek(5);
  engine.seekMachine("A", 300);
  engine.seekMachine("B", 300);
  const [droppedId] = engine.dropAtPlayhead();
  snap = engine.snapshot();
  const dropped = snap.takes.find((take) => take.id === droppedId);
  assert.strictEqual(dropped.track, 2);
  assert.strictEqual(dropped.startSample, 300);
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 300);
  assert.strictEqual(snap.dualTape.machines.B.playheadSample, 340);
  assert.strictEqual(snap.transport.playheadSample, 5);
});

test("Dual Tape Mode v0 loops Machine A and B independently", () => {
  const engine = new UselessTaperEngine({ sampleRate: 10, tapeLengthSamples: 100 });
  engine.setDualMode(true);
  engine.setMachineLoop("A", 10, 20);
  engine.machineLoopOn("A");
  engine.seekMachine("A", 18);
  engine.seekMachine("B", 18);
  engine.playMachine("A");
  engine.playMachine("B");
  engine.advanceDualTransport(5);
  const snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 13);
  assert.strictEqual(snap.dualTape.machines.B.playheadSample, 23);
});

test("Dual Tape Mode v0 renders Machine A and B track groups into one mix", () => {
  const engine = new UselessTaperEngine({ sampleRate: 10, tapeLengthSamples: 100 });
  const aSource = source(engine, 20, 0);
  const bSource = constantSource(engine, 20, 10, 20);
  engine.createTake({ track: 0, startSample: 0, lengthSamples: 20, sourceId: aSource });
  engine.createTake({ track: 2, startSample: 0, lengthSamples: 20, sourceId: bSource });
  engine.setDualMode(true);
  engine.seekMachine("A", 0);
  engine.seekMachine("B", 5);
  const rendered = engine.renderDualMix(4);
  assertArrayClose(rendered.left, [10, 11, 12, 13]);
  assertArrayClose(rendered.right, [20, 19, 18, 17]);
});

test("Dual Tape Mode v0 render uses each machine loop range", () => {
  const engine = new UselessTaperEngine({ sampleRate: 10, tapeLengthSamples: 100 });
  const aSource = source(engine, 20, 0);
  const bSource = constantSource(engine, 20, 10, 10);
  engine.createTake({ track: 0, startSample: 0, lengthSamples: 20, sourceId: aSource });
  engine.createTake({ track: 2, startSample: 0, lengthSamples: 20, sourceId: bSource });
  engine.setDualMode(true);
  engine.setMachineLoop("A", 0, 2);
  engine.machineLoopOn("A");
  engine.seekMachine("A", 1);
  engine.seekMachine("B", 0);
  const rendered = engine.renderDualMix(4);
  assertArrayClose(rendered.left, [11, 10, 11, 10]);
  assertArrayClose(rendered.right, [9, 10, 9, 10]);
});

test("Dual Tape Mode v0 serializes and restores machine state", () => {
  const engine = new UselessTaperEngine({ sampleRate: 10, tapeLengthSamples: 100 });
  engine.setDualMode(true);
  engine.seekMachine("A", 12);
  engine.seekMachine("B", 40);
  engine.setMachineSpeed("B", 0.5);
  engine.setMachineDirection("B", -1);
  engine.setMachineLoop("A", 10, 20);
  engine.machineLoopOn("A");
  const restored = new UselessTaperEngine({ sampleRate: 10, tapeLengthSamples: 100 });
  restored.restoreProject(engine.serializeProject());
  const snap = restored.snapshot();
  assert.strictEqual(snap.dualTape.enabled, true);
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 12);
  assert.strictEqual(snap.dualTape.machines.A.loop.enabled, true);
  assert.strictEqual(snap.dualTape.machines.B.playheadSample, 40);
  assert.strictEqual(snap.dualTape.machines.B.speed, 0.5);
  assert.strictEqual(snap.dualTape.machines.B.direction, -1);
});

test("Dual Tape Mode recording on T1/T2 uses Machine A playhead only", () => {
  const engine = makeEngine();
  engine.setDualMode(true);
  engine.seekMachine("A", 30);
  engine.seekMachine("B", 80);
  engine.startRecord({ track: 1 });
  engine.recordSamples([1, 2, 3]);
  const takeId = engine.stopRecord();
  const take = engine.getTake(takeId);
  const snap = engine.snapshot();
  assert.strictEqual(take.track, 1);
  assert.strictEqual(take.startSample, 30);
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 33);
  assert.strictEqual(snap.dualTape.machines.B.playheadSample, 80);
  assertArrayClose(engine.renderTrack(1, 30, 3).left, [1, 2, 3]);
  assertArrayClose(engine.renderTrack(2, 30, 3).left, [0, 0, 0]);
});

test("Dual Tape Mode recording on T3/T4 uses Machine B playhead only", () => {
  const engine = makeEngine();
  engine.setDualMode(true);
  engine.seekMachine("A", 10);
  engine.seekMachine("B", 60);
  engine.startRecord({ track: 2 });
  engine.recordSamples([4, 5]);
  const takeId = engine.stopRecord();
  const take = engine.getTake(takeId);
  const snap = engine.snapshot();
  assert.strictEqual(take.track, 2);
  assert.strictEqual(take.startSample, 60);
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 10);
  assert.strictEqual(snap.dualTape.machines.B.playheadSample, 62);
  assertArrayClose(engine.renderTrack(2, 60, 2).left, [4, 5]);
  assertArrayClose(engine.renderTrack(0, 60, 2).left, [0, 0]);
});

test("Dual Tape Mode recording follows independent machine loop", () => {
  const engine = makeEngine();
  engine.setDualMode(true);
  engine.setMachineLoop("B", 20, 24);
  engine.machineLoopOn("B");
  engine.seekMachine("B", 22);
  engine.startRecord({ track: 3 });
  engine.recordSamples([1, 2, 3, 4]);
  engine.stopRecord();
  const snap = engine.snapshot();
  const recorded = snap.takes.filter((take) => take.track === 3).sort((a, b) => a.startSample - b.startSample);
  assert.strictEqual(recorded.length, 2);
  assert.strictEqual(recorded[0].startSample, 20);
  assert.strictEqual(recorded[0].lengthSamples, 2);
  assert.strictEqual(recorded[1].startSample, 22);
  assert.strictEqual(recorded[1].lengthSamples, 2);
  assert.strictEqual(snap.dualTape.machines.B.playheadSample, 22);
  assertArrayClose(engine.renderTrack(3, 20, 4).left, [3, 4, 1, 2]);
});

test("Dual Tape Mode sync and resync align target machine playheads", () => {
  const engine = makeEngine();
  engine.setDualMode(true);
  engine.seekMachine("A", 40);
  engine.seekMachine("B", 90);
  assert.strictEqual(engine.syncMachine("B", "A"), 40);
  let snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.activeMachineId, "B");
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 40);
  assert.strictEqual(snap.dualTape.machines.B.playheadSample, 40);

  engine.playMachine("A");
  engine.playMachine("B");
  engine.advanceDualTransport(5);
  engine.seekMachine("A", 70);
  assert.strictEqual(engine.resyncMachine("B", "A"), 70);
  snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 70);
  assert.strictEqual(snap.dualTape.machines.B.playheadSample, 70);
});

test("Dual Tape Mode deterministic drift is saved and restored", () => {
  const engine = makeEngine();
  engine.setDualMode(true);
  engine.seekMachine("A", 50);
  const drift = engine.setMachineDrift("B", "A", 12);
  assert.strictEqual(drift.enabled, true);
  assert.strictEqual(drift.sourceMachineId, "A");
  assert.strictEqual(drift.targetMachineId, "B");
  assert.strictEqual(drift.offsetSamples, 12);
  let snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.B.playheadSample, 62);

  const restored = new UselessTaperEngine({ sampleRate: 10, tapeLengthSamples: 100 });
  restored.restoreProject(engine.serializeProject());
  snap = restored.snapshot();
  assert.strictEqual(snap.dualTape.drift.enabled, true);
  assert.strictEqual(snap.dualTape.drift.sourceMachineId, "A");
  assert.strictEqual(snap.dualTape.drift.targetMachineId, "B");
  assert.strictEqual(snap.dualTape.drift.offsetSamples, 12);
  assert.strictEqual(snap.dualTape.machines.B.playheadSample, 62);

  const cleared = restored.clearMachineDrift();
  assert.strictEqual(cleared.enabled, false);
  assert.strictEqual(restored.snapshot().dualTape.drift.offsetSamples, 0);
});

test("Dual Tape Mode sync and drift respect the target machine loop", () => {
  const engine = makeEngine();
  engine.setDualMode(true);
  engine.setMachineLoop("B", 20, 30);
  engine.machineLoopOn("B");
  engine.seekMachine("A", 77);
  assert.strictEqual(engine.syncMachine("B", "A"), 27);
  assert.strictEqual(engine.snapshot().dualTape.machines.B.playheadSample, 27);

  const drift = engine.setMachineDrift("B", "A", 8);
  assert.strictEqual(drift.offsetSamples, 8);
  assert.strictEqual(engine.snapshot().dualTape.machines.B.playheadSample, 25);

  engine.playMachine("A");
  engine.playMachine("B");
  engine.advanceDualTransport(10);
  const snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 87);
  assert.strictEqual(snap.dualTape.machines.B.playheadSample, 25);
});

test("Dual Tape Mode drift clamps at tape edges without failing", () => {
  const engine = makeEngine();
  engine.setDualMode(true);
  engine.seekMachine("A", 2);
  assert.strictEqual(engine.setMachineDrift("B", "A", -10).offsetSamples, -10);
  assert.strictEqual(engine.snapshot().dualTape.machines.A.playheadSample, 2);
  assert.strictEqual(engine.snapshot().dualTape.machines.B.playheadSample, 0);
  assert.strictEqual(engine.snapshot().dualTape.machines.B.startDelaySamples, 8);
  engine.resyncMachine("B", "A");
  assert.strictEqual(engine.snapshot().dualTape.machines.B.startDelaySamples, 0);
  assert.strictEqual(engine.setMachineDrift("B", "A", -10).offsetSamples, -10);
  engine.play();
  engine.advanceDualTransport(8);
  assert.strictEqual(engine.snapshot().dualTape.machines.A.playheadSample, 10);
  assert.strictEqual(engine.snapshot().dualTape.machines.B.playheadSample, 0);
  engine.advanceDualTransport(1);
  assert.strictEqual(engine.snapshot().dualTape.machines.A.playheadSample, 11);
  assert.strictEqual(engine.snapshot().dualTape.machines.B.playheadSample, 1);
  engine.seekMachine("A", engine.tapeLengthSamples - 3);
  assert.strictEqual(engine.setMachineDrift("B", "A", 10).offsetSamples, 10);
  assert.strictEqual(engine.snapshot().dualTape.machines.A.playheadSample, engine.tapeLengthSamples - 3);
  assert.strictEqual(engine.snapshot().dualTape.machines.B.playheadSample, engine.tapeLengthSamples - 1);
});

test("Dual Tape Phase Process requires Dual Tape Mode", () => {
  const engine = makeEngine();
  assert.throws(
    () => engine.setPhaseEnabled(true),
    (error) => error.code === ErrorCodes.INVALID_COMMAND
  );
  engine.setDualMode(true);
  const phase = engine.setPhaseEnabled(true);
  assert.strictEqual(phase.enabled, true);
});

test("Dual Tape Phase Process slips target by amount over cycle", () => {
  const engine = new UselessTaperEngine({ sampleRate: 1000, tapeLengthSamples: 1000 });
  engine.setDualMode(true);
  engine.seekMachine("A", 100);
  engine.seekMachine("B", 100);
  engine.setPhaseProcess({
    referenceMachineId: "A",
    targetMachineId: "B",
    amountMs: 10,
    cycleMs: 100,
    direction: 1,
    enabled: true,
  });
  engine.playMachine("A");
  engine.playMachine("B");
  engine.advanceDualTransport(100);
  const snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 200);
  assert.ok(Math.abs(snap.dualTape.machines.B.playheadSample - 210) < 1e-9);
  assert.strictEqual(snap.dualTape.phase.elapsedSamples, 100);
});

test("Dual Tape Phase Process only applies slip until cycle completion", () => {
  const engine = new UselessTaperEngine({ sampleRate: 1000, tapeLengthSamples: 1000 });
  engine.setDualMode(true);
  engine.seekMachine("A", 100);
  engine.seekMachine("B", 100);
  engine.setPhaseProcess({
    referenceMachineId: "A",
    targetMachineId: "B",
    amountSamples: 10,
    cycleSamples: 100,
    direction: 1,
    enabled: true,
  });
  engine.playMachine("A");
  engine.playMachine("B");
  engine.advanceDualTransport(150);
  const snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 250);
  assert.ok(Math.abs(snap.dualTape.machines.B.playheadSample - 260) < 1e-9);
  assert.strictEqual(snap.dualTape.phase.elapsedSamples, 100);
});

test("Dual Tape Phase Process supports slower slip direction", () => {
  const engine = new UselessTaperEngine({ sampleRate: 1000, tapeLengthSamples: 1000 });
  engine.setDualMode(true);
  engine.seekMachine("A", 100);
  engine.seekMachine("B", 100);
  engine.setPhaseProcess({
    referenceMachineId: "A",
    targetMachineId: "B",
    amountSamples: 10,
    cycleSamples: 100,
    direction: -1,
    enabled: true,
  });
  engine.playMachine("A");
  engine.playMachine("B");
  engine.advanceDualTransport(100);
  const snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 200);
  assert.ok(Math.abs(snap.dualTape.machines.B.playheadSample - 190) < 1e-9);
});

test("Dual Tape Phase Process can return to sync", () => {
  const engine = new UselessTaperEngine({ sampleRate: 1000, tapeLengthSamples: 1000 });
  engine.setDualMode(true);
  engine.seekMachine("A", 100);
  engine.seekMachine("B", 100);
  engine.setPhaseProcess({
    referenceMachineId: "A",
    targetMachineId: "B",
    amountSamples: 10,
    cycleSamples: 100,
    direction: 1,
    returnMode: "cycle",
    returnSamples: 50,
    enabled: true,
  });
  engine.playMachine("A");
  engine.playMachine("B");
  engine.advanceDualTransport(100);
  engine.advanceDualTransport(50);
  const snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 250);
  assert.ok(Math.abs(snap.dualTape.machines.B.playheadSample - 250) < 1e-9);
  assert.strictEqual(snap.dualTape.phase.returning, false);
});

test("Dual Tape Phase Process return only applies for the return span before cycling again", () => {
  const engine = new UselessTaperEngine({ sampleRate: 1000, tapeLengthSamples: 1000 });
  engine.setDualMode(true);
  engine.seekMachine("A", 100);
  engine.seekMachine("B", 100);
  engine.setPhaseProcess({
    referenceMachineId: "A",
    targetMachineId: "B",
    amountSamples: 10,
    cycleSamples: 100,
    direction: 1,
    returnMode: "cycle",
    returnSamples: 50,
    enabled: true,
  });
  engine.playMachine("A");
  engine.playMachine("B");
  engine.advanceDualTransport(175);
  const snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 275);
  assert.ok(Math.abs(snap.dualTape.machines.B.playheadSample - 277.5) < 1e-9);
  assert.strictEqual(snap.dualTape.phase.returning, false);
  assert.strictEqual(snap.dualTape.phase.elapsedSamples, 25);
});

test("Dual Tape Phase Process is saved and restored", () => {
  const engine = makeEngine();
  engine.setDualMode(true);
  engine.setPhaseProcess({
    referenceMachineId: "A",
    targetMachineId: "B",
    amountSamples: 7,
    cycleSamples: 70,
    direction: -1,
    returnMode: "manual",
    returnSamples: 12,
    enabled: true,
  });
  engine.play();
  engine.advanceDualTransport(10);

  const restored = makeEngine();
  restored.restoreProject(engine.serializeProject());
  const phase = restored.snapshot().dualTape.phase;
  assert.strictEqual(phase.enabled, true);
  assert.strictEqual(phase.referenceMachineId, "A");
  assert.strictEqual(phase.targetMachineId, "B");
  assert.strictEqual(phase.amountSamples, 7);
  assert.strictEqual(phase.cycleSamples, 70);
  assert.strictEqual(phase.direction, -1);
  assert.strictEqual(phase.returnMode, "manual");
  assert.strictEqual(phase.elapsedSamples, 10);
});

test("Dual Tape Phase Process can reset and manually resync", () => {
  const engine = new UselessTaperEngine({ sampleRate: 1000, tapeLengthSamples: 1000 });
  engine.setDualMode(true);
  engine.seekMachine("A", 100);
  engine.seekMachine("B", 400);
  engine.setPhaseProcess({
    referenceMachineId: "A",
    targetMachineId: "B",
    amountSamples: 10,
    cycleSamples: 100,
    returnMode: "manual",
    returnSamples: 10,
    enabled: true,
  });
  engine.phaseReset();
  assert.strictEqual(engine.snapshot().dualTape.machines.B.playheadSample, 100);
  engine.playMachine("A");
  engine.playMachine("B");
  engine.advanceDualTransport(50);
  engine.phaseResync();
  engine.advanceDualTransport(10);
  const snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 160);
  assert.ok(Math.abs(snap.dualTape.machines.B.playheadSample - 160) < 1e-9);
});

test("Dual Tape Phase Process pauses while either machine is stopped", () => {
  const engine = new UselessTaperEngine({ sampleRate: 1000, tapeLengthSamples: 1000 });
  engine.setDualMode(true);
  engine.seekMachine("A", 100);
  engine.seekMachine("B", 100);
  engine.setPhaseProcess({
    referenceMachineId: "A",
    targetMachineId: "B",
    amountSamples: 10,
    cycleSamples: 100,
    enabled: true,
  });
  engine.playMachine("A");
  engine.advanceDualTransport(50);
  let snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 150);
  assert.strictEqual(snap.dualTape.machines.B.playheadSample, 100);
  assert.strictEqual(snap.dualTape.phase.elapsedSamples, 0);
  engine.playMachine("B");
  engine.advanceDualTransport(50);
  snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 200);
  assert.ok(Math.abs(snap.dualTape.machines.B.playheadSample - 155) < 1e-9);
  assert.strictEqual(snap.dualTape.phase.elapsedSamples, 50);
});

test("Dual Tape Phase Process wraps the target through its machine loop", () => {
  const engine = new UselessTaperEngine({ sampleRate: 1000, tapeLengthSamples: 1000 });
  engine.setDualMode(true);
  engine.seekMachine("A", 100);
  engine.setMachineLoop("B", 100, 120);
  engine.machineLoopOn("B");
  engine.seekMachine("B", 100);
  engine.setPhaseProcess({
    referenceMachineId: "A",
    targetMachineId: "B",
    amountSamples: 5,
    cycleSamples: 50,
    enabled: true,
  });
  engine.playMachine("A");
  engine.playMachine("B");
  engine.advanceDualTransport(50);
  const snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 150);
  assert.ok(Math.abs(snap.dualTape.machines.B.playheadSample - 115) < 1e-9);
});

test("Dual Tape Phase Process disable preserves playheads and resumes normal Dual transport", () => {
  const engine = new UselessTaperEngine({ sampleRate: 1000, tapeLengthSamples: 1000 });
  engine.setDualMode(true);
  engine.seekMachine("A", 100);
  engine.seekMachine("B", 100);
  engine.setPhaseProcess({
    referenceMachineId: "A",
    targetMachineId: "B",
    amountSamples: 10,
    cycleSamples: 100,
    enabled: true,
  });
  engine.playMachine("A");
  engine.playMachine("B");
  engine.advanceDualTransport(50);
  engine.setPhaseEnabled(false);
  let snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.phase.enabled, false);
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 150);
  assert.ok(Math.abs(snap.dualTape.machines.B.playheadSample - 155) < 1e-9);
  engine.advanceDualTransport(10);
  snap = engine.snapshot();
  assert.strictEqual(snap.dualTape.machines.A.playheadSample, 160);
  assert.ok(Math.abs(snap.dualTape.machines.B.playheadSample - 165) < 1e-9);
});

test("Dual Tape Phase Print A to B writes modulated source read into destination", () => {
  const engine = new UselessTaperEngine({ sampleRate: 1000, tapeLengthSamples: 100 });
  const a = source(engine, 20);
  const old = constantSource(engine, 8, 9);
  engine.createTake({ track: 0, startSample: 0, lengthSamples: 20, sourceId: a });
  engine.createTake({ track: 2, startSample: 0, lengthSamples: 8, sourceId: old });
  engine.setDualMode(true);
  engine.seekMachine("A", 0);
  engine.seekMachine("B", 2);
  const printed = engine.phasePrint({
    sourceMachineId: "A",
    destinationMachineId: "B",
    startSample: 2,
    lengthSamples: 4,
    waveform: "triangle",
    valueA: 0,
    valueB: 2,
    cycleSamples: 4,
  });
  const take = engine.snapshot().takes.find((candidate) => candidate.id === printed);
  assert.strictEqual(take.track, 2);
  assertArrayClose(engine.renderTrack(2, 0, 8).left, [9, 9, 0, 2, 4, 4, 9, 9]);
  assert.strictEqual(engine.snapshot().dualTape.machines.B.playheadSample, 6);
});

test("Dual Tape Phase Print B to A supports inverse direction and undo", () => {
  const engine = new UselessTaperEngine({ sampleRate: 1000, tapeLengthSamples: 100 });
  const b = source(engine, 20, 100);
  const old = constantSource(engine, 6, -1);
  engine.createTake({ track: 2, startSample: 0, lengthSamples: 20, sourceId: b });
  engine.createTake({ track: 0, startSample: 0, lengthSamples: 6, sourceId: old });
  engine.setDualMode(true);
  engine.seekMachine("B", 0);
  engine.seekMachine("A", 1);
  engine.phasePrint({
    sourceMachineId: "B",
    destinationMachineId: "A",
    startSample: 1,
    lengthSamples: 4,
    waveform: "ramp_up",
    valueA: 0,
    valueB: 3,
    cycleSamples: 4,
  });
  assertArrayClose(engine.renderTrack(0, 0, 6).left, [-1, 100, 101.75, 103.5, 105.25, -1]);
  engine.undo();
  assertArrayClose(engine.renderTrack(0, 0, 6).left, [-1, -1, -1, -1, -1, -1]);
});

test("Dual Tape Phase Print read-speed target prints source speed modulation", () => {
  const engine = new UselessTaperEngine({ sampleRate: 1000, tapeLengthSamples: 100 });
  const a = source(engine, 20);
  engine.createTake({ track: 0, startSample: 0, lengthSamples: 20, sourceId: a });
  engine.setDualMode(true);
  engine.seekMachine("A", 0);
  engine.seekMachine("B", 0);
  engine.phasePrint({
    sourceMachineId: "A",
    destinationMachineId: "B",
    startSample: 0,
    lengthSamples: 4,
    target: "read_speed",
    waveform: "triangle",
    valueA: 0.75,
    valueB: 1.25,
    cycleSamples: 4,
  });
  assertArrayClose(engine.renderTrack(2, 0, 4).left, [0, 0.75, 1.75, 3]);
});

let passed = 0;
for (const { name, fn } of tests) {
  try {
    fn();
    passed += 1;
    console.log(`ok ${passed} - ${name}`);
  } catch (error) {
    console.error(`not ok ${passed + 1} - ${name}`);
    console.error(error);
    process.exit(1);
  }
}

console.log(`# ${passed}/${tests.length} tests passed`);
