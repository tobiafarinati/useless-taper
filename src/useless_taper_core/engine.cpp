#include "useless_taper_core/engine.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <utility>

namespace useless_taper {

namespace {

float clampPan(float value) {
  return std::max(-1.0f, std::min(1.0f, value));
}

bool validGrid(const TapeGrid& grid) {
  const int mode = static_cast<int>(grid.mode);
  return std::isfinite(grid.bpm) && grid.bpm > 0.0 && grid.beatsPerBar > 0 && grid.beatUnit > 0 &&
         mode >= static_cast<int>(GridMode::Off) && mode <= static_cast<int>(GridMode::Bar);
}

uint32_t hashAnalogWord(uint32_t hash, uint64_t value) {
  hash ^= static_cast<uint32_t>(value & 0xffffffffu);
  hash *= 16777619u;
  hash ^= static_cast<uint32_t>((value >> 32) & 0xffffffffu);
  hash *= 16777619u;
  return hash;
}

uint64_t analogDoubleBits(double value) {
  uint64_t bits = 0;
  static_assert(sizeof(bits) == sizeof(value));
  std::memcpy(&bits, &value, sizeof(bits));
  return bits;
}

int snapGridDivision(int denominator) {
  if (denominator <= 1) {
    return 1;
  }
  if (denominator <= 2) {
    return 2;
  }
  if (denominator <= 4) {
    return 4;
  }
  if (denominator <= 8) {
    return 8;
  }
  if (denominator <= 16) {
    return 16;
  }
  if (denominator <= 32) {
    return 32;
  }
  return 64;
}

} // namespace

Result Engine::createSource(const std::vector<float>& left, const std::vector<float>& right, int* sourceIdOut) {
  if (left.empty() || left.size() != right.size() || sourceIdOut == nullptr) {
    return {ErrorCode::InvalidArgument};
  }

  const int slot = freeSourceSlot();
  if (slot < 0) {
    return {ErrorCode::NoFreeSourceSlot};
  }

  const int64_t start = static_cast<int64_t>(sourcePoolLeft_.size());
  sourcePoolLeft_.insert(sourcePoolLeft_.end(), left.begin(), left.end());
  sourcePoolRight_.insert(sourcePoolRight_.end(), right.begin(), right.end());

  Source& source = sources_[slot];
  source.active = true;
  source.id = nextSourceId_++;
  source.startFrame = start;
  source.lengthFrames = static_cast<int64_t>(left.size());
  source.analog = makeSourceAnalogMetadata(SourceAnalogOperation::ExternalSource,
                                           -1,
                                           0,
                                           source.lengthFrames,
                                           0);
  *sourceIdOut = source.id;
  return {};
}

Result Engine::createTake(int track,
                          int64_t startSample,
                          int64_t lengthSamples,
                          int sourceId,
                          int64_t sourceStartSample,
                          int64_t sourceLengthSamples,
                          int* takeIdOut) {
  if (track < 0 || track >= kTracks || startSample < 0 || lengthSamples <= 0 || sourceStartSample < 0 ||
      sourceLengthSamples <= 0 || takeIdOut == nullptr) {
    return {ErrorCode::InvalidArgument};
  }

  const Source* source = findSource(sourceId);
  if (source == nullptr) {
    return {ErrorCode::SourceNotFound};
  }
  if (sourceStartSample + sourceLengthSamples > source->lengthFrames) {
    return {ErrorCode::SourceRangeInvalid};
  }
  if (overlapsExistingTake(track, startSample, startSample + lengthSamples)) {
    return {ErrorCode::OverlapDetected};
  }

  const int slot = freeTakeSlot();
  if (slot < 0) {
    return {ErrorCode::NoFreeTakeSlot};
  }

  Take& take = takes_[slot];
  take.active = true;
  take.id = nextTakeId_++;
  take.tapeId = transport_.activeTapeId;
  take.track = track;
  take.start = startSample;
  take.length = lengthSamples;
  take.sourceId = sourceId;
  take.sourceStart = sourceStartSample;
  take.sourceLength = sourceLengthSamples;
  *takeIdOut = take.id;
  return {};
}

Result Engine::setAnalogTapeModule(AnalogTapeModule module, bool enabled) {
  switch (module) {
    case AnalogTapeModule::Color:
      analogTape_.modules.color = enabled;
      return {};
    case AnalogTapeModule::TransportPhysics:
      analogTape_.modules.transportPhysics = enabled;
      syncTransportPhysicsState(enabled);
      return {};
    case AnalogTapeModule::WowFlutter:
      analogTape_.modules.wowFlutter = enabled;
      return {};
    case AnalogTapeModule::GenerationLoss:
      analogTape_.modules.generationLoss = enabled;
      return {};
    case AnalogTapeModule::NoiseWear:
      analogTape_.modules.noiseWear = enabled;
      return {};
  }
  return {ErrorCode::InvalidArgument};
}

Result Engine::setAnalogTapeModules(const AnalogTapeModules& modules) {
  analogTape_.modules = modules;
  syncTransportPhysicsState(modules.transportPhysics);
  return {};
}

SourceAnalogMetadata Engine::makeSourceAnalogMetadata(SourceAnalogOperation operation,
                                                      int targetTrack,
                                                      int64_t startSample,
                                                      int64_t lengthSamples,
                                                      uint8_t sourceTrackMask,
                                                      double recordedTapeSpeedIps) const {
  SourceAnalogMetadata metadata;
  metadata.recordedTapeSpeedIps =
      std::isfinite(recordedTapeSpeedIps) && recordedTapeSpeedIps > 0.0 ? recordedTapeSpeedIps : 15.0;

  const int64_t endSample = startSample + std::max<int64_t>(0, lengthSamples);
  if (sourceTrackMask != 0 && lengthSamples > 0) {
    for (const Take& take : takes_) {
      if (!take.active || take.tapeId != transport_.activeTapeId ||
          (sourceTrackMask & static_cast<uint8_t>(1u << take.track)) == 0) {
        continue;
      }
      if (take.start >= endSample || take.start + take.length <= startSample) {
        continue;
      }
      const Source* source = findSource(take.sourceId);
      if (source == nullptr) {
        continue;
      }
      metadata.generation = std::max(metadata.generation, source->analog.generation);
      metadata.analogFlags |= source->analog.analogFlags;
    }
  }

  uint32_t hash = 2166136261u;
  hash = hashAnalogWord(hash, static_cast<uint64_t>(operation));
  hash = hashAnalogWord(hash, static_cast<uint64_t>(sampleRate_));
  hash = hashAnalogWord(hash, static_cast<uint64_t>(tapeLengthSamples_));
  hash = hashAnalogWord(hash, static_cast<uint64_t>(transport_.activeTapeId));
  hash = hashAnalogWord(hash, static_cast<uint64_t>(targetTrack + 4096));
  hash = hashAnalogWord(hash, static_cast<uint64_t>(startSample));
  hash = hashAnalogWord(hash, static_cast<uint64_t>(lengthSamples));
  hash = hashAnalogWord(hash, static_cast<uint64_t>(sourceTrackMask));
  hash = hashAnalogWord(hash, static_cast<uint64_t>(nextSourceId_));
  hash = hashAnalogWord(hash, analogDoubleBits(metadata.recordedTapeSpeedIps));
  hash = hashAnalogWord(hash, analogTape_.wowFlutterSeed);
  hash = hashAnalogWord(hash, analogTape_.noiseWearSeed);
  metadata.seed = hash != 0 ? hash : 0x6d2b79f5u;
  return metadata;
}

Result Engine::applyControlCommand(const ControlCommand& command) {
  switch (command.type) {
    case ControlCommandType::Play:
      return play();
    case ControlCommandType::Stop:
      return stop();
    case ControlCommandType::PlayStop:
      return (transport_.motorEnabled || transport_.motionActive || transport_.isRecording) ? stop() : play();
    case ControlCommandType::ToggleRecord:
      if (transport_.isRecording) {
        int takeId = 0;
        return stopRecord(&takeId);
      }
      return startRecord(transport_.activeTrack, editPlayheadSample());
    case ControlCommandType::SetTransportDirection:
      return setTransportDirection(command.direction);
    case ControlCommandType::ToggleTransportDirection:
      return setTransportDirection(transport_.direction < 0 ? 1 : -1);
    case ControlCommandType::SetTransportSpeed:
      return setTransportSpeed(command.value);
    case ControlCommandType::AdjustTransportSpeed:
      return setTransportSpeed(std::max(0.125, std::min(4.0, transport_.desiredSpeed + command.value)));
    case ControlCommandType::AdjustTransportSpeedSemitones:
      if (!std::isfinite(command.value)) {
        return {ErrorCode::InvalidArgument};
      }
      return setTransportSpeed(
          std::max(0.125, std::min(4.0, transport_.desiredSpeed * std::pow(2.0, command.value / 12.0))));
    case ControlCommandType::SeekPlayhead:
      return seek(command.sample);
    case ControlCommandType::SetLoop:
      return setLoop(command.sample, command.endSample, command.value != 0.0);
    case ControlCommandType::ToggleLoop:
      return toggleLoop();
    case ControlCommandType::JumpByGridDivision:
      return jumpByGridDivision(command.direction, command.gridDenominator);
    case ControlCommandType::BeginKeyboardShuttle:
      return beginKeyboardShuttle(command.direction, command.value > 0.0 ? command.value : 1.0);
    case ControlCommandType::EndKeyboardShuttle:
      return endKeyboardShuttle();
    case ControlCommandType::SelectTrack:
      return setActiveTrack(command.track);
    case ControlCommandType::SetTrackMute:
      if (command.track < 0 || command.track >= kTracks) {
        return {ErrorCode::InvalidArgument};
      }
      return setTrackMute(command.track, command.value != 0.0);
    case ControlCommandType::ToggleTrackMute:
      if (command.track < 0 || command.track >= kTracks) {
        return {ErrorCode::InvalidArgument};
      }
      return setTrackMute(command.track, !mixer_[static_cast<size_t>(command.track)].mute);
    case ControlCommandType::SetTrackSolo:
      if (command.track < 0 || command.track >= kTracks) {
        return {ErrorCode::InvalidArgument};
      }
      return setTrackSolo(command.track, command.value != 0.0);
    case ControlCommandType::ToggleTrackSolo:
      if (command.track < 0 || command.track >= kTracks) {
        return {ErrorCode::InvalidArgument};
      }
      return setTrackSolo(command.track, !mixer_[static_cast<size_t>(command.track)].solo);
    case ControlCommandType::SetTrackPan:
      if (command.track < 0 || command.track >= kTracks) {
        return {ErrorCode::InvalidArgument};
      }
      return setTrackPan(command.track, static_cast<float>(command.value));
    case ControlCommandType::AdjustTrackPan:
      if (command.track < 0 || command.track >= kTracks) {
        return {ErrorCode::InvalidArgument};
      }
      return setTrackPan(command.track, mixer_[static_cast<size_t>(command.track)].pan + static_cast<float>(command.value));
    case ControlCommandType::SetTrackLevel:
      if (command.track < 0 || command.track >= kTracks) {
        return {ErrorCode::InvalidArgument};
      }
      return setTrackLevel(command.track, static_cast<float>(command.value));
    case ControlCommandType::AdjustTrackLevel:
      if (command.track < 0 || command.track >= kTracks) {
        return {ErrorCode::InvalidArgument};
      }
      return setTrackLevel(command.track,
                           std::max(0.0f, mixer_[static_cast<size_t>(command.track)].level + static_cast<float>(command.value)));
    case ControlCommandType::SetDualMode:
      return setDualMode(command.value != 0.0);
    case ControlCommandType::SetMachinePlay:
      return setMachinePlay(command.machineId, command.value != 0.0);
    case ControlCommandType::StopMachine:
      return stopMachine(command.machineId);
    case ControlCommandType::SeekMachine:
      return seekMachine(command.machineId, command.sample);
    case ControlCommandType::SetMachineSpeed:
      return setMachineSpeed(command.machineId, command.value);
    case ControlCommandType::SetMachineDirection:
      return setMachineDirection(command.machineId, command.direction);
    case ControlCommandType::SetMachineLoop:
      return setMachineLoop(command.machineId, command.sample, command.endSample, command.value != 0.0);
    case ControlCommandType::ToggleMachineLoop:
      return toggleMachineLoop(command.machineId);
    case ControlCommandType::NudgeLoop:
      return nudgeLoopByGridDivision(command.loopNudgeTarget, command.direction, command.gridDenominator);
    case ControlCommandType::SyncMachine:
      return syncMachine(command.machineId, command.sourceMachineId);
    case ControlCommandType::ResyncMachine:
      return resyncMachine(command.machineId, command.sourceMachineId);
    case ControlCommandType::SetMachineDrift:
      return setMachineDrift(command.machineId, command.sourceMachineId, command.sample);
    case ControlCommandType::ClearMachineDrift:
      return clearMachineDrift();
    case ControlCommandType::SetLivePhase:
      return setLivePhase(command.value != 0.0,
                          command.livePhaseAssignment,
                          command.livePhaseTarget,
                          command.phaseWaveform,
                          command.valueA,
                          command.valueB,
                          command.cycleSamples,
                          command.phaseSyncMode == 1 ? LivePhaseState::SyncMode::Loop : LivePhaseState::SyncMode::Free,
                          command.rate,
                          command.depth);
    case ControlCommandType::SetLivePhaseEnabled:
      return setLivePhaseEnabled(command.value != 0.0);
    case ControlCommandType::SetLivePhaseAssignment:
      return setLivePhaseAssignment(command.livePhaseAssignment);
    case ControlCommandType::ResetLivePhase:
      return resetLivePhase();
    case ControlCommandType::SetAnalogTapeModule:
      return setAnalogTapeModule(command.analogModule, command.value != 0.0);
    case ControlCommandType::SelectTake:
      return selectTake(command.takeId);
    case ControlCommandType::ToggleTakeSelection:
      return toggleTakeSelection(command.takeId);
    case ControlCommandType::Split: {
      int leftId = 0;
      int rightId = 0;
      return splitSelectedAtPlayhead(&leftId, &rightId);
    }
    case ControlCommandType::GridCut:
      return splitSelectedByGridDivision(command.gridDenominator);
    case ControlCommandType::Lift:
      return liftSelectedTake();
    case ControlCommandType::Drop: {
      int takeId = 0;
      return dropClipboardAtPlayhead(&takeId);
    }
    case ControlCommandType::MergeDrop: {
      int takeId = 0;
      return mergeDropClipboardAtPlayhead(&takeId);
    }
    case ControlCommandType::Join: {
      int takeId = 0;
      return joinSelectedTake(&takeId);
    }
    case ControlCommandType::ApplyGainRegion: {
      int takeId = 0;
      return applyGainToSelectedTake(static_cast<float>(command.value), &takeId);
    }
    case ControlCommandType::NormalizeRegion: {
      int takeId = 0;
      float appliedGain = 0.0f;
      float peak = 0.0f;
      const float target = command.value > 0.0 ? static_cast<float>(command.value) : 1.0f;
      return normalizeSelectedTake(target, &takeId, &appliedGain, &peak);
    }
    case ControlCommandType::ReverseRegion: {
      int takeId = 0;
      return reverseSelectedTake(&takeId);
    }
    case ControlCommandType::ToggleRegionUnderPlayhead:
      return toggleRegionUnderPlayhead();
    case ControlCommandType::Undo:
      return undo();
    case ControlCommandType::Redo:
      return redo();
  }
  return {ErrorCode::InvalidArgument};
}

Result Engine::setActiveTrack(int track) {
  if (track < 0 || track >= kTracks) {
    return {ErrorCode::InvalidArgument};
  }
  clearPendingTakeClick();
  transport_.activeTrack = track;
  if (dualTape_.enabled) {
    dualTape_.activeMachineId = machineIdForTrack(track);
  }
  transport_.selectedTakeId = 0;
  clearTakeSelection();
  return {};
}

Result Engine::setTrackMixer(int track, const TrackMixer& mixer) {
  if (track < 0 || track >= kTracks) {
    return {ErrorCode::InvalidArgument};
  }
  if (!std::isfinite(mixer.level) || mixer.level < 0.0f || !std::isfinite(mixer.pan)) {
    return {ErrorCode::InvalidArgument};
  }
  mixer_[track] = mixer;
  mixer_[track].pan = clampPan(mixer_[track].pan);
  return {};
}

Result Engine::setTrackLevel(int track, float level) {
  if (track < 0 || track >= kTracks || !std::isfinite(level) || level < 0.0f) {
    return {ErrorCode::InvalidArgument};
  }
  mixer_[static_cast<size_t>(track)].level = level;
  return {};
}

Result Engine::setTrackPan(int track, float pan) {
  if (track < 0 || track >= kTracks || !std::isfinite(pan)) {
    return {ErrorCode::InvalidArgument};
  }
  mixer_[static_cast<size_t>(track)].pan = clampPan(pan);
  return {};
}

Result Engine::setTrackMute(int track, bool mute) {
  if (track < 0 || track >= kTracks) {
    return {ErrorCode::InvalidArgument};
  }
  mixer_[static_cast<size_t>(track)].mute = mute;
  return {};
}

Result Engine::setTrackSolo(int track, bool solo) {
  if (track < 0 || track >= kTracks) {
    return {ErrorCode::InvalidArgument};
  }
  mixer_[static_cast<size_t>(track)].solo = solo;
  return {};
}

Result Engine::setTapeGrid(int tapeId, const TapeGrid& grid) {
  if (tapeId < 0 || tapeId >= kMaxTapes || !validGrid(grid)) {
    return {ErrorCode::InvalidArgument};
  }
  grids_[static_cast<size_t>(tapeId)] = grid;
  return {};
}

int64_t Engine::gridStepSamples(GridMode mode) const {
  const TapeGrid& grid = grids_[static_cast<size_t>(transport_.activeTapeId)];
  const GridMode resolved = mode == GridMode::Off ? grid.mode : mode;
  if (resolved == GridMode::Off || grid.bpm <= 0.0) {
    return 0;
  }
  const double beatSamples = (static_cast<double>(sampleRate_) * 60.0) / grid.bpm;
  const double step = resolved == GridMode::Bar ? beatSamples * static_cast<double>(std::max(1, grid.beatsPerBar))
                                                : beatSamples;
  return std::max<int64_t>(1, static_cast<int64_t>(std::llround(step)));
}

int64_t Engine::gridDivisionStepSamples(int denominator) const {
  const TapeGrid& grid = grids_[static_cast<size_t>(transport_.activeTapeId)];
  if (denominator == 0) {
    return gridStepSamples(GridMode::Bar);
  }
  if (grid.bpm <= 0.0 || grid.beatUnit <= 0) {
    return 0;
  }
  const int snappedDenominator = snapGridDivision(denominator);
  const double beatSamples = (static_cast<double>(sampleRate_) * 60.0) / grid.bpm;
  const double wholeNoteSamples = beatSamples * static_cast<double>(grid.beatUnit);
  return std::max<int64_t>(1, static_cast<int64_t>(
                                  std::llround(wholeNoteSamples / static_cast<double>(snappedDenominator))));
}

Result Engine::jumpByGrid(int steps, GridMode mode) {
  const int64_t step = gridStepSamples(mode);
  return jumpByGridToStep(steps, step);
}

Result Engine::jumpByGridDivision(int steps, int denominator) {
  const int64_t step = gridDivisionStepSamples(denominator);
  return jumpByGridToStep(steps, step);
}

Result Engine::beginKeyboardShuttle(int direction, double speed) {
  if ((direction != -1 && direction != 1) || !std::isfinite(speed) || speed <= 0.0 || speed > 8.0) {
    return {ErrorCode::InvalidArgument};
  }
  keyboardShuttle_.active = true;
  keyboardShuttle_.direction = direction;
  keyboardShuttle_.speed = speed;
  return {};
}

Result Engine::advanceKeyboardShuttle(int64_t frames) {
  if (frames < 0) {
    return {ErrorCode::InvalidArgument};
  }
  if (!keyboardShuttle_.active || frames == 0) {
    return {};
  }
  const double delta = static_cast<double>(frames) * static_cast<double>(keyboardShuttle_.direction) * keyboardShuttle_.speed;
  if (resample_.active) {
    return setResampleReadHead(resample_.readSample + delta);
  }
  const int64_t current = editPlayheadSample();
  const int64_t target = static_cast<int64_t>(std::llround(static_cast<double>(current) + delta));
  setEditPlayheadSample(target);
  return {};
}

Result Engine::endKeyboardShuttle() {
  keyboardShuttle_ = {};
  return {};
}

std::array<float, kChannels> Engine::readKeyboardShuttleMonitor() const {
  if (resample_.active) {
    return readActiveResampleSource();
  }
  const DualMachineState* machine = activeEditMachine();
  if (machine != nullptr) {
    return readMachineAt(machine->id, static_cast<double>(machine->playheadSample));
  }
  return readMixAt(static_cast<double>(transport_.playheadSample));
}

Result Engine::jumpByGridToStep(int steps, int64_t step) {
  if (step <= 0) {
    return {ErrorCode::InvalidState};
  }
  if (steps == 0) {
    return {};
  }
  const int64_t playhead = editPlayheadSample();
  int64_t target = playhead;
  if (steps > 0) {
    const int64_t currentLine = playhead / step;
    target = (currentLine + static_cast<int64_t>(steps)) * step;
  } else {
    const int64_t currentLine = (playhead + step - 1) / step;
    target = (currentLine + static_cast<int64_t>(steps)) * step;
  }
  setEditPlayheadSample(target);
  return {};
}

Result Engine::undo() {
  if (undoDepth_ <= 0) {
    return {ErrorCode::UndoEmpty};
  }
  const UndoDelta delta = undoStack_[undoDepth_ - 1];
  --undoDepth_;
  applyDeltaBefore(delta);
  pushRedo(delta);
  return {};
}

Result Engine::redo() {
  if (redoDepth_ <= 0) {
    return {ErrorCode::RedoEmpty};
  }
  const UndoDelta delta = redoStack_[redoDepth_ - 1];
  --redoDepth_;
  applyDeltaAfter(delta);
  pushUndo(delta, false);
  return {};
}

const Engine::Source* Engine::findSource(int sourceId) const {
  for (const Source& source : sources_) {
    if (source.active && source.id == sourceId) {
      return &source;
    }
  }
  return nullptr;
}

Engine::Take* Engine::findTake(int takeId) {
  for (Take& take : takes_) {
    if (take.active && take.id == takeId) {
      return &take;
    }
  }
  return nullptr;
}

const Engine::Take* Engine::findTake(int takeId) const {
  for (const Take& take : takes_) {
    if (take.active && take.id == takeId) {
      return &take;
    }
  }
  return nullptr;
}

const Engine::Take* Engine::findTakeAt(int track, int64_t timelineSample) const {
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId || take.track != track) {
      continue;
    }
    if (timelineSample >= take.start && timelineSample < take.start + take.length) {
      return &take;
    }
  }
  return nullptr;
}

