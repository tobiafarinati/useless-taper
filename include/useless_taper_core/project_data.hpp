#pragma once

#include "useless_taper_core/engine_types.hpp"

#include <array>
#include <vector>

namespace useless_taper {

struct ProjectSourceData {
  int id = 0;
  SourceAnalogMetadata analog;
  std::vector<float> left;
  std::vector<float> right;
};

struct ProjectTakeData {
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
};

struct ProjectData {
  int formatVersion = kProjectFormatVersion;
  int sampleRate = 48000;
  int64_t tapeLengthSamples = 48000 * kDefaultTapeLengthSeconds;
  Transport transport;
  DualTapeState dualTape;
  LivePhaseState phase;
  AnalogTapeState analogTape;
  std::array<TrackMixer, kTracks> mixer;
  std::array<TapeGrid, kMaxTapes> grids;
  std::vector<ProjectSourceData> sources;
  std::vector<ProjectTakeData> takes;
};

} // namespace useless_taper
