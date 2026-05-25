#!/usr/bin/env node

const assert = require("assert");
const fs = require("fs");
const path = require("path");
const vm = require("vm");

const timelinePath = path.join(__dirname, "..", "max", "patchers", "useless_taper_timeline.js");
const inputAdapterPath = path.join(__dirname, "..", "max", "patchers", "useless_taper_input_adapter.js");
const source = fs.readFileSync(timelinePath, "utf8");

function createTimelineContext() {
  const messages = [];
  const setMessages = [];
  let context;
  function runJsFile(filename) {
    const filePath = path.join(path.dirname(timelinePath), filename);
    vm.runInContext(fs.readFileSync(filePath, "utf8"), context, { filename: filePath });
  }
  context = {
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
      messages.push([index, ...args]);
    },
    include(filename) {
      runJsFile(filename);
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
  return { context, messages, setMessages };
}

function createStandaloneInputAdapterContext() {
  const sent = [];
  const calls = [];
  let speed = 1;
  const context = {
    console,
    Task: function Task(fn, owner) {
      this.fn = fn;
      this.owner = owner;
      this.interval = 0;
      this.repeat = function repeat() {};
      this.cancel = function cancel() {};
      this.schedule = function schedule() {};
    }
  };
  context.global = context;
  vm.createContext(context);
  vm.runInContext(fs.readFileSync(inputAdapterPath, "utf8"), context, { filename: inputAdapterPath });
  context.configureInputAdapterHost({
    handleCommand(command) {
      switch (command.type) {
        case "transport.play_stop":
          sent.push(["play"]);
          return 1;
        case "navigation.grid_jump":
          sent.push(["jump_grid", command.direction, command.gridDenominator || 8]);
          return 1;
        case "loop.toggle":
          sent.push(["loop_toggle"]);
          return 1;
        case "loop.nudge":
          sent.push(["loop_nudge", command.target || "move", command.direction, command.gridDenominator || 8]);
          return 1;
        case "track.pan_adjust":
          sent.push(["track_pan", command.track, command.amount]);
          return 1;
        case "host.import_dialog":
          calls.push(["import"]);
          return 1;
      }
      return 0;
    },
    send(...args) {
      sent.push(args);
    },
    isTransportActive() {
      return false;
    },
    toggleTransportReverse() {
      calls.push(["reverse"]);
    },
    adjustTransportSpeed(direction, step) {
      speed += direction * step;
      sent.push(["speed", speed]);
    },
    adjustTransportSpeedSemitone(direction) {
      speed *= Math.pow(2, direction / 12);
      sent.push(["speed", speed]);
    },
    gridDivision() {
      return 8;
    },
    keyboardTransportSpeed(modifiers) {
      if (modifiers && modifiers.slow) {
        return 1;
      }
      if (modifiers && modifiers.alt) {
        return 1;
      }
      return 6;
    },
    adjustTrackPanByAmount(track, amount) {
      sent.push(["track_pan", track, amount]);
    },
    adjustTrackLevelByAmount(track, amount) {
      sent.push(["track_level", track, amount]);
    },
    toggleTrackMute(track) {
      sent.push(["track_mute_toggle", track]);
    },
    toggleTrackSolo(track) {
      sent.push(["track_solo_toggle", track]);
    },
    triggerImportDialog() {
      calls.push(["import"]);
    },
    createTask(fn, owner) {
      return new context.Task(fn, owner);
    }
  });
  return { context, sent, calls };
}

function lastMessage(messages) {
  return messages[messages.length - 1];
}

function test(name, fn) {
  try {
    fn();
    console.log(`ok - ${name}`);
  } catch (error) {
    console.error(`not ok - ${name}`);
    throw error;
  }
}

test("space maps to transport play/stop through input command adapter", () => {
  const { context, messages } = createTimelineContext();
  assert.strictEqual(context.handleTimelineKey(32, 0, 0), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "play"]);
  context.transportPlaying = true;
  assert.strictEqual(context.handleTimelineKey(32, 0, 0), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "stop"]);
});