void Engine::clearPendingTakeClick() {
  pendingTakeClick_ = {};
}

Engine::Take* Engine::findLeftAdjacent(const Take& take) {
  for (Take& candidate : takes_) {
    if (!candidate.active || candidate.tapeId != take.tapeId || candidate.track != take.track || candidate.id == take.id) {
      continue;
    }
    if (candidate.start + candidate.length == take.start) {
      return &candidate;
    }
  }
  return nullptr;
}

Engine::Take* Engine::findRightAdjacent(const Take& take) {
  for (Take& candidate : takes_) {
    if (!candidate.active || candidate.tapeId != take.tapeId || candidate.track != take.track || candidate.id == take.id) {
      continue;
    }
    if (take.start + take.length == candidate.start) {
      return &candidate;
    }
  }
  return nullptr;
}

bool Engine::overlapsExistingTake(int track, int64_t startSample, int64_t endSample) const {
  return overlapsExistingTakeExcept(0, track, startSample, endSample);
}

bool Engine::overlapsExistingTakeExcept(int excludedTakeId, int track, int64_t startSample, int64_t endSample) const {
  for (const Take& take : takes_) {
    if (!take.active || take.id == excludedTakeId || take.tapeId != transport_.activeTapeId || take.track != track) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (startSample < takeEnd && endSample > take.start) {
      return true;
    }
  }
  return false;
}

