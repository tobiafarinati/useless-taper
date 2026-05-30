#include "useless_taper_core/engine.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace useless_taper {

namespace {

constexpr int64_t kAutoFadeSamples = 64;

float clampPan(float value) {
  return std::max(-1.0f, std::min(1.0f, value));
}

std::array<float, kChannels> applyPan(float left, float right, float pan) {
  const float clamped = clampPan(pan);
  const float leftGain = clamped <= 0.0f ? 1.0f : 1.0f - clamped;
  const float rightGain = clamped >= 0.0f ? 1.0f : 1.0f + clamped;
  return {left * leftGain, right * rightGain};
}

int64_t autoFadeForLength(int64_t length) {
  if (length < 16) {
    return 0;
  }
  return std::max<int64_t>(1, std::min<int64_t>(kAutoFadeSamples, length / 4));
}

float fadeGainForOffset(int64_t offset, int64_t length, int64_t fadeIn, int64_t fadeOut) {
  float gain = 1.0f;
  if (fadeIn > 0 && offset < fadeIn) {
    gain = std::min(gain, static_cast<float>(offset) / static_cast<float>(fadeIn));
  }
  const int64_t remaining = length - 1 - offset;
  if (fadeOut > 0 && remaining < fadeOut) {
    gain = std::min(gain, static_cast<float>(remaining) / static_cast<float>(fadeOut));
  }
  return std::max(0.0f, gain);
}

double phaseWaveformUnit(PhaseWaveform waveform, double phase) {
  const double p = phase - std::floor(phase);
  switch (waveform) {
  case PhaseWaveform::Sine:
    return (1.0 - std::cos(p * 6.28318530717958647692)) * 0.5;
  case PhaseWaveform::RampUp:
    return p;
  case PhaseWaveform::RampDown:
    return 1.0 - p;
  case PhaseWaveform::Square:
    return p < 0.5 ? 0.0 : 1.0;
  case PhaseWaveform::Triangle:
  default:
    return p < 0.5 ? p * 2.0 : (1.0 - p) * 2.0;
  }
}

double phaseModValue(PhaseWaveform waveform,
                     double valueA,
                     double valueB,
                     int64_t cycleSamples,
                     double depth,
                     int64_t sampleOffset) {
  const double cycle = static_cast<double>(std::max<int64_t>(1, cycleSamples));
  const double center = (valueA + valueB) * 0.5;
  const double raw = valueA + (valueB - valueA) * phaseWaveformUnit(waveform, static_cast<double>(sampleOffset) / cycle);
  return center + (raw - center) * depth;
}

} // namespace

Result Engine::selectTake(int takeId) {
  const Take* take = findTake(takeId);
  if (take == nullptr || take->tapeId != transport_.activeTapeId) {
    return {ErrorCode::TakeNotFound};
  }
  clearPendingTakeClick();
  transport_.selectedTakeId = takeId;
  transport_.activeTrack = take->track;
  clearTakeSelection();
  Take* selected = findTake(takeId);
  if (selected != nullptr) {
    selected->selected = true;
  }
  return {};
}

Result Engine::toggleTakeSelection(int takeId) {
  Take* take = findTake(takeId);
  if (take == nullptr || take->tapeId != transport_.activeTapeId) {
    return {ErrorCode::TakeNotFound};
  }
  clearPendingTakeClick();

  take->selected = !take->selected;
  if (take->selected) {
    transport_.selectedTakeId = take->id;
    transport_.activeTrack = take->track;
    return {};
  }

  transport_.selectedTakeId = 0;
  for (const Take& existing : takes_) {
    if (existing.active && existing.tapeId == transport_.activeTapeId && existing.selected) {
      transport_.selectedTakeId = existing.id;
    }
  }
  transport_.activeTrack = take->track;
  return {};
}

Result Engine::toggleRegionUnderPlayhead() {
  const Take* take = findTakeAt(transport_.activeTrack, editPlayheadSample());
  if (take == nullptr) {
    clearPendingTakeClick();
    transport_.selectedTakeId = 0;
    clearTakeSelection();
    return {};
  }
  return toggleTakeSelection(take->id);
}

Result Engine::clickTake(int takeId) {
  Take* take = findTake(takeId);
  if (take == nullptr || take->tapeId != transport_.activeTapeId) {
    return {ErrorCode::TakeNotFound};
  }
  const bool toggleOffOnRelease = take->selected || takeId == transport_.selectedTakeId;
  pendingTakeClick_.takeId = takeId;
  pendingTakeClick_.action =
      toggleOffOnRelease ? PendingTakeClickAction::ToggleOffOnRelease : PendingTakeClickAction::None;
  if (!toggleOffOnRelease) {
    take->selected = true;
    transport_.selectedTakeId = take->id;
    transport_.activeTrack = take->track;
    if (dualTape_.enabled) {
      dualTape_.activeMachineId = take->track < 2 ? 'A' : 'B';
    }
    pendingTakeClick_ = {};
    return {};
  }
  transport_.selectedTakeId = take->id;
  transport_.activeTrack = take->track;
  if (dualTape_.enabled) {
    dualTape_.activeMachineId = take->track < 2 ? 'A' : 'B';
  }
  return {};
}

Result Engine::releaseTakeClick(int takeId, bool dragged) {
  if (!pendingTakeClick_.active() || pendingTakeClick_.takeId != takeId) {
    return {};
  }
  const bool shouldToggleOff = pendingTakeClick_.action == PendingTakeClickAction::ToggleOffOnRelease && !dragged;
  pendingTakeClick_ = {};
  if (!shouldToggleOff) {
    return {};
  }
  return toggleTakeSelection(takeId);
}

Result Engine::splitTakeAt(int takeId, int64_t splitSample, int* leftTakeIdOut, int* rightTakeIdOut) {
  if (leftTakeIdOut == nullptr || rightTakeIdOut == nullptr) {
    return {ErrorCode::InvalidArgument};
  }

  Take* take = findTake(takeId);
  if (take == nullptr || take->tapeId != transport_.activeTapeId) {
    return {ErrorCode::TakeNotFound};
  }
  if (splitSample <= take->start || splitSample >= take->start + take->length) {
    return {ErrorCode::InvalidSplit};
  }

  const int slot = freeTakeSlot();
  if (slot < 0) {
    return {ErrorCode::NoFreeTakeSlot};
  }

  const int64_t leftLength = splitSample - take->start;
  const int64_t rightLength = take->length - leftLength;
  const int64_t leftSourceLength =
      std::max<int64_t>(1, static_cast<int64_t>(std::llround(static_cast<double>(take->sourceLength) *
                                                            static_cast<double>(leftLength) /
                                                            static_cast<double>(take->length))));
  const int64_t rightSourceLength = take->sourceLength - leftSourceLength;
  if (rightSourceLength <= 0) {
    return {ErrorCode::InvalidSplit};
  }

  const int leftId = take->id;
  const int rightId = nextTakeId_++;
  const int64_t originalFadeOut = take->fadeOut;
  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.beforeClipboard = clipboard_;
  delta.takeChanges[0] = {leftId, captureTakeState(leftId), {}};
  delta.takeChanges[1] = {rightId, {}, {}};
  delta.takeChangeCount = 2;

  take->length = leftLength;
  take->sourceLength = leftSourceLength;
  take->fadeOut = std::max(take->fadeOut, autoFadeForLength(take->length));
  take->selected = false;

  Take& right = takes_[slot];
  right = *take;
  right.id = rightId;
  right.start = splitSample;
  right.length = rightLength;
  right.sourceStart = take->sourceStart + leftSourceLength;
  right.sourceLength = rightSourceLength;
  right.fadeIn = autoFadeForLength(right.length);
  right.fadeOut = originalFadeOut;
  right.selected = true;

  *leftTakeIdOut = leftId;
  *rightTakeIdOut = rightId;
  transport_.selectedTakeId = rightId;
  delta.takeChanges[0].after = captureTakeState(leftId);
  delta.takeChanges[1].after = captureTakeState(rightId);
  delta.afterTransport = transport_;
  delta.afterClipboard = clipboard_;
  pushUndo(delta);
  return {};
}

Result Engine::splitSelectedAtPlayhead(int* leftTakeIdOut, int* rightTakeIdOut) {
  return splitTakeAt(transport_.selectedTakeId, editPlayheadSample(), leftTakeIdOut, rightTakeIdOut);
}

Result Engine::splitSelectedByGrid(GridMode mode) {
  const TapeGrid& grid = grids_[static_cast<size_t>(transport_.activeTapeId)];
  if (mode == GridMode::Bar) {
    return splitSelectedByGridDivision(0);
  }
  if (mode == GridMode::Beat || (mode == GridMode::Off && grid.mode == GridMode::Beat)) {
    return splitSelectedByGridDivision(grid.beatUnit);
  }
  if (mode == GridMode::Off && grid.mode == GridMode::Bar) {
    return splitSelectedByGridDivision(0);
  }
  return {ErrorCode::InvalidState};
}

