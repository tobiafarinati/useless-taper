#include "useless_taper_core/engine.hpp"
#include "useless_taper_core/analog/tape_path.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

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

float cubicInterpolate(float y0, float y1, float y2, float y3, double t) {
  const double t2 = t * t;
  const double t3 = t2 * t;
  return static_cast<float>(0.5 * ((2.0 * y1) + (-y0 + y2) * t + (2.0 * y0 - 5.0 * y1 + 4.0 * y2 - y3) * t2 +
                                   (-y0 + 3.0 * y1 - 3.0 * y2 + y3) * t3));
}

float readSourceCubic(const std::vector<float>& pool, int64_t sourceStartFrame, int64_t sourceLengthFrames, double sourcePosition) {
  if (!std::isfinite(sourcePosition) || sourceLengthFrames <= 0) {
    return 0.0f;
  }
  const double clamped = std::max(0.0, std::min(static_cast<double>(sourceLengthFrames - 1), sourcePosition));
  const int64_t base = static_cast<int64_t>(std::floor(clamped));
  const double frac = clamped - static_cast<double>(base);
  const int64_t maxIndex = sourceLengthFrames - 1;
  const auto valueAt = [&](int64_t relativeFrame) {
    const int64_t clampedFrame = std::max<int64_t>(0, std::min<int64_t>(maxIndex, relativeFrame));
    return pool[static_cast<size_t>(sourceStartFrame + clampedFrame)];
  };
  if (base <= 0 || base + 2 > maxIndex) {
    const float a = valueAt(base);
    const float b = valueAt(base + 1);
    return a + static_cast<float>((b - a) * frac);
  }
  return cubicInterpolate(valueAt(base - 1), valueAt(base), valueAt(base + 1), valueAt(base + 2), frac);
}

} // namespace

Result Engine::startRecord(int track, int64_t startSample) {
  const Result result = startRecordReplacing(track, startSample);
  if (result.ok()) {
    recording_.replaceExisting = false;
  }
  return result;
}

Result Engine::startMuteRecord(int track, int64_t startSample) {
  std::array<bool, kTracks> restore{};
  for (int i = 0; i < kTracks; ++i) {
    restore[static_cast<size_t>(i)] = mixer_[static_cast<size_t>(i)].mute;
  }

  const Result result = startRecord(track, startSample);
  if (!result.ok()) {
    return result;
  }

  recording_.muteRecord = true;
  recording_.muteRecordRestore = restore;
  transport_.recordMode = RecordMode::Mute;
  const int activeTrack = recording_.track;
  for (int i = 0; i < kTracks; ++i) {
    mixer_[static_cast<size_t>(i)].mute = i != activeTrack;
  }
  return {};
}

Result Engine::startRecordReplacing(int track, int64_t startSample) {
  if (track < 0 || track >= kTracks) {
    return {ErrorCode::InvalidArgument};
  }
  if (recording_.active) {
    return {ErrorCode::InvalidState};
  }
  DualMachineState* machine = nullptr;
  if (dualTape_.enabled) {
    machine = findMachine(track < 2 ? 'A' : 'B');
    if (machine == nullptr) {
      return {ErrorCode::InvalidState};
    }
    startSample = machine->playheadSample;
  }
  if (startSample < 0 || startSample >= tapeLengthSamples_) {
    return {ErrorCode::InvalidArgument};
  }

  reserveRealtimeRecordCapacity();
  setTransportPhysicsBypassed(true);
  recording_.active = true;
  recording_.tapeId = transport_.activeTapeId;
  recording_.track = track;
  recording_.startSample = startSample;
  recording_.sourceStartFrame = static_cast<int64_t>(sourcePoolLeft_.size());
  recording_.frames = 0;
  recording_.direction = machine != nullptr ? machine->direction : transport_.direction;
  recording_.speed = machine != nullptr ? machine->speed : transport_.actualSpeed;
  recording_.machineId = machine != nullptr ? machine->id : 0;
  recording_.loopEnabled = machine != nullptr ? machine->loopEnabled : transport_.loopEnabled;
  recording_.loopStartSample = machine != nullptr ? machine->loopStartSample : transport_.loopStartSample;
  recording_.loopEndSample = machine != nullptr ? machine->loopEndSample : transport_.loopEndSample;
  recording_.replaceExisting = true;
  recording_.segmentCount = 1;
  recording_.segments[0] = {0, startSample, 0, recording_.direction, recording_.speed};
  transport_.isRecording = true;
  transport_.recordMode = RecordMode::Normal;
  if (machine != nullptr) {
    machine->playheadSample = startSample;
    dualPlaybackPosition_[static_cast<size_t>(machine->id == 'A' ? 0 : 1)] = static_cast<double>(startSample);
  } else {
    transport_.playheadSample = startSample;
    syncPlaybackPositionToTransport();
  }
  return {};
}