int Engine::freeSourceSlot() const {
  for (int i = 0; i < kMaxSources; ++i) {
    if (!sources_[i].active) {
      return i;
    }
  }
  return -1;
}

int64_t Engine::activeTapeContentEnd() const {
  int64_t end = 0;
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId) {
      continue;
    }
    end = std::max(end, take.start + take.length);
  }
  return end;
}

int Engine::freeTakeSlot() const {
  for (int i = 0; i < kMaxTakes; ++i) {
    if (!takes_[i].active) {
      return i;
    }
  }
  return -1;
}

int64_t Engine::wrapOrClampPlayhead(int64_t sample) const {
  if (transport_.loopEnabled) {
    const int64_t loopStart = transport_.loopStartSample;
    const int64_t loopEnd = transport_.loopEndSample;
    const int64_t loopLength = loopEnd - loopStart;
    if (loopLength > 0) {
      while (sample >= loopEnd) {
        sample -= loopLength;
      }
      while (sample < loopStart) {
        sample += loopLength;
      }
      return sample;
    }
  }

  return std::max<int64_t>(0, std::min(sample, tapeLengthSamples_));
}

double Engine::wrapOrClampPlayhead(double sample) const {
  if (transport_.loopEnabled) {
    const double loopStart = static_cast<double>(transport_.loopStartSample);
    const double loopEnd = static_cast<double>(transport_.loopEndSample);
    const double loopLength = loopEnd - loopStart;
    if (loopLength > 0.0) {
      while (sample >= loopEnd) {
        sample -= loopLength;
      }
      while (sample < loopStart) {
        sample += loopLength;
      }
      return sample;
    }
  }

  return std::max(0.0, std::min(sample, static_cast<double>(tapeLengthSamples_)));
}

