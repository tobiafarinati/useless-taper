#include "useless_taper_core/engine.hpp"

#include <algorithm>

namespace useless_taper {

Result Engine::setMachineLoop(char machineId, int64_t startSample, int64_t endSample, bool enabled) {
  DualMachineState* machine = findMachine(machineId);
  if (machine == nullptr || startSample < 0 || endSample <= startSample || endSample > tapeLengthSamples_) {
    return {ErrorCode::InvalidArgument};
  }
  machine->loopStartSample = startSample;
  machine->loopEndSample = endSample;
  machine->loopEnabled = enabled;
  if (enabled && (machine->playheadSample < startSample || machine->playheadSample >= endSample)) {
    machine->playheadSample = startSample;
    const int index = machine->id == 'A' ? 0 : 1;
    dualPlaybackPosition_[static_cast<size_t>(index)] = static_cast<double>(machine->playheadSample);
  }
  return {};
}

Result Engine::toggleLoop() {
  if (!transport_.loopEnabled || transport_.loopEndSample <= transport_.loopStartSample) {
    const int64_t startSample = loopEditDefaultStartSample('\0');
    const int64_t endSample = std::min<int64_t>(tapeLengthSamples_, startSample + sampleRate_);
    return setLoop(startSample, std::max(startSample + 1, endSample), true);
  }
  transport_.loopEnabled = false;
  return {};
}

Result Engine::toggleMachineLoop(char machineId) {
  DualMachineState* machine = findMachine(machineId);
  if (machine == nullptr) {
    return {ErrorCode::InvalidArgument};
  }
  if (!machine->loopEnabled || machine->loopEndSample <= machine->loopStartSample) {
    const int64_t startSample = loopEditDefaultStartSample(machineId);
    const int64_t endSample = std::min<int64_t>(tapeLengthSamples_, startSample + sampleRate_);
    return setMachineLoop(machineId, startSample, std::max(startSample + 1, endSample), true);
  }
  machine->loopEnabled = false;
  return {};
}

Result Engine::beginLoopEdit(int mode, int64_t sample) {
  if (sample < 0) {
    return {ErrorCode::InvalidArgument};
  }
  const LoopEditMode editMode = mode == 1 ? LoopEditMode::Move
                              : mode == 2 ? LoopEditMode::ResizeStart
                              : mode == 3 ? LoopEditMode::ResizeEnd
                                          : LoopEditMode::Create;
  loopEdit_.active = true;
  loopEdit_.target = LoopEditTarget::Main;
  loopEdit_.machineId = '\0';
  loopEdit_.mode = editMode;
  loopEdit_.anchorSample = std::max<int64_t>(0, std::min<int64_t>(sample, tapeLengthSamples_));
  loopEdit_.baseStart = transport_.loopStartSample;
  loopEdit_.baseEnd = transport_.loopEndSample;
  applyLoopEditSample(loopEdit_.anchorSample);
  return {};
}

Result Engine::beginMachineLoopEdit(char machineId, int mode, int64_t sample) {
  DualMachineState* machine = findMachine(machineId);
  if (machine == nullptr || sample < 0) {
    return {ErrorCode::InvalidArgument};
  }
  const LoopEditMode editMode = mode == 1 ? LoopEditMode::Move
                              : mode == 2 ? LoopEditMode::ResizeStart
                              : mode == 3 ? LoopEditMode::ResizeEnd
                                          : LoopEditMode::Create;
  loopEdit_.active = true;
  loopEdit_.target = LoopEditTarget::Machine;
  loopEdit_.machineId = machineId;
  loopEdit_.mode = editMode;
  loopEdit_.anchorSample = std::max<int64_t>(0, std::min<int64_t>(sample, tapeLengthSamples_));
  loopEdit_.baseStart = machine->loopStartSample;
  loopEdit_.baseEnd = machine->loopEndSample;
  applyLoopEditSample(loopEdit_.anchorSample);
  return {};
}

Result Engine::updateLoopEdit(int64_t sample) {
  if (!loopEdit_.active || sample < 0) {
    return {ErrorCode::InvalidState};
  }
  applyLoopEditSample(sample);
  return {};
}

Result Engine::endLoopEdit() {
  if (!loopEdit_.active) {
    return {ErrorCode::InvalidState};
  }
  if (loopEdit_.target == LoopEditTarget::Machine) {
    DualMachineState* machine = findMachine(loopEdit_.machineId);
    if (machine != nullptr && machine->loopEndSample <= machine->loopStartSample) {
      machine->loopEnabled = false;
    }
  } else if (transport_.loopEndSample <= transport_.loopStartSample) {
    transport_.loopEnabled = false;
  }
  loopEdit_ = {};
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

void Engine::applyLoopEditSample(int64_t sample) {
  const int64_t clampedSample = std::max<int64_t>(0, std::min<int64_t>(sample, tapeLengthSamples_));
  int64_t* start = &transport_.loopStartSample;
  int64_t* end = &transport_.loopEndSample;
  bool* enabled = &transport_.loopEnabled;
  if (loopEdit_.target == LoopEditTarget::Machine) {
    if (DualMachineState* machine = findMachine(loopEdit_.machineId)) {
      start = &machine->loopStartSample;
      end = &machine->loopEndSample;
      enabled = &machine->loopEnabled;
    }
  }

  if (loopEdit_.mode == LoopEditMode::Move) {
    const int64_t delta = clampedSample - loopEdit_.anchorSample;
    const int64_t length = std::max<int64_t>(1, loopEdit_.baseEnd - loopEdit_.baseStart);
    *start = std::max<int64_t>(0, std::min<int64_t>(tapeLengthSamples_ - length, loopEdit_.baseStart + delta));
    *end = *start + length;
  } else if (loopEdit_.mode == LoopEditMode::ResizeStart) {
    *start = std::max<int64_t>(0, std::min<int64_t>(clampedSample, loopEdit_.baseEnd - 1));
    *end = loopEdit_.baseEnd;
  } else if (loopEdit_.mode == LoopEditMode::ResizeEnd) {
    *start = loopEdit_.baseStart;
    *end = std::min<int64_t>(tapeLengthSamples_, std::max<int64_t>(clampedSample, loopEdit_.baseStart + 1));
  } else {
    *start = std::min(loopEdit_.anchorSample, clampedSample);
    *end = std::max(loopEdit_.anchorSample, clampedSample);
    if (*end <= *start) {
      *end = std::min<int64_t>(tapeLengthSamples_, *start + 1);
    }
  }
  *enabled = *end > *start;
}

} // namespace useless_taper
