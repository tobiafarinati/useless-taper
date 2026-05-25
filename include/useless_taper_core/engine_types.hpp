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

enum class PhaseReturnMode {
  Off = 0,
  Cycle = 1,
  Manual = 2,
};

enum class PhaseWaveform {
  Triangle = 0,
  Sine = 1,
  RampUp = 2,
  RampDown = 3,
  Square = 4,
};

enum class PhasePrintTarget {
  ReadOffset = 0,
  ReadSpeed = 1,
};

enum class LivePhaseAssignment {
  Normal = 0,
  MachineA = 1,
  MachineB = 2,
};

enum class LivePhaseTarget {
  Drift = 0,
  ReadOffset = 0,
  ReadSpeed = 1,
};

enum class ControlCommandType {
  Play,
  Stop,
  PlayStop,
  ToggleRecord,
  SetTransportDirection,
  ToggleTransportDirection,
  SetTransportSpeed,
  AdjustTransportSpeed,
  AdjustTransportSpeedSemitones,
  SeekPlayhead,
  SetLoop,
  ToggleLoop,
  JumpByGridDivision,
  BeginKeyboardShuttle,
  EndKeyboardShuttle,
  SelectTrack,
  SetTrackMute,
  ToggleTrackMute,
  SetTrackSolo,
  ToggleTrackSolo,
  SetTrackPan,
  AdjustTrackPan,
  SetTrackLevel,
  AdjustTrackLevel,
  SetDualMode,
  SetMachinePlay,
  StopMachine,
  SeekMachine,
  SetMachineSpeed,
  SetMachineDirection,
  SetMachineLoop,
  ToggleMachineLoop,
  NudgeLoop,
  SyncMachine,
  ResyncMachine,
  SetMachineDrift,
  ClearMachineDrift,
  SetLivePhase,
  SetLivePhaseEnabled,
  SetLivePhaseAssignment,
  ResetLivePhase,
  SelectTake,
  ToggleTakeSelection,
  Split,
  GridCut,
  Lift,
  Drop,
  MergeDrop,
  Join,
  ApplyGainRegion,
  NormalizeRegion,
  ReverseRegion,
  ToggleRegionUnderPlayhead,
  Undo,
  Redo,
};

enum class LoopNudgeTarget {
  Move = 0,
  Start = 1,
  End = 2,
};

struct ControlCommand {
  ControlCommandType type = ControlCommandType::PlayStop;
  int track = 0;
  int takeId = 0;
  int direction = 1;
  int gridDenominator = 16;
  double value = 0.0;
  char machineId = 0;
  char sourceMachineId = 0;
  int64_t sample = 0;
  int64_t endSample = 0;
  LivePhaseAssignment livePhaseAssignment = LivePhaseAssignment::Normal;
  LivePhaseTarget livePhaseTarget = LivePhaseTarget::ReadSpeed;
  LoopNudgeTarget loopNudgeTarget = LoopNudgeTarget::Move;
  PhaseWaveform phaseWaveform = PhaseWaveform::Triangle;
  double valueA = 0.0;
  double valueB = 0.0;
  int64_t cycleSamples = 1;
  int phaseSyncMode = 0;
  double rate = 0.125;
  double depth = 1.0;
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

enum class RecordMode {
  Off = 0,
  Normal = 1,
  Mute = 2,
};

struct Transport {
  bool isPlaying = false;
  bool isRecording = false;
  RecordMode recordMode = RecordMode::Off;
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

struct DualPhaseState {
  bool enabled = false;
  char referenceMachineId = 'A';
  char targetMachineId = 'B';
  int64_t amountSamples = 0;
  int64_t cycleSamples = 1;
  int direction = 1;
  PhaseReturnMode returnMode = PhaseReturnMode::Off;
  int64_t returnSamples = 1;
  int64_t elapsedSamples = 0;
  bool returning = false;
  int64_t returnElapsedSamples = 0;
  double returnStartOffsetSamples = 0.0;
};

struct DualTapeState {
  bool enabled = false;
  int globalDirection = 1;
  char activeMachineId = 'A';
  bool driftEnabled = false;
  char driftSourceMachineId = 'A';
  char driftTargetMachineId = 'B';
  int64_t driftOffsetSamples = 0;
  DualPhaseState phase;
  std::array<DualMachineState, 2> machines{DualMachineState{'A', {0, 1}}, DualMachineState{'B', {2, 3}}};
};

struct PhasePrintPreviewState {
  bool active = false;
  char sourceMachineId = 'A';
  char destinationMachineId = 'B';
  int destinationTrack = 2;
  int64_t startSample = 0;
  int64_t sourceStartSample = 0;
  int64_t elapsedSamples = 0;
  double readSample = 0.0;
  double writeSample = 0.0;
  PhaseWaveform waveform = PhaseWaveform::Triangle;
  double valueA = 0.75;
  double valueB = 1.25;
  int64_t cycleSamples = 1;
  double depth = 1.0;
  PhasePrintTarget target = PhasePrintTarget::ReadSpeed;
};

struct LivePhaseState {
  enum class SyncMode { Free, Loop };

  bool enabled = false;
  LivePhaseAssignment assignment = LivePhaseAssignment::Normal;
  LivePhaseTarget target = LivePhaseTarget::ReadSpeed;
  PhaseWaveform waveform = PhaseWaveform::Triangle;
  double valueA = 1.0;
  double valueB = 1.0;
  int64_t cycleSamples = 1;
  SyncMode syncMode = SyncMode::Free;
  double rate = 0.125;
  double depth = 1.0;
};

struct ResampleRuntimeState {
  bool active = false;
  int targetTrack = -1;
  char targetMachineId = 0;
  uint8_t sourceTrackMask = 0;
  char sourceMachineId = 0;
  double writeSample = 0.0;
  double readSample = 0.0;
  double readSpeed = 1.0;
  int readDirection = 1;
  bool phaseAssigned = false;
  bool replaceOverlap = true;
  double startedAtSample = 0.0;
  int64_t elapsedSamples = 0;
};

struct KeyboardShuttleState {
  bool active = false;
  int direction = 1;
  double speed = 1.0;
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