double Engine::wrapOrClampMachinePlayhead(const DualMachineState& machine, double sample) const {
  if (machine.loopEnabled) {
    const double loopStart = static_cast<double>(machine.loopStartSample);
    const double loopEnd = static_cast<double>(machine.loopEndSample);
    const double loopLength = loopEnd - loopStart;
    if (loopLength > 0.0) {
      while (sample >= loopEnd) {
        sample -= loopLength;
      }
      while (sample < loopStart) {
        sample += loopLength;
      }
      return sample;
    }
  }
  return std::max(0.0, std::min(sample, static_cast<double>(tapeLengthSamples_ - 1)));
}

bool Engine::validDualTapeState(const DualTapeState& state) const {
  if (state.globalDirection != 1 && state.globalDirection != -1) {
    return false;
  }
  if (state.activeMachineId != 'A' && state.activeMachineId != 'B') {
    return false;
  }
  if ((state.driftSourceMachineId != 'A' && state.driftSourceMachineId != 'B') ||
      (state.driftTargetMachineId != 'A' && state.driftTargetMachineId != 'B') ||
      state.driftSourceMachineId == state.driftTargetMachineId) {
    return false;
  }
  const int returnMode = static_cast<int>(state.phase.returnMode);
  if (state.phase.enabled && !state.enabled) {
    return false;
  }
  if ((state.phase.referenceMachineId != 'A' && state.phase.referenceMachineId != 'B') ||
      (state.phase.targetMachineId != 'A' && state.phase.targetMachineId != 'B') ||
      state.phase.referenceMachineId == state.phase.targetMachineId || state.phase.amountSamples < 0 ||
      state.phase.cycleSamples <= 0 || (state.phase.direction != 1 && state.phase.direction != -1) ||
      returnMode < static_cast<int>(PhaseReturnMode::Off) ||
      returnMode > static_cast<int>(PhaseReturnMode::Manual) || state.phase.returnSamples <= 0 ||
      state.phase.elapsedSamples < 0 || state.phase.returnElapsedSamples < 0 ||
      !std::isfinite(state.phase.returnStartOffsetSamples)) {
    return false;
  }
  for (const DualMachineState& machine : state.machines) {
    if ((machine.id != 'A' && machine.id != 'B') || machine.playheadSample < 0 || machine.startDelaySamples < 0 ||
        machine.playheadSample >= tapeLengthSamples_ || (machine.direction != 1 && machine.direction != -1) ||
        (machine.localDirection != 1 && machine.localDirection != -1) || !std::isfinite(machine.speed) ||
        machine.speed <= 0.0 || machine.speed > 8.0) {
      return false;
    }
    if (machine.loopEnabled &&
        (machine.loopStartSample < 0 || machine.loopEndSample <= machine.loopStartSample ||
         machine.loopEndSample > tapeLengthSamples_)) {
      return false;
    }
  }
  return state.machines[0].tracks == std::array<int, 2>{0, 1} &&
         state.machines[1].tracks == std::array<int, 2>{2, 3};
}