void Engine::reserveRealtimeRecordCapacity() {
  const size_t currentFrames = sourcePoolLeft_.size();
  const size_t tapeFrames = static_cast<size_t>(std::max<int64_t>(0, tapeLengthSamples_));
  const size_t requiredFrames =
      tapeFrames > sourcePoolLeft_.max_size() - currentFrames ? sourcePoolLeft_.max_size() : currentFrames + tapeFrames;
  sourcePoolLeft_.reserve(requiredFrames);
  sourcePoolRight_.reserve(requiredFrames);
}

void Engine::restoreMuteRecord(const Recording& recording) {
  if (!recording.muteRecord) {
    return;
  }
  for (int track = 0; track < kTracks; ++track) {
    mixer_[static_cast<size_t>(track)].mute = recording.muteRecordRestore[static_cast<size_t>(track)];
  }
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

  DualMachineState* machine = recording_.machineId != 0 ? findMachine(recording_.machineId) : nullptr;
  const int currentDirection = machine != nullptr ? machine->direction : transport_.direction;
  const double currentSpeed = machine != nullptr ? machine->speed : transport_.actualSpeed;
  if (recording_.segmentCount <= 0 ||
      recording_.segments[static_cast<size_t>(recording_.segmentCount - 1)].direction != currentDirection ||
      recording_.segments[static_cast<size_t>(recording_.segmentCount - 1)].speed != currentSpeed) {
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
  if (machine != nullptr) {
    DualMachineState loopMachine = *machine;
    loopMachine.loopEnabled = recording_.loopEnabled;
    loopMachine.loopStartSample = recording_.loopStartSample;
    loopMachine.loopEndSample = recording_.loopEndSample;
    machine->playheadSample = static_cast<int64_t>(
        std::llround(wrapOrClampMachinePlayhead(loopMachine, segment.startSample + tapeAdvance)));
    dualPlaybackPosition_[static_cast<size_t>(machine->id == 'A' ? 0 : 1)] = static_cast<double>(machine->playheadSample);
  } else {
    transport_.playheadSample = wrapOrClampPlayhead(segment.startSample + tapeAdvance);
    syncPlaybackPositionToTransport();
  }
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
  transport_.recordMode = RecordMode::Off;
  setTransportPhysicsBypassed(false);
  Transport beforeTransport = transport_;
  beforeTransport.playheadSample = rec.startSample;
  beforeTransport.selectedTakeId = 0;
  auto finishRecord = [&](Result result) {
    restoreMuteRecord(rec);
    return result;
  };

  if (rec.frames <= 0) {
    sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
    sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
    return finishRecord({ErrorCode::ZeroLengthTake});
  }

  const int sourceSlot = freeSourceSlot();
  if (sourceSlot < 0) {
    sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
    sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
    return finishRecord({ErrorCode::NoFreeSourceSlot});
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
    source.analog = makeSourceAnalogMetadata(SourceAnalogOperation::Recording,
                                             rec.track,
                                             rec.startSample,
                                             rec.frames,
                                             0,
                                             15.0 * std::max(0.0, std::abs(rec.speed)));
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
      return finishRecord({ErrorCode::ZeroLengthTake});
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
      return finishRecord(created);
    }
    delta.takeChanges[static_cast<size_t>(delta.takeChangeCount++)] = {takeId, {}, captureTakeState(takeId)};
    delta.sourceChanges[0] = {source.id, {}, captureSourceState(source.id)};
    delta.sourceChangeCount = 1;

    transport_.selectedTakeId = 0;
    transport_.activeTrack = rec.track;
    delta.afterTransport = transport_;
    *takeIdOut = takeId;
    pushUndo(delta);
    return finishRecord({});
  }

  const bool loopRecording = rec.loopEnabled && rec.loopEndSample > rec.loopStartSample;
  const int64_t loopStart = rec.loopStartSample;
  const int64_t loopEnd = rec.loopEndSample;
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
    return finishRecord({ErrorCode::ZeroLengthTake});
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

    if (loopRecording) {
      committedSourceFrames = committedFrames;
      std::vector<float> printedLeft(static_cast<size_t>(committedFrames), 0.0f);
      std::vector<float> printedRight(static_cast<size_t>(committedFrames), 0.0f);
      if (!rec.replaceExisting) {
        const StereoBuffer existingAudio = renderTrack(rec.track, recordStart, committedFrames);
        printedLeft = existingAudio.left;
        printedRight = existingAudio.right;
      }

      const double loopLength = static_cast<double>(loopEnd - loopStart);
      const double travel = static_cast<double>(rec.frames) * rec.speed;
      const double rawMin = rec.direction < 0 ? static_cast<double>(rec.startSample) - travel : static_cast<double>(rec.startSample);
      const double rawMax = rec.direction < 0 ? static_cast<double>(rec.startSample) : static_cast<double>(rec.startSample) + travel;
      for (int64_t frame = 0; frame < committedFrames; ++frame) {
        const double timeline = static_cast<double>(recordStart + frame);
        const int64_t firstWrap = static_cast<int64_t>(std::floor((rawMin - timeline) / loopLength)) - 1;
        const int64_t lastWrap = static_cast<int64_t>(std::ceil((rawMax - timeline) / loopLength)) + 1;
        for (int64_t wrap = firstWrap; wrap <= lastWrap; ++wrap) {
          const double rawTimeline = timeline + static_cast<double>(wrap) * loopLength;
          const double sourcePosition = rec.direction < 0
                                            ? (static_cast<double>(rec.startSample) - rawTimeline) / rec.speed
                                            : (rawTimeline - static_cast<double>(rec.startSample)) / rec.speed;
          if (sourcePosition < 0.0 || sourcePosition >= static_cast<double>(rec.frames)) {
            continue;
          }
          printedLeft[static_cast<size_t>(frame)] += sampleRecorded(recordedLeft, sourcePosition);
          printedRight[static_cast<size_t>(frame)] += sampleRecorded(recordedRight, sourcePosition);
        }
      }

      sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame + committedSourceFrames));
      sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame + committedSourceFrames));
      for (int64_t i = 0; i < committedSourceFrames; ++i) {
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
      std::vector<float> printedLeft(static_cast<size_t>(committedSourceFrames), 0.0f);
      std::vector<float> printedRight(static_cast<size_t>(committedSourceFrames), 0.0f);
      const double sourceToTimeline =
          static_cast<double>(committedFrames) / static_cast<double>(std::max<int64_t>(1, committedSourceFrames));
      for (int64_t i = 0; i < committedSourceFrames; ++i) {
        const double timeline = static_cast<double>(recordStart) + static_cast<double>(i) * sourceToTimeline;
        const auto existing = !rec.replaceExisting ? readAtInterpolated(rec.track, timeline) : std::array<float, kChannels>{0.0f, 0.0f};
        const double sourcePosition = reverseRecording
                                          ? (static_cast<double>(rec.startSample) - timeline) / rec.speed
                                          : (timeline - static_cast<double>(rec.startSample)) / rec.speed;
        printedLeft[static_cast<size_t>(i)] = existing[0] + sampleRecorded(recordedLeft, sourcePosition);
        printedRight[static_cast<size_t>(i)] = existing[1] + sampleRecorded(recordedRight, sourcePosition);
      }

      sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame + committedSourceFrames));
      sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame + committedSourceFrames));
      for (int64_t i = 0; i < committedSourceFrames; ++i) {
      const size_t frame = static_cast<size_t>(rec.sourceStartFrame + i);
        sourcePoolLeft_[frame] = printedLeft[static_cast<size_t>(i)];
        sourcePoolRight_[frame] = printedRight[static_cast<size_t>(i)];
      }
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
      return finishRecord({ErrorCode::NoFreeTakeSlot});
    }
    originalChangeIndexes[static_cast<size_t>(originalChangeCount++)] = changeIndex;

    if (take.start < recordStart) {
      if (pieceCount >= static_cast<int>(pieces.size())) {
        sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
        sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
        return finishRecord({ErrorCode::NoFreeTakeSlot});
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
        return finishRecord({ErrorCode::NoFreeTakeSlot});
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
  source.analog = makeSourceAnalogMetadata(SourceAnalogOperation::Recording,
                                           rec.track,
                                           rec.startSample,
                                           committedSourceFrames,
                                           0,
                                           15.0 * std::max(0.0, std::abs(rec.speed)));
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
      return finishRecord(pieceCreated);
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
      return finishRecord({ErrorCode::NoFreeTakeSlot});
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
    return finishRecord(created);
  }
  if (originalChangeCount > 0) {
    if (Take* take = findTake(*takeIdOut)) {
      const int64_t fade = autoFadeForLength(take->length);
      take->fadeIn = std::max(take->fadeIn, fade);
      take->fadeOut = std::max(take->fadeOut, fade);
    }
  }
  transport_.selectedTakeId = 0;
  transport_.activeTrack = rec.track;

  delta.afterTransport = transport_;
  const int newTakeChangeIndex = addCreatedTake(*takeIdOut);
  if (newTakeChangeIndex < 0) {
    applyDeltaBefore(delta);
    source.active = false;
    sourcePoolLeft_.resize(static_cast<size_t>(rec.sourceStartFrame));
    sourcePoolRight_.resize(static_cast<size_t>(rec.sourceStartFrame));
    return finishRecord({ErrorCode::NoFreeTakeSlot});
  }
  delta.takeChanges[static_cast<size_t>(newTakeChangeIndex)].after = captureTakeState(*takeIdOut);
  pushUndo(delta);
  return finishRecord({});
}

