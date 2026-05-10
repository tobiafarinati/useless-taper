#include "useless_taper_core/engine.hpp"

#include <algorithm>
#include <cmath>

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

} // namespace

Engine::Engine(int sampleRate, int64_t tapeLengthSamples)
    : sampleRate_(sampleRate), tapeLengthSamples_(tapeLengthSamples) {}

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

Result Engine::seek(int64_t sample) {
  if (sample < 0) {
    return {ErrorCode::InvalidArgument};
  }
  transport_.playheadSample = std::min(sample, tapeLengthSamples_);
  syncPlaybackPositionToTransport();
  return {};
}

Result Engine::play() {
  if (transport_.direction < 0 && transport_.playheadSample <= 0) {
    const int64_t contentEnd = activeTapeContentEnd();
    if (contentEnd > 0) {
      transport_.playheadSample = std::min(contentEnd - 1, tapeLengthSamples_);
    }
  }
  transport_.isPlaying = true;
  syncPlaybackPositionToTransport();
  return {};
}

Result Engine::stop() {
  transport_.isPlaying = false;
  syncPlaybackPositionToTransport();
  return {};
}

Result Engine::setTransportDirection(int direction) {
  if (direction != -1 && direction != 1) {
    return {ErrorCode::InvalidArgument};
  }
  transport_.direction = direction;
  if (recording_.active) {
    return startRecordingSegment();
  }
  return {};
}

Result Engine::setTransportSpeed(double speed) {
  if (!std::isfinite(speed) || speed <= 0.0 || speed > 8.0) {
    return {ErrorCode::InvalidArgument};
  }
  transport_.desiredSpeed = speed;
  transport_.targetSpeed = speed;
  transport_.actualSpeed = speed;
  if (recording_.active) {
    return startRecordingSegment();
  }
  return {};
}

Result Engine::setActiveTrack(int track) {
  if (track < 0 || track >= kTracks) {
    return {ErrorCode::InvalidArgument};
  }
  transport_.activeTrack = track;
  transport_.selectedTakeId = 0;
  clearTakeSelection();
  return {};
}

Result Engine::startRecord(int track, int64_t startSample) {
  const Result result = startRecordReplacing(track, startSample);
  if (result.ok()) {
    recording_.replaceExisting = false;
  }
  return result;
}

Result Engine::startRecordReplacing(int track, int64_t startSample) {
  if (track < 0 || track >= kTracks || startSample < 0 || startSample >= tapeLengthSamples_) {
    return {ErrorCode::InvalidArgument};
  }
  if (recording_.active) {
    return {ErrorCode::InvalidState};
  }

  recording_.active = true;
  recording_.tapeId = transport_.activeTapeId;
  recording_.track = track;
  recording_.startSample = startSample;
  recording_.sourceStartFrame = static_cast<int64_t>(sourcePoolLeft_.size());
  recording_.frames = 0;
  recording_.direction = transport_.direction;
  recording_.speed = transport_.actualSpeed;
  recording_.replaceExisting = true;
  recording_.segmentCount = 1;
  recording_.segments[0] = {0, startSample, 0, transport_.direction, transport_.actualSpeed};
  transport_.isRecording = true;
  transport_.playheadSample = startSample;
  syncPlaybackPositionToTransport();
  return {};
}

Result Engine::recordInputBlock(const ConstAudioBlock& input) {
  if (!recording_.active) {
    return {ErrorCode::InvalidState};
  }
  if (input.frames < 0 || (input.frames > 0 && input.left == nullptr)) {
    return {ErrorCode::InvalidArgument};
  }
  if (input.frames == 0) {
    return {};
  }

  if (recording_.segmentCount <= 0 ||
      recording_.segments[static_cast<size_t>(recording_.segmentCount - 1)].direction != transport_.direction ||
      recording_.segments[static_cast<size_t>(recording_.segmentCount - 1)].speed != transport_.actualSpeed) {
    const Result segmentStarted = startRecordingSegment();
    if (!segmentStarted.ok()) {
      return segmentStarted;
    }
  }

  for (int64_t i = 0; i < input.frames; ++i) {
    const float left = input.left[i];
    const float right = input.right != nullptr ? input.right[i] : left;
    sourcePoolLeft_.push_back(left);
    sourcePoolRight_.push_back(right);
  }
  Recording::Segment& segment = recording_.segments[static_cast<size_t>(recording_.segmentCount - 1)];
  segment.frames += input.frames;
  recording_.frames += input.frames;
  const int64_t tapeAdvance =
      static_cast<int64_t>(std::llround(static_cast<double>(segment.frames) * segment.speed)) * segment.direction;
  transport_.playheadSample = wrapOrClampPlayhead(segment.startSample + tapeAdvance);
  syncPlaybackPositionToTransport();
  return {};
}