void Engine::syncPlaybackPositionToTransport() {
  playbackPosition_ = static_cast<double>(transport_.playheadSample);
}

Engine::TakeState Engine::captureTakeState(int takeId) const {
  TakeState state;
  const Take* take = findTake(takeId);
  if (take != nullptr) {
    state.present = true;
    state.take = *take;
  }
  return state;
}

Engine::SourceState Engine::captureSourceState(int sourceId) const {
  SourceState state;
  const Source* source = findSource(sourceId);
  if (source != nullptr) {
    state.present = true;
    state.source = *source;
  }
  return state;
}

void Engine::applyTakeState(const TakeState& state, int takeId) {
  Take* existing = findTake(takeId);
  if (!state.present) {
    if (existing != nullptr) {
      existing->active = false;
    }
    return;
  }

  if (existing != nullptr) {
    *existing = state.take;
    return;
  }

  const int slot = freeTakeSlot();
  if (slot >= 0) {
    takes_[slot] = state.take;
  }
}

void Engine::applySourceState(const SourceState& state, int sourceId) {
  Source* existing = nullptr;
  for (Source& source : sources_) {
    if (source.active && source.id == sourceId) {
      existing = &source;
      break;
    }
  }

  if (!state.present) {
    if (existing != nullptr) {
      existing->active = false;
    }
    return;
  }

  if (existing != nullptr) {
    *existing = state.source;
    return;
  }

  const int slot = freeSourceSlot();
  if (slot >= 0) {
    sources_[slot] = state.source;
  }
}