Result Engine::advanceTransport(int64_t frames) {
  if (frames < 0) {
    return {ErrorCode::InvalidArgument};
  }
  const double phaseSpeed = dualTape_.enabled ? 1.0 : livePhaseReadSpeedMultiplier(LivePhaseAssignment::Normal, playbackPosition_);
  const double signedSpeed = advanceTransportPhysicalSpeed(frames);
  const double delta = static_cast<double>(frames) * signedSpeed * phaseSpeed;
  playbackPosition_ = wrapOrClampPlayhead(playbackPosition_ + delta);
  transport_.playheadSample = static_cast<int64_t>(std::llround(playbackPosition_));
  return {};
}

Result Engine::processPlaybackBlock(const AudioBlock& output) {
  if (output.frames < 0 || (output.frames > 0 && (output.left == nullptr || output.right == nullptr))) {
    return {ErrorCode::InvalidArgument};
  }

  if (dualTape_.enabled) {
    for (int64_t i = 0; i < output.frames; ++i) {
      output.left[i] = 0.0f;
      output.right[i] = 0.0f;
      for (size_t machineIndex = 0; machineIndex < dualTape_.machines.size(); ++machineIndex) {
        DualMachineState& machine = dualTape_.machines[machineIndex];
        analog::TransportMotor& motor = dualMotors_[machineIndex];
        if (!motor.motionActive()) {
          continue;
        }
        if (machine.startDelaySamples > 0) {
          --machine.startDelaySamples;
          continue;
        }
        uint8_t mask = 0;
        for (int track : machine.tracks) {
          if (track >= 0 && track < kTracks) {
            mask |= static_cast<uint8_t>(1u << track);
          }
        }
        TapePathContext context = makeMonitorTapePathContext();
        context.sourceTrack = machine.tracks[0];
        const TapeHeadPosition head =
            computeTapeHeadPosition(dualPlaybackPosition_[machineIndex], context, std::abs(motor.physicalSpeed()));
        const auto sample = readMixAtFromTracks(head.physicalPosition, mask);
        output.left[i] += sample[0];
        output.right[i] += sample[1];

        const LivePhaseAssignment assignment = machine.id == 'A' ? LivePhaseAssignment::MachineA : LivePhaseAssignment::MachineB;
        const double phaseSpeed = livePhaseReadSpeedMultiplier(assignment, dualPlaybackPosition_[machineIndex]);
        const double signedSpeed = advanceDualMotorPhysicalSpeed(machineIndex, 1);
        const double next = dualPlaybackPosition_[machineIndex] + signedSpeed * phaseSpeed;
        dualPlaybackPosition_[machineIndex] = wrapOrClampMachinePlayhead(machine, next);
        machine.playheadSample = static_cast<int64_t>(std::llround(dualPlaybackPosition_[machineIndex]));
        if (!machine.loopEnabled && (next <= 0.0 || next >= static_cast<double>(tapeLengthSamples_ - 1))) {
          machine.isPlaying = false;
          syncDualMotorRuntime(machineIndex);
        }
      }
    }
    return {};
  }

  for (int64_t i = 0; i < output.frames; ++i) {
    if (!transport_.motionActive) {
      output.left[i] = 0.0f;
      output.right[i] = 0.0f;
      continue;
    }

    const TapePathContext context = makeMonitorTapePathContext();
    const TapeHeadPosition head = computeTapeHeadPosition(playbackPosition_, context, transport_.actualSpeed);
    const auto sample = readMixAt(head.physicalPosition);
    output.left[i] = sample[0];
    output.right[i] = sample[1];

    const double phaseSpeed = livePhaseReadSpeedMultiplier(LivePhaseAssignment::Normal, playbackPosition_);
    const double signedSpeed = advanceTransportPhysicalSpeed(1);
    const double delta = signedSpeed * phaseSpeed;
    const double next = playbackPosition_ + delta;
    playbackPosition_ = wrapOrClampPlayhead(next);
    transport_.playheadSample = static_cast<int64_t>(std::llround(playbackPosition_));
    if (!transport_.loopEnabled && (next <= 0.0 || next >= static_cast<double>(tapeLengthSamples_))) {
      transport_.isPlaying = false;
      transport_.motorEnabled = false;
      transport_.motionActive = false;
      if (transportPhysicsActive()) {
        transport_.targetSpeed = 0.0;
        transport_.actualSpeed = 0.0;
        transportMotor_.stopImmediately();
      }
      syncPlaybackPositionToTransport();
    }
  }

  return {};
}