test("space stops dual transport when either machine is playing", () => {
  const { context, messages } = createTimelineContext();
  context.dual(1, "A");
  context.machine("A", 10, 1, 1, 1, 0, 0, 0, 0, 1);
  assert.strictEqual(context.handleTimelineKey(32, 0, 0), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "stop"]);
});

test("reverse toggle follows resample read direction while resampling", () => {
  const { context, messages } = createTimelineContext();
  context.resample_runtime(1, 1, "none", 1, "none", 0, 8, 1, 1, 0, 1, 0, 1);
  assert.strictEqual(context.handleTimelineKey("r", 0, 0), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "reverse", 1]);
  context.resample_runtime(1, 1, "none", 1, "none", 0, 8, 1, -1, 0, 1, 0, 1);
  assert.strictEqual(context.handleTimelineKey("r", 0, 0), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "reverse", 0]);
});

test("up and shift-up adjust resample read speed while resampling", () => {
  const { context, messages } = createTimelineContext();
  context.resample_runtime(1, 1, "none", 1, "none", 0, 8, 0.5, 1, 0, 1, 0, 1);
  assert.strictEqual(context.handleTimelineKey(126, 0, 126), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "resample_read_speed", 0.515]);
  assert.strictEqual(context.onkeyup(126), 1);
  context.resample_runtime(1, 1, "none", 1, "none", 0, 8, 0.5, 1, 0, 1, 0, 1);
  assert.strictEqual(context.handleTimelineKey(126, 512, 126), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "resample_read_speed", 0.5 * Math.pow(2, 1 / 12)]);
});

test("enter and tab map to record and region commands", () => {
  const { context, messages } = createTimelineContext();
  assert.strictEqual(context.handleTimelineKey(36, 0, 36), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "record"]);
  assert.strictEqual(context.handleTimelineKey(36, 512, 36), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "mute_record"]);
  assert.strictEqual(context.handleTimelineKey(9, 0, 0), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "toggle_region_under_playhead"]);
});

test("w keycode is a loop modifier and never record", () => {
  const { context, messages } = createTimelineContext();
  assert.strictEqual(context.handleTimelineKey(13, 0, 13), 1);
  assert.strictEqual(messages.length, 0);
  assert.strictEqual(context.handleTimelineKey(123, 0, 123), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "loop_nudge", "start", -1, 16]);
  assert.strictEqual(context.onkeyup(13), 1);
});

test("shift arrows map to discrete grid and semitone commands", () => {
  const { context, messages } = createTimelineContext();
  assert.strictEqual(context.handleTimelineKey(124, 512, 124), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "jump_grid", 1, 16]);
  assert.strictEqual(context.handleTimelineKey(126, 512, 126), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "speed", Math.pow(2, 1 / 12)]);
});

test("q toggles loop on release and q arrows move the loop by grid", () => {
  const { context, messages } = createTimelineContext();
  assert.strictEqual(context.handleTimelineKey("q", 0, 0), 1);
  assert.strictEqual(context.onkeyup("q"), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "loop_toggle"]);

  assert.strictEqual(context.handleTimelineKey("q", 0, 0), 1);
  assert.strictEqual(context.handleTimelineKey(124, 0, 124), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "loop_nudge", "move", 1, 16]);
  const countAfterNudge = messages.length;
  assert.strictEqual(context.onkeyup(124), 1);
  assert.strictEqual(context.onkeyup("q"), 1);
  assert.strictEqual(messages.length, countAfterNudge);
});

test("w and e arrow shortcuts resize loop edges by grid", () => {
  const { context, messages } = createTimelineContext();
  assert.strictEqual(context.handleTimelineKey("w", 0, 0), 1);
  assert.strictEqual(context.handleTimelineKey(123, 0, 123), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "loop_nudge", "start", -1, 16]);
  assert.strictEqual(context.onkeyup("w"), 1);

  assert.strictEqual(context.handleTimelineKey("e", 0, 0), 1);
  assert.strictEqual(context.handleTimelineKey(124, 0, 124), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "loop_nudge", "end", 1, 16]);
  assert.strictEqual(context.onkeyup("e"), 1);
});

