#!/usr/bin/env node

const assert = require("assert");
const fs = require("fs");
const path = require("path");
const vm = require("vm");

const timelinePath = path.join(__dirname, "..", "max", "patchers", "useless_taper_timeline.js");
const maxpatPath = path.join(__dirname, "..", "max", "patchers", "useless_taper_ui_v0.maxpat");
const source = fs.readFileSync(timelinePath, "utf8");

function createTimelineContext() {
  const outletMessages = [];
  const setMessages = [];
  const context = {
    console,
    autowatch: 0,
    outlets: 0,
    mgraphics: {
      init() {},
      relative_coords: 0,
      autofill: 0,
      redraw() {},
      set_source_rgba() {},
      rectangle() {},
      fill() {},
      stroke() {},
      move_to() {},
      line_to() {},
      set_line_width() {},
      select_font_face() {},
      set_font_size() {},
      show_text() {},
      text_measure(text) {
        return [String(text).length * 6, 10];
      }
    },
    Task: function Task(fn, owner) {
      this.fn = fn;
      this.owner = owner;
      this.interval = 0;
      this.repeat = function repeat() {};
      this.cancel = function cancel() {};
      this.schedule = function schedule() {};
    },
    outlet(index, ...args) {
      outletMessages.push([index, ...args]);
    },
    patcher: {
      getnamed(name) {
        return {
          message(...args) {
            setMessages.push([name, ...args]);
          }
        };
      }
    }
  };
  context.global = context;
  vm.createContext(context);
  vm.runInContext(source, context, { filename: timelinePath });
  return { context, outletMessages, setMessages };
}

function lastSet(setMessages, name) {
  for (let i = setMessages.length - 1; i >= 0; --i) {
    if (setMessages[i][0] === name) {
      return setMessages[i];
    }
  }
  return null;
}

function assertSet(setMessages, name, value) {
  assert.deepStrictEqual(lastSet(setMessages, name), [name, "set", value]);
}

function testTransportSnapshotSyncDoesNotEmitCommands() {
  const { context, outletMessages, setMessages } = createTimelineContext();
  context.transport(120, 0, 0, 1, 0, -1, 0.5, 0, 0, 2.5);

  assertSet(setMessages, "reverse-live", 1);
  assertSet(setMessages, "reverse-toggle", 1);
  assertSet(setMessages, "speed_offset", 50);
  assert.deepStrictEqual(outletMessages, []);
}

function testMixerSnapshotSyncCoversLegacyAndLiveControls() {
  const { context, outletMessages, setMessages } = createTimelineContext();
  context.mixer(2, 0.75, -0.25, 1, 1);

  assertSet(setMessages, "t3_level", 0.75);
  assertSet(setMessages, "t3_pan", -0.25);
  assertSet(setMessages, "track3-mute-toggle", 1);
  assertSet(setMessages, "track3-mute-toggle-live", 1);
  assertSet(setMessages, "track3-solo-toggle-live", 1);
  assert.deepStrictEqual(outletMessages, []);
}

function testDualAndPhaseSnapshotSync() {
  const { context, outletMessages, setMessages } = createTimelineContext();
  context.dual(1, "B");
  context.machine("B", 1000, 1, -1, 0.5, 0, 0, 0, 2, 3);
  context.dual_drift(1, "A", "B", 2400, 50);
  context.live_phase(1, "normal", "read_speed", "triangle", 0.75, 1.25, 8000, 1, 384000, "free", 0.125);

  assertSet(setMessages, "dual-enable-live", 1);
  assertSet(setMessages, "dual-b-rev-live", 1);
  assertSet(setMessages, "dual-b-speed-dial", -66.666667);
  assertSet(setMessages, "dual-drift-a-ms-dial", 0);
  assertSet(setMessages, "dual-drift-b-ms-dial", 50);
  assertSet(setMessages, "phase-enable-live", 1);
  assertSet(setMessages, "phase-print-value-a-live", 0.75);
  assertSet(setMessages, "phase-print-value-b-live", 1.25);
  assertSet(setMessages, "phase-print-cycle-live", 0.125);
  assert.deepStrictEqual(outletMessages, []);
}

function testGridDivisionSnapshotSync() {
  const { context, outletMessages, setMessages } = createTimelineContext();
  context.grid_division(32);

  assertSet(setMessages, "grid_division_dial", 5);
  assert.deepStrictEqual(outletMessages, []);
}

