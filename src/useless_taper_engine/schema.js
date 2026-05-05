"use strict";

const TRACKS = 4;
const CHANNELS_PER_TRACK = 2;
const MAX_TAPES = 8;
const DEFAULT_MAX_TAKES = 256;
const DEFAULT_MAX_SOURCES = 256;
const DEFAULT_UNDO_LEVELS = 7;
const DEFAULT_SAMPLE_RATE = 48000;
const DEFAULT_EDIT_FADE_MS = 3;
const DEFAULT_LOOP_CROSSFADE_MS = 5;
const MIN_FADE_SAMPLES = 16;
const MAX_FADE_SAMPLES = 1024;

const TapeStyles = Object.freeze({
  STUDIO: "studio_4_track",
  VINTAGE: "vintage_4_track",
  PORTA: "porta_4_track",
  DISK_MINI: "disk_mini",
});

const SelectionModes = Object.freeze({
  NONE: "none",
  TAKE: "take",
  RANGE: "range",
  MULTI_TRACK_RANGE: "multi_track_range",
});

const ClipboardModes = Object.freeze({
  NONE: "none",
  SINGLE_TAKE: "single_take",
  SINGLE_TRACK_RANGE: "single_track_range",
  MULTI_TRACK_RANGE: "multi_track_range",
  MERGED_AUDIO: "merged_audio",
});

function editFadeSamples(sampleRate) {
  return Math.max(
    MIN_FADE_SAMPLES,
    Math.min(MAX_FADE_SAMPLES, Math.round((sampleRate * DEFAULT_EDIT_FADE_MS) / 1000))
  );
}

module.exports = {
  TRACKS,
  CHANNELS_PER_TRACK,
  MAX_TAPES,
  DEFAULT_MAX_TAKES,
  DEFAULT_MAX_SOURCES,
  DEFAULT_UNDO_LEVELS,
  DEFAULT_SAMPLE_RATE,
  DEFAULT_LOOP_CROSSFADE_MS,
  TapeStyles,
  SelectionModes,
  ClipboardModes,
  editFadeSamples,
};