test("track chord maps mixer shortcuts through command adapter", () => {
  const { context, messages } = createTimelineContext();
  assert.strictEqual(context.handleTimelineKey(18, 0, 18), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "track", 0]);
  assert.strictEqual(context.handleTimelineKey("m", 0, 0), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "track_mute", 0, 1]);
  assert.strictEqual(context.handleTimelineKey("s", 0, 0), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "track_solo", 0, 1]);
});

test("plain arrows begin and release keyboard shuttle", () => {
  const { context, messages } = createTimelineContext();
  assert.strictEqual(context.handleTimelineKey(123, 0, 123), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "keyboard_shuttle", -1, 6]);
  assert.strictEqual(context.onkeyup(123), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "keyboard_shuttle_end"]);
});

test("option arrows remain a host-neutral slow shuttle compatibility path", () => {
  const { context, messages } = createTimelineContext();
  assert.strictEqual(context.handleTimelineKey(123, 4, 123), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "keyboard_shuttle", -1, 1]);
  assert.strictEqual(context.onkeyup(123), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "keyboard_shuttle_end"]);
  assert.strictEqual(context.handleTimelineKey(124, { option: true }, 124), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "keyboard_shuttle", 1, 1]);
  assert.strictEqual(context.onkeyup(124), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "keyboard_shuttle_end"]);
});

test("z arrows use slow keyboard shuttle without OS modifiers", () => {
  const { context, messages } = createTimelineContext();
  assert.strictEqual(context.handleTimelineKey("z", 0, 0), 1);
  assert.strictEqual(context.handleTimelineKey(123, 0, 123), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "keyboard_shuttle", -1, 1]);
  assert.strictEqual(context.onkeyup(123), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "keyboard_shuttle_end"]);
  assert.strictEqual(context.onkeyup("z"), 1);
});

test("z modifier changes update active arrow shuttle speed", () => {
  const { context, messages } = createTimelineContext();
  assert.strictEqual(context.handleTimelineKey(123, 0, 123), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "keyboard_shuttle", -1, 6]);
  assert.strictEqual(context.handleTimelineKey("z", 0, 0), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "keyboard_shuttle", -1, 1]);
  assert.strictEqual(context.onkeyup("z"), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "keyboard_shuttle", -1, 6]);
  assert.strictEqual(context.onkeyup(123), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "keyboard_shuttle_end"]);
});

test("host-neutral input events use the same command adapter", () => {
  const { context, messages } = createTimelineContext();
  assert.strictEqual(context.handleInputEvent({ phase: "press", key: 32 }), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "play"]);
  assert.strictEqual(context.handleInputEvent({ phase: "press", key: 124, nativeCode: 124, modifiers: { shift: true } }), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "jump_grid", 1, 16]);
  assert.strictEqual(context.handleInputEvent({ phase: "press", key: 123, nativeCode: 123 }), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "keyboard_shuttle", -1, 6]);
  assert.strictEqual(context.handleInputEvent({ phase: "release", key: 123, nativeCode: 123 }), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "keyboard_shuttle_end"]);
});

test("host-neutral command events bypass Max key codes", () => {
  const { context, messages } = createTimelineContext();
  assert.strictEqual(context.handleInputEvent({ command: "edit.split" }), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "split"]);
  assert.strictEqual(context.handleInputEvent({ command: "navigation.grid_jump", direction: -1, gridDenominator: 8 }), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "jump_grid", -1, 8]);
});

test("host-neutral encoder events map speed and track controls", () => {
  const { context, messages } = createTimelineContext();
  assert.strictEqual(context.handleInputEvent({ control: "speed", direction: 1, step: 0.02 }), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "speed", 1.02]);
  assert.strictEqual(context.handleInputEvent({ control: "speed", direction: -1, semitone: true }), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "speed", 1.02 * Math.pow(2, -1 / 12)]);
  assert.strictEqual(context.handleInputEvent({ control: "pan", direction: 1, track: 2, amount: 0.05 }), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "track_pan", 2, 0.05]);
  assert.strictEqual(context.handleInputEvent({ control: "level", direction: -1, track: 2, amount: -0.1 }), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "track_level", 2, 0.9]);
});

