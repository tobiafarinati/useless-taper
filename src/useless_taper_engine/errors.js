"use strict";

const ErrorCodes = Object.freeze({
  INVALID_COMMAND: "invalid_command",
  INVALID_TAKE_ID: "invalid_take_id",
  INVALID_SOURCE_ID: "invalid_source_id",
  INVALID_TRACK: "invalid_track",
  INVALID_TAPE: "invalid_tape",
  INVALID_LOOP_RANGE: "invalid_loop_range",
  INVALID_SELECTION: "invalid_selection",
  ZERO_LENGTH_TAKE: "zero_length_take",
  OVERLAP_DETECTED: "overlap_detected",
  COLLISION_BLOCKED: "collision_blocked",
  CLIPBOARD_EMPTY: "clipboard_empty",
  SOURCE_POOL_FULL: "source_pool_full",
  RENDER_FAILED: "render_failed",
  IMPORT_FAILED: "import_failed",
  UNSUPPORTED_AUDIO_FORMAT: "unsupported_audio_format",
  UNDO_EMPTY: "undo_empty",
  REDO_EMPTY: "redo_empty",
  STATE_INVARIANT_FAILED: "state_invariant_failed",
});

class EngineError extends Error {
  constructor(code, message, details = {}) {
    super(message || code);
    this.name = "EngineError";
    this.code = code;
    this.details = details;
  }
}

module.exports = { ErrorCodes, EngineError };
