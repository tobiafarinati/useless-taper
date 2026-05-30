#pragma once

#include "useless_taper_core/engine_types.hpp"

#include <array>
#include <vector>

namespace useless_taper {

struct TakeSnapshot {
  int id = 0;
  int tapeId = 0;
  int track = 0;
  int64_t startSample = 0;
  int64_t lengthSamples = 0;
  int sourceId = 0;
  int64_t sourceStartSample = 0;
  int64_t sourceLengthSamples = 0;
  float gain = 1.0f;
  float pan = 0.0f;
  int64_t fadeInSamples = 0;
  int64_t fadeOutSamples = 0;
  bool selected = false;
  std::array<float, kWaveformBins> waveform{};
  int waveformBinCount = kWaveformBins;
};

struct Snapshot {
  Transport transport;
  DualTapeState dualTape;
  LivePhaseState phase;
  AnalogTapeState analogTape;
  PhasePrintPreviewState phasePrintPreview;
  ResampleRuntimeState resample;
  TransferState transfer;
  std::array<TrackMixer, kTracks> mixer;
  TapeGrid grid;
  std::vector<TakeSnapshot> takes;
  bool canUndo = false;
  bool canRedo = false;
};

struct RecordingPreviewSnapshot {
  bool valid = false;
  int track = 0;
  int64_t startSample = 0;
  int64_t lengthSamples = 0;
  std::array<float, kWaveformBins> waveform{};
  int waveformBinCount = kWaveformBins;
};

struct UiSnapshot {
  Transport transport;
  DualTapeState dualTape;
  LivePhaseState phase;
  AnalogTapeState analogTape;
  PhasePrintPreviewState phasePrintPreview;
  ResampleRuntimeState resample;
  TransferState transfer;
  std::array<TrackMixer, kTracks> mixer;
  TapeGrid grid;
  std::array<TakeSnapshot, kMaxTakes> takes;
  int takeCount = 0;
  RecordingPreviewSnapshot recordingPreview;
  bool clipboardValid = false;
  int64_t clipboardLengthSamples = 0;
  bool canUndo = false;
  bool canRedo = false;
};

} // namespace useless_taper