void Engine::pushUndo(const UndoDelta& delta, bool clearRedoStack) {
  if (undoDepth_ == kUndoLevels) {
    for (int i = 1; i < kUndoLevels; ++i) {
      undoStack_[i - 1] = undoStack_[i];
    }
    undoStack_[kUndoLevels - 1] = delta;
  } else {
    undoStack_[undoDepth_] = delta;
    ++undoDepth_;
  }
  if (clearRedoStack) {
    clearRedo();
  }
}

void Engine::pushRedo(const UndoDelta& delta) {
  if (redoDepth_ == kUndoLevels) {
    for (int i = 1; i < kUndoLevels; ++i) {
      redoStack_[i - 1] = redoStack_[i];
    }
    redoStack_[kUndoLevels - 1] = delta;
  } else {
    redoStack_[redoDepth_] = delta;
    ++redoDepth_;
  }
}

void Engine::applyDeltaBefore(const UndoDelta& delta) {
  for (int i = delta.sourceChangeCount - 1; i >= 0; --i) {
    applySourceState(delta.sourceChanges[static_cast<size_t>(i)].before, delta.sourceChanges[static_cast<size_t>(i)].id);
  }
  for (int i = delta.takeChangeCount - 1; i >= 0; --i) {
    applyTakeState(delta.takeChanges[static_cast<size_t>(i)].before, delta.takeChanges[static_cast<size_t>(i)].id);
  }
  transport_ = delta.beforeTransport;
  syncPlaybackPositionToTransport();
  clipboard_ = delta.beforeClipboard;
  if (delta.hasDualTapeChange) {
    dualTape_ = delta.beforeDualTape;
    syncAllDualMotorRuntimes();
    dualPlaybackPosition_[0] = static_cast<double>(dualTape_.machines[0].playheadSample);
    dualPlaybackPosition_[1] = static_cast<double>(dualTape_.machines[1].playheadSample);
  }
}

