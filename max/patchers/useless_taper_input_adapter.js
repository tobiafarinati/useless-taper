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
    var state = modifiers && typeof modifiers === "object" ? modifiers : keyboardModifierState(modifiers, 0);
    if (state.slow || state.alt) {
      return 1.0;
    }
    if (state.cmd) {
      return 12.0;
    }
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
  return {
    value: state.value || 0,
    shift: !!state.shift,
    cmd: !!state.cmd,
    alt: !!state.alt,
    slow: keyboardSlowDown || (preserve && !!state.slow)
  };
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
