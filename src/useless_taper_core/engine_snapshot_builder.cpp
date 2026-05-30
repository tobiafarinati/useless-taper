#include "useless_taper_core/engine.hpp"

#include <algorithm>
#include <cmath>

namespace useless_taper {

namespace {

float sampleRecordedPool(const std::vector<float>& pool, int64_t sourceStartFrame, int64_t frames, double sourcePosition) {
  if (frames <= 0 || pool.empty() || !std::isfinite(sourcePosition)) {
    return 0.0f;
  }
  const double clamped = std::max(0.0, std::min(static_cast<double>(frames - 1), sourcePosition));
  const int64_t index0 = static_cast<int64_t>(std::floor(clamped));
  const int64_t index1 = std::min<int64_t>(frames - 1, index0 + 1);
  const double frac = clamped - static_cast<double>(index0);
  const size_t frame0 = static_cast<size_t>(sourceStartFrame + index0);
  const size_t frame1 = static_cast<size_t>(sourceStartFrame + index1);
  if (frame0 >= pool.size() || frame1 >= pool.size()) {
    return 0.0f;
  }
  return pool[frame0] + static_cast<float>((pool[frame1] - pool[frame0]) * frac);
}

} // namespace

Snapshot Engine::snapshot() const {
  Snapshot snap;
  snap.transport = transport_;
  snap.dualTape = dualTape_;
  snap.phase = phase_;
  snap.analogTape = analogTape_;
  snap.phasePrintPreview = phasePrintPreview_;
  snap.resample = resample_;
  snap.transfer = transfer_;
  snap.mixer = mixer_;
  snap.grid = grids_[static_cast<size_t>(transport_.activeTapeId)];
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
                      take.selected || take.id == transport_.selectedTakeId};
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
  snap.dualTape = dualTape_;
  snap.phase = phase_;
  snap.analogTape = analogTape_;
  snap.phasePrintPreview = phasePrintPreview_;
  snap.resample = resample_;
  snap.transfer = transfer_;
  snap.mixer = mixer_;
  snap.grid = grids_[static_cast<size_t>(transport_.activeTapeId)];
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
                      take.selected || take.id == transport_.selectedTakeId};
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

  if (recording_.active && recording_.frames > 0) {
    snap.recordingPreview.valid = true;
    snap.recordingPreview.track = recording_.track;
    const bool loopRecording = recording_.loopEnabled && recording_.loopEndSample > recording_.loopStartSample;
    int64_t previewStart = tapeLengthSamples_;
    int64_t previewEnd = 0;
    bool previewWrapsLoop = false;

    for (int segmentIndex = 0; segmentIndex < recording_.segmentCount; ++segmentIndex) {
      const Recording::Segment& segment = recording_.segments[static_cast<size_t>(segmentIndex)];
      if (segment.frames <= 0) {
        continue;
      }
      const int64_t timelineFrames =
          std::max<int64_t>(1, static_cast<int64_t>(std::llround(static_cast<double>(segment.frames) * segment.speed)));
      int64_t start = segment.direction < 0 ? segment.startSample - timelineFrames + 1 : segment.startSample;
      int64_t end = segment.direction < 0 ? segment.startSample + 1 : segment.startSample + timelineFrames;
      if (loopRecording) {
        const int64_t loopStart = recording_.loopStartSample;
        const int64_t loopEnd = recording_.loopEndSample;
        const int64_t loopLength = loopEnd - loopStart;
        const int64_t rawStart = start;
        const int64_t rawEnd = end;
        previewWrapsLoop = previewWrapsLoop || rawStart < loopStart || rawEnd > loopEnd || (rawEnd - rawStart) >= loopLength;
        while (start < loopStart) {
          start += loopLength;
        }
        while (start >= loopEnd) {
          start -= loopLength;
        }
        end = std::min<int64_t>(loopEnd, start + std::max<int64_t>(1, std::min<int64_t>(timelineFrames, loopLength)));
        if (previewWrapsLoop) {
          previewStart = loopStart;
          previewEnd = loopEnd;
          break;
        }
      } else {
        previewStart = std::min(previewStart, start);
        previewEnd = std::max(previewEnd, end);
      }
      previewStart = std::min(previewStart, start);
      previewEnd = std::max(previewEnd, end);
    }

    previewStart = std::max<int64_t>(0, std::min<int64_t>(previewStart, tapeLengthSamples_ - 1));
    previewEnd = std::max<int64_t>(previewStart + 1, std::min<int64_t>(previewEnd, tapeLengthSamples_));
    snap.recordingPreview.startSample = previewStart;
    snap.recordingPreview.lengthSamples = previewEnd - previewStart;

    const double loopLength = loopRecording ? static_cast<double>(recording_.loopEndSample - recording_.loopStartSample) : 0.0;
    const auto previewSampleAt = [&](int64_t timelineSample) {
      std::array<float, kChannels> sample =
          !recording_.replaceExisting ? readAtInterpolated(recording_.track, static_cast<double>(timelineSample))
                                      : std::array<float, kChannels>{0.0f, 0.0f};
      for (int segmentIndex = 0; segmentIndex < recording_.segmentCount; ++segmentIndex) {
        const Recording::Segment& segment = recording_.segments[static_cast<size_t>(segmentIndex)];
        if (segment.frames <= 0 || segment.speed <= 0.0) {
          continue;
        }
        const double travel = static_cast<double>(segment.frames) * segment.speed;
        const double rawMin = segment.direction < 0 ? static_cast<double>(segment.startSample) - travel
                                                    : static_cast<double>(segment.startSample);
        const double rawMax = segment.direction < 0 ? static_cast<double>(segment.startSample)
                                                    : static_cast<double>(segment.startSample) + travel;
        int64_t firstWrap = 0;
        int64_t lastWrap = 0;
        if (loopRecording && loopLength > 0.0) {
          firstWrap = static_cast<int64_t>(std::floor((rawMin - static_cast<double>(timelineSample)) / loopLength)) - 1;
          lastWrap = static_cast<int64_t>(std::ceil((rawMax - static_cast<double>(timelineSample)) / loopLength)) + 1;
        }
        for (int64_t wrap = firstWrap; wrap <= lastWrap; ++wrap) {
          const double rawTimeline = static_cast<double>(timelineSample) + static_cast<double>(wrap) * loopLength;
          const double sourcePosition = segment.direction < 0
                                            ? static_cast<double>(segment.sourceOffset) +
                                                  (static_cast<double>(segment.startSample) - rawTimeline) / segment.speed
                                            : static_cast<double>(segment.sourceOffset) +
                                                  (rawTimeline - static_cast<double>(segment.startSample)) / segment.speed;
          if (sourcePosition < static_cast<double>(segment.sourceOffset) ||
              sourcePosition >= static_cast<double>(segment.sourceOffset + segment.frames)) {
            continue;
          }
          sample[0] += sampleRecordedPool(sourcePoolLeft_, recording_.sourceStartFrame, recording_.frames, sourcePosition);
          sample[1] += sampleRecordedPool(sourcePoolRight_, recording_.sourceStartFrame, recording_.frames, sourcePosition);
        }
      }
      return sample;
    };

    const int64_t previewFrames = snap.recordingPreview.lengthSamples;
    for (int bin = 0; bin < kWaveformBins; ++bin) {
      const int64_t begin = (static_cast<int64_t>(bin) * previewFrames) / kWaveformBins;
      int64_t end = (static_cast<int64_t>(bin + 1) * previewFrames) / kWaveformBins;
      if (end <= begin) {
        end = std::min<int64_t>(previewFrames, begin + 1);
      }
      const int64_t span = std::max<int64_t>(1, end - begin);
      const int64_t stride = std::max<int64_t>(1, span / 24);
      float peak = 0.0f;
      for (int64_t frame = begin; frame < end; frame += stride) {
        const auto sample = previewSampleAt(previewStart + frame);
        peak = std::max(peak, static_cast<float>(std::fabs(sample[0])));
        peak = std::max(peak, static_cast<float>(std::fabs(sample[1])));
      }
      snap.recordingPreview.waveform[static_cast<size_t>(bin)] = std::min(1.0f, peak);
    }
    snap.recordingPreview.waveformBinCount = kWaveformBins;
  }

  return snap;
}

} // namespace useless_taper