Result Engine::stopRecord(int* takeIdOut) {
  if (!recording_.active) {
    return {ErrorCode::InvalidState};
  }
  if (takeIdOut == nullptr) {
    return {ErrorCode::InvalidArgument};
  }

  Recording rec = recording_;
  recording_ = {};
  transport_.isRecording = false;
  Transport beforeTransport = transport_;
  beforeTransport.playheadSample = rec.startSample;
  beforeTransport.selectedTakeId = 0;

  if (rec.frames <= 0) {
    sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
    sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
    return {ErrorCode::ZeroLengthTake};
  }

  const int sourceSlot = freeSourceSlot();
  if (sourceSlot < 0) {
    sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
    sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
    return {ErrorCode::NoFreeSourceSlot};
  }

  int activeRecordSegmentCount = 0;
  for (int i = 0; i < rec.segmentCount; ++i) {
    if (rec.segments[static_cast<size_t>(i)].frames > 0) {
      ++activeRecordSegmentCount;
    }
  }

  if (activeRecordSegmentCount > 1) {
    UndoDelta delta;
    delta.beforeTransport = beforeTransport;
    delta.beforeClipboard = clipboard_;
    delta.afterClipboard = clipboard_;

    Source& source = sources_[sourceSlot];
    source.active = true;
    source.id = nextSourceId_++;
    source.startFrame = rec.sourceStartFrame;
    source.lengthFrames = rec.frames;

    int64_t flattenedStart = tapeLengthSamples_;
    int64_t flattenedEnd = 0;
    for (int segmentIndex = 0; segmentIndex < rec.segmentCount; ++segmentIndex) {
      const Recording::Segment& segment = rec.segments[static_cast<size_t>(segmentIndex)];
      if (segment.frames <= 0) {
        continue;
      }
      const int64_t timelineFrames =
          std::max<int64_t>(1, static_cast<int64_t>(std::llround(static_cast<double>(segment.frames) * segment.speed)));
      int64_t start = segment.direction < 0 ? segment.startSample - timelineFrames + 1 : segment.startSample;
      int64_t end = segment.direction < 0 ? segment.startSample + 1 : segment.startSample + timelineFrames;
      start = std::max<int64_t>(0, start);
      end = std::min<int64_t>(tapeLengthSamples_, end);
      if (end <= start) {
        continue;
      }
      flattenedStart = std::min(flattenedStart, start);
      flattenedEnd = std::max(flattenedEnd, end);
    }

    const int64_t flattenedFrames = flattenedEnd - flattenedStart;
    if (flattenedFrames <= 0) {
      source.active = false;
      sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
      sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
      return {ErrorCode::ZeroLengthTake};
    }
    std::vector<float> recordedLeft(static_cast<size_t>(rec.frames), 0.0f);
    std::vector<float> recordedRight(static_cast<size_t>(rec.frames), 0.0f);
    for (int64_t i = 0; i < rec.frames; ++i) {
      recordedLeft[static_cast<size_t>(i)] = sourcePoolLeft_[static_cast<size_t>(rec.sourceStartFrame + i)];
      recordedRight[static_cast<size_t>(i)] = sourcePoolRight_[static_cast<size_t>(rec.sourceStartFrame + i)];
    }

    auto sampleRecorded = [](const std::vector<float>& samples, double sourcePosition) -> float {
      if (samples.empty()) {
        return 0.0f;
      }
      if (sourcePosition <= 0.0) {
        return samples.front();
      }
      const double last = static_cast<double>(samples.size() - 1);
      if (sourcePosition >= last) {
        return samples.back();
      }
      const int64_t index0 = static_cast<int64_t>(std::floor(sourcePosition));
      const int64_t index1 = index0 + 1;
      const double frac = sourcePosition - static_cast<double>(index0);
      const float a = samples[static_cast<size_t>(index0)];
      const float b = samples[static_cast<size_t>(index1)];
      return a + static_cast<float>((b - a) * frac);
    };

    std::vector<float> printedLeft(static_cast<size_t>(flattenedFrames), 0.0f);
    std::vector<float> printedRight(static_cast<size_t>(flattenedFrames), 0.0f);
    for (int64_t frame = 0; frame < flattenedFrames; ++frame) {
      const int64_t timeline = flattenedStart + frame;
      for (int segmentIndex = 0; segmentIndex < rec.segmentCount; ++segmentIndex) {
        const Recording::Segment& segment = rec.segments[static_cast<size_t>(segmentIndex)];
        if (segment.frames <= 0) {
          continue;
        }
        const int64_t timelineFrames =
            std::max<int64_t>(1, static_cast<int64_t>(std::llround(static_cast<double>(segment.frames) * segment.speed)));
        const int64_t segmentStart = segment.direction < 0 ? segment.startSample - timelineFrames + 1 : segment.startSample;
        const int64_t segmentEnd = segment.direction < 0 ? segment.startSample + 1 : segment.startSample + timelineFrames;
        if (timeline < segmentStart || timeline >= segmentEnd) {
          continue;
        }
        const double sourcePosition = segment.direction < 0
                                          ? static_cast<double>(segment.sourceOffset) +
                                                (static_cast<double>(segment.startSample - timeline) / segment.speed)
                                          : static_cast<double>(segment.sourceOffset) +
                                                (static_cast<double>(timeline - segment.startSample) / segment.speed);
        printedLeft[static_cast<size_t>(frame)] = sampleRecorded(recordedLeft, sourcePosition);
        printedRight[static_cast<size_t>(frame)] = sampleRecorded(recordedRight, sourcePosition);
      }
    }
    sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame + flattenedFrames));
    sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame + flattenedFrames));
    for (int64_t i = 0; i < flattenedFrames; ++i) {
      sourcePoolLeft_[static_cast<size_t>(rec.sourceStartFrame + i)] = printedLeft[static_cast<size_t>(i)];
      sourcePoolRight_[static_cast<size_t>(rec.sourceStartFrame + i)] = printedRight[static_cast<size_t>(i)];
    }
    source.lengthFrames = flattenedFrames;

    int takeId = 0;
    const Result created = createTake(rec.track, flattenedStart, flattenedFrames, source.id, 0, flattenedFrames, &takeId);
    if (!created.ok()) {
      source.active = false;
      sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
      sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
      return created;
    }
    delta.takeChanges[static_cast<size_t>(delta.takeChangeCount++)] = {takeId, {}, captureTakeState(takeId)};
    delta.sourceChanges[0] = {source.id, {}, captureSourceState(source.id)};
    delta.sourceChangeCount = 1;

    transport_.selectedTakeId = takeId;
    transport_.activeTrack = rec.track;
    delta.afterTransport = transport_;
    *takeIdOut = takeId;
    pushUndo(delta);
    return {};
  }

  const bool loopRecording = transport_.loopEnabled && transport_.loopEndSample > transport_.loopStartSample;
  const int64_t loopStart = transport_.loopStartSample;
  const int64_t loopEnd = transport_.loopEndSample;
  const int64_t timelineFrames =
      std::max<int64_t>(1, static_cast<int64_t>(std::llround(static_cast<double>(rec.frames) * rec.speed)));
  const bool reverseRecording = rec.direction < 0;
  const bool wrapsLoop = loopRecording &&
                         (reverseRecording ? rec.startSample - timelineFrames + 1 < loopStart
                                           : rec.startSample + timelineFrames > loopEnd);
  int64_t recordStart = 0;
  int64_t recordEnd = 0;
  if (loopRecording && wrapsLoop) {
    recordStart = loopStart;
    recordEnd = loopEnd;
  } else if (reverseRecording) {
    recordStart = rec.startSample - timelineFrames + 1;
    recordEnd = rec.startSample + 1;
  } else {
    recordStart = rec.startSample;
    recordEnd = rec.startSample + timelineFrames;
  }
  recordStart = std::max<int64_t>(0, recordStart);
  recordEnd = std::min<int64_t>(tapeLengthSamples_, recordEnd);
  const int64_t committedFrames = recordEnd - recordStart;
  if (committedFrames <= 0) {
    sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
    sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
    return {ErrorCode::ZeroLengthTake};
  }

  bool overlapsRecordedRange = false;
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != rec.tapeId || take.track != rec.track) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (recordStart < takeEnd && recordEnd > take.start) {
      overlapsRecordedRange = true;
      break;
    }
  }
  const bool printTimelineAudio = loopRecording || overlapsRecordedRange;
  int64_t committedSourceFrames = committedFrames;

  if (printTimelineAudio) {
    std::vector<float> printedLeft(static_cast<size_t>(committedFrames), 0.0f);
    std::vector<float> printedRight(static_cast<size_t>(committedFrames), 0.0f);
    if (!rec.replaceExisting) {
      const StereoBuffer existingAudio = renderTrack(rec.track, recordStart, committedFrames);
      printedLeft = existingAudio.left;
      printedRight = existingAudio.right;
    }
    for (int64_t i = 0; i < rec.frames; ++i) {
      const int64_t tapeAdvance =
          static_cast<int64_t>(std::llround(static_cast<double>(i) * rec.speed)) * rec.direction;
      const int64_t rawTimeline = rec.startSample + tapeAdvance;
      const int64_t timeline = loopRecording ? wrapOrClampPlayhead(rawTimeline) : rawTimeline;
      if (timeline < recordStart || timeline >= recordEnd) {
        continue;
      }
      const size_t inputFrame = static_cast<size_t>(rec.sourceStartFrame + i);
      const size_t outputFrame = static_cast<size_t>(timeline - recordStart);
      printedLeft[outputFrame] += sourcePoolLeft_[inputFrame];
      printedRight[outputFrame] += sourcePoolRight_[inputFrame];
    }
    for (int64_t i = 0; i < committedFrames; ++i) {
      const size_t frame = static_cast<size_t>(rec.sourceStartFrame + i);
      sourcePoolLeft_[frame] = printedLeft[static_cast<size_t>(i)];
      sourcePoolRight_[frame] = printedRight[static_cast<size_t>(i)];
    }
  } else {
    committedSourceFrames =
        std::max<int64_t>(1, static_cast<int64_t>(std::llround(static_cast<double>(committedFrames) *
                                                              static_cast<double>(rec.frames) /
                                                              static_cast<double>(timelineFrames))));
    committedSourceFrames = std::min<int64_t>(committedSourceFrames, rec.frames);
    std::vector<float> committedLeft(static_cast<size_t>(committedSourceFrames));
    std::vector<float> committedRight(static_cast<size_t>(committedSourceFrames));
    for (int64_t i = 0; i < committedSourceFrames; ++i) {
      const int64_t sourceOffset = reverseRecording ? committedSourceFrames - 1 - i : i;
      const size_t sourceFrame = static_cast<size_t>(rec.sourceStartFrame + sourceOffset);
      committedLeft[static_cast<size_t>(i)] = sourcePoolLeft_[sourceFrame];
      committedRight[static_cast<size_t>(i)] = sourcePoolRight_[sourceFrame];
    }
    for (int64_t i = 0; i < committedSourceFrames; ++i) {
      const size_t outputFrame = static_cast<size_t>(rec.sourceStartFrame + i);
      sourcePoolLeft_[outputFrame] = committedLeft[static_cast<size_t>(i)];
      sourcePoolRight_[outputFrame] = committedRight[static_cast<size_t>(i)];
    }
  }
  sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame + committedSourceFrames));
  sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame + committedSourceFrames));

  UndoDelta delta;
  delta.beforeTransport = beforeTransport;
  delta.beforeClipboard = clipboard_;
  delta.afterClipboard = clipboard_;

  auto addTakeBefore = [&](int takeId) -> int {
    if (delta.takeChangeCount >= static_cast<int>(delta.takeChanges.size())) {
      return -1;
    }
    const int index = delta.takeChangeCount++;
    delta.takeChanges[static_cast<size_t>(index)] = {takeId, captureTakeState(takeId), {}};
    return index;
  };

  auto addCreatedTake = [&](int takeId) -> int {
    if (delta.takeChangeCount >= static_cast<int>(delta.takeChanges.size())) {
      return -1;
    }
    const int index = delta.takeChangeCount++;
    delta.takeChanges[static_cast<size_t>(index)] = {takeId, {}, {}};
    return index;
  };

  struct PieceToCreate {
    int track = 0;
    int64_t start = 0;
    int64_t length = 0;
    int sourceId = 0;
    int64_t sourceStart = 0;
    int64_t sourceLength = 0;
    float gain = 1.0f;
    float pan = 0.0f;
    int64_t fadeIn = 0;
    int64_t fadeOut = 0;
  };

  std::array<PieceToCreate, 8> pieces;
  int pieceCount = 0;
  std::array<int, 8> originalChangeIndexes{};
  int originalChangeCount = 0;

  for (Take& take : takes_) {
    if (!take.active || take.tapeId != rec.tapeId || take.track != rec.track) {
      continue;
    }
    const int64_t takeEnd = take.start + take.length;
    if (!(recordStart < takeEnd && recordEnd > take.start)) {
      continue;
    }

    const int changeIndex = addTakeBefore(take.id);
    if (changeIndex < 0 || originalChangeCount >= static_cast<int>(originalChangeIndexes.size())) {
      sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
      sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
      return {ErrorCode::NoFreeTakeSlot};
    }
    originalChangeIndexes[static_cast<size_t>(originalChangeCount++)] = changeIndex;

    if (take.start < recordStart) {
      if (pieceCount >= static_cast<int>(pieces.size())) {
        sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
        sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
        return {ErrorCode::NoFreeTakeSlot};
      }
      const int64_t leftLength = recordStart - take.start;
      const int64_t leftSourceLength =
          std::max<int64_t>(1, static_cast<int64_t>(std::llround(static_cast<double>(take.sourceLength) *
                                                                static_cast<double>(leftLength) /
                                                                static_cast<double>(take.length))));
      pieces[static_cast<size_t>(pieceCount++)] = {take.track,
                                                   take.start,
                                                   leftLength,
                                                   take.sourceId,
                                                   take.sourceStart,
                                                   leftSourceLength,
                                                   take.gain,
                                                   take.pan,
                                                   take.fadeIn,
                                                   take.fadeOut};
    }

    if (takeEnd > recordEnd) {
      if (pieceCount >= static_cast<int>(pieces.size())) {
        sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
        sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
        return {ErrorCode::NoFreeTakeSlot};
      }
      const int64_t tapeOffset = recordEnd - take.start;
      const int64_t rightStartOffset =
          std::max<int64_t>(0, static_cast<int64_t>(std::llround(static_cast<double>(take.sourceLength) *
                                                                static_cast<double>(tapeOffset) /
                                                                static_cast<double>(take.length))));
      const int64_t rightLength = takeEnd - recordEnd;
      const int64_t rightSourceLength = take.sourceLength - rightStartOffset;
      if (rightSourceLength > 0) {
        pieces[static_cast<size_t>(pieceCount++)] = {take.track,
                                                     recordEnd,
                                                     rightLength,
                                                     take.sourceId,
                                                     take.sourceStart + rightStartOffset,
                                                     rightSourceLength,
                                                     take.gain,
                                                     take.pan,
                                                     take.fadeIn,
                                                     take.fadeOut};
      }
    }

    take.active = false;
  }

  Source& source = sources_[sourceSlot];
  source.active = true;
  source.id = nextSourceId_++;
  source.startFrame = rec.sourceStartFrame;
  source.lengthFrames = committedSourceFrames;
  delta.sourceChanges[0] = {source.id, {}, captureSourceState(source.id)};
  delta.sourceChangeCount = 1;

  for (int i = 0; i < originalChangeCount; ++i) {
    const int changeIndex = originalChangeIndexes[static_cast<size_t>(i)];
    delta.takeChanges[static_cast<size_t>(changeIndex)].after =
        captureTakeState(delta.takeChanges[static_cast<size_t>(changeIndex)].id);
  }

  for (int i = 0; i < pieceCount; ++i) {
    const PieceToCreate& piece = pieces[static_cast<size_t>(i)];
    int pieceId = 0;
    const Result pieceCreated = createTake(piece.track,
                                           piece.start,
                                           piece.length,
                                           piece.sourceId,
                                           piece.sourceStart,
                                           piece.sourceLength,
                                           &pieceId);
    if (!pieceCreated.ok()) {
      applyDeltaBefore(delta);
      sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
      sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
      return pieceCreated;
    }
    Take* pieceTake = findTake(pieceId);
    if (pieceTake != nullptr) {
      pieceTake->gain = piece.gain;
      pieceTake->pan = piece.pan;
      pieceTake->fadeIn = piece.fadeIn;
      pieceTake->fadeOut = piece.fadeOut;
      if (pieceTake->start + pieceTake->length == recordStart) {
        pieceTake->fadeOut = std::max(pieceTake->fadeOut, autoFadeForLength(pieceTake->length));
      }
      if (pieceTake->start == recordEnd) {
        pieceTake->fadeIn = std::max(pieceTake->fadeIn, autoFadeForLength(pieceTake->length));
      }
    }
    const int changeIndex = addCreatedTake(pieceId);
    if (changeIndex < 0) {
      applyDeltaBefore(delta);
      sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
      sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
      return {ErrorCode::NoFreeTakeSlot};
    }
    delta.takeChanges[static_cast<size_t>(changeIndex)].after = captureTakeState(pieceId);
  }

  const Result created =
      createTake(rec.track, recordStart, committedFrames, source.id, 0, committedSourceFrames, takeIdOut);
  if (!created.ok()) {
    applyDeltaBefore(delta);
    source.active = false;
    sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
    sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
    return created;
  }
  if (originalChangeCount > 0) {
    if (Take* take = findTake(*takeIdOut)) {
      const int64_t fade = autoFadeForLength(take->length);
      take->fadeIn = std::max(take->fadeIn, fade);
      take->fadeOut = std::max(take->fadeOut, fade);
    }
  }

  transport_.selectedTakeId = *takeIdOut;
  transport_.activeTrack = rec.track;

  delta.afterTransport = transport_;
  const int newTakeChangeIndex = addCreatedTake(*takeIdOut);
  if (newTakeChangeIndex < 0) {
    applyDeltaBefore(delta);
    source.active = false;
    sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
    sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
    return {ErrorCode::NoFreeTakeSlot};
  }
  delta.takeChanges[static_cast<size_t>(newTakeChangeIndex)].after = captureTakeState(*takeIdOut);
  pushUndo(delta);
  return {};
}