Result Engine::processRecordMonitorBlock(const AudioBlock& output) const {
  if (output.frames < 0 || (output.frames > 0 && (output.left == nullptr || output.right == nullptr))) {
    return {ErrorCode::InvalidArgument};
  }
  if (!recording_.active) {
    for (int64_t i = 0; i < output.frames; ++i) {
      output.left[i] = 0.0f;
      output.right[i] = 0.0f;
    }
    return {};
  }

  const DualMachineState* machine = recording_.machineId != 0 ? findMachine(recording_.machineId) : nullptr;
  const double start = machine != nullptr ? static_cast<double>(machine->playheadSample)
                                          : static_cast<double>(transport_.playheadSample);
  const double speed = machine != nullptr ? machine->speed : transport_.actualSpeed;
  const int direction = machine != nullptr ? machine->direction : transport_.direction;
  const uint8_t sourceMask = static_cast<uint8_t>(0x0fu & ~(1u << recording_.track));

  auto wrapOrClampRecordingSample = [&](double sample) {
    if (recording_.loopEnabled && recording_.loopEndSample > recording_.loopStartSample) {
      const double loopStart = static_cast<double>(recording_.loopStartSample);
      const double loopLength = static_cast<double>(recording_.loopEndSample - recording_.loopStartSample);
      double offset = std::fmod(sample - loopStart, loopLength);
      if (offset < 0.0) {
        offset += loopLength;
      }
      return loopStart + offset;
    }
    return std::max(0.0, std::min(sample, static_cast<double>(tapeLengthSamples_ - 1)));
  };

  for (int64_t i = 0; i < output.frames; ++i) {
    const double samplePosition =
        wrapOrClampRecordingSample(start + static_cast<double>(i) * speed * static_cast<double>(direction));
    const TapeHeadPosition head =
        computeTapeHeadPosition(samplePosition, makeRecordMonitorTapePathContext(), speed);
    const auto sample = readMixAtFromTracks(head.physicalPosition, sourceMask);
    output.left[i] = sample[0];
    output.right[i] = sample[1];
  }
  return {};
}