Result Engine::splitSelectedByGridDivision(int denominator) {
  const int64_t step = gridDivisionStepSamples(denominator);
  if (step <= 0) {
    return {ErrorCode::InvalidArgument};
  }

  std::vector<Take> selected;
  for (const Take& take : takes_) {
    if (take.active && take.tapeId == transport_.activeTapeId && take.selected) {
      selected.push_back(take);
    }
  }
  if (selected.empty()) {
    const Take* take = findTake(transport_.selectedTakeId);
    if (take != nullptr && take->active && take->tapeId == transport_.activeTapeId) {
      selected.push_back(*take);
    }
  }
  if (selected.empty()) {
    return {ErrorCode::TakeNotFound};
  }

  std::sort(selected.begin(), selected.end(), [](const Take& a, const Take& b) {
    if (a.start != b.start) {
      return a.start < b.start;
    }
    return a.id < b.id;
  });

  const int track = selected[0].track;
  for (const Take& take : selected) {
    if (take.track != track) {
      return {ErrorCode::InvalidArgument};
    }
  }

  int splitCount = 0;
  int affectedCount = 0;
  for (const Take& take : selected) {
    int takeSplits = 0;
    const int64_t end = take.start + take.length;
    int64_t point = ((take.start + 1 + step - 1) / step) * step;
    while (point < end) {
      ++takeSplits;
      point += step;
    }
    if (takeSplits > 0) {
      ++affectedCount;
      splitCount += takeSplits;
    }
  }
  if (splitCount <= 0) {
    return {ErrorCode::InvalidSplit};
  }
  if (affectedCount + splitCount > static_cast<int>(UndoDelta{}.takeChanges.size())) {
    return {ErrorCode::InvalidArgument};
  }
  int freeSlots = 0;
  for (const Take& take : takes_) {
    if (!take.active) {
      ++freeSlots;
    }
  }
  if (freeSlots < splitCount) {
    return {ErrorCode::NoFreeTakeSlot};
  }

  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.beforeClipboard = clipboard_;
  int changeIndex = 0;
  int lastTakeId = 0;

  for (const Take& original : selected) {
    std::vector<int64_t> boundaries;
    boundaries.push_back(original.start);
    const int64_t originalEnd = original.start + original.length;
    int64_t point = ((original.start + 1 + step - 1) / step) * step;
    while (point < originalEnd) {
      boundaries.push_back(point);
      point += step;
    }
    boundaries.push_back(originalEnd);
    if (boundaries.size() <= 2) {
      continue;
    }

    Take* take = findTake(original.id);
    if (take == nullptr || !take->active) {
      applyDeltaBefore(delta);
      return {ErrorCode::TakeNotFound};
    }

    delta.takeChanges[static_cast<size_t>(changeIndex)] = {original.id, captureTakeState(original.id), {}};
    ++changeIndex;

    for (size_t i = 0; i + 1 < boundaries.size(); ++i) {
      const int64_t segmentStart = boundaries[i];
      const int64_t segmentEnd = boundaries[i + 1];
      const int64_t segmentLength = segmentEnd - segmentStart;
      const int64_t sourceOffsetStart =
          std::max<int64_t>(0, static_cast<int64_t>(std::llround(static_cast<double>(original.sourceLength) *
                                                                static_cast<double>(segmentStart - original.start) /
                                                                static_cast<double>(original.length))));
      const int64_t sourceOffsetEnd =
          i + 2 == boundaries.size()
              ? original.sourceLength
              : std::max<int64_t>(sourceOffsetStart + 1,
                                  static_cast<int64_t>(std::llround(static_cast<double>(original.sourceLength) *
                                                                    static_cast<double>(segmentEnd - original.start) /
                                                                    static_cast<double>(original.length))));
      const int64_t sourceLength = sourceOffsetEnd - sourceOffsetStart;
      if (segmentLength <= 0 || sourceLength <= 0) {
        applyDeltaBefore(delta);
        return {ErrorCode::InvalidSplit};
      }

      Take* target = nullptr;
      int targetId = original.id;
      if (i == 0) {
        target = take;
      } else {
        const int slot = freeTakeSlot();
        if (slot < 0) {
          applyDeltaBefore(delta);
          return {ErrorCode::NoFreeTakeSlot};
        }
        targetId = nextTakeId_++;
        target = &takes_[static_cast<size_t>(slot)];
        *target = original;
        target->id = targetId;
        delta.takeChanges[static_cast<size_t>(changeIndex)] = {targetId, {}, {}};
        ++changeIndex;
      }

      target->start = segmentStart;
      target->length = segmentLength;
      target->sourceStart = original.sourceStart + sourceOffsetStart;
      target->sourceLength = sourceLength;
      target->fadeIn = i == 0 ? original.fadeIn : autoFadeForLength(segmentLength);
      target->fadeOut = i + 2 == boundaries.size() ? original.fadeOut : autoFadeForLength(segmentLength);
      target->selected = true;
      lastTakeId = targetId;
    }

    for (int i = 0; i < changeIndex; ++i) {
      if (delta.takeChanges[static_cast<size_t>(i)].after.present) {
        continue;
      }
      delta.takeChanges[static_cast<size_t>(i)].after =
          captureTakeState(delta.takeChanges[static_cast<size_t>(i)].id);
    }
  }

  delta.takeChangeCount = changeIndex;
  if (lastTakeId > 0) {
    transport_.selectedTakeId = lastTakeId;
  }
  delta.afterTransport = transport_;
  delta.afterClipboard = clipboard_;
  pushUndo(delta);
  return {};
}

Result Engine::mergeDropClipboardAtPlayhead(int* takeIdOut) {
  if (takeIdOut == nullptr) {
    return {ErrorCode::InvalidArgument};
  }
  if (!clipboard_.valid || clipboard_.length <= 0) {
    return {ErrorCode::ClipboardEmpty};
  }

  const int entryCount = clipboard_.entryCount > 0 ? clipboard_.entryCount : 1;
  if (entryCount > 8) {
    return {ErrorCode::InvalidArgument};
  }

  const int targetTrack = transport_.activeTrack;
  const int64_t playhead = editPlayheadSample();
  const int64_t replaceStart = playhead;
  const int64_t replaceLength = clipboard_.length;
  const int64_t replaceEnd = replaceStart + replaceLength;
  if (replaceEnd > tapeLengthSamples_) {
    return {ErrorCode::InvalidArgument};
  }

  int affectedCount = 0;
  int preservedPieceCount = 0;
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId || take.track != targetTrack) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (take.start >= replaceEnd || takeEnd <= replaceStart) {
      continue;
    }
    ++affectedCount;
    const int64_t leftLength = std::max<int64_t>(0, std::min(takeEnd, replaceStart) - take.start);
    const int64_t rightLength = std::max<int64_t>(0, takeEnd - std::max(take.start, replaceEnd));
    if (leftLength > 0) {
      ++preservedPieceCount;
    }
    if (rightLength > 0) {
      ++preservedPieceCount;
    }
  }
  if (affectedCount + preservedPieceCount + 1 > 8) {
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
    if (take.start >= replaceEnd || takeEnd <= replaceStart) {
      continue;
    }
    affectedTakes[static_cast<size_t>(affectedIndex++)] = take;
  }

  StereoBuffer existingAudio = renderTrack(targetTrack, replaceStart, replaceLength);
  std::vector<float> renderedLeft = existingAudio.left;
  std::vector<float> renderedRight = existingAudio.right;
  for (int i = 0; i < entryCount; ++i) {
    const auto& entry = clipboard_.entryCount > 0 ? clipboard_.entries[static_cast<size_t>(i)] : clipboard_.entries[0];
    const int64_t entryOffset = clipboard_.entryCount > 0 ? entry.offset : 0;
    const int64_t entryLength = clipboard_.entryCount > 0 ? entry.length : clipboard_.length;
    const Source* source = findSource(clipboard_.entryCount > 0 ? entry.sourceId : clipboard_.sourceId);
    if (source == nullptr || entryLength <= 0) {
      return {ErrorCode::SourceNotFound};
    }
    for (int64_t frame = 0; frame < entryLength; ++frame) {
      const int64_t outFrame = entryOffset + frame;
      if (outFrame < 0 || outFrame >= replaceLength) {
        continue;
      }
      const double sourceRatio = static_cast<double>(entry.sourceLength) / static_cast<double>(entryLength);
      const double sourcePosition = static_cast<double>(entry.sourceStart) + static_cast<double>(frame) * sourceRatio;
      const int64_t sourceFrame0 = source->startFrame + static_cast<int64_t>(std::floor(sourcePosition));
      const int64_t sourceFrame1 = sourceFrame0 + 1;
      if (sourceFrame0 < source->startFrame || sourceFrame0 >= source->startFrame + source->lengthFrames) {
        continue;
      }
      const double frac = sourcePosition - std::floor(sourcePosition);
      const bool canInterpolate = sourceFrame1 < source->startFrame + source->lengthFrames;
      const float left0 = sourcePoolLeft_[sourceFrame0];
      const float right0 = sourcePoolRight_[sourceFrame0];
      const float left1 = canInterpolate ? sourcePoolLeft_[sourceFrame1] : left0;
      const float right1 = canInterpolate ? sourcePoolRight_[sourceFrame1] : right0;
      const float fadeGain = fadeGainForOffset(frame, entryLength, entry.fadeIn, entry.fadeOut);
      const float left = (left0 + static_cast<float>((left1 - left0) * frac)) * fadeGain * entry.gain;
      const float right = (right0 + static_cast<float>((right1 - right0) * frac)) * fadeGain * entry.gain;
      const auto panned = applyPan(left, right, entry.pan);
      renderedLeft[static_cast<size_t>(outFrame)] += panned[0];
      renderedRight[static_cast<size_t>(outFrame)] += panned[1];
    }
  }

  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.beforeClipboard = clipboard_;
  delta.afterClipboard = clipboard_;
  clearTakeSelection();
  int changeIndex = 0;
  const auto sourceOffsetFor = [](const Take& t, int64_t tapeOffset) {
    if (t.length <= 0 || tapeOffset <= 0) {
      return int64_t{0};
    }
    return std::max<int64_t>(0,
                             std::min<int64_t>(t.sourceLength,
                                               static_cast<int64_t>(std::llround(static_cast<double>(t.sourceLength) *
                                                                                 static_cast<double>(tapeOffset) /
                                                                                 static_cast<double>(t.length)))));
  };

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
    const int64_t cutStart = std::max(original.start, replaceStart);
    const int64_t cutEnd = std::min(takeEnd, replaceEnd);
    const int64_t leftLength = cutStart - original.start;
    const int64_t rightLength = takeEnd - cutEnd;

    if (leftLength > 0) {
      const int leftSlot = freeTakeSlot();
      if (leftSlot < 0) {
        return {ErrorCode::NoFreeTakeSlot};
      }
      const int leftId = nextTakeId_++;
      Take& left = takes_[static_cast<size_t>(leftSlot)];
      left = original;
      left.id = leftId;
      left.length = leftLength;
      left.sourceLength = sourceOffsetFor(original, leftLength);
      left.fadeOut = std::max(left.fadeOut, autoFadeForLength(left.length));
      left.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {leftId, {}, captureTakeState(leftId)};
      ++changeIndex;
    }

    if (rightLength > 0) {
      const int64_t rightSourceOffset = sourceOffsetFor(original, cutEnd - original.start);
      const int rightSlot = freeTakeSlot();
      if (rightSlot < 0) {
        return {ErrorCode::NoFreeTakeSlot};
      }
      const int rightId = nextTakeId_++;
      Take& right = takes_[static_cast<size_t>(rightSlot)];
      right = original;
      right.id = rightId;
      right.start = cutEnd;
      right.length = rightLength;
      right.sourceStart = original.sourceStart + rightSourceOffset;
      right.sourceLength = original.sourceLength - rightSourceOffset;
      right.fadeIn = std::max(right.fadeIn, autoFadeForLength(right.length));
      right.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {rightId, {}, captureTakeState(rightId)};
      ++changeIndex;
    }
  }

  const int64_t sourceStartFrame = static_cast<int64_t>(sourcePoolLeft_.size());
  sourcePoolLeft_.insert(sourcePoolLeft_.end(), renderedLeft.begin(), renderedLeft.end());
  sourcePoolRight_.insert(sourcePoolRight_.end(), renderedRight.begin(), renderedRight.end());
  Source& source = sources_[sourceSlot];
  source.active = true;
  source.id = nextSourceId_++;
  source.analog = makeSourceAnalogMetadata(SourceAnalogOperation::RenderEdit,
                                           targetTrack,
                                           replaceStart,
                                           replaceLength,
                                           static_cast<uint8_t>(1u << targetTrack));
  source.startFrame = sourceStartFrame;
  source.lengthFrames = replaceLength;
  delta.sourceChanges[0] = {source.id, {}, captureSourceState(source.id)};
  delta.sourceChangeCount = 1;

  const int takeSlot = freeTakeSlot();
  if (takeSlot < 0) {
    return {ErrorCode::NoFreeTakeSlot};
  }
  const int mergedTakeId = nextTakeId_++;
  Take& merged = takes_[static_cast<size_t>(takeSlot)];
  merged.active = true;
  merged.id = mergedTakeId;
  merged.tapeId = transport_.activeTapeId;
  merged.track = targetTrack;
  merged.start = replaceStart;
  merged.length = replaceLength;
  merged.sourceId = source.id;
  merged.sourceStart = 0;
  merged.sourceLength = replaceLength;
  merged.fadeIn = autoFadeForLength(replaceLength);
  merged.fadeOut = autoFadeForLength(replaceLength);
  merged.selected = true;

  delta.takeChanges[static_cast<size_t>(changeIndex)] = {mergedTakeId, {}, captureTakeState(mergedTakeId)};
  ++changeIndex;
  delta.takeChangeCount = changeIndex;

  *takeIdOut = mergedTakeId;
  transport_.selectedTakeId = mergedTakeId;
  transport_.activeTrack = targetTrack;
  setEditPlayheadSample(playhead + replaceLength);
  delta.afterTransport = transport_;
  pushUndo(delta);
  return {};
}

