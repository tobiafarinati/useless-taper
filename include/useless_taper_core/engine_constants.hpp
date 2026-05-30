#pragma once

#include <cstdint>

namespace useless_taper {

constexpr int kTracks = 4;
constexpr int kChannels = 2;
constexpr int kMaxTapes = 8;
constexpr int kMaxTakes = 512;
constexpr int kMaxSources = 512;
constexpr int kUndoLevels = 7;
constexpr int kEventQueueSize = 128;
constexpr int kMaxRecordSegments = 512;
constexpr int kWaveformBins = 512;
constexpr int kMaxUndoTakeChanges = kMaxTakes;
constexpr int kProjectFormatVersion = 7;
constexpr int64_t kDefaultTapeLengthSeconds = 10 * 60;

} // namespace useless_taper