void Engine::applyDeltaAfter(const UndoDelta& delta) {
  for (int i = 0; i < delta.sourceChangeCount; ++i) {
    applySourceState(delta.sourceChanges[static_cast<size_t>(i)].after, delta.sourceChanges[static_cast<size_t>(i)].id);
  }
  for (int i = 0; i < delta.takeChangeCount; ++i) {
    applyTakeState(delta.takeChanges[static_cast<size_t>(i)].after, delta.takeChanges[static_cast<size_t>(i)].id);
  }
  transport_ = delta.afterTransport;
  syncPlaybackPositionToTransport();
  clipboard_ = delta.afterClipboard;
  if (delta.hasDualTapeChange) {
    dualTape_ = delta.afterDualTape;
    syncAllDualMotorRuntimes();
    dualPlaybackPosition_[0] = static_cast<double>(dualTape_.machines[0].playheadSample);
    dualPlaybackPosition_[1] = static_cast<double>(dualTape_.machines[1].playheadSample);
  }
}

void Engine::clearRedo() {
  redoDepth_ = 0;
}

bool Engine::canMergeSlideDelta(const UndoDelta& previous, const UndoDelta& next) const {
  if (previous.takeChangeCount != next.takeChangeCount || previous.sourceChangeCount != 0 || next.sourceChangeCount != 0) {
    return false;
  }
  for (int i = 0; i < next.takeChangeCount; ++i) {
    const TakeChange& a = previous.takeChanges[static_cast<size_t>(i)];
    const TakeChange& b = next.takeChanges[static_cast<size_t>(i)];
    if (a.id != b.id || !a.after.present || !b.before.present) {
      return false;
    }
    const Take& after = a.after.take;
    const Take& before = b.before.take;
    if (after.id != before.id || after.tapeId != before.tapeId || after.track != before.track ||
        after.start != before.start || after.length != before.length || after.sourceId != before.sourceId ||
        after.sourceStart != before.sourceStart || after.sourceLength != before.sourceLength ||
        after.selected != before.selected) {
      return false;
    }
  }
  return true;
}