function testAnalogSnapshotSyncAndVisibleControls() {
  const { context, outletMessages, setMessages } = createTimelineContext();
  context.analog_modules(1, 1, 0, 1, 0, 123, 456);

  assertSet(setMessages, "analog-color-live", 1);
  assertSet(setMessages, "analog-transport-live", 1);
  assertSet(setMessages, "analog-wow-flutter-live", 0);
  assertSet(setMessages, "analog-generation-live", 1);
  assertSet(setMessages, "analog-noise-wear-live", 0);
  assert.deepStrictEqual(outletMessages, []);
}

function testMainPatcherKeepsKeyboardFallbackWithoutLegacyPhasePrint() {
  const patcher = JSON.parse(fs.readFileSync(maxpatPath, "utf8")).patcher;
  const boxes = patcher.boxes.map((entry) => entry.box);
  const boxIds = new Set(boxes.map((box) => box.id));
  const productSurfaceIds = new Set([
    "dual-enable-live",
    "dual-a-play-live",
    "dual-a-stop-live",
    "dual-b-play-live",
    "dual-b-stop-live",
    "phase-enable-live",
    "phase-assign-menu",
    "phase-target-menu",
    "phase-print-waveform",
    "analog-color-live",
    "analog-transport-live",
    "analog-wow-flutter-live",
    "analog-generation-live",
    "analog-noise-wear-live"
  ]);
  const forbiddenIds = new Set([
    "phase-print-ab",
    "phase-print-ba",
    "phase-print-ab-live",
    "phase-print-ba-live"
  ]);
  assert(boxIds.has("timeline-key"), "global key fallback is the product keyboard path in the current Max patcher");
  assert(boxIds.has("timeline-keyup"), "global keyup fallback is required to release held shortcuts");
  assert(!boxIds.has("timeline-keyboard-capture"), "experimental v8ui keyboard capture should not be in the main patcher");
  assert(!boxIds.has("timeline-modifiers"), "OS modifier polling should not be required for the Z slow-shuttle shortcut");
  for (const box of boxes) {
    if (productSurfaceIds.has(box.id)) {
      assert(box.presentation, `Dual/Phase product control should remain visible in presentation: ${box.id}`);
    }
  }
  for (const box of boxes) {
    assert(!forbiddenIds.has(box.id), `removed legacy phase print object is present: ${box.id}`);
  }
  for (const { patchline } of patcher.lines || []) {
    assert(!forbiddenIds.has(patchline.source && patchline.source[0]), "removed object used as patchline source");
    assert(!forbiddenIds.has(patchline.destination && patchline.destination[0]), "removed object used as patchline destination");
  }
  const requiredAnalogMessages = new Map([
    ["analog-color-msg", "analog_color $1"],
    ["analog-transport-msg", "analog_transport $1"],
    ["analog-wow-flutter-msg", "analog_wow_flutter $1"],
    ["analog-generation-msg", "analog_generation $1"],
    ["analog-noise-wear-msg", "analog_noise_wear $1"]
  ]);
  for (const [id, text] of requiredAnalogMessages) {
    const box = boxes.find((candidate) => candidate.id === id);
    assert(box, `missing analog message object: ${id}`);
    assert.strictEqual(box.text, text, `wrong analog message text for ${id}`);
    assert((patcher.lines || []).some(({ patchline }) => patchline.source && patchline.source[0] === id &&
      patchline.destination && patchline.destination[0] === "engine"), `${id} must connect to engine`);
  }
  assert(!boxIds.has("motor-speed-live"), "normal transport motor regime must remain internal");
  assert(!boxIds.has("motor-speed-msg"), "normal transport must not expose a motor_speed command");
}

const tests = [
  ["transport snapshot sync does not emit commands", testTransportSnapshotSyncDoesNotEmitCommands],
  ["mixer snapshot sync covers legacy and live controls", testMixerSnapshotSyncCoversLegacyAndLiveControls],
  ["dual and phase snapshot sync", testDualAndPhaseSnapshotSync],
  ["grid division snapshot sync", testGridDivisionSnapshotSync],
  ["analog snapshot sync and visible controls", testAnalogSnapshotSyncAndVisibleControls],
  ["main patcher keeps keyboard fallback without legacy phase print", testMainPatcherKeepsKeyboardFallbackWithoutLegacyPhasePrint]
];

for (const [name, fn] of tests) {
  fn();
  console.log(`ok - ${name}`);
}