test("host-neutral track chord state drives follow-up actions", () => {
  const { context, messages } = createTimelineContext();
  assert.strictEqual(context.handleInputTrackChord(3, true), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "track", 3]);
  assert.strictEqual(context.handleInputEvent({ command: "track.mute_toggle", track: 3 }), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "track_mute", 3, 1]);
  assert.strictEqual(context.handleInputTrackChord(3, false), 1);
  assert.strictEqual(context.handleInputEvent({ phase: "press", key: "m" }), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "merge_drop"]);
});

test("host-neutral continuous encoder hold starts and releases cleanly", () => {
  const { context, messages } = createTimelineContext();
  assert.strictEqual(context.handleInputEvent({ phase: "hold", control: "speed", direction: 1 }), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "speed", 1.015]);
  assert.strictEqual(context.keyboardSpeedDirection, 1);
  assert.strictEqual(context.handleInputEvent({ phase: "release", control: "speed" }), 1);
  assert.strictEqual(context.keyboardSpeedDirection, 0);
  const countAfterRelease = messages.length;
  context.keyboardSpeedTick();
  assert.strictEqual(messages.length, countAfterRelease);
});

test("host-neutral continuous track hold uses selected track and can change direction", () => {
  const { context, messages } = createTimelineContext();
  assert.strictEqual(context.handleInputTrackChord(1, true), 1);
  assert.strictEqual(context.handleInputEvent({ phase: "hold", control: "pan", direction: 1 }), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "track_pan", 1, 0.01]);
  assert.strictEqual(context.handleInputEvent({ phase: "hold", control: "pan", direction: -1 }), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "track_pan", 1, 0]);
  assert.strictEqual(context.keyboardSpeedDirection, -1);
  assert.strictEqual(context.handleInputEvent({ phase: "release", control: "pan" }), 1);
  assert.strictEqual(context.keyboardSpeedDirection, 0);
});

test("host-neutral continuous shuttle handles opposing directions", () => {
  const { context, messages } = createTimelineContext();
  assert.strictEqual(context.handleInputEvent({ phase: "hold", control: "shuttle", direction: -1 }), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "keyboard_shuttle", -1, 6]);
  assert.strictEqual(context.handleInputEvent({ phase: "hold", control: "shuttle", direction: 1 }), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "keyboard_shuttle", 1, 6]);
  assert.strictEqual(context.handleInputEvent({ phase: "release", control: "shuttle", direction: 1 }), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "keyboard_shuttle", -1, 6]);
  assert.strictEqual(context.handleInputEvent({ phase: "release", control: "shuttle", direction: -1 }), 1);
  assert.deepStrictEqual(lastMessage(messages), [0, "keyboard_shuttle_end"]);
});

test("input adapter runs with standalone host callbacks", () => {
  const { context, sent, calls } = createStandaloneInputAdapterContext();
  assert.strictEqual(context.handleInputEvent({ command: "transport.play_stop" }), 1);
  assert.deepStrictEqual(sent[sent.length - 1], ["play"]);
  assert.strictEqual(context.handleInputEvent({ command: "navigation.grid_jump", direction: 1 }), 1);
  assert.deepStrictEqual(sent[sent.length - 1], ["jump_grid", 1, 8]);
  assert.strictEqual(context.handleInputEvent({ command: "loop.toggle" }), 1);
  assert.deepStrictEqual(sent[sent.length - 1], ["loop_toggle"]);
  assert.strictEqual(context.handleInputEvent({ command: "loop.nudge", target: "end", direction: -1 }), 1);
  assert.deepStrictEqual(sent[sent.length - 1], ["loop_nudge", "end", -1, 8]);
  assert.strictEqual(context.handleInputEvent({ control: "pan", direction: -1, track: 2 }), 1);
  assert.deepStrictEqual(sent[sent.length - 1], ["track_pan", 2, -0.01]);
  assert.strictEqual(context.handleInputEvent({ command: "host.import_dialog" }), 1);
  assert.deepStrictEqual(calls[calls.length - 1], ["import"]);
});