Result Engine::liftSelectedTake() {
  std::vector<Take*> selected;
  for (Take& candidate : takes_) {
    if (candidate.active && candidate.tapeId == transport_.activeTapeId && candidate.selected) {
      selected.push_back(&candidate);
    }
  }

  if (selected.empty()) {
    Take* take = findTake(transport_.selectedTakeId);
    if (take != nullptr && take->tapeId == transport_.activeTapeId) {
      selected.push_back(take);
    }
  }

  if (selected.empty()) {
    return {ErrorCode::TakeNotFound};
  }
  if (selected.size() > 8) {
    return {ErrorCode::InvalidArgument};
  }

  std::sort(selected.begin(), selected.end(), [](const Take* a, const Take* b) {
    if (a->start != b->start) {
      return a->start < b->start;
    }
    return a->id < b->id;
  });

  const int64_t baseStart = selected[0]->start;
  int64_t end = selected[0]->start + selected[0]->length;
  for (const Take* take : selected) {
    end = std::max(end, take->start + take->length);
  }

  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.beforeClipboard = clipboard_;
  for (size_t i = 0; i < selected.size(); ++i) {
    delta.takeChanges[i] = {selected[i]->id, captureTakeState(selected[i]->id), {}};
  }
  delta.takeChangeCount = static_cast<int>(selected.size());

  clipboard_.valid = true;
  clipboard_.track = selected[0]->track;
  clipboard_.length = end - baseStart;
  clipboard_.entryCount = static_cast<int>(selected.size());
  for (size_t i = 0; i < selected.size(); ++i) {
    const Take* take = selected[i];
    clipboard_.entries[i] = {take->start - baseStart,
                             take->length,
                             take->sourceId,
                             take->sourceStart,
                             take->sourceLength,
                             take->gain,
                             take->pan,
                             take->fadeIn,
                             take->fadeOut};
  }
  const Take* first = selected[0];
  clipboard_.sourceId = first->sourceId;
  clipboard_.sourceStart = first->sourceStart;
  clipboard_.sourceLength = first->sourceLength;
  clipboard_.gain = first->gain;
  clipboard_.pan = first->pan;
  clipboard_.fadeIn = first->fadeIn;
  clipboard_.fadeOut = first->fadeOut;

  for (Take* take : selected) {
    take->active = false;
    take->selected = false;
  }
  transport_.selectedTakeId = 0;
  for (size_t i = 0; i < selected.size(); ++i) {
    delta.takeChanges[i].after = captureTakeState(delta.takeChanges[i].id);
  }
  delta.afterTransport = transport_;
  delta.afterClipboard = clipboard_;
  pushUndo(delta);
  return {};
}

Result Engine::dropClipboardAtPlayhead(int* takeIdOut) {
  if (takeIdOut == nullptr) {
    return {ErrorCode::InvalidArgument};
  }
  if (!clipboard_.valid || clipboard_.length <= 0) {
    return {ErrorCode::ClipboardEmpty};
  }
  const int entryCount = clipboard_.entryCount > 0 ? clipboard_.entryCount : 1;
  if (entryCount > 8) {
    return {ErrorCode::InvalidArgument};
  }

  const int targetTrack = transport_.activeTrack;
  const int64_t playhead = editPlayheadSample();
  const int64_t replaceStart = playhead;
  const int64_t replaceLength = clipboard_.length;
  const int64_t replaceEnd = replaceStart + replaceLength;
  if (replaceEnd > tapeLengthSamples_) {
    return {ErrorCode::InvalidArgument};
  }

  int affectedCount = 0;
  int preservedPieceCount = 0;
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId || take.track != targetTrack) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (take.start >= replaceEnd || takeEnd <= replaceStart) {
      continue;
    }
    ++affectedCount;
    const int64_t leftLength = std::max<int64_t>(0, std::min(takeEnd, replaceStart) - take.start);
    const int64_t rightLength = std::max<int64_t>(0, takeEnd - std::max(take.start, replaceEnd));
    if (leftLength > 0) {
      ++preservedPieceCount;
    }
    if (rightLength > 0) {
      ++preservedPieceCount;
    }
  }
  if (affectedCount + preservedPieceCount + entryCount > static_cast<int>(UndoDelta{}.takeChanges.size())) {
    return {ErrorCode::InvalidArgument};
  }

  for (int i = 0; i < entryCount; ++i) {
    const auto& entry = clipboard_.entryCount > 0 ? clipboard_.entries[static_cast<size_t>(i)] : clipboard_.entries[0];
    const int sourceId = clipboard_.entryCount > 0 ? entry.sourceId : clipboard_.sourceId;
    const int64_t entryOffset = clipboard_.entryCount > 0 ? entry.offset : 0;
    const int64_t entryLength = clipboard_.entryCount > 0 ? entry.length : clipboard_.length;
    const int64_t sourceStart = clipboard_.entryCount > 0 ? entry.sourceStart : clipboard_.sourceStart;
    const int64_t sourceLength = clipboard_.entryCount > 0 ? entry.sourceLength : clipboard_.sourceLength;
    const Source* source = findSource(sourceId);
    if (source == nullptr) {
      return {ErrorCode::SourceNotFound};
    }
    if (entryOffset < 0 || entryOffset + entryLength > replaceLength || entryLength <= 0 || sourceStart < 0 ||
        sourceLength <= 0 || sourceStart + sourceLength > source->lengthFrames) {
      return {ErrorCode::InvalidArgument};
    }
  }

  int freeSlots = 0;
  for (const Take& take : takes_) {
    if (!take.active) {
      ++freeSlots;
    }
  }
  if (freeSlots + affectedCount < preservedPieceCount + entryCount) {
    return {ErrorCode::NoFreeTakeSlot};
  }

  std::array<Take, 8> affectedTakes{};
  int affectedIndex = 0;
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId || take.track != targetTrack) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (take.start >= replaceEnd || takeEnd <= replaceStart) {
      continue;
    }
    affectedTakes[static_cast<size_t>(affectedIndex++)] = take;
  }

  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.afterClipboard = clipboard_;
  delta.beforeClipboard = clipboard_;
  clearTakeSelection();
  int changeIndex = 0;
  const auto sourceOffsetFor = [](const Take& t, int64_t tapeOffset) {
    if (t.length <= 0 || tapeOffset <= 0) {
      return int64_t{0};
    }
    return std::max<int64_t>(0,
                             std::min<int64_t>(t.sourceLength,
                                               static_cast<int64_t>(std::llround(static_cast<double>(t.sourceLength) *
                                                                                 static_cast<double>(tapeOffset) /
                                                                                 static_cast<double>(t.length)))));
  };

  for (int i = 0; i < affectedIndex; ++i) {
    const Take& original = affectedTakes[static_cast<size_t>(i)];
    Take* existing = findTake(original.id);
    if (existing == nullptr) {
      return {ErrorCode::TakeNotFound};
    }
    const int originalId = original.id;
    delta.takeChanges[static_cast<size_t>(changeIndex)] = {originalId, captureTakeState(originalId), {}};
    existing->active = false;
    existing->selected = false;
    delta.takeChanges[static_cast<size_t>(changeIndex)].after = captureTakeState(originalId);
    ++changeIndex;

    const int64_t takeEnd = original.start + original.length;
    const int64_t cutStart = std::max(original.start, replaceStart);
    const int64_t cutEnd = std::min(takeEnd, replaceEnd);
    const int64_t leftLength = cutStart - original.start;
    const int64_t rightLength = takeEnd - cutEnd;

    if (leftLength > 0) {
      const int leftSlot = freeTakeSlot();
      if (leftSlot < 0) {
        return {ErrorCode::NoFreeTakeSlot};
      }
      const int leftId = nextTakeId_++;
      Take& left = takes_[static_cast<size_t>(leftSlot)];
      left = original;
      left.id = leftId;
      left.length = leftLength;
      left.sourceLength = sourceOffsetFor(original, leftLength);
      left.fadeOut = std::max(left.fadeOut, autoFadeForLength(left.length));
      left.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {leftId, {}, captureTakeState(leftId)};
      ++changeIndex;
    }

    if (rightLength > 0) {
      const int64_t rightSourceOffset = sourceOffsetFor(original, cutEnd - original.start);
      const int rightSlot = freeTakeSlot();
      if (rightSlot < 0) {
        return {ErrorCode::NoFreeTakeSlot};
      }
      const int rightId = nextTakeId_++;
      Take& right = takes_[static_cast<size_t>(rightSlot)];
      right = original;
      right.id = rightId;
      right.start = cutEnd;
      right.length = rightLength;
      right.sourceStart = original.sourceStart + rightSourceOffset;
      right.sourceLength = original.sourceLength - rightSourceOffset;
      right.fadeIn = std::max(right.fadeIn, autoFadeForLength(right.length));
      right.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {rightId, {}, captureTakeState(rightId)};
      ++changeIndex;
    }
  }

  int firstDroppedTakeId = 0;
  for (int i = 0; i < entryCount; ++i) {
    const auto& entry = clipboard_.entryCount > 0 ? clipboard_.entries[static_cast<size_t>(i)] : clipboard_.entries[0];
    const int64_t entryOffset = clipboard_.entryCount > 0 ? entry.offset : 0;
    const int64_t entryLength = clipboard_.entryCount > 0 ? entry.length : clipboard_.length;
    const int sourceId = clipboard_.entryCount > 0 ? entry.sourceId : clipboard_.sourceId;
    const int64_t sourceStart = clipboard_.entryCount > 0 ? entry.sourceStart : clipboard_.sourceStart;
    const int64_t sourceLength = clipboard_.entryCount > 0 ? entry.sourceLength : clipboard_.sourceLength;
    const float gain = clipboard_.entryCount > 0 ? entry.gain : clipboard_.gain;
    const float pan = clipboard_.entryCount > 0 ? entry.pan : clipboard_.pan;
    const int64_t fadeIn = clipboard_.entryCount > 0 ? entry.fadeIn : clipboard_.fadeIn;
    const int64_t fadeOut = clipboard_.entryCount > 0 ? entry.fadeOut : clipboard_.fadeOut;

    const int takeSlot = freeTakeSlot();
    if (takeSlot < 0) {
      return {ErrorCode::NoFreeTakeSlot};
    }
    const int droppedTakeId = nextTakeId_++;
    Take& dropped = takes_[static_cast<size_t>(takeSlot)];
    dropped.active = true;
    dropped.id = droppedTakeId;
    dropped.tapeId = transport_.activeTapeId;
    dropped.track = targetTrack;
    dropped.start = replaceStart + entryOffset;
    dropped.length = entryLength;
    dropped.sourceId = sourceId;
    dropped.sourceStart = sourceStart;
    dropped.sourceLength = sourceLength;
    dropped.gain = gain;
    dropped.pan = pan;
    dropped.fadeIn = fadeIn;
    dropped.fadeOut = fadeOut;
    dropped.selected = true;

    if (firstDroppedTakeId == 0) {
      firstDroppedTakeId = droppedTakeId;
    }
    delta.takeChanges[static_cast<size_t>(changeIndex)] = {droppedTakeId, {}, captureTakeState(droppedTakeId)};
    ++changeIndex;
  }
  delta.takeChangeCount = changeIndex;

  *takeIdOut = firstDroppedTakeId;
  transport_.selectedTakeId = firstDroppedTakeId;
  transport_.activeTrack = targetTrack;
  setEditPlayheadSample(playhead + replaceLength);
  delta.afterTransport = transport_;
  pushUndo(delta);
  return {};
}