Result Engine::setLoop(int64_t startSample, int64_t endSample, bool enabled) {
  if (startSample < 0 || endSample <= startSample || endSample > tapeLengthSamples_) {
    return {ErrorCode::InvalidArgument};
  }
  transport_.loopStartSample = startSample;
  transport_.loopEndSample = endSample;
  transport_.loopEnabled = enabled;
  return {};
}

Result Engine::setTrackMixer(int track, const TrackMixer& mixer) {
  if (track < 0 || track >= kTracks) {
    return {ErrorCode::InvalidArgument};
  }
  mixer_[track] = mixer;
  mixer_[track].pan = clampPan(mixer_[track].pan);
  return {};
}

Result Engine::advanceTransport(int64_t frames) {
  if (frames < 0) {
    return {ErrorCode::InvalidArgument};
  }
  const double delta = static_cast<double>(frames) * transport_.actualSpeed * static_cast<double>(transport_.direction);
  playbackPosition_ = wrapOrClampPlayhead(playbackPosition_ + delta);
  transport_.playheadSample = static_cast<int64_t>(std::llround(playbackPosition_));
  return {};
}

Result Engine::processPlaybackBlock(const AudioBlock& output) {
  if (output.frames < 0 || (output.frames > 0 && (output.left == nullptr || output.right == nullptr))) {
    return {ErrorCode::InvalidArgument};
  }

  for (int64_t i = 0; i < output.frames; ++i) {
    if (!transport_.isPlaying) {
      output.left[i] = 0.0f;
      output.right[i] = 0.0f;
      continue;
    }

    const auto sample = readMixAt(playbackPosition_);
    output.left[i] = sample[0];
    output.right[i] = sample[1];

    const double delta = transport_.actualSpeed * static_cast<double>(transport_.direction);
    const double next = playbackPosition_ + delta;
    playbackPosition_ = wrapOrClampPlayhead(next);
    transport_.playheadSample = static_cast<int64_t>(std::llround(playbackPosition_));
    if (!transport_.loopEnabled && (next <= 0.0 || next >= static_cast<double>(tapeLengthSamples_))) {
      transport_.isPlaying = false;
      syncPlaybackPositionToTransport();
    }
  }

  return {};
}