void Engine::clearTakeSelection() {
  for (Take& take : takes_) {
    if (take.active && take.tapeId == transport_.activeTapeId) {
      take.selected = false;
    }
  }
}

const char* errorCodeName(ErrorCode code) {
  switch (code) {
  case ErrorCode::Ok:
    return "Ok";
  case ErrorCode::InvalidArgument:
    return "InvalidArgument";
  case ErrorCode::InvalidState:
    return "InvalidState";
  case ErrorCode::NoFreeSourceSlot:
    return "NoFreeSourceSlot";
  case ErrorCode::NoFreeTakeSlot:
    return "NoFreeTakeSlot";
  case ErrorCode::SourceNotFound:
    return "SourceNotFound";
  case ErrorCode::TakeNotFound:
    return "TakeNotFound";
  case ErrorCode::SourceRangeInvalid:
    return "SourceRangeInvalid";
  case ErrorCode::OverlapDetected:
    return "OverlapDetected";
  case ErrorCode::ZeroLengthTake:
    return "ZeroLengthTake";
  case ErrorCode::InvalidSplit:
    return "InvalidSplit";
  case ErrorCode::ClipboardEmpty:
    return "ClipboardEmpty";
  case ErrorCode::JoinNotPossible:
    return "JoinNotPossible";
  case ErrorCode::UndoEmpty:
    return "UndoEmpty";
  case ErrorCode::RedoEmpty:
    return "RedoEmpty";
  }
  return "Unknown";
}

} // namespace useless_taper