Result Engine::importAudioToTrack(const StereoBuffer& audio,
                                  int track,
                                  int64_t startSample,
                                  bool replaceOverlap,
                                  int* takeIdOut) {
  if (track < 0 || track >= kTracks || startSample < 0 || takeIdOut == nullptr || audio.left.empty() ||
      audio.left.size() != audio.right.size()) {
    return {ErrorCode::InvalidArgument};
  }

  const int64_t lengthSamples = static_cast<int64_t>(audio.left.size());
  const int64_t replaceEnd = startSample + lengthSamples;
  if (replaceEnd > tapeLengthSamples_) {
    return {ErrorCode::InvalidArgument};
  }

  int affectedCount = 0;
  int preservedPieceCount = 0;
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId || take.track != track) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (take.start >= replaceEnd || takeEnd <= startSample) {
      continue;
    }
    if (!replaceOverlap) {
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

  std::vector<Take> affectedTakes;
  affectedTakes.reserve(static_cast<size_t>(affectedCount));
  if (replaceOverlap) {
    for (const Take& take : takes_) {
      if (!take.active || take.tapeId != transport_.activeTapeId || take.track != track) {
        continue;
      }
      const int64_t takeEnd = take.start + take.length;
      if (take.start < replaceEnd && takeEnd > startSample) {
        affectedTakes.push_back(take);
      }
    }
  }

  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.beforeClipboard = clipboard_;
  delta.afterClipboard = clipboard_;
  clearTakeSelection();

  const auto sourceOffsetFor = [](const Take& t, int64_t tapeOffset) {
    if (t.length <= 0 || tapeOffset <= 0) {
      return int64_t{0};
    }
    return std::max<int64_t>(0,
                             std::min<int64_t>(t.sourceLength,
                                               static_cast<int64_t>(std::llround(static_cast<double>(t.sourceLength) *
                                                                                 static_cast<double>(tapeOffset) /
                                                                                 static_cast<double>(t.length)))));
  };

  int changeIndex = 0;
  for (const Take& original : affectedTakes) {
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
      left.sourceLength = sourceOffsetFor(original, leftLength);
      left.fadeOut = std::max(left.fadeOut, autoFadeForLength(left.length));
      left.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {leftId, {}, captureTakeState(leftId)};
      ++changeIndex;
    }

    if (rightLength > 0) {
      const int64_t rightSourceOffset = sourceOffsetFor(original, replaceEnd - original.start);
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
      right.fadeIn = std::max(right.fadeIn, autoFadeForLength(right.length));
      right.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {rightId, {}, captureTakeState(rightId)};
      ++changeIndex;
    }
  }

  const int64_t sourceStartFrame = static_cast<int64_t>(sourcePoolLeft_.size());
  sourcePoolLeft_.insert(sourcePoolLeft_.end(), audio.left.begin(), audio.left.end());
  sourcePoolRight_.insert(sourcePoolRight_.end(), audio.right.begin(), audio.right.end());
  Source& source = sources_[static_cast<size_t>(sourceSlot)];
  source.active = true;
  source.id = nextSourceId_++;
  source.analog = makeSourceAnalogMetadata(SourceAnalogOperation::Import,
                                           track,
                                           startSample,
                                           lengthSamples,
                                           0);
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
  const int importedTakeId = nextTakeId_++;
  Take& imported = takes_[static_cast<size_t>(takeSlot)];
  imported.active = true;
  imported.id = importedTakeId;
  imported.tapeId = transport_.activeTapeId;
  imported.track = track;
  imported.start = startSample;
  imported.length = lengthSamples;
  imported.sourceId = source.id;
  imported.sourceStart = 0;
  imported.sourceLength = lengthSamples;
  imported.fadeIn = autoFadeForLength(lengthSamples);
  imported.fadeOut = autoFadeForLength(lengthSamples);
  delta.takeChanges[static_cast<size_t>(changeIndex)] = {importedTakeId, {}, captureTakeState(importedTakeId)};
  ++changeIndex;
  delta.takeChangeCount = changeIndex;

  *takeIdOut = importedTakeId;
  transport_.selectedTakeId = 0;
  transport_.activeTrack = track;
  transport_.playheadSample = replaceEnd;
  delta.afterTransport = transport_;
  pushUndo(delta);
  return {};
}

Result Engine::bounceToTrack(int targetTrack,
                             uint8_t sourceTrackMask,
                             int64_t startSample,
                             int64_t lengthSamples,
                             int* takeIdOut) {
  if (targetTrack < 0 || targetTrack >= kTracks || startSample < 0 || lengthSamples <= 0 || takeIdOut == nullptr) {
    return {ErrorCode::InvalidArgument};
  }
  if (startSample + lengthSamples > tapeLengthSamples_) {
    return {ErrorCode::InvalidArgument};
  }
  if ((sourceTrackMask & static_cast<uint8_t>(0x0f)) == 0) {
    return {ErrorCode::InvalidArgument};
  }

  int affectedCount = 0;
  int preservedPieceCount = 0;
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId || take.track != targetTrack) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (take.start >= startSample + lengthSamples || takeEnd <= startSample) {
      continue;
    }
    ++affectedCount;
    if (take.start < startSample) {
      ++preservedPieceCount;
    }
    if (takeEnd > startSample + lengthSamples) {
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
    if (take.start < startSample + lengthSamples && takeEnd > startSample) {
      affectedTakes[static_cast<size_t>(affectedIndex++)] = take;
    }
  }

  const StereoBuffer rendered = [&]() {
    StereoBuffer output;
    output.left.resize(static_cast<size_t>(lengthSamples), 0.0f);
    output.right.resize(static_cast<size_t>(lengthSamples), 0.0f);
    for (int64_t i = 0; i < lengthSamples; ++i) {
      const auto sample = readMixAtFromTracks(static_cast<double>(startSample + i), sourceTrackMask);
      output.left[static_cast<size_t>(i)] = sample[0];
      output.right[static_cast<size_t>(i)] = sample[1];
    }
    return output;
  }();

  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.beforeClipboard = clipboard_;
  delta.afterClipboard = clipboard_;
  clearTakeSelection();

  const auto sourceOffsetFor = [](const Take& t, int64_t tapeOffset) {
    if (t.length <= 0 || tapeOffset <= 0) {
      return int64_t{0};
    }
    return std::max<int64_t>(0,
                             std::min<int64_t>(t.sourceLength,
                                               static_cast<int64_t>(std::llround(static_cast<double>(t.sourceLength) *
                                                                                 static_cast<double>(tapeOffset) /
                                                                                 static_cast<double>(t.length)))));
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

    const int64_t replaceEnd = startSample + lengthSamples;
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
      left.sourceLength = sourceOffsetFor(original, leftLength);
      left.fadeOut = std::max(left.fadeOut, autoFadeForLength(left.length));
      left.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {leftId, {}, captureTakeState(leftId)};
      ++changeIndex;
    }

    if (rightLength > 0) {
      const int64_t rightSourceOffset = sourceOffsetFor(original, replaceEnd - original.start);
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
      right.fadeIn = std::max(right.fadeIn, autoFadeForLength(right.length));
      right.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {rightId, {}, captureTakeState(rightId)};
      ++changeIndex;
    }
  }

  const int64_t sourceStartFrame = static_cast<int64_t>(sourcePoolLeft_.size());
  sourcePoolLeft_.insert(sourcePoolLeft_.end(), rendered.left.begin(), rendered.left.end());
  sourcePoolRight_.insert(sourcePoolRight_.end(), rendered.right.begin(), rendered.right.end());
  Source& source = sources_[static_cast<size_t>(sourceSlot)];
  source.active = true;
  source.id = nextSourceId_++;
  source.analog = makeSourceAnalogMetadata(SourceAnalogOperation::Bounce,
                                           targetTrack,
                                           startSample,
                                           lengthSamples,
                                           sourceTrackMask);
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
  const int bouncedTakeId = nextTakeId_++;
  Take& bounced = takes_[static_cast<size_t>(takeSlot)];
  bounced.active = true;
  bounced.id = bouncedTakeId;
  bounced.tapeId = transport_.activeTapeId;
  bounced.track = targetTrack;
  bounced.start = startSample;
  bounced.length = lengthSamples;
  bounced.sourceId = source.id;
  bounced.sourceStart = 0;
  bounced.sourceLength = lengthSamples;
  bounced.fadeIn = autoFadeForLength(lengthSamples);
  bounced.fadeOut = autoFadeForLength(lengthSamples);
  delta.takeChanges[static_cast<size_t>(changeIndex)] = {bouncedTakeId, {}, captureTakeState(bouncedTakeId)};
  ++changeIndex;
  delta.takeChangeCount = changeIndex;

  *takeIdOut = bouncedTakeId;
  transport_.selectedTakeId = 0;
  transport_.activeTrack = targetTrack;
  transport_.playheadSample = startSample + lengthSamples;
  delta.afterTransport = transport_;
  pushUndo(delta);
  return {};
}

