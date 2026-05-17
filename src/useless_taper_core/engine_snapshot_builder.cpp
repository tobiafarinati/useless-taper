#include "useless_taper_core/engine.hpp"

#include <algorithm>

namespace useless_taper {

Snapshot Engine::snapshot() const {
  Snapshot snap;
  snap.transport = transport_;
  snap.dualTape = dualTape_;
  snap.phase = phase_;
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
    const DualMachineState* previewMachine = recording_.machineId != 0 ? findMachine(recording_.machineId) : nullptr;
    const int64_t previewPlayhead = previewMachine != nullptr ? previewMachine->playheadSample : transport_.playheadSample;
    snap.recordingPreview.startSample = std::min(recording_.startSample, previewPlayhead);
    snap.recordingPreview.lengthSamples =
        std::max<int64_t>(1, std::abs(previewPlayhead - recording_.startSample) + 1);
    snap.recordingPreview.waveform = waveformForSourceRange(recording_.sourceStartFrame, recording_.frames);
    if (recording_.direction < 0) {
      std::reverse(snap.recordingPreview.waveform.begin(), snap.recordingPreview.waveform.end());
    }
    snap.recordingPreview.waveformBinCount = kWaveformBins;
  }

  return snap;
}

} // namespace useless_taper