Result Engine::selectTake(int takeId) {
  const Take* take = findTake(takeId);
  if (take == nullptr || take->tapeId != transport_.activeTapeId) {
    return {ErrorCode::TakeNotFound};
  }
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
  return splitTakeAt(transport_.selectedTakeId, transport_.playheadSample, leftTakeIdOut, rightTakeIdOut);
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
  if (!clipboard_.valid) {
    return {ErrorCode::ClipboardEmpty};
  }
  const int entryCount = clipboard_.entryCount > 0 ? clipboard_.entryCount : 1;
  const int targetTrack = transport_.activeTrack;
  if (entryCount > 8) {
    return {ErrorCode::InvalidArgument};
  }

  int affectedCount = 0;
  int splitCount = 0;
  for (int i = 0; i < entryCount; ++i) {
    const auto& entry = clipboard_.entryCount > 0 ? clipboard_.entries[static_cast<size_t>(i)] : clipboard_.entries[0];
    const int64_t start = transport_.playheadSample + (clipboard_.entryCount > 0 ? entry.offset : 0);
    const int64_t length = clipboard_.entryCount > 0 ? entry.length : clipboard_.length;
    const int64_t end = start + length;
    for (const Take& take : takes_) {
      if (!take.active || take.tapeId != transport_.activeTapeId || take.track != targetTrack) {
        continue;
      }
      const int64_t takeEnd = take.start + take.length;
      if (take.start >= end || takeEnd <= start) {
        continue;
      }
      ++affectedCount;
      if (start > take.start && end < takeEnd) {
        ++splitCount;
      }
    }
  }

  int freeSlots = 0;
  for (const Take& take : takes_) {
    if (!take.active) {
      ++freeSlots;
    }
  }
  if (freeSlots < entryCount + splitCount) {
    return {ErrorCode::NoFreeTakeSlot};
  }
  if (affectedCount + splitCount + entryCount > 8) {
    return {ErrorCode::InvalidArgument};
  }

  UndoDelta delta;
  delta.beforeTransport = transport_;
  delta.afterClipboard = clipboard_;
  delta.beforeClipboard = clipboard_;
  clearTakeSelection();
  int changeIndex = 0;

  for (int i = 0; i < entryCount; ++i) {
    const auto& entry = clipboard_.entryCount > 0 ? clipboard_.entries[static_cast<size_t>(i)] : clipboard_.entries[0];
    const int64_t replaceStart = transport_.playheadSample + (clipboard_.entryCount > 0 ? entry.offset : 0);
    const int64_t replaceLength = clipboard_.entryCount > 0 ? entry.length : clipboard_.length;
    const int64_t replaceEnd = replaceStart + replaceLength;

    for (Take& take : takes_) {
      if (!take.active || take.tapeId != transport_.activeTapeId || take.track != targetTrack) {
        continue;
      }
      const int64_t takeEnd = take.start + take.length;
      if (take.start >= replaceEnd || takeEnd <= replaceStart) {
        continue;
      }

      const int originalId = take.id;
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {originalId, captureTakeState(originalId), {}};
      ++changeIndex;

      const int64_t cutStart = std::max(take.start, replaceStart);
      const int64_t cutEnd = std::min(takeEnd, replaceEnd);
      const int64_t leftLength = cutStart - take.start;
      const int64_t rightLength = takeEnd - cutEnd;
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

      if (leftLength <= 0 && rightLength <= 0) {
        take.active = false;
        take.selected = false;
        delta.takeChanges[static_cast<size_t>(changeIndex - 1)].after = captureTakeState(originalId);
        continue;
      }

      if (leftLength <= 0) {
        const int64_t sourceOffset = sourceOffsetFor(take, cutEnd - take.start);
        take.start = cutEnd;
        take.length = rightLength;
        take.sourceStart += sourceOffset;
        take.sourceLength -= sourceOffset;
        take.fadeIn = std::max(take.fadeIn, autoFadeForLength(take.length));
        take.selected = false;
        delta.takeChanges[static_cast<size_t>(changeIndex - 1)].after = captureTakeState(originalId);
        continue;
      }

      if (rightLength <= 0) {
        take.length = leftLength;
        take.sourceLength = sourceOffsetFor(take, leftLength);
        take.fadeOut = std::max(take.fadeOut, autoFadeForLength(take.length));
        take.selected = false;
        delta.takeChanges[static_cast<size_t>(changeIndex - 1)].after = captureTakeState(originalId);
        continue;
      }

      const int64_t rightSourceOffset = sourceOffsetFor(take, cutEnd - take.start);
      const int64_t rightSourceLength = take.sourceLength - rightSourceOffset;
      const int64_t leftSourceLength = sourceOffsetFor(take, leftLength);
      const int rightSlot = freeTakeSlot();
      if (rightSlot < 0) {
        return {ErrorCode::NoFreeTakeSlot};
      }
      const int rightId = nextTakeId_++;
      Take& right = takes_[static_cast<size_t>(rightSlot)];
      right = take;
      right.id = rightId;
      right.start = cutEnd;
      right.length = rightLength;
      right.sourceStart = take.sourceStart + rightSourceOffset;
      right.sourceLength = rightSourceLength;
      right.fadeIn = std::max(right.fadeIn, autoFadeForLength(right.length));
      right.selected = false;

      take.length = leftLength;
      take.sourceLength = leftSourceLength;
      take.fadeOut = std::max(take.fadeOut, autoFadeForLength(take.length));
      take.selected = false;
      delta.takeChanges[static_cast<size_t>(changeIndex - 1)].after = captureTakeState(originalId);
      delta.takeChanges[static_cast<size_t>(changeIndex)] = {rightId, {}, captureTakeState(rightId)};
      ++changeIndex;
    }
  }

  int firstTakeId = 0;
  for (int i = 0; i < entryCount; ++i) {
    const auto& entry = clipboard_.entryCount > 0 ? clipboard_.entries[static_cast<size_t>(i)] : clipboard_.entries[0];
    const int slot = freeTakeSlot();
    if (slot < 0) {
      return {ErrorCode::NoFreeTakeSlot};
    }

    const int newTakeId = nextTakeId_++;
    Take& take = takes_[slot];
    take.active = true;
    take.id = newTakeId;
    take.tapeId = transport_.activeTapeId;
    take.track = targetTrack;
    take.start = transport_.playheadSample + (clipboard_.entryCount > 0 ? entry.offset : 0);
    take.length = clipboard_.entryCount > 0 ? entry.length : clipboard_.length;
    take.sourceId = clipboard_.entryCount > 0 ? entry.sourceId : clipboard_.sourceId;
    take.sourceStart = clipboard_.entryCount > 0 ? entry.sourceStart : clipboard_.sourceStart;
    take.sourceLength = clipboard_.entryCount > 0 ? entry.sourceLength : clipboard_.sourceLength;
    take.gain = clipboard_.entryCount > 0 ? entry.gain : clipboard_.gain;
    take.pan = clipboard_.entryCount > 0 ? entry.pan : clipboard_.pan;
    take.fadeIn = clipboard_.entryCount > 0 ? entry.fadeIn : clipboard_.fadeIn;
    take.fadeOut = clipboard_.entryCount > 0 ? entry.fadeOut : clipboard_.fadeOut;
    const int64_t fade = autoFadeForLength(take.length);
    take.fadeIn = std::max(take.fadeIn, fade);
    take.fadeOut = std::max(take.fadeOut, fade);
    take.selected = true;

    if (firstTakeId == 0) {
      firstTakeId = take.id;
    }
    delta.takeChanges[static_cast<size_t>(changeIndex)] = {newTakeId, {}, captureTakeState(newTakeId)};
    ++changeIndex;
  }
  delta.takeChangeCount = changeIndex;

  *takeIdOut = firstTakeId;
  transport_.selectedTakeId = firstTakeId;
  transport_.activeTrack = targetTrack;
  transport_.playheadSample += clipboard_.length;
  delta.afterTransport = transport_;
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
  const int64_t replaceStart = transport_.playheadSample;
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
  transport_.playheadSample += replaceLength;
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
  bounced.selected = true;
  delta.takeChanges[static_cast<size_t>(changeIndex)] = {bouncedTakeId, {}, captureTakeState(bouncedTakeId)};
  ++changeIndex;
  delta.takeChangeCount = changeIndex;

  *takeIdOut = bouncedTakeId;
  transport_.selectedTakeId = bouncedTakeId;
  transport_.activeTrack = targetTrack;
  transport_.playheadSample = startSample + lengthSamples;
  delta.afterTransport = transport_;
  pushUndo(delta);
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

  int64_t minStart = selected[0]->start;
  int64_t maxEnd = selected[0]->start + selected[0]->length;
  int track = selected[0]->track;
  for (const Take* take : selected) {
    if (take->track != track) {
      return {ErrorCode::InvalidArgument};
    }
    minStart = std::min(minStart, take->start);
    maxEnd = std::max(maxEnd, take->start + take->length);
  }

  int64_t minDelta = -minStart;
  int64_t maxDelta = tapeLengthSamples_ - maxEnd;
  for (const Take& blocker : takes_) {
    if (!blocker.active || blocker.tapeId != transport_.activeTapeId || blocker.track != track || blocker.selected) {
      continue;
    }
    const int64_t blockerEnd = blocker.start + blocker.length;
    if (blockerEnd <= minStart) {
      minDelta = std::max(minDelta, blockerEnd - minStart);
    } else if (blocker.start >= maxEnd) {
      maxDelta = std::min(maxDelta, blocker.start - maxEnd);
    }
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

std::array<float, kChannels> Engine::readAt(int track, int64_t timelineSample) const {
  if (track < 0 || track >= kTracks || timelineSample < 0) {
    return {0.0f, 0.0f};
  }

  const Take* take = findTakeAt(track, timelineSample);
  if (take == nullptr) {
    return {0.0f, 0.0f};
  }

  const Source* source = findSource(take->sourceId);
  if (source == nullptr) {
    return {0.0f, 0.0f};
  }

  const int64_t offsetOnTape = timelineSample - take->start;
  const double sourceRatio = static_cast<double>(take->sourceLength) / static_cast<double>(take->length);
  const double sourcePosition = static_cast<double>(take->sourceStart) + static_cast<double>(offsetOnTape) * sourceRatio;
  const int64_t sourceFrame0 = source->startFrame + static_cast<int64_t>(std::floor(sourcePosition));
  const int64_t sourceFrame1 = sourceFrame0 + 1;
  if (sourceFrame0 < source->startFrame || sourceFrame0 >= source->startFrame + source->lengthFrames) {
    return {0.0f, 0.0f};
  }

  const double frac = sourcePosition - std::floor(sourcePosition);
  const bool canInterpolate = sourceFrame1 < source->startFrame + source->lengthFrames;
  const float left0 = sourcePoolLeft_[sourceFrame0];
  const float right0 = sourcePoolRight_[sourceFrame0];
  const float left1 = canInterpolate ? sourcePoolLeft_[sourceFrame1] : left0;
  const float right1 = canInterpolate ? sourcePoolRight_[sourceFrame1] : right0;
  const float fadeGain = fadeGainForOffset(offsetOnTape, take->length, take->fadeIn, take->fadeOut);
  const float left = (left0 + static_cast<float>((left1 - left0) * frac)) * fadeGain;
  const float right = (right0 + static_cast<float>((right1 - right0) * frac)) * fadeGain;
  return applyPan(left * take->gain, right * take->gain, take->pan);
}

std::array<float, kChannels> Engine::readMixAt(int64_t timelineSample) const {
  std::array<float, kChannels> output{0.0f, 0.0f};
  const bool anySolo = std::any_of(mixer_.begin(), mixer_.end(), [](const TrackMixer& track) { return track.solo; });
  for (int track = 0; track < kTracks; ++track) {
    const TrackMixer& mix = mixer_[track];
    if (mix.mute || (anySolo && !mix.solo)) {
      continue;
    }

    const auto sample = readAt(track, timelineSample);
    const auto panned = applyPan(sample[0] * mix.level, sample[1] * mix.level, mix.pan);
    output[0] += panned[0];
    output[1] += panned[1];
  }
  return output;
}

std::array<float, kChannels> Engine::readAtInterpolated(int track, double timelineSample) const {
  if (track < 0 || track >= kTracks || !std::isfinite(timelineSample) || timelineSample < 0.0) {
    return {0.0f, 0.0f};
  }

  const Take* take = nullptr;
  for (const Take& candidate : takes_) {
    if (!candidate.active || candidate.tapeId != transport_.activeTapeId || candidate.track != track) {
      continue;
    }
    const double start = static_cast<double>(candidate.start);
    const double end = static_cast<double>(candidate.start + candidate.length);
    if (timelineSample >= start && timelineSample < end) {
      take = &candidate;
      break;
    }
  }
  if (take == nullptr) {
    return {0.0f, 0.0f};
  }

  const Source* source = findSource(take->sourceId);
  if (source == nullptr) {
    return {0.0f, 0.0f};
  }

  const double offsetOnTape = timelineSample - static_cast<double>(take->start);
  const double sourceRatio = static_cast<double>(take->sourceLength) / static_cast<double>(take->length);
  const double sourcePosition = static_cast<double>(take->sourceStart) + offsetOnTape * sourceRatio;
  const int64_t sourceFrame0 = source->startFrame + static_cast<int64_t>(std::floor(sourcePosition));
  const int64_t sourceFrame1 = sourceFrame0 + 1;
  if (sourceFrame0 < source->startFrame || sourceFrame0 >= source->startFrame + source->lengthFrames) {
    return {0.0f, 0.0f};
  }

  const double frac = sourcePosition - std::floor(sourcePosition);
  const bool canInterpolate = sourceFrame1 < source->startFrame + source->lengthFrames;
  const float left0 = sourcePoolLeft_[sourceFrame0];
  const float right0 = sourcePoolRight_[sourceFrame0];
  const float left1 = canInterpolate ? sourcePoolLeft_[sourceFrame1] : left0;
  const float right1 = canInterpolate ? sourcePoolRight_[sourceFrame1] : right0;
  const int64_t fadeOffset = static_cast<int64_t>(std::floor(offsetOnTape));
  const float fadeGain = fadeGainForOffset(fadeOffset, take->length, take->fadeIn, take->fadeOut);
  const float left = (left0 + static_cast<float>((left1 - left0) * frac)) * fadeGain;
  const float right = (right0 + static_cast<float>((right1 - right0) * frac)) * fadeGain;
  return applyPan(left * take->gain, right * take->gain, take->pan);
}

std::array<float, kChannels> Engine::readMixAt(double timelineSample) const {
  return readMixAtFromTracks(timelineSample, 0x0f);
}

std::array<float, kChannels> Engine::readMixAtFromTracks(double timelineSample, uint8_t sourceTrackMask) const {
  if (!std::isfinite(timelineSample) || timelineSample < 0.0) {
    return {0.0f, 0.0f};
  }

  std::array<float, kChannels> output{0.0f, 0.0f};
  for (int track = 0; track < kTracks; ++track) {
    if ((sourceTrackMask & static_cast<uint8_t>(1u << track)) == 0) {
      continue;
    }
    const TrackMixer& mix = mixer_[track];
    if (mix.mute) {
      continue;
    }

    const auto sample = readAtInterpolated(track, timelineSample);
    const auto panned = applyPan(sample[0] * mix.level, sample[1] * mix.level, mix.pan);
    output[0] += panned[0];
    output[1] += panned[1];
  }
  return output;
}

std::array<float, kWaveformBins> Engine::waveformForTake(const Take& take) const {
  const Source* source = findSource(take.sourceId);
  if (source == nullptr) {
    return {};
  }
  return waveformForSourceRange(source->startFrame + take.sourceStart, take.sourceLength);
}

std::array<float, kWaveformBins> Engine::waveformForSourceRange(int64_t sourceStartFrame, int64_t frames) const {
  std::array<float, kWaveformBins> peaks{};
  if (frames <= 0 || sourceStartFrame < 0 || sourceStartFrame >= static_cast<int64_t>(sourcePoolLeft_.size())) {
    return peaks;
  }

  const int64_t availableFrames =
      std::min<int64_t>(frames, static_cast<int64_t>(sourcePoolLeft_.size()) - sourceStartFrame);
  if (availableFrames <= 0) {
    return peaks;
  }

  for (int bin = 0; bin < kWaveformBins; ++bin) {
    const int64_t binStart = (availableFrames * bin) / kWaveformBins;
    int64_t binEnd = (availableFrames * (bin + 1)) / kWaveformBins;
    if (binEnd <= binStart) {
      binEnd = std::min<int64_t>(availableFrames, binStart + 1);
    }
    const int64_t span = std::max<int64_t>(1, binEnd - binStart);
    const int64_t stride = std::max<int64_t>(1, span / 24);
    float peak = 0.0f;
    for (int64_t offset = binStart; offset < binEnd; offset += stride) {
      const size_t frame = static_cast<size_t>(sourceStartFrame + offset);
      const float left = frame < sourcePoolLeft_.size() ? std::abs(sourcePoolLeft_[frame]) : 0.0f;
      const float right = frame < sourcePoolRight_.size() ? std::abs(sourcePoolRight_[frame]) : left;
      peak = std::max(peak, std::max(left, right));
    }
    peaks[static_cast<size_t>(bin)] = std::min(1.0f, peak);
  }
  return peaks;
}

StereoBuffer Engine::renderTrack(int track, int64_t startSample, int64_t lengthSamples) const {
  StereoBuffer output;
  if (lengthSamples <= 0) {
    return output;
  }

  output.left.resize(static_cast<size_t>(lengthSamples), 0.0f);
  output.right.resize(static_cast<size_t>(lengthSamples), 0.0f);
  for (int64_t i = 0; i < lengthSamples; ++i) {
    const auto sample = readAt(track, startSample + i);
    output.left[static_cast<size_t>(i)] = sample[0];
    output.right[static_cast<size_t>(i)] = sample[1];
  }
  return output;
}

StereoBuffer Engine::renderMix(int64_t startSample, int64_t lengthSamples) const {
  StereoBuffer output;
  if (lengthSamples <= 0) {
    return output;
  }

  output.left.resize(static_cast<size_t>(lengthSamples), 0.0f);
  output.right.resize(static_cast<size_t>(lengthSamples), 0.0f);

  for (int64_t i = 0; i < lengthSamples; ++i) {
    const auto sample = readMixAt(startSample + i);
    output.left[static_cast<size_t>(i)] = sample[0];
    output.right[static_cast<size_t>(i)] = sample[1];
  }

  return output;
}

int64_t Engine::contentEndSample() const {
  return activeTapeContentEnd();
}

Snapshot Engine::snapshot() const {
  Snapshot snap;
  snap.transport = transport_;
  snap.mixer = mixer_;
  snap.canUndo = undoDepth_ > 0;
  snap.canRedo = redoDepth_ > 0;
  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId) {
      continue;
    }
    TakeSnapshot item{take.id,
                      take.tapeId,
                      take.track,
                      take.start,
                      take.length,
                      take.sourceId,
                      take.sourceStart,
                      take.sourceLength,
                      take.gain,
                      take.pan,
                      take.fadeIn,
                      take.fadeOut,
                      take.selected};
    if (!recording_.active) {
      item.waveform = waveformForTake(take);
    }
    snap.takes.push_back(item);
  }

  std::sort(snap.takes.begin(), snap.takes.end(), [](const TakeSnapshot& a, const TakeSnapshot& b) {
    if (a.track != b.track) {
      return a.track < b.track;
    }
    if (a.startSample != b.startSample) {
      return a.startSample < b.startSample;
    }
    return a.id < b.id;
  });
  return snap;
}