Result Engine::phasePrint(char sourceMachineId,
                          char destinationMachineId,
                          int destinationTrack,
                          int64_t startSample,
                          int64_t sourceStartSample,
                          int64_t lengthSamples,
                          PhaseWaveform waveform,
                          double valueAMs,
                          double valueBMs,
                          int64_t cycleSamples,
                          double depth,
                          PhasePrintTarget target,
                          int* takeIdOut) {
  if (!dualTape_.enabled || takeIdOut == nullptr || startSample < 0 || lengthSamples <= 0 || cycleSamples <= 0 ||
      !std::isfinite(valueAMs) || !std::isfinite(valueBMs) || !std::isfinite(depth)) {
    return {ErrorCode::InvalidArgument};
  }
  if (startSample + lengthSamples > tapeLengthSamples_) {
    return {ErrorCode::InvalidArgument};
  }
  const DualMachineState* sourceMachine = findMachine(sourceMachineId);
  DualMachineState* destinationMachine = findMachine(destinationMachineId);
  if (sourceMachine == nullptr || destinationMachine == nullptr || sourceMachine->id == destinationMachine->id) {
    return {ErrorCode::InvalidArgument};
  }
  if (destinationTrack < 0 || destinationTrack >= kTracks ||
      (destinationTrack != destinationMachine->tracks[0] && destinationTrack != destinationMachine->tracks[1])) {
    return {ErrorCode::InvalidArgument};
  }

  int affectedCount = 0;
  int preservedPieceCount = 0;
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId || take.track != destinationTrack) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (take.start >= startSample + lengthSamples || takeEnd <= startSample) {
      continue;
    }
    ++affectedCount;
    if (take.start < startSample) {
      ++preservedPieceCount;
    }
    if (takeEnd > startSample + lengthSamples) {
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

  std::vector<Take> affectedTakes;
  affectedTakes.reserve(static_cast<size_t>(affectedCount));
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId || take.track != destinationTrack) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (take.start < startSample + lengthSamples && takeEnd > startSample) {
      affectedTakes.push_back(take);
    }
  }

  const double valueASamples = (valueAMs * static_cast<double>(sampleRate_)) / 1000.0;
  const double valueBSamples = (valueBMs * static_cast<double>(sampleRate_)) / 1000.0;
  const double clampedDepth = std::max(0.0, std::min(1.0, depth));
  double speedReadSample = static_cast<double>(sourceStartSample);
  StereoBuffer rendered;
  rendered.left.resize(static_cast<size_t>(lengthSamples), 0.0f);
  rendered.right.resize(static_cast<size_t>(lengthSamples), 0.0f);
  for (int64_t i = 0; i < lengthSamples; ++i) {
    double readSample = speedReadSample;
    if (target == PhasePrintTarget::ReadOffset) {
      const double offset = phaseModValue(waveform, valueASamples, valueBSamples, cycleSamples, clampedDepth, i);
      readSample = static_cast<double>(sourceStartSample) +
                   static_cast<double>(i) * sourceMachine->speed * static_cast<double>(sourceMachine->direction) +
                   offset;
    }
    const auto sample = readMachineAt(sourceMachine->id, readSample);
    rendered.left[static_cast<size_t>(i)] = sample[0];
    rendered.right[static_cast<size_t>(i)] = sample[1];
    if (target == PhasePrintTarget::ReadSpeed) {
      const double speedMod = std::max(0.01, std::min(8.0, phaseModValue(waveform, valueAMs, valueBMs, cycleSamples, clampedDepth, i)));
      speedReadSample += sourceMachine->speed * static_cast<double>(sourceMachine->direction) * speedMod;
    }
  }

  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.beforeClipboard = clipboard_;
  delta.afterClipboard = clipboard_;
  delta.hasDualTapeChange = true;
  delta.beforeDualTape = dualTape_;
  clearTakeSelection();

  const auto sourceOffsetFor = [](const Take& t, int64_t tapeOffset) {
    if (t.length <= 0 || tapeOffset <= 0) {
      return int64_t{0};
    }
    return std::max<int64_t>(0,
                             std::min<int64_t>(t.sourceLength,
                                               static_cast<int64_t>(std::llround(static_cast<double>(t.sourceLength) *
                                                                                 static_cast<double>(tapeOffset) /
                                                                                 static_cast<double>(t.length)))));
  };

  int changeIndex = 0;
  for (const Take& original : affectedTakes) {
    Take* existing = findTake(original.id);
    if (existing == nullptr) {
      return {ErrorCode::TakeNotFound};
    }
    delta.takeChanges[static_cast<size_t>(changeIndex)] = {original.id, captureTakeState(original.id), {}};
    existing->active = false;
    existing->selected = false;
    delta.takeChanges[static_cast<size_t>(changeIndex)].after = captureTakeState(original.id);
    ++changeIndex;

    const int64_t replaceEnd = startSample + lengthSamples;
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
      left.sourceLength = sourceOffsetFor(original, leftLength);
      left.fadeOut = std::max(left.fadeOut, autoFadeForLength(left.length));
      left.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {leftId, {}, captureTakeState(leftId)};
      ++changeIndex;
    }

    if (rightLength > 0) {
      const int64_t rightSourceOffset = sourceOffsetFor(original, replaceEnd - original.start);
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
      right.fadeIn = std::max(right.fadeIn, autoFadeForLength(right.length));
      right.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {rightId, {}, captureTakeState(rightId)};
      ++changeIndex;
    }
  }

  const int64_t sourceStartFrame = static_cast<int64_t>(sourcePoolLeft_.size());
  sourcePoolLeft_.insert(sourcePoolLeft_.end(), rendered.left.begin(), rendered.left.end());
  sourcePoolRight_.insert(sourcePoolRight_.end(), rendered.right.begin(), rendered.right.end());
  Source& source = sources_[static_cast<size_t>(sourceSlot)];
  source.active = true;
  source.id = nextSourceId_++;
  source.analog = makeSourceAnalogMetadata(SourceAnalogOperation::RenderEdit,
                                           destinationTrack,
                                           startSample,
                                           lengthSamples,
                                           static_cast<uint8_t>(1u << sourceMachine->tracks[0]) |
                                               static_cast<uint8_t>(1u << sourceMachine->tracks[1]));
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
  const int printedTakeId = nextTakeId_++;
  Take& printed = takes_[static_cast<size_t>(takeSlot)];
  printed.active = true;
  printed.id = printedTakeId;
  printed.tapeId = transport_.activeTapeId;
  printed.track = destinationTrack;
  printed.start = startSample;
  printed.length = lengthSamples;
  printed.sourceId = source.id;
  printed.sourceStart = 0;
  printed.sourceLength = lengthSamples;
  printed.fadeIn = autoFadeForLength(lengthSamples);
  printed.fadeOut = autoFadeForLength(lengthSamples);
  delta.takeChanges[static_cast<size_t>(changeIndex)] = {printedTakeId, {}, captureTakeState(printedTakeId)};
  ++changeIndex;
  delta.takeChangeCount = changeIndex;

  *takeIdOut = printedTakeId;
  transport_.selectedTakeId = 0;
  transport_.activeTrack = destinationTrack;
  destinationMachine->playheadSample = static_cast<int64_t>(std::llround(wrapOrClampMachinePlayhead(*destinationMachine, static_cast<double>(startSample + lengthSamples))));
  dualPlaybackPosition_[static_cast<size_t>(destinationMachine->id == 'A' ? 0 : 1)] =
      static_cast<double>(destinationMachine->playheadSample);
  dualTape_.activeMachineId = destinationMachine->id;
  delta.afterTransport = transport_;
  delta.afterDualTape = dualTape_;
  pushUndo(delta);
  return {};
}

double Engine::phasePrintPreviewModValue(const PhasePrintPreviewState& preview, int64_t sampleOffset) const {
  return phaseModValue(preview.waveform,
                       preview.valueA,
                       preview.valueB,
                       std::max<int64_t>(1, preview.cycleSamples),
                       std::max(0.0, std::min(1.0, preview.depth)),
                       sampleOffset);
}

