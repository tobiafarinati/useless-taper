#pragma once

#include "useless_taper_core/engine_constants.hpp"

#include <array>
#include <cstdint>
#include <vector>

namespace useless_taper {

enum class GridMode {
  Off = 0,
  Beat = 1,
  Bar = 2,
};

enum class TransferMode {
  None = 0,
  Bounce = 1,
  Resample = 2,
};

enum class TransferPhase {
  Inactive = 0,
  SelectingSources = 1,
  Ready = 2,
  RecordingResample = 3,
};

enum class ErrorCode {
  Ok,
  InvalidArgument,
  InvalidState,
  NoFreeSourceSlot,
  NoFreeTakeSlot,
  SourceNotFound,
  TakeNotFound,
  SourceRangeInvalid,
  OverlapDetected,
  ZeroLengthTake,
  InvalidSplit,
  ClipboardEmpty,
  JoinNotPossible,
  UndoEmpty,
  RedoEmpty,
};

struct Result {
  ErrorCode code = ErrorCode::Ok;

  [[nodiscard]] bool ok() const { return code == ErrorCode::Ok; }
};

struct Transport {
  bool isPlaying = false;
  bool isRecording = false;
  bool isArmed = false;
  int direction = 1;
  double desiredSpeed = 1.0;
  double targetSpeed = 1.0;
  double actualSpeed = 1.0;
  bool physicsEnabled = false;
  int64_t playheadSample = 0;
  int activeTrack = 0;
  int activeTapeId = 0;
  int selectedTakeId = 0;
  bool loopEnabled = false;
  int64_t loopStartSample = 0;
  int64_t loopEndSample = 0;
};

struct TrackMixer {
  float level = 1.0f;
  float pan = 0.0f;
  bool mute = false;
  bool solo = false;
};

struct TapeGrid {
  double bpm = 120.0;
  int beatsPerBar = 4;
  int beatUnit = 4;
  GridMode mode = GridMode::Off;
};

struct DualMachineState {
  char id = 'A';
  std::array<int, 2> tracks{0, 1};
  int64_t playheadSample = 0;
  int64_t startDelaySamples = 0;
  bool isPlaying = false;
  int direction = 1;
  int localDirection = 1;
  double speed = 1.0;
  bool loopEnabled = false;
  int64_t loopStartSample = 0;
  int64_t loopEndSample = 0;
};

struct DualTapeState {
  bool enabled = false;
  int globalDirection = 1;
  char activeMachineId = 'A';
  bool driftEnabled = false;
  char driftSourceMachineId = 'A';
  char driftTargetMachineId = 'B';
  int64_t driftOffsetSamples = 0;
  std::array<DualMachineState, 2> machines{DualMachineState{'A', {0, 1}}, DualMachineState{'B', {2, 3}}};
};

struct TransferState {
  TransferMode mode = TransferMode::None;
  int targetTrack = 0;
  uint8_t sourceTrackMask = 0;
  TransferPhase phase = TransferPhase::Inactive;

  [[nodiscard]] bool active() const {
    return mode != TransferMode::None && phase != TransferPhase::Inactive;
  }

  [[nodiscard]] bool sourceTracksSelectable() const {
    return active() && phase != TransferPhase::RecordingResample;
  }
};

struct StereoBuffer {
  std::vector<float> left;
  std::vector<float> right;
};

struct AudioBlock {
  float* left = nullptr;
  float* right = nullptr;
  int64_t frames = 0;
};

struct ConstAudioBlock {
  const float* left = nullptr;
  const float* right = nullptr;
  int64_t frames = 0;
};

} // namespace useless_taper