TapePathContext Engine::makeMonitorTapePathContext() const {
  TapePathContext context;
  context.kind = TapePathKind::Monitor;
  context.captureTransport = analogTape_.modules.transportPhysics || analogTape_.modules.wowFlutter;
  context.commitColor = false;
  context.commitNoiseWear = false;
  context.commitGenerationLoss = false;
  context.seed = analogTape_.wowFlutterSeed;
  return context;
}

TapePathContext Engine::makeRecordMonitorTapePathContext() const {
  TapePathContext context = makeMonitorTapePathContext();
  context.kind = TapePathKind::RecordMonitor;
  context.targetTrack = recording_.track;
  return context;
}

TapePathContext Engine::makeResampleTapePathContext() const {
  TapePathContext context;
  context.kind = TapePathKind::Resample;
  context.captureTransport = analogTape_.modules.transportPhysics || analogTape_.modules.wowFlutter;
  context.commitColor = analogTape_.modules.color;
  context.commitNoiseWear = analogTape_.modules.noiseWear;
  context.commitGenerationLoss = analogTape_.modules.generationLoss;
  context.seed = analogTape_.wowFlutterSeed ^ analogTape_.noiseWearSeed;
  context.targetTrack = resample_.targetTrack;
  return context;
}

TapeHeadPosition Engine::computeTapeHeadPosition(double nominalPosition,
                                                 const TapePathContext& context,
                                                 double speed) const {
  return analog::computeTapeHeadPosition(nominalPosition, context, speed);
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
  if (sourcePosition < 0.0 || sourcePosition > static_cast<double>(source->lengthFrames - 1)) {
    return {0.0f, 0.0f};
  }

  const float fadeGain = fadeGainForOffset(offsetOnTape, take->length, take->fadeIn, take->fadeOut);
  const float left = readSourceCubic(sourcePoolLeft_, source->startFrame, source->lengthFrames, sourcePosition) * fadeGain;
  const float right = readSourceCubic(sourcePoolRight_, source->startFrame, source->lengthFrames, sourcePosition) * fadeGain;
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
  if (sourcePosition < 0.0 || sourcePosition > static_cast<double>(source->lengthFrames - 1)) {
    return {0.0f, 0.0f};
  }

  const int64_t fadeOffset = static_cast<int64_t>(std::floor(offsetOnTape));
  const float fadeGain = fadeGainForOffset(fadeOffset, take->length, take->fadeIn, take->fadeOut);
  const float left = readSourceCubic(sourcePoolLeft_, source->startFrame, source->lengthFrames, sourcePosition) * fadeGain;
  const float right = readSourceCubic(sourcePoolRight_, source->startFrame, source->lengthFrames, sourcePosition) * fadeGain;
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

std::array<float, kChannels> Engine::readMachineAt(char machineId, double timelineSample) const {
  const DualMachineState* machine = findMachine(machineId);
  if (machine == nullptr || !std::isfinite(timelineSample)) {
    return {0.0f, 0.0f};
  }
  uint8_t mask = 0;
  for (int track : machine->tracks) {
    if (track >= 0 && track < kTracks) {
      mask |= static_cast<uint8_t>(1u << track);
    }
  }
  return readMixAtFromTracks(wrapOrClampMachinePlayhead(*machine, timelineSample), mask);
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

StereoBuffer Engine::renderMachineMix(char machineId, int64_t lengthSamples) const {
  StereoBuffer output;
  const DualMachineState* machine = findMachine(machineId);
  if (machine == nullptr || lengthSamples <= 0) {
    return output;
  }

  output.left.resize(static_cast<size_t>(lengthSamples), 0.0f);
  output.right.resize(static_cast<size_t>(lengthSamples), 0.0f);

  uint8_t mask = 0;
  for (int track : machine->tracks) {
    if (track >= 0 && track < kTracks) {
      mask |= static_cast<uint8_t>(1u << track);
    }
  }

  for (int64_t i = 0; i < lengthSamples; ++i) {
    if (i < machine->startDelaySamples) {
      continue;
    }
    const double rawPosition = static_cast<double>(machine->playheadSample) +
                               static_cast<double>(i - machine->startDelaySamples) * machine->speed *
                                   static_cast<double>(machine->direction);
    const double position = wrapOrClampMachinePlayhead(*machine, rawPosition);
    const auto sample = readMixAtFromTracks(position, mask);
    output.left[static_cast<size_t>(i)] = sample[0];
    output.right[static_cast<size_t>(i)] = sample[1];
  }

  return output;
}

StereoBuffer Engine::renderDualMix(int64_t lengthSamples) const {
  StereoBuffer output;
  if (lengthSamples <= 0) {
    return output;
  }

  output.left.resize(static_cast<size_t>(lengthSamples), 0.0f);
  output.right.resize(static_cast<size_t>(lengthSamples), 0.0f);
  for (const char machineId : {'A', 'B'}) {
    const StereoBuffer machine = renderMachineMix(machineId, lengthSamples);
    for (int64_t i = 0; i < lengthSamples; ++i) {
      output.left[static_cast<size_t>(i)] += machine.left[static_cast<size_t>(i)];
      output.right[static_cast<size_t>(i)] += machine.right[static_cast<size_t>(i)];
    }
  }
  return output;
}

Result Engine::waveformForTakeView(int takeId,
                                   int64_t viewStartSample,
                                   int64_t viewLengthSamples,
                                   int binCount,
                                   std::vector<float>* peaksOut) const {
  if (takeId <= 0 || viewStartSample < 0 || viewLengthSamples <= 0 || binCount <= 0 || binCount > 2048 ||
      peaksOut == nullptr) {
    return {ErrorCode::InvalidArgument};
  }

  const Take* take = findTake(takeId);
  if (take == nullptr || !take->active || take->tapeId != transport_.activeTapeId) {
    return {ErrorCode::TakeNotFound};
  }
  const Source* source = findSource(take->sourceId);
  if (source == nullptr) {
    return {ErrorCode::SourceNotFound};
  }

  peaksOut->assign(static_cast<size_t>(binCount), 0.0f);
  const int64_t viewEndSample = viewStartSample + viewLengthSamples;
  const int64_t takeEnd = take->start + take->length;
  if (viewEndSample <= take->start || viewStartSample >= takeEnd) {
    return {};
  }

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

  for (int bin = 0; bin < binCount; ++bin) {
    const int64_t binStart = viewStartSample + (viewLengthSamples * bin) / binCount;
    const int64_t rawBinEnd = viewStartSample + (viewLengthSamples * (bin + 1)) / binCount;
    const int64_t binEnd = rawBinEnd > binStart ? rawBinEnd : binStart + 1;
    const int64_t overlapStart = std::max<int64_t>(binStart, take->start);
    const int64_t overlapEnd = std::min<int64_t>(binEnd, takeEnd);
    if (overlapEnd <= overlapStart) {
      continue;
    }

    const int64_t sourceStartOffset = sourceOffsetFor(*take, overlapStart - take->start);
    const int64_t sourceEndOffset = std::max<int64_t>(sourceStartOffset + 1, sourceOffsetFor(*take, overlapEnd - take->start));
    const int64_t sourceStartFrame = source->startFrame + take->sourceStart + sourceStartOffset;
    const int64_t sourceEndFrame =
        std::min<int64_t>(source->startFrame + take->sourceStart + take->sourceLength,
                          source->startFrame + take->sourceStart + sourceEndOffset);
    const int64_t span = std::max<int64_t>(1, sourceEndFrame - sourceStartFrame);
    const int64_t stride = std::max<int64_t>(1, span / 32);

    float peak = 0.0f;
    for (int64_t frame = sourceStartFrame; frame < sourceEndFrame; frame += stride) {
      if (frame < 0 || frame >= static_cast<int64_t>(sourcePoolLeft_.size())) {
        continue;
      }
      const size_t index = static_cast<size_t>(frame);
      const float left = std::abs(sourcePoolLeft_[index]);
      const float right = index < sourcePoolRight_.size() ? std::abs(sourcePoolRight_[index]) : left;
      peak = std::max(peak, std::max(left, right));
    }
    (*peaksOut)[static_cast<size_t>(bin)] = std::min(1.0f, peak);
  }

  return {};
}

int64_t Engine::contentEndSample() const {
  return activeTapeContentEnd();
}

Result Engine::startRecordingSegment() {
  if (!recording_.active) {
    return {ErrorCode::InvalidState};
  }
  const DualMachineState* machine = recording_.machineId != 0 ? findMachine(recording_.machineId) : nullptr;
  const int64_t playhead = machine != nullptr ? machine->playheadSample : transport_.playheadSample;
  const int direction = machine != nullptr ? machine->direction : transport_.direction;
  const double speed = machine != nullptr ? machine->speed : transport_.actualSpeed;
  if (recording_.segmentCount > 0) {
    const Recording::Segment& current = recording_.segments[static_cast<size_t>(recording_.segmentCount - 1)];
    if (current.frames <= 0) {
      recording_.segments[static_cast<size_t>(recording_.segmentCount - 1)] = {
          recording_.frames, playhead, 0, direction, speed};
      recording_.direction = direction;
      recording_.speed = speed;
      return {};
    }
  }
  if (recording_.segmentCount >= kMaxRecordSegments) {
    return {ErrorCode::InvalidState};
  }
  recording_.segments[static_cast<size_t>(recording_.segmentCount++)] = {
      recording_.frames, playhead, 0, direction, speed};
  recording_.direction = direction;
  recording_.speed = speed;
  return {};
}

} // namespace useless_taper