UiSnapshot Engine::uiSnapshot() const {
  UiSnapshot snap;
  snap.transport = transport_;
  snap.mixer = mixer_;
  snap.clipboardValid = clipboard_.valid;
  snap.clipboardLengthSamples = clipboard_.valid ? clipboard_.length : 0;
  snap.canUndo = undoDepth_ > 0;
  snap.canRedo = redoDepth_ > 0;

  for (const Take& take : takes_) {
    if (!take.active || take.tapeId != transport_.activeTapeId || snap.takeCount >= kMaxTakes) {
      continue;
    }
    TakeSnapshot item{take.id,
                      take.tapeId,
                      take.track,
                      take.start,
                      take.length,
                      take.sourceId,
                      take.sourceStart,
                      take.sourceLength,
                      take.gain,
                      take.pan,
                      take.fadeIn,
                      take.fadeOut,
                      take.selected};
    item.waveform = waveformForTake(take);
    snap.takes[static_cast<size_t>(snap.takeCount)] = item;
    ++snap.takeCount;
  }

  std::sort(snap.takes.begin(), snap.takes.begin() + snap.takeCount, [](const TakeSnapshot& a, const TakeSnapshot& b) {
    if (a.track != b.track) {
      return a.track < b.track;
    }
    if (a.startSample != b.startSample) {
      return a.startSample < b.startSample;
    }
    return a.id < b.id;
  });

  return snap;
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

void Engine::syncPlaybackPositionToTransport() {
  playbackPosition_ = static_cast<double>(transport_.playheadSample);
}

Result Engine::startRecordingSegment() {
  if (!recording_.active) {
    return {ErrorCode::InvalidState};
  }
  if (recording_.segmentCount > 0) {
    const Recording::Segment& current = recording_.segments[static_cast<size_t>(recording_.segmentCount - 1)];
    if (current.frames <= 0) {
      recording_.segments[static_cast<size_t>(recording_.segmentCount - 1)] = {
          recording_.frames, transport_.playheadSample, 0, transport_.direction, transport_.actualSpeed};
      recording_.direction = transport_.direction;
      recording_.speed = transport_.actualSpeed;
      return {};
    }
  }
  if (recording_.segmentCount >= kMaxRecordSegments) {
    return {ErrorCode::InvalidState};
  }
  recording_.segments[static_cast<size_t>(recording_.segmentCount++)] = {
      recording_.frames, transport_.playheadSample, 0, transport_.direction, transport_.actualSpeed};
  recording_.direction = transport_.direction;
  recording_.speed = transport_.actualSpeed;
  return {};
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