double Engine::phasePrintPreviewReadSample(const PhasePrintPreviewState& preview, int64_t elapsedSamples) const {
  const DualMachineState* sourceMachine = findMachine(preview.sourceMachineId);
  if (sourceMachine == nullptr) {
    return static_cast<double>(preview.sourceStartSample);
  }
  if (preview.target == PhasePrintTarget::ReadOffset) {
    const double offset = phasePrintPreviewModValue(preview, elapsedSamples);
    return static_cast<double>(preview.sourceStartSample) +
           static_cast<double>(elapsedSamples) * sourceMachine->speed * static_cast<double>(sourceMachine->direction) + offset;
  }
  double readSample = static_cast<double>(preview.sourceStartSample);
  constexpr int64_t kMaxPreviewIntegrationSteps = 512;
  const int64_t steps = std::max<int64_t>(1, std::min<int64_t>(kMaxPreviewIntegrationSteps, elapsedSamples));
  int64_t previous = 0;
  for (int64_t step = 1; step <= steps; ++step) {
    const int64_t current = static_cast<int64_t>(std::llround(static_cast<double>(elapsedSamples) * static_cast<double>(step) /
                                                             static_cast<double>(steps)));
    const int64_t mid = previous + std::max<int64_t>(0, current - previous) / 2;
    const double speedMod = std::max(0.01, std::min(8.0, phasePrintPreviewModValue(preview, mid)));
    readSample += static_cast<double>(current - previous) * sourceMachine->speed *
                  static_cast<double>(sourceMachine->direction) * speedMod;
    previous = current;
  }
  return readSample;
}

void Engine::refreshPhasePrintPreviewHeads() {
  if (!phasePrintPreview_.active) {
    return;
  }
  const DualMachineState* sourceMachine = findMachine(phasePrintPreview_.sourceMachineId);
  const DualMachineState* destinationMachine = findMachine(phasePrintPreview_.destinationMachineId);
  if (sourceMachine == nullptr || destinationMachine == nullptr) {
    phasePrintPreview_ = {};
    return;
  }
  phasePrintPreview_.readSample =
      wrapOrClampMachinePlayhead(*sourceMachine, phasePrintPreviewReadSample(phasePrintPreview_, phasePrintPreview_.elapsedSamples));
  phasePrintPreview_.writeSample =
      wrapOrClampMachinePlayhead(*destinationMachine,
                                 static_cast<double>(phasePrintPreview_.startSample + phasePrintPreview_.elapsedSamples));
}

Result Engine::beginPhasePrintPreview(char sourceMachineId,
                                      char destinationMachineId,
                                      int destinationTrack,
                                      int64_t startSample,
                                      int64_t sourceStartSample,
                                      PhaseWaveform waveform,
                                      double valueA,
                                      double valueB,
                                      int64_t cycleSamples,
                                      double depth,
                                      PhasePrintTarget target) {
  if (!dualTape_.enabled || startSample < 0 || startSample >= tapeLengthSamples_ || cycleSamples <= 0 ||
      !std::isfinite(valueA) || !std::isfinite(valueB) || !std::isfinite(depth)) {
    return {ErrorCode::InvalidArgument};
  }
  const DualMachineState* sourceMachine = findMachine(sourceMachineId);
  const DualMachineState* destinationMachine = findMachine(destinationMachineId);
  if (sourceMachine == nullptr || destinationMachine == nullptr || sourceMachine->id == destinationMachine->id ||
      destinationTrack < 0 || destinationTrack >= kTracks ||
      (destinationTrack != destinationMachine->tracks[0] && destinationTrack != destinationMachine->tracks[1])) {
    return {ErrorCode::InvalidArgument};
  }
  phasePrintPreview_.active = true;
  phasePrintPreview_.sourceMachineId = sourceMachine->id;
  phasePrintPreview_.destinationMachineId = destinationMachine->id;
  phasePrintPreview_.destinationTrack = destinationTrack;
  phasePrintPreview_.startSample = startSample;
  phasePrintPreview_.sourceStartSample = sourceStartSample;
  phasePrintPreview_.elapsedSamples = 0;
  phasePrintPreview_.waveform = waveform;
  phasePrintPreview_.valueA = valueA;
  phasePrintPreview_.valueB = valueB;
  phasePrintPreview_.cycleSamples = cycleSamples;
  phasePrintPreview_.depth = std::max(0.0, std::min(1.0, depth));
  phasePrintPreview_.target = target;
  refreshPhasePrintPreviewHeads();
  return {};
}

Result Engine::updatePhasePrintPreview(PhaseWaveform waveform,
                                       double valueA,
                                       double valueB,
                                       int64_t cycleSamples,
                                       double depth,
                                       PhasePrintTarget target) {
  if (!phasePrintPreview_.active || cycleSamples <= 0 || !std::isfinite(valueA) || !std::isfinite(valueB) ||
      !std::isfinite(depth)) {
    return {ErrorCode::InvalidArgument};
  }
  phasePrintPreview_.waveform = waveform;
  phasePrintPreview_.valueA = valueA;
  phasePrintPreview_.valueB = valueB;
  phasePrintPreview_.cycleSamples = cycleSamples;
  phasePrintPreview_.depth = std::max(0.0, std::min(1.0, depth));
  phasePrintPreview_.target = target;
  refreshPhasePrintPreviewHeads();
  return {};
}

Result Engine::advancePhasePrintPreview(int64_t frames) {
  if (!phasePrintPreview_.active) {
    return {};
  }
  if (frames < 0) {
    return {ErrorCode::InvalidArgument};
  }
  phasePrintPreview_.elapsedSamples += frames;
  refreshPhasePrintPreviewHeads();
  return {};
}

Result Engine::clearPhasePrintPreview() {
  phasePrintPreview_ = {};
  return {};
}

Result Engine::joinSelectedTake(int* takeIdOut) {
  if (takeIdOut == nullptr) {
    return {ErrorCode::InvalidArgument};
  }

  std::vector<Take*> selected;
  for (Take& take : takes_) {
    if (take.active && take.tapeId == transport_.activeTapeId && take.selected) {
      selected.push_back(&take);
    }
  }
  if (selected.size() < 2) {
    return {ErrorCode::JoinNotPossible};
  }
  if (selected.size() > 7) {
    return {ErrorCode::InvalidArgument};
  }

  std::sort(selected.begin(), selected.end(), [](const Take* a, const Take* b) {
    if (a->start != b->start) {
      return a->start < b->start;
    }
    return a->id < b->id;
  });

  const int track = selected[0]->track;
  bool sourceContiguous = true;
  int64_t length = selected[0]->length;
  for (size_t i = 1; i < selected.size(); ++i) {
    if (selected[i]->track != track || selected[i - 1]->start + selected[i - 1]->length != selected[i]->start) {
      return {ErrorCode::JoinNotPossible};
    }
    if (selected[i - 1]->sourceId != selected[i]->sourceId ||
        selected[i - 1]->sourceStart + selected[i - 1]->sourceLength != selected[i]->sourceStart) {
      sourceContiguous = false;
    }
    length += selected[i]->length;
  }

  Take* left = selected[0];
  if (left == nullptr) {
    return {ErrorCode::JoinNotPossible};
  }

  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.beforeClipboard = clipboard_;
  delta.afterClipboard = clipboard_;
  for (size_t i = 0; i < selected.size(); ++i) {
    delta.takeChanges[i] = {selected[i]->id, captureTakeState(selected[i]->id), {}};
  }
  delta.takeChangeCount = static_cast<int>(selected.size());

  if (sourceContiguous) {
    left->length = length;
    for (size_t i = 1; i < selected.size(); ++i) {
      left->sourceLength += selected[i]->sourceLength;
      selected[i]->active = false;
      selected[i]->selected = false;
    }
    left->fadeOut = selected.back()->fadeOut;
    clearTakeSelection();
    left->selected = true;
    *takeIdOut = left->id;
    transport_.selectedTakeId = left->id;
    transport_.activeTrack = left->track;
    for (size_t i = 0; i < selected.size(); ++i) {
      delta.takeChanges[i].after = captureTakeState(delta.takeChanges[i].id);
    }
    delta.afterTransport = transport_;
    pushUndo(delta);
    return {};
  }

  const int sourceSlot = freeSourceSlot();
  const int takeSlot = freeTakeSlot();
  if (sourceSlot < 0) {
    return {ErrorCode::NoFreeSourceSlot};
  }
  if (takeSlot < 0) {
    return {ErrorCode::NoFreeTakeSlot};
  }

  const int64_t start = left->start;
  const StereoBuffer rendered = renderTrack(left->track, start, length);
  const int64_t sourceStartFrame = static_cast<int64_t>(sourcePoolLeft_.size());
  sourcePoolLeft_.insert(sourcePoolLeft_.end(), rendered.left.begin(), rendered.left.end());
  sourcePoolRight_.insert(sourcePoolRight_.end(), rendered.right.begin(), rendered.right.end());

  Source& source = sources_[sourceSlot];
  source.active = true;
  source.id = nextSourceId_++;
  source.analog = makeSourceAnalogMetadata(SourceAnalogOperation::RenderEdit,
                                           left->track,
                                           start,
                                           length,
                                           static_cast<uint8_t>(1u << left->track));
  source.startFrame = sourceStartFrame;
  source.lengthFrames = length;
  delta.sourceChanges[0] = {source.id, {}, captureSourceState(source.id)};
  delta.sourceChangeCount = 1;

  const int renderedTakeId = nextTakeId_++;
  for (Take* take : selected) {
    take->active = false;
    take->selected = false;
  }

  Take& renderedTake = takes_[takeSlot];
  renderedTake.active = true;
  renderedTake.id = renderedTakeId;
  renderedTake.tapeId = transport_.activeTapeId;
  renderedTake.track = left->track;
  renderedTake.start = start;
  renderedTake.length = length;
  renderedTake.sourceId = source.id;
  renderedTake.sourceStart = 0;
  renderedTake.sourceLength = length;
  renderedTake.fadeIn = left->fadeIn;
  renderedTake.fadeOut = selected.back()->fadeOut;
  renderedTake.selected = true;

  *takeIdOut = renderedTakeId;
  transport_.selectedTakeId = renderedTakeId;
  transport_.activeTrack = renderedTake.track;
  for (size_t i = 0; i < selected.size(); ++i) {
    delta.takeChanges[i].after = captureTakeState(delta.takeChanges[i].id);
  }
  delta.takeChanges[selected.size()] = {renderedTakeId, {}, captureTakeState(renderedTakeId)};
  delta.takeChangeCount = static_cast<int>(selected.size() + 1);
  delta.afterTransport = transport_;
  pushUndo(delta);
  return {};
}

