#include "useless_taper_core/engine.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>

namespace useless_taper {

Engine::Engine(int sampleRate, int64_t tapeLengthSamples)
    : sampleRate_(sampleRate),
      tapeLengthSamples_(tapeLengthSamples > 0 ? tapeLengthSamples
                                               : static_cast<int64_t>(sampleRate) * kDefaultTapeLengthSeconds) {
  dualTape_.machines[0].id = 'A';
  dualTape_.machines[0].tracks = {0, 1};
  dualTape_.machines[1].id = 'B';
  dualTape_.machines[1].tracks = {2, 3};
  dualPlaybackPosition_[0] = static_cast<double>(dualTape_.machines[0].playheadSample);
  dualPlaybackPosition_[1] = static_cast<double>(dualTape_.machines[1].playheadSample);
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
  if (dualTape_.enabled) {
    dualTape_.machines[0].isPlaying = true;
    dualTape_.machines[1].isPlaying = true;
    return {};
  }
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
  if (dualTape_.enabled) {
    const bool anyPlaying = dualTape_.machines[0].isPlaying || dualTape_.machines[1].isPlaying;
    if (anyPlaying) {
      dualTape_.machines[0].isPlaying = false;
      dualTape_.machines[1].isPlaying = false;
    } else {
      static_cast<void>(seekMachine('A', 0));
      static_cast<void>(seekMachine('B', 0));
    }
    return {};
  }
  transport_.isPlaying = false;
  syncPlaybackPositionToTransport();
  return {};
}

Result Engine::setTransportDirection(int direction) {
  if (direction != -1 && direction != 1) {
    return {ErrorCode::InvalidArgument};
  }
  if (dualTape_.enabled) {
    dualTape_.globalDirection = direction;
    syncDualMachineDirections();
    transport_.direction = direction;
    if (recording_.active) {
      return startRecordingSegment();
    }
    return {};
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
  if (dualTape_.enabled) {
    dualTape_.machines[0].speed = speed;
    dualTape_.machines[1].speed = speed;
    transport_.desiredSpeed = speed;
    transport_.targetSpeed = speed;
    transport_.actualSpeed = speed;
    if (recording_.active) {
      return startRecordingSegment();
    }
    return {};
  }
  transport_.desiredSpeed = speed;
  transport_.targetSpeed = speed;
  transport_.actualSpeed = speed;
  if (recording_.active) {
    return startRecordingSegment();
  }
  return {};
}

Result Engine::setDualMode(bool enabled) {
  dualTape_.enabled = enabled;
  if (enabled) {
    dualTape_.globalDirection = transport_.direction;
    dualTape_.machines[0].speed = transport_.actualSpeed;
    dualTape_.machines[1].speed = transport_.actualSpeed;
    syncDualMachineDirections();
  }
  return {};
}

Result Engine::setMachinePlay(char machineId, bool playing) {
  DualMachineState* machine = findMachine(machineId);
  if (machine == nullptr) {
    return {ErrorCode::InvalidArgument};
  }
  machine->isPlaying = playing;
  return {};
}

Result Engine::stopMachine(char machineId) {
  DualMachineState* machine = findMachine(machineId);
  if (machine == nullptr) {
    return {ErrorCode::InvalidArgument};
  }
  if (machine->isPlaying) {
    machine->isPlaying = false;
    return {};
  }
  return seekMachine(machine->id, 0);
}

Result Engine::seekMachine(char machineId, int64_t sample) {
  DualMachineState* machine = findMachine(machineId);
  if (machine == nullptr || sample < 0) {
    return {ErrorCode::InvalidArgument};
  }
  dualTape_.activeMachineId = machine->id;
  machine->playheadSample = std::min<int64_t>(sample, tapeLengthSamples_ - 1);
  machine->startDelaySamples = 0;
  const int index = machine->id == 'A' ? 0 : 1;
  dualPlaybackPosition_[static_cast<size_t>(index)] = static_cast<double>(machine->playheadSample);
  return {};
}

Result Engine::setMachineSpeed(char machineId, double speed) {
  DualMachineState* machine = findMachine(machineId);
  if (machine == nullptr || !std::isfinite(speed) || speed <= 0.0 || speed > 8.0) {
    return {ErrorCode::InvalidArgument};
  }
  machine->speed = speed;
  return {};
}

Result Engine::setMachineDirection(char machineId, int direction) {
  DualMachineState* machine = findMachine(machineId);
  if (machine == nullptr || (direction != 1 && direction != -1)) {
    return {ErrorCode::InvalidArgument};
  }
  machine->localDirection = direction;
  syncDualMachineDirections();
  return {};
}

Result Engine::syncMachine(char targetMachineId, char sourceMachineId) {
  DualMachineState* target = findMachine(targetMachineId);
  const DualMachineState* source = findMachine(sourceMachineId);
  if (target == nullptr || source == nullptr || target->id == source->id) {
    return {ErrorCode::InvalidArgument};
  }
  const double targetSample = wrapOrClampMachinePlayhead(*target, static_cast<double>(source->playheadSample));
  for (DualMachineState& machine : dualTape_.machines) {
    machine.startDelaySamples = 0;
  }
  return seekMachine(target->id, static_cast<int64_t>(std::llround(targetSample)));
}

Result Engine::resyncMachine(char targetMachineId, char sourceMachineId) {
  return syncMachine(targetMachineId, sourceMachineId);
}

Result Engine::setMachineDrift(char targetMachineId, char sourceMachineId, int64_t offsetSamples) {
  DualMachineState* target = findMachine(targetMachineId);
  DualMachineState* source = findMachine(sourceMachineId);
  if (target == nullptr || source == nullptr || target->id == source->id) {
    return {ErrorCode::InvalidArgument};
  }
  int64_t targetSample = target->playheadSample;
  int64_t targetDelaySamples = 0;
  const int64_t maxSample = tapeLengthSamples_ - 1;
  const long double rawTargetSample =
      static_cast<long double>(source->playheadSample) + static_cast<long double>(offsetSamples);
  if (target->loopEnabled) {
    targetSample = static_cast<int64_t>(
        std::llround(wrapOrClampMachinePlayhead(*target, static_cast<double>(rawTargetSample))));
  } else {
    long double desiredTarget = rawTargetSample;
    if (desiredTarget < 0.0L) {
      targetDelaySamples = static_cast<int64_t>(std::llround(-desiredTarget));
      desiredTarget = 0.0L;
    } else if (desiredTarget > static_cast<long double>(maxSample)) {
      desiredTarget = static_cast<long double>(maxSample);
    }
    targetSample = static_cast<int64_t>(std::llround(desiredTarget));
  }
  dualTape_.driftEnabled = true;
  dualTape_.driftSourceMachineId = source->id;
  dualTape_.driftTargetMachineId = target->id;
  dualTape_.driftOffsetSamples = offsetSamples;
  source->startDelaySamples = 0;
  Result result = seekMachine(target->id, targetSample);
  if (!result.ok()) {
    return result;
  }
  target = findMachine(targetMachineId);
  if (target != nullptr) {
    target->startDelaySamples = targetDelaySamples;
  }
  return {};
}

Result Engine::clearMachineDrift() {
  dualTape_.driftEnabled = false;
  dualTape_.driftSourceMachineId = 'A';
  dualTape_.driftTargetMachineId = 'B';
  dualTape_.driftOffsetSamples = 0;
  for (DualMachineState& machine : dualTape_.machines) {
    machine.startDelaySamples = 0;
  }
  return {};
}

Result Engine::advanceMachineTransport(char machineId, int64_t frames) {
  DualMachineState* machine = findMachine(machineId);
  if (machine == nullptr || frames < 0) {
    return {ErrorCode::InvalidArgument};
  }
  if (!machine->isPlaying || frames == 0) {
    return {};
  }
  int64_t advanceFrames = frames;
  if (machine->startDelaySamples > 0) {
    const int64_t consumedDelay = std::min(machine->startDelaySamples, frames);
    machine->startDelaySamples -= consumedDelay;
    advanceFrames -= consumedDelay;
    if (advanceFrames == 0) {
      return {};
    }
  }

  const int index = machine->id == 'A' ? 0 : 1;
  const double next = dualPlaybackPosition_[static_cast<size_t>(index)] +
                      static_cast<double>(advanceFrames) * machine->speed * static_cast<double>(machine->direction);
  const double wrapped = wrapOrClampMachinePlayhead(*machine, next);
  dualPlaybackPosition_[static_cast<size_t>(index)] = wrapped;
  machine->playheadSample = static_cast<int64_t>(std::llround(wrapped));
  if (!machine->loopEnabled && (next <= 0.0 || next >= static_cast<double>(tapeLengthSamples_ - 1))) {
    machine->isPlaying = false;
  }
  return {};
}

Result Engine::advanceDualTransport(int64_t frames) {
  if (frames < 0) {
    return {ErrorCode::InvalidArgument};
  }
  Result result = advanceMachineTransport('A', frames);
  if (!result.ok()) {
    return result;
  }
  return advanceMachineTransport('B', frames);
}

const DualMachineState* Engine::findMachine(char machineId) const {
  const char id = static_cast<char>(std::toupper(static_cast<unsigned char>(machineId)));
  for (const DualMachineState& machine : dualTape_.machines) {
    if (machine.id == id) {
      return &machine;
    }
  }
  return nullptr;
}

DualMachineState* Engine::findMachine(char machineId) {
  const char id = static_cast<char>(std::toupper(static_cast<unsigned char>(machineId)));
  for (DualMachineState& machine : dualTape_.machines) {
    if (machine.id == id) {
      return &machine;
    }
  }
  return nullptr;
}

const DualMachineState* Engine::activeEditMachine() const {
  if (!dualTape_.enabled) {
    return nullptr;
  }
  const DualMachineState* machine = findMachine(dualTape_.activeMachineId);
  return machine != nullptr ? machine : findMachine(transport_.activeTrack < 2 ? 'A' : 'B');
}

DualMachineState* Engine::activeEditMachine() {
  if (!dualTape_.enabled) {
    return nullptr;
  }
  DualMachineState* machine = findMachine(dualTape_.activeMachineId);
  return machine != nullptr ? machine : findMachine(transport_.activeTrack < 2 ? 'A' : 'B');
}

int64_t Engine::loopEditDefaultStartSample(char machineId) const {
  if (machineId == 'A' || machineId == 'B') {
    const DualMachineState* machine = findMachine(machineId);
    if (machine != nullptr) {
      return std::max<int64_t>(0, std::min<int64_t>(machine->playheadSample, tapeLengthSamples_ - 1));
    }
  }
  return std::max<int64_t>(0, std::min<int64_t>(editPlayheadSample(), tapeLengthSamples_ - 1));
}

int64_t Engine::editPlayheadSample() const {
  const DualMachineState* machine = activeEditMachine();
  return machine != nullptr ? machine->playheadSample : transport_.playheadSample;
}

void Engine::setEditPlayheadSample(int64_t sample) {
  const int64_t clamped = std::max<int64_t>(0, std::min<int64_t>(sample, tapeLengthSamples_));
  DualMachineState* machine = activeEditMachine();
  if (machine != nullptr) {
    machine->playheadSample = std::min<int64_t>(clamped, tapeLengthSamples_ - 1);
    dualPlaybackPosition_[static_cast<size_t>(machine->id == 'A' ? 0 : 1)] = static_cast<double>(machine->playheadSample);
    return;
  }
  transport_.playheadSample = clamped;
  syncPlaybackPositionToTransport();
}

void Engine::syncDualMachineDirections() {
  const bool globalReverse = dualTape_.globalDirection < 0;
  for (DualMachineState& machine : dualTape_.machines) {
    machine.direction = (globalReverse || machine.localDirection < 0) ? -1 : 1;
  }
}

} // namespace useless_taper
