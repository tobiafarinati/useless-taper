#include "useless_taper_core/engine.hpp"

#include <algorithm>
#include <cmath>

namespace useless_taper {

Result Engine::beginTransfer(TransferMode mode) {
  if (mode == TransferMode::None || transport_.isRecording) {
    return {ErrorCode::InvalidState};
  }
  transfer_.mode = mode;
  transfer_.phase = TransferPhase::SelectingSources;
  transfer_.targetTrack = transport_.activeTrack;
  transfer_.sourceTrackMask = 0;
  return {};
}

Result Engine::cancelTransfer() {
  transfer_ = {};
  transfer_.targetTrack = transport_.activeTrack;
  return {};
}

Result Engine::toggleTransferSourceTrack(int track) {
  if (transfer_.mode == TransferMode::None || transfer_.phase == TransferPhase::Inactive ||
      transfer_.phase == TransferPhase::RecordingResample) {
    return {ErrorCode::InvalidState};
  }
  if (track < 0 || track >= kTracks || track == transfer_.targetTrack) {
    return {ErrorCode::InvalidArgument};
  }
  transfer_.sourceTrackMask ^= static_cast<uint8_t>(1u << track);
  transfer_.phase =
      transfer_.sourceTrackMask == 0 ? TransferPhase::SelectingSources : TransferPhase::Ready;
  return {};
}

Result Engine::completeTransferSelection() {
  if (transfer_.mode == TransferMode::None || transfer_.sourceTrackMask == 0) {
    return {ErrorCode::InvalidState};
  }
  transfer_.phase = TransferPhase::Ready;
  return {};
}

Result Engine::completeBounceTransfer(int* takeIdOut) {
  if (takeIdOut == nullptr || transfer_.mode != TransferMode::Bounce || transfer_.sourceTrackMask == 0) {
    return {ErrorCode::InvalidState};
  }
  const int64_t startSample = transferStartSample();
  const int64_t lengthSamples = transferLengthSamples();
  if (lengthSamples <= 0) {
    return {ErrorCode::InvalidState};
  }
  const Result result = bounceToTrack(transfer_.targetTrack, transfer_.sourceTrackMask, startSample, lengthSamples, takeIdOut);
  if (result.ok()) {
    finishTransfer();
  }
  return result;
}

Result Engine::startResampleTransfer(int64_t* startSampleOut) {
  if (startSampleOut == nullptr || transfer_.mode != TransferMode::Resample || transfer_.sourceTrackMask == 0) {
    return {ErrorCode::InvalidState};
  }
  const int64_t startSample = transferStartSample();
  if (startSample < 0 || startSample >= tapeLengthSamples_) {
    return {ErrorCode::InvalidState};
  }
  transfer_.phase = TransferPhase::RecordingResample;
  *startSampleOut = startSample;
  return {};
}

void Engine::finishTransfer() {
  transfer_ = {};
  transfer_.targetTrack = transport_.activeTrack;
}

int64_t Engine::transferStartSample() const {
  if (transport_.loopEnabled && transport_.loopEndSample > transport_.loopStartSample) {
    return transport_.loopStartSample;
  }
  return editPlayheadSample();
}

int64_t Engine::transferLengthSamples() const {
  if (transport_.loopEnabled && transport_.loopEndSample > transport_.loopStartSample) {
    return transport_.loopEndSample - transport_.loopStartSample;
  }
  return contentEndSample() - transferStartSample();
}

bool Engine::transferRangeValid() const {
  return transferLengthSamples() > 0;
}

char Engine::machineIdForTrack(int track) const {
  return track < 2 ? 'A' : 'B';
}

bool Engine::resampleSourcesStayOnOneMachine(uint8_t sourceTrackMask, char* machineIdOut) const {
  char machine = 0;
  for (int track = 0; track < kTracks; ++track) {
    if ((sourceTrackMask & static_cast<uint8_t>(1u << track)) == 0) {
      continue;
    }
    const char trackMachine = machineIdForTrack(track);
    if (machine == 0) {
      machine = trackMachine;
    } else if (machine != trackMachine) {
      return false;
    }
  }
  if (machineIdOut != nullptr) {
    *machineIdOut = machine;
  }
  return true;
}

Result Engine::beginResample(int targetTrack, bool replaceOverlap) {
  if (targetTrack < 0 || targetTrack >= kTracks || recording_.active || resample_.active) {
    return {ErrorCode::InvalidState};
  }
  const DualMachineState* targetMachine = dualTape_.enabled ? findMachine(machineIdForTrack(targetTrack)) : nullptr;
  if (dualTape_.enabled && targetMachine == nullptr) {
    return {ErrorCode::InvalidState};
  }
  const double start = targetMachine != nullptr ? static_cast<double>(targetMachine->playheadSample)
                                                : static_cast<double>(transport_.playheadSample);
  setTransportPhysicsBypassed(true);
  resample_ = {};
  resample_.active = true;
  resample_.targetTrack = targetTrack;
  resample_.targetMachineId = targetMachine != nullptr ? targetMachine->id : 0;
  resample_.writeSample = start;
  resample_.readSample = start;
  resample_.readSpeed = 1.0;
  resample_.readDirection = 1;
  resample_.replaceOverlap = replaceOverlap;
  resample_.startedAtSample = start;
  resampleBeforeTransport_ = transport_;
  resampleBeforeDualTape_ = dualTape_;
  resampleLeft_.clear();
  resampleRight_.clear();
  resampleLeft_.reserve(static_cast<size_t>(tapeLengthSamples_));
  resampleRight_.reserve(static_cast<size_t>(tapeLengthSamples_));
  return {};
}

Result Engine::toggleResampleSourceTrack(int track) {
  if (!resample_.active || track < 0 || track >= kTracks || track == resample_.targetTrack) {
    return {ErrorCode::InvalidArgument};
  }
  const uint8_t bit = static_cast<uint8_t>(1u << track);
  if ((resample_.sourceTrackMask & bit) != 0) {
    resample_.sourceTrackMask &= static_cast<uint8_t>(~bit);
    if (resample_.sourceTrackMask == 0) {
      resample_.sourceMachineId = 0;
    }
    return {};
  }

  uint8_t nextMask = static_cast<uint8_t>(resample_.sourceTrackMask | bit);
  char sourceMachineId = 0;
  if (dualTape_.enabled && !resampleSourcesStayOnOneMachine(nextMask, &sourceMachineId)) {
    return {ErrorCode::InvalidState};
  }
  const bool wasEmpty = resample_.sourceTrackMask == 0;
  resample_.sourceTrackMask = nextMask;
  if (dualTape_.enabled) {
    resample_.sourceMachineId = sourceMachineId;
    if (wasEmpty) {
      const DualMachineState* sourceMachine = findMachine(sourceMachineId);
      if (sourceMachine == nullptr) {
        return {ErrorCode::InvalidState};
      }
      resample_.readSample = static_cast<double>(sourceMachine->playheadSample);
      resample_.readSpeed = sourceMachine->speed;
      resample_.readDirection = sourceMachine->direction;
    }
  }
  return {};
}

Result Engine::setResampleReadHead(double sample) {
  if (!resample_.active || !std::isfinite(sample)) {
    return {ErrorCode::InvalidArgument};
  }
  resample_.readSample = std::max(0.0, std::min(sample, static_cast<double>(tapeLengthSamples_)));
  return {};
}

Result Engine::setResampleReadSpeed(double speed) {
  if (!resample_.active || !std::isfinite(speed) || speed < 0.0) {
    return {ErrorCode::InvalidArgument};
  }
  resample_.readSpeed = speed;
  return {};
}

Result Engine::setResampleReadDirection(int direction) {
  if (!resample_.active || (direction != 1 && direction != -1)) {
    return {ErrorCode::InvalidArgument};
  }
  resample_.readDirection = direction;
  return {};
}

std::array<float, kChannels> Engine::readResampleSourceAt(double timelineSample) const {
  if (!resample_.active || resample_.sourceTrackMask == 0 || !std::isfinite(timelineSample)) {
    return {0.0f, 0.0f};
  }
  double sample = timelineSample;
  if (dualTape_.enabled && resample_.sourceMachineId != 0) {
    const DualMachineState* sourceMachine = findMachine(resample_.sourceMachineId);
    if (sourceMachine == nullptr) {
      return {0.0f, 0.0f};
    }
    sample = wrapOrClampMachinePlayhead(*sourceMachine, sample);
  } else {
    sample = wrapOrClampPlayhead(sample);
  }
  const TapeHeadPosition head =
      computeTapeHeadPosition(sample, makeResampleTapePathContext(), resample_.readSpeed);
  return readMixAtFromTracks(head.physicalPosition, resample_.sourceTrackMask);
}

double Engine::advanceResampleReadSample(double sample) const {
  if (dualTape_.enabled && resample_.sourceMachineId != 0) {
    const DualMachineState* sourceMachine = findMachine(resample_.sourceMachineId);
    if (sourceMachine == nullptr) {
      return std::max(0.0, std::min(sample, static_cast<double>(tapeLengthSamples_)));
    }
    return wrapOrClampMachinePlayhead(*sourceMachine, sample);
  }
  return wrapOrClampPlayhead(sample);
}

Result Engine::advanceResample(int64_t frames) {
  if (!resample_.active || frames < 0) {
    return {ErrorCode::InvalidState};
  }
  if (frames == 0) {
    return {};
  }
  if (resample_.sourceTrackMask == 0 || resample_.writeSample + static_cast<double>(frames) > static_cast<double>(tapeLengthSamples_)) {
    return {ErrorCode::InvalidState};
  }
  for (int64_t i = 0; i < frames; ++i) {
    const auto sample = readResampleSourceAt(resample_.readSample);
    resampleLeft_.push_back(sample[0]);
    resampleRight_.push_back(sample[1]);
    const double phaseSpeed = livePhaseReadSpeedMultiplier(LivePhaseAssignment::Normal, resample_.readSample);
    resample_.phaseAssigned = phase_.enabled && phase_.assignment == LivePhaseAssignment::Normal;
    resample_.readSample = advanceResampleReadSample(
        resample_.readSample + resample_.readSpeed * phaseSpeed * static_cast<double>(resample_.readDirection));
    resample_.writeSample += 1.0;
    ++resample_.elapsedSamples;
  }
  return {};
}

Result Engine::cancelResample() {
  if (!resample_.active) {
    return {ErrorCode::InvalidState};
  }
  resample_ = {};
  resampleLeft_.clear();
  resampleRight_.clear();
  setTransportPhysicsBypassed(false);
  return {};
}

std::array<float, kChannels> Engine::readActiveResampleSource() const {
  if (!resample_.active || resample_.sourceTrackMask == 0) {
    return {0.0f, 0.0f};
  }
  return readResampleSourceAt(resample_.readSample);
}

Result Engine::commitResample(int* takeIdOut) {
  if (!resample_.active || takeIdOut == nullptr || resample_.sourceTrackMask == 0 || resample_.elapsedSamples <= 0 ||
      resampleLeft_.size() != static_cast<size_t>(resample_.elapsedSamples) ||
      resampleRight_.size() != static_cast<size_t>(resample_.elapsedSamples)) {
    return {ErrorCode::InvalidState};
  }
  const int targetTrack = resample_.targetTrack;
  const int64_t startSample = static_cast<int64_t>(std::llround(resample_.startedAtSample));
  const int64_t lengthSamples = resample_.elapsedSamples;
  const int64_t replaceEnd = startSample + lengthSamples;
  if (targetTrack < 0 || targetTrack >= kTracks || startSample < 0 || replaceEnd > tapeLengthSamples_) {
    return {ErrorCode::InvalidArgument};
  }

  int affectedCount = 0;
  int preservedPieceCount = 0;
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId || take.track != targetTrack) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (take.start >= replaceEnd || takeEnd <= startSample) {
      continue;
    }
    if (!resample_.replaceOverlap) {
      return {ErrorCode::OverlapDetected};
    }
    ++affectedCount;
    if (take.start < startSample) {
      ++preservedPieceCount;
    }
    if (takeEnd > replaceEnd) {
      ++preservedPieceCount;
    }
  }
  if (affectedCount + preservedPieceCount + 1 > static_cast<int>(UndoDelta{}.takeChanges.size())) {
    return {ErrorCode::InvalidArgument};
  }

  const int sourceSlot = freeSourceSlot();
  if (sourceSlot < 0) {
    return {ErrorCode::NoFreeSourceSlot};
  }
  int freeSlots = 0;
  for (const Take& take : takes_) {
    if (!take.active) {
      ++freeSlots;
    }
  }
  if (freeSlots + affectedCount < preservedPieceCount + 1) {
    return {ErrorCode::NoFreeTakeSlot};
  }

  std::array<Take, 8> affectedTakes{};
  int affectedIndex = 0;
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId || take.track != targetTrack) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (take.start < replaceEnd && takeEnd > startSample) {
      affectedTakes[static_cast<size_t>(affectedIndex++)] = take;
    }
  }

  UndoDelta delta;
  delta.beforeTransport = resampleBeforeTransport_;
  delta.afterClipboard = clipboard_;
  delta.beforeClipboard = clipboard_;
  delta.hasDualTapeChange = dualTape_.enabled;
  delta.beforeDualTape = resampleBeforeDualTape_;
  clearTakeSelection();

  const auto sourceOffsetForTake = [](const Take& take, int64_t tapeOffset) {
    if (take.length <= 0 || tapeOffset <= 0) {
      return int64_t{0};
    }
    return std::max<int64_t>(0,
                             std::min<int64_t>(take.sourceLength,
                                               static_cast<int64_t>(std::llround(static_cast<double>(take.sourceLength) *
                                                                                 static_cast<double>(tapeOffset) /
                                                                                 static_cast<double>(take.length)))));
  };

  int changeIndex = 0;
  for (int i = 0; i < affectedIndex; ++i) {
    const Take& original = affectedTakes[static_cast<size_t>(i)];
    Take* existing = findTake(original.id);
    if (existing == nullptr) {
      return {ErrorCode::TakeNotFound};
    }
    delta.takeChanges[static_cast<size_t>(changeIndex)] = {original.id, captureTakeState(original.id), {}};
    existing->active = false;
    existing->selected = false;
    delta.takeChanges[static_cast<size_t>(changeIndex)].after = captureTakeState(original.id);
    ++changeIndex;

    const int64_t takeEnd = original.start + original.length;
    const int64_t leftLength = std::max<int64_t>(0, startSample - original.start);
    const int64_t rightLength = std::max<int64_t>(0, takeEnd - replaceEnd);
    if (leftLength > 0) {
      const int leftSlot = freeTakeSlot();
      if (leftSlot < 0) {
        applyDeltaBefore(delta);
        return {ErrorCode::NoFreeTakeSlot};
      }
      const int leftId = nextTakeId_++;
      Take& left = takes_[static_cast<size_t>(leftSlot)];
      left = original;
      left.id = leftId;
      left.length = leftLength;
      left.sourceLength = sourceOffsetForTake(original, leftLength);
      left.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {leftId, {}, captureTakeState(leftId)};
      ++changeIndex;
    }
    if (rightLength > 0) {
      const int64_t rightSourceOffset = sourceOffsetForTake(original, replaceEnd - original.start);
      const int rightSlot = freeTakeSlot();
      if (rightSlot < 0) {
        applyDeltaBefore(delta);
        return {ErrorCode::NoFreeTakeSlot};
      }
      const int rightId = nextTakeId_++;
      Take& right = takes_[static_cast<size_t>(rightSlot)];
      right = original;
      right.id = rightId;
      right.start = replaceEnd;
      right.length = rightLength;
      right.sourceStart = original.sourceStart + rightSourceOffset;
      right.sourceLength = original.sourceLength - rightSourceOffset;
      right.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {rightId, {}, captureTakeState(rightId)};
      ++changeIndex;
    }
  }

  const int64_t sourceStartFrame = static_cast<int64_t>(sourcePoolLeft_.size());
  sourcePoolLeft_.insert(sourcePoolLeft_.end(), resampleLeft_.begin(), resampleLeft_.end());
  sourcePoolRight_.insert(sourcePoolRight_.end(), resampleRight_.begin(), resampleRight_.end());
  Source& source = sources_[static_cast<size_t>(sourceSlot)];
  source.active = true;
  source.id = nextSourceId_++;
  source.analog = makeSourceAnalogMetadata(SourceAnalogOperation::Resample,
                                           targetTrack,
                                           startSample,
                                           lengthSamples,
                                           resample_.sourceTrackMask);
  source.startFrame = sourceStartFrame;
  source.lengthFrames = lengthSamples;
  delta.sourceChanges[0] = {source.id, {}, captureSourceState(source.id)};
  delta.sourceChangeCount = 1;

  const int takeSlot = freeTakeSlot();
  if (takeSlot < 0) {
    source.active = false;
    sourcePoolLeft_.resize(static_cast<size_t>(sourceStartFrame));
    sourcePoolRight_.resize(static_cast<size_t>(sourceStartFrame));
    applyDeltaBefore(delta);
    return {ErrorCode::NoFreeTakeSlot};
  }
  const int resampledTakeId = nextTakeId_++;
  Take& resampled = takes_[static_cast<size_t>(takeSlot)];
  resampled.active = true;
  resampled.id = resampledTakeId;
  resampled.tapeId = transport_.activeTapeId;
  resampled.track = targetTrack;
  resampled.start = startSample;
  resampled.length = lengthSamples;
  resampled.sourceId = source.id;
  resampled.sourceStart = 0;
  resampled.sourceLength = lengthSamples;
  delta.takeChanges[static_cast<size_t>(changeIndex)] = {resampledTakeId, {}, captureTakeState(resampledTakeId)};
  ++changeIndex;
  delta.takeChangeCount = changeIndex;

  transport_.selectedTakeId = 0;
  transport_.activeTrack = targetTrack;
  if (resample_.targetMachineId != 0) {
    DualMachineState* targetMachine = findMachine(resample_.targetMachineId);
    if (targetMachine == nullptr) {
      return {ErrorCode::InvalidState};
    }
    targetMachine->playheadSample =
        static_cast<int64_t>(std::llround(wrapOrClampMachinePlayhead(*targetMachine, static_cast<double>(replaceEnd))));
    dualPlaybackPosition_[static_cast<size_t>(targetMachine->id == 'A' ? 0 : 1)] = static_cast<double>(targetMachine->playheadSample);
    dualTape_.activeMachineId = targetMachine->id;
  } else {
    transport_.playheadSample = std::max<int64_t>(0, std::min<int64_t>(replaceEnd, tapeLengthSamples_));
    syncPlaybackPositionToTransport();
  }

  *takeIdOut = resampledTakeId;
  delta.afterTransport = transport_;
  delta.afterDualTape = dualTape_;
  resample_ = {};
  resampleLeft_.clear();
  resampleRight_.clear();
  setTransportPhysicsBypassed(false);
  pushUndo(delta);
  return {};
}

} // namespace useless_taper