Result Engine::reverseSelectedTake(int* takeIdOut) {
  if (takeIdOut == nullptr) {
    return {ErrorCode::InvalidArgument};
  }

  std::vector<Take*> selected;
  for (Take& take : takes_) {
    if (take.active && take.tapeId == transport_.activeTapeId && take.selected) {
      selected.push_back(&take);
    }
  }
  if (selected.empty()) {
    Take* take = findTake(transport_.selectedTakeId);
    if (take != nullptr && take->tapeId == transport_.activeTapeId) {
      selected.push_back(take);
    }
  }
  if (selected.empty()) {
    return {ErrorCode::TakeNotFound};
  }

  std::sort(selected.begin(), selected.end(), [](const Take* a, const Take* b) {
    if (a->track != b->track) {
      return a->track < b->track;
    }
    if (a->start != b->start) {
      return a->start < b->start;
    }
    return a->id < b->id;
  });

  const int targetTrack = selected[0]->track;
  for (const Take* take : selected) {
    if (take->track != targetTrack) {
      return {ErrorCode::InvalidArgument};
    }
  }

  if (selected.size() > 1) {
    if (selected.size() * 2 > UndoDelta{}.takeChanges.size()) {
      return {ErrorCode::InvalidArgument};
    }
    const int sourceSlot = freeSourceSlot();
    if (sourceSlot < 0) {
      return {ErrorCode::NoFreeSourceSlot};
    }
    UndoDelta delta;
    delta.beforeTransport = transport_;
    delta.beforeClipboard = clipboard_;
    delta.afterClipboard = clipboard_;

    std::vector<float> renderedLeft;
    std::vector<float> renderedRight;
    std::vector<int64_t> sourceStarts(selected.size(), 0);
    std::vector<Take> originalTakes(selected.size());
    int changeIndex = 0;
    for (size_t i = 0; i < selected.size(); ++i) {
      const Take* take = selected[i];
      originalTakes[i] = *take;
      sourceStarts[i] = static_cast<int64_t>(renderedLeft.size());
      StereoBuffer rendered = renderTrack(take->track, take->start, take->length);
      std::reverse(rendered.left.begin(), rendered.left.end());
      std::reverse(rendered.right.begin(), rendered.right.end());
      renderedLeft.insert(renderedLeft.end(), rendered.left.begin(), rendered.left.end());
      renderedRight.insert(renderedRight.end(), rendered.right.begin(), rendered.right.end());
    }

    for (Take* take : selected) {
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {take->id, captureTakeState(take->id), {}};
      take->active = false;
      take->selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)].after = captureTakeState(delta.takeChanges[static_cast<size_t>(changeIndex)].id);
      ++changeIndex;
    }

    const int64_t sourceStartFrame = static_cast<int64_t>(sourcePoolLeft_.size());
    sourcePoolLeft_.insert(sourcePoolLeft_.end(), renderedLeft.begin(), renderedLeft.end());
    sourcePoolRight_.insert(sourcePoolRight_.end(), renderedRight.begin(), renderedRight.end());
    Source& source = sources_[static_cast<size_t>(sourceSlot)];
    source.active = true;
    source.id = nextSourceId_++;
    source.analog = makeSourceAnalogMetadata(SourceAnalogOperation::RenderEdit,
                                             targetTrack,
                                             selected.front()->start,
                                             static_cast<int64_t>(renderedLeft.size()),
                                             static_cast<uint8_t>(1u << targetTrack));
    source.startFrame = sourceStartFrame;
    source.lengthFrames = static_cast<int64_t>(renderedLeft.size());
    delta.sourceChanges[0] = {source.id, {}, captureSourceState(source.id)};
    delta.sourceChangeCount = 1;

    clearTakeSelection();
    int firstReversedId = 0;
    for (size_t i = 0; i < selected.size(); ++i) {
      const Take& original = originalTakes[i];
      const int takeSlot = freeTakeSlot();
      if (takeSlot < 0) {
        applyDeltaBefore(delta);
        return {ErrorCode::NoFreeTakeSlot};
      }
      const int reversedId = nextTakeId_++;
      Take& reversed = takes_[static_cast<size_t>(takeSlot)];
      reversed.active = true;
      reversed.id = reversedId;
      reversed.tapeId = transport_.activeTapeId;
      reversed.track = targetTrack;
      reversed.start = original.start;
      reversed.length = original.length;
      reversed.sourceId = source.id;
      reversed.sourceStart = sourceStarts[i];
      reversed.sourceLength = original.length;
      reversed.fadeIn = autoFadeForLength(reversed.length);
      reversed.fadeOut = autoFadeForLength(reversed.length);
      reversed.selected = true;
      if (firstReversedId == 0) {
        firstReversedId = reversedId;
      }
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {reversedId, {}, captureTakeState(reversedId)};
      ++changeIndex;
    }

    delta.takeChangeCount = changeIndex;
    *takeIdOut = firstReversedId;
    transport_.selectedTakeId = firstReversedId;
    transport_.activeTrack = targetTrack;
    delta.afterTransport = transport_;
    pushUndo(delta);
    return {};
  }

  int64_t start = selected[0]->start;
  int64_t end = selected[0]->start + selected[0]->length;
  for (const Take* take : selected) {
    start = std::min(start, take->start);
    end = std::max(end, take->start + take->length);
  }
  const int64_t length = end - start;
  if (length <= 0 || start < 0 || end > tapeLengthSamples_) {
    return {ErrorCode::InvalidArgument};
  }

  int affectedCount = 0;
  int preservedPieceCount = 0;
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId || take.track != targetTrack) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (take.start >= end || takeEnd <= start) {
      continue;
    }
    ++affectedCount;
    if (take.start < start) {
      ++preservedPieceCount;
    }
    if (takeEnd > end) {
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
    if (take.start < end && takeEnd > start) {
      affectedTakes[static_cast<size_t>(affectedIndex++)] = take;
    }
  }

  StereoBuffer rendered = renderTrack(targetTrack, start, length);
  std::reverse(rendered.left.begin(), rendered.left.end());
  std::reverse(rendered.right.begin(), rendered.right.end());

  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.beforeClipboard = clipboard_;
  delta.afterClipboard = clipboard_;
  clearTakeSelection();

  const auto sourceOffsetFor = [](const Take& t, int64_t tapeOffset) {
    if (t.length <= 0 || tapeOffset <= 0) {
      return int64_t{0};
    }
    return std::max<int64_t>(0,
                             std::min<int64_t>(t.sourceLength,
                                               static_cast<int64_t>(std::llround(static_cast<double>(t.sourceLength) *
                                                                                 static_cast<double>(tapeOffset) /
                                                                                 static_cast<double>(t.length)))));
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
    const int64_t leftLength = std::max<int64_t>(0, start - original.start);
    const int64_t rightLength = std::max<int64_t>(0, takeEnd - end);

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
      left.sourceLength = sourceOffsetFor(original, leftLength);
      left.fadeOut = std::max(left.fadeOut, autoFadeForLength(left.length));
      left.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {leftId, {}, captureTakeState(leftId)};
      ++changeIndex;
    }

    if (rightLength > 0) {
      const int64_t rightSourceOffset = sourceOffsetFor(original, end - original.start);
      const int rightSlot = freeTakeSlot();
      if (rightSlot < 0) {
        applyDeltaBefore(delta);
        return {ErrorCode::NoFreeTakeSlot};
      }
      const int rightId = nextTakeId_++;
      Take& right = takes_[static_cast<size_t>(rightSlot)];
      right = original;
      right.id = rightId;
      right.start = end;
      right.length = rightLength;
      right.sourceStart = original.sourceStart + rightSourceOffset;
      right.sourceLength = original.sourceLength - rightSourceOffset;
      right.fadeIn = std::max(right.fadeIn, autoFadeForLength(right.length));
      right.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {rightId, {}, captureTakeState(rightId)};
      ++changeIndex;
    }
  }

  const int64_t sourceStartFrame = static_cast<int64_t>(sourcePoolLeft_.size());
  sourcePoolLeft_.insert(sourcePoolLeft_.end(), rendered.left.begin(), rendered.left.end());
  sourcePoolRight_.insert(sourcePoolRight_.end(), rendered.right.begin(), rendered.right.end());
  Source& source = sources_[static_cast<size_t>(sourceSlot)];
  source.active = true;
  source.id = nextSourceId_++;
  source.analog = makeSourceAnalogMetadata(SourceAnalogOperation::RenderEdit,
                                           targetTrack,
                                           start,
                                           length,
                                           static_cast<uint8_t>(1u << targetTrack));
  source.startFrame = sourceStartFrame;
  source.lengthFrames = length;
  delta.sourceChanges[0] = {source.id, {}, captureSourceState(source.id)};
  delta.sourceChangeCount = 1;

  const int takeSlot = freeTakeSlot();
  if (takeSlot < 0) {
    applyDeltaBefore(delta);
    return {ErrorCode::NoFreeTakeSlot};
  }
  const int reversedTakeId = nextTakeId_++;
  Take& reversed = takes_[static_cast<size_t>(takeSlot)];
  reversed.active = true;
  reversed.id = reversedTakeId;
  reversed.tapeId = transport_.activeTapeId;
  reversed.track = targetTrack;
  reversed.start = start;
  reversed.length = length;
  reversed.sourceId = source.id;
  reversed.sourceStart = 0;
  reversed.sourceLength = length;
  reversed.fadeIn = autoFadeForLength(length);
  reversed.fadeOut = autoFadeForLength(length);
  reversed.selected = true;

  delta.takeChanges[static_cast<size_t>(changeIndex)] = {reversedTakeId, {}, captureTakeState(reversedTakeId)};
  ++changeIndex;
  delta.takeChangeCount = changeIndex;

  *takeIdOut = reversedTakeId;
  transport_.selectedTakeId = reversedTakeId;
  transport_.activeTrack = targetTrack;
  delta.afterTransport = transport_;
  pushUndo(delta);
  return {};
}

Result Engine::applyGainToSelectedTake(float gain, int* takeIdOut) {
  if (takeIdOut == nullptr || !std::isfinite(gain) || gain < 0.0f) {
    return {ErrorCode::InvalidArgument};
  }

  std::vector<Take*> selected;
  for (Take& take : takes_) {
    if (take.active && take.tapeId == transport_.activeTapeId && take.selected) {
      selected.push_back(&take);
    }
  }
  if (selected.empty()) {
    Take* take = findTake(transport_.selectedTakeId);
    if (take != nullptr && take->tapeId == transport_.activeTapeId) {
      selected.push_back(take);
    }
  }
  if (selected.empty()) {
    return {ErrorCode::TakeNotFound};
  }

  std::sort(selected.begin(), selected.end(), [](const Take* a, const Take* b) {
    if (a->track != b->track) {
      return a->track < b->track;
    }
    if (a->start != b->start) {
      return a->start < b->start;
    }
    return a->id < b->id;
  });

  const int targetTrack = selected[0]->track;
  int64_t start = selected[0]->start;
  int64_t end = selected[0]->start + selected[0]->length;
  for (const Take* take : selected) {
    if (take->track != targetTrack) {
      return {ErrorCode::InvalidArgument};
    }
    start = std::min(start, take->start);
    end = std::max(end, take->start + take->length);
  }

  const int64_t length = end - start;
  if (length <= 0 || start < 0 || end > tapeLengthSamples_) {
    return {ErrorCode::InvalidArgument};
  }

  int affectedCount = 0;
  int preservedPieceCount = 0;
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId || take.track != targetTrack) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (take.start >= end || takeEnd <= start) {
      continue;
    }
    ++affectedCount;
    if (take.start < start) {
      ++preservedPieceCount;
    }
    if (takeEnd > end) {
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

  std::vector<Take> affectedTakes;
  affectedTakes.reserve(static_cast<size_t>(affectedCount));
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId || take.track != targetTrack) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (take.start < end && takeEnd > start) {
      affectedTakes.push_back(take);
    }
  }

  StereoBuffer rendered = renderTrack(targetTrack, start, length);
  for (float& sample : rendered.left) {
    sample *= gain;
  }
  for (float& sample : rendered.right) {
    sample *= gain;
  }

  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.beforeClipboard = clipboard_;
  delta.afterClipboard = clipboard_;
  clearTakeSelection();

  const auto sourceOffsetFor = [](const Take& t, int64_t tapeOffset) {
    if (t.length <= 0 || tapeOffset <= 0) {
      return int64_t{0};
    }
    return std::max<int64_t>(0,
                             std::min<int64_t>(t.sourceLength,
                                               static_cast<int64_t>(std::llround(static_cast<double>(t.sourceLength) *
                                                                                 static_cast<double>(tapeOffset) /
                                                                                 static_cast<double>(t.length)))));
  };

  int changeIndex = 0;
  for (const Take& original : affectedTakes) {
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
    const int64_t leftLength = std::max<int64_t>(0, start - original.start);
    const int64_t rightLength = std::max<int64_t>(0, takeEnd - end);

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
      left.sourceLength = sourceOffsetFor(original, leftLength);
      left.fadeOut = std::max(left.fadeOut, autoFadeForLength(left.length));
      left.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {leftId, {}, captureTakeState(leftId)};
      ++changeIndex;
    }

    if (rightLength > 0) {
      const int64_t rightSourceOffset = sourceOffsetFor(original, end - original.start);
      const int rightSlot = freeTakeSlot();
      if (rightSlot < 0) {
        applyDeltaBefore(delta);
        return {ErrorCode::NoFreeTakeSlot};
      }
      const int rightId = nextTakeId_++;
      Take& right = takes_[static_cast<size_t>(rightSlot)];
      right = original;
      right.id = rightId;
      right.start = end;
      right.length = rightLength;
      right.sourceStart = original.sourceStart + rightSourceOffset;
      right.sourceLength = original.sourceLength - rightSourceOffset;
      right.fadeIn = std::max(right.fadeIn, autoFadeForLength(right.length));
      right.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {rightId, {}, captureTakeState(rightId)};
      ++changeIndex;
    }
  }

  const int64_t sourceStartFrame = static_cast<int64_t>(sourcePoolLeft_.size());
  sourcePoolLeft_.insert(sourcePoolLeft_.end(), rendered.left.begin(), rendered.left.end());
  sourcePoolRight_.insert(sourcePoolRight_.end(), rendered.right.begin(), rendered.right.end());
  Source& source = sources_[static_cast<size_t>(sourceSlot)];
  source.active = true;
  source.id = nextSourceId_++;
  source.analog = makeSourceAnalogMetadata(SourceAnalogOperation::RenderEdit,
                                           targetTrack,
                                           start,
                                           length,
                                           static_cast<uint8_t>(1u << targetTrack));
  source.startFrame = sourceStartFrame;
  source.lengthFrames = length;
  delta.sourceChanges[0] = {source.id, {}, captureSourceState(source.id)};
  delta.sourceChangeCount = 1;

  const int takeSlot = freeTakeSlot();
  if (takeSlot < 0) {
    applyDeltaBefore(delta);
    return {ErrorCode::NoFreeTakeSlot};
  }
  const int gainedTakeId = nextTakeId_++;
  Take& gained = takes_[static_cast<size_t>(takeSlot)];
  gained.active = true;
  gained.id = gainedTakeId;
  gained.tapeId = transport_.activeTapeId;
  gained.track = targetTrack;
  gained.start = start;
  gained.length = length;
  gained.sourceId = source.id;
  gained.sourceStart = 0;
  gained.sourceLength = length;
  gained.fadeIn = autoFadeForLength(length);
  gained.fadeOut = autoFadeForLength(length);
  gained.selected = true;

  delta.takeChanges[static_cast<size_t>(changeIndex)] = {gainedTakeId, {}, captureTakeState(gainedTakeId)};
  ++changeIndex;
  delta.takeChangeCount = changeIndex;

  *takeIdOut = gainedTakeId;
  transport_.selectedTakeId = gainedTakeId;
  transport_.activeTrack = targetTrack;
  delta.afterTransport = transport_;
  pushUndo(delta);
  return {};
}

Result Engine::normalizeSelectedTake(float targetPeak, int* takeIdOut, float* appliedGainOut, float* peakOut) {
  if (takeIdOut == nullptr || !std::isfinite(targetPeak) || targetPeak <= 0.0f) {
    return {ErrorCode::InvalidArgument};
  }

  std::vector<const Take*> selected;
  for (const Take& take : takes_) {
    if (take.active && take.tapeId == transport_.activeTapeId && take.selected) {
      selected.push_back(&take);
    }
  }
  if (selected.empty()) {
    const Take* take = findTake(transport_.selectedTakeId);
    if (take != nullptr && take->tapeId == transport_.activeTapeId) {
      selected.push_back(take);
    }
  }
  if (selected.empty()) {
    return {ErrorCode::TakeNotFound};
  }

  const int targetTrack = selected[0]->track;
  int64_t start = selected[0]->start;
  int64_t end = selected[0]->start + selected[0]->length;
  for (const Take* take : selected) {
    if (take->track != targetTrack) {
      return {ErrorCode::InvalidArgument};
    }
    start = std::min(start, take->start);
    end = std::max(end, take->start + take->length);
  }

  const int64_t length = end - start;
  if (length <= 0 || start < 0 || end > tapeLengthSamples_) {
    return {ErrorCode::InvalidArgument};
  }

  const StereoBuffer rendered = renderTrack(targetTrack, start, length);
  float peak = 0.0f;
  for (size_t i = 0; i < rendered.left.size(); ++i) {
    peak = std::max(peak, std::abs(rendered.left[i]));
    peak = std::max(peak, std::abs(rendered.right[i]));
  }
  if (peak <= 0.0f) {
    return {ErrorCode::InvalidState};
  }

  const float gain = targetPeak / peak;
  const Result result = applyGainToSelectedTake(gain, takeIdOut);
  if (result.ok()) {
    if (appliedGainOut != nullptr) {
      *appliedGainOut = gain;
    }
    if (peakOut != nullptr) {
      *peakOut = peak;
    }
  }
  return result;
}

Result Engine::beginSlideGesture() {
  slideGestureActive_ = true;
  slideGestureUndoIndex_ = -1;
  return {};
}

Result Engine::slideSelection(int64_t deltaSamples) {
  std::vector<Take*> selected;
  for (Take& take : takes_) {
    if (take.active && take.tapeId == transport_.activeTapeId && take.selected) {
      selected.push_back(&take);
    }
  }
  if (selected.empty()) {
    return {ErrorCode::TakeNotFound};
  }
  if (selected.size() > 8) {
    return {ErrorCode::InvalidArgument};
  }

  int64_t minDelta = std::numeric_limits<int64_t>::min();
  int64_t maxDelta = std::numeric_limits<int64_t>::max();
  for (const Take* take : selected) {
    int64_t takeMinDelta = -take->start;
    int64_t takeMaxDelta = tapeLengthSamples_ - (take->start + take->length);
    for (const Take& blocker : takes_) {
      if (!blocker.active || blocker.tapeId != transport_.activeTapeId || blocker.track != take->track || blocker.selected ||
          blocker.id == take->id) {
        continue;
      }
      const int64_t blockerEnd = blocker.start + blocker.length;
      if (blockerEnd <= take->start) {
        takeMinDelta = std::max(takeMinDelta, blockerEnd - take->start);
      } else if (blocker.start >= take->start + take->length) {
        takeMaxDelta = std::min(takeMaxDelta, blocker.start - (take->start + take->length));
      }
    }
    minDelta = std::max(minDelta, takeMinDelta);
    maxDelta = std::min(maxDelta, takeMaxDelta);
  }

  const int64_t clampedDelta = std::max(minDelta, std::min(maxDelta, deltaSamples));
  if (clampedDelta == 0) {
    return {};
  }

  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.beforeClipboard = clipboard_;
  delta.afterClipboard = clipboard_;
  for (size_t i = 0; i < selected.size(); ++i) {
    delta.takeChanges[i] = {selected[i]->id, captureTakeState(selected[i]->id), {}};
  }
  delta.takeChangeCount = static_cast<int>(selected.size());

  for (Take* take : selected) {
    take->start += clampedDelta;
  }
  for (size_t i = 0; i < selected.size(); ++i) {
    delta.takeChanges[i].after = captureTakeState(delta.takeChanges[i].id);
  }
  delta.afterTransport = transport_;

  if (slideGestureActive_ && slideGestureUndoIndex_ >= 0 && slideGestureUndoIndex_ < undoDepth_ &&
      canMergeSlideDelta(undoStack_[static_cast<size_t>(slideGestureUndoIndex_)], delta)) {
    UndoDelta& previous = undoStack_[static_cast<size_t>(slideGestureUndoIndex_)];
    for (int i = 0; i < delta.takeChangeCount; ++i) {
      previous.takeChanges[static_cast<size_t>(i)].after = delta.takeChanges[static_cast<size_t>(i)].after;
    }
    previous.afterTransport = delta.afterTransport;
    previous.afterClipboard = delta.afterClipboard;
    clearRedo();
    return {};
  }

  pushUndo(delta);
  if (slideGestureActive_) {
    slideGestureUndoIndex_ = undoDepth_ - 1;
  }
  return {};
}

Result Engine::endSlideGesture() {
  slideGestureActive_ = false;
  slideGestureUndoIndex_ = -1;
  return {};
}

} // namespace useless_taper
