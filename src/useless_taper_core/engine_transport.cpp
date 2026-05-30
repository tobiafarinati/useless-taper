#include "useless_taper_core/engine.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>

namespace useless_taper {

namespace {

constexpr double kTransportStopThreshold = 0.0001;

double livePhaseWaveformUnit(PhaseWaveform waveform, double phase) {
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

double livePhaseModValue(const LivePhaseState& phase, double phaseSample, int64_t cycleSamples) {
  const double cycle = static_cast<double>(std::max<int64_t>(1, cycleSamples));
  const double center = (phase.valueA + phase.valueB) * 0.5;
  const double raw =
      phase.valueA + (phase.valueB - phase.valueA) * livePhaseWaveformUnit(phase.waveform, phaseSample / cycle);
  return center + (raw - center) * phase.depth;
}

bool validLivePhaseAssignment(LivePhaseAssignment assignment) {
  const int value = static_cast<int>(assignment);
  return value >= static_cast<int>(LivePhaseAssignment::Normal) && value <= static_cast<int>(LivePhaseAssignment::MachineB);
}

bool validLivePhaseTarget(LivePhaseTarget target) {
  const int value = static_cast<int>(target);
  return value >= static_cast<int>(LivePhaseTarget::Drift) && value <= static_cast<int>(LivePhaseTarget::ReadSpeed);
}

} // namespace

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
  clampMainPlayheadToLoop();
  syncPlaybackPositionToTransport();
  return {};
}

Result Engine::play() {
  if (dualTape_.enabled) {
    dualTape_.machines[0].isPlaying = true;
    dualTape_.machines[1].isPlaying = true;
    syncAllDualMotorRuntimes();
    return {};
  }
  if (transport_.direction < 0 && transport_.playheadSample <= 0) {
    const int64_t contentEnd = activeTapeContentEnd();
    if (contentEnd > 0) {
      transport_.playheadSample = std::min(contentEnd - 1, tapeLengthSamples_);
    }
  }
  transport_.motorEnabled = true;
  transport_.isPlaying = true;
  transport_.motionActive = true;
  transportMotor_.setMotorEnabled(true);
  if (transportPhysicsActive()) {
    transport_.targetSpeed = transport_.desiredSpeed;
  }
  syncPlaybackPositionToTransport();
  return {};
}

Result Engine::stop() {
  if (dualTape_.enabled) {
    const bool anyMotorEnabled = dualMotors_[0].motorEnabled() || dualMotors_[1].motorEnabled();
    if (anyMotorEnabled) {
      dualTape_.machines[0].isPlaying = false;
      dualTape_.machines[1].isPlaying = false;
      syncAllDualMotorRuntimes();
    } else if (transportPhysicsActive() && anyDualMotorMotionActive()) {
      for (analog::TransportMotor& motor : dualMotors_) {
        motor.stopImmediately();
      }
      static_cast<void>(seekMachine('A', 0));
      static_cast<void>(seekMachine('B', 0));
    } else {
      static_cast<void>(seekMachine('A', 0));
      static_cast<void>(seekMachine('B', 0));
    }
    return {};
  }
  if (transport_.motorEnabled) {
    transport_.motorEnabled = false;
    transport_.isPlaying = false;
    transportMotor_.setMotorEnabled(false);
    if (transportPhysicsActive() && transport_.actualSpeed > kTransportStopThreshold) {
      transport_.targetSpeed = 0.0;
      return {};
    }
    transport_.motionActive = false;
    if (transportPhysicsActive()) {
      transport_.targetSpeed = 0.0;
      transport_.actualSpeed = 0.0;
      transportMotor_.stopImmediately();
    }
    syncPlaybackPositionToTransport();
    return {};
  }
  if (transportPhysicsActive() && transport_.motionActive) {
    transport_.motionActive = false;
    transport_.targetSpeed = 0.0;
    transport_.actualSpeed = 0.0;
    transportMotor_.stopImmediately();
    transport_.playheadSample = 0;
    syncPlaybackPositionToTransport();
    return {};
  }
  transport_.playheadSample = transport_.loopEnabled && transport_.loopEndSample > transport_.loopStartSample
                                  ? transport_.loopStartSample
                                  : 0;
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
    syncAllDualMotorRuntimes();
    if (recording_.active) {
      return startRecordingSegment();
    }
    return {};
  }
  transport_.desiredSpeed = speed;
  transport_.targetSpeed = transport_.motorEnabled ? speed : 0.0;
  if (transportPhysicsActive()) {
    if (!transport_.motionActive && std::abs(transportMotor_.physicalSpeed()) <= kTransportStopThreshold) {
      transport_.actualSpeed = 0.0;
    }
  } else {
    transport_.actualSpeed = speed;
    transportMotor_.setRuntime(transport_.motorEnabled,
                               transport_.motionActive,
                               static_cast<double>(transport_.direction) * speed);
  }
  if (recording_.active) {
    return startRecordingSegment();
  }
  return {};
}

bool Engine::transportPhysicsActive() const {
  return !transportPhysicsBypassed_ && (analogTape_.modules.transportPhysics || transport_.physicsEnabled);
}

void Engine::setTransportPhysicsBypassed(bool bypassed) {
  if (transportPhysicsBypassed_ == bypassed) {
    return;
  }
  transportPhysicsBypassed_ = bypassed;
  if (bypassed) {
    transport_.targetSpeed = transport_.desiredSpeed;
    transport_.actualSpeed = transport_.desiredSpeed;
    transportMotor_.setRuntime(transport_.motorEnabled,
                               transport_.motionActive,
                               static_cast<double>(transport_.direction) * transport_.desiredSpeed);
    syncAllDualMotorRuntimes();
    return;
  }
  syncTransportPhysicsState(analogTape_.modules.transportPhysics || transport_.physicsEnabled);
}

void Engine::syncTransportPhysicsState(bool enabled) {
  transport_.physicsEnabled = enabled;
  if (!enabled) {
    transport_.targetSpeed = transport_.desiredSpeed;
    transport_.actualSpeed = transport_.desiredSpeed;
    transport_.motorEnabled = transport_.isPlaying;
    transport_.motionActive = transport_.isPlaying;
    transportMotor_.setRuntime(transport_.motorEnabled,
                               transport_.motionActive,
                               static_cast<double>(transport_.direction) * transport_.desiredSpeed);
    syncAllDualMotorRuntimes();
    return;
  }
  transport_.motorEnabled = transport_.isPlaying;
  transport_.targetSpeed = transport_.motorEnabled ? transport_.desiredSpeed : 0.0;
  if (!transport_.motionActive && !transport_.motorEnabled) {
    transport_.actualSpeed = 0.0;
    transportMotor_.stopImmediately();
    syncAllDualMotorRuntimes();
    return;
  }
  transport_.motionActive = transport_.motorEnabled || transport_.actualSpeed > kTransportStopThreshold;
  transportMotor_.setRuntime(transport_.motorEnabled,
                             transport_.motionActive,
                             static_cast<double>(transport_.direction) * transport_.actualSpeed);
  syncAllDualMotorRuntimes();
}

double Engine::advanceTransportPhysicalSpeed(int64_t frames) {
  if (frames <= 0) {
    return transportPhysicsActive() ? transportMotor_.physicalSpeed()
                                    : static_cast<double>(transport_.direction) * transport_.actualSpeed;
  }
  if (!transportPhysicsActive()) {
    transport_.targetSpeed = transport_.desiredSpeed;
    transport_.actualSpeed = transport_.desiredSpeed;
    transportMotor_.setRuntime(transport_.motorEnabled,
                               transport_.motionActive,
                               static_cast<double>(transport_.direction) * transport_.actualSpeed);
    return transportMotor_.physicalSpeed();
  }

  const double target = static_cast<double>(transport_.direction) * std::max(0.0, transport_.targetSpeed);
  const double signedSpeed = transportMotor_.advance(frames, sampleRate_, true, target);
  transport_.actualSpeed = std::abs(transportMotor_.physicalSpeed());
  if (transport_.targetSpeed == 0.0 && transport_.actualSpeed == 0.0) {
    transport_.motionActive = false;
  }
  return signedSpeed;
}

void Engine::syncDualMotorRuntime(size_t machineIndex) {
  if (machineIndex >= dualTape_.machines.size()) {
    return;
  }
  const DualMachineState& machine = dualTape_.machines[machineIndex];
  analog::TransportMotor& motor = dualMotors_[machineIndex];
  if (!transportPhysicsActive()) {
    motor.setRuntime(machine.isPlaying, machine.isPlaying, static_cast<double>(machine.direction) * machine.speed);
    return;
  }
  if (!motor.motionActive() && !machine.isPlaying) {
    motor.stopImmediately();
    return;
  }
  motor.setMotorEnabled(machine.isPlaying);
}

void Engine::syncAllDualMotorRuntimes() {
  for (size_t i = 0; i < dualTape_.machines.size(); ++i) {
    syncDualMotorRuntime(i);
  }
}

double Engine::advanceDualMotorPhysicalSpeed(size_t machineIndex, int64_t frames) {
  if (machineIndex >= dualTape_.machines.size() || frames <= 0) {
    return machineIndex < dualMotors_.size() ? dualMotors_[machineIndex].physicalSpeed() : 0.0;
  }
  const DualMachineState& machine = dualTape_.machines[machineIndex];
  analog::TransportMotor& motor = dualMotors_[machineIndex];
  const double target = motor.motorEnabled() ? static_cast<double>(machine.direction) * machine.speed : 0.0;
  return motor.advance(frames, sampleRate_, transportPhysicsActive(), target);
}

bool Engine::anyDualMotorMotionActive() const {
  return dualMotors_[0].motionActive() || dualMotors_[1].motionActive();
}

bool Engine::dualTransportMotionActive() const {
  return dualTape_.enabled && anyDualMotorMotionActive();
}

Result Engine::setDualMode(bool enabled) {
  dualTape_.enabled = enabled;
  if (enabled) {
    dualTape_.globalDirection = transport_.direction;
    dualTape_.machines[0].speed = transport_.desiredSpeed;
    dualTape_.machines[1].speed = transport_.desiredSpeed;
    if (phase_.assignment == LivePhaseAssignment::Normal) {
      phase_.assignment = LivePhaseAssignment::MachineA;
    }
    syncDualMachineDirections();
    syncAllDualMotorRuntimes();
  } else {
    phase_.assignment = LivePhaseAssignment::Normal;
    if (phase_.target == LivePhaseTarget::Drift) {
      phase_.target = LivePhaseTarget::ReadSpeed;
    }
  }
  return {};
}

Result Engine::setMachinePlay(char machineId, bool playing) {
  DualMachineState* machine = findMachine(machineId);
  if (machine == nullptr) {
    return {ErrorCode::InvalidArgument};
  }
  machine->isPlaying = playing;
  syncDualMotorRuntime(static_cast<size_t>(machine->id == 'A' ? 0 : 1));
  return {};
}

Result Engine::stopMachine(char machineId) {
  DualMachineState* machine = findMachine(machineId);
  if (machine == nullptr) {
    return {ErrorCode::InvalidArgument};
  }
  const size_t machineIndex = static_cast<size_t>(machine->id == 'A' ? 0 : 1);
  analog::TransportMotor& motor = dualMotors_[machineIndex];
  if (motor.motorEnabled()) {
    machine->isPlaying = false;
    syncDualMotorRuntime(machineIndex);
    return {};
  }
  if (transportPhysicsActive() && motor.motionActive()) {
    motor.stopImmediately();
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
  clampMachinePlayheadToLoop(*machine);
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
  syncDualMotorRuntime(static_cast<size_t>(machine->id == 'A' ? 0 : 1));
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

Result Engine::setPhaseProcess(bool enabled,
                               char referenceMachineId,
                               char targetMachineId,
                               int64_t amountSamples,
                               int64_t cycleSamples,
                               int direction,
                               PhaseReturnMode returnMode,
                               int64_t returnSamples) {
  const DualMachineState* reference = findMachine(referenceMachineId);
  const DualMachineState* target = findMachine(targetMachineId);
  const int returnModeValue = static_cast<int>(returnMode);
  if ((enabled && !dualTape_.enabled) || reference == nullptr || target == nullptr || reference->id == target->id ||
      amountSamples < 0 || cycleSamples <= 0 || (direction != 1 && direction != -1) ||
      returnSamples <= 0 || returnModeValue < static_cast<int>(PhaseReturnMode::Off) ||
      returnModeValue > static_cast<int>(PhaseReturnMode::Manual)) {
    return {ErrorCode::InvalidArgument};
  }
  dualTape_.phase.enabled = enabled;
  dualTape_.phase.referenceMachineId = reference->id;
  dualTape_.phase.targetMachineId = target->id;
  dualTape_.phase.amountSamples = amountSamples;
  dualTape_.phase.cycleSamples = cycleSamples;
  dualTape_.phase.direction = direction;
  dualTape_.phase.returnMode = returnMode;
  dualTape_.phase.returnSamples = returnSamples;
  if (!enabled) {
    dualTape_.phase.returning = false;
    dualTape_.phase.returnElapsedSamples = 0;
    dualTape_.phase.returnStartOffsetSamples = 0.0;
  }
  return {};
}

Result Engine::setPhaseEnabled(bool enabled) {
  return setPhaseProcess(enabled,
                         dualTape_.phase.referenceMachineId,
                         dualTape_.phase.targetMachineId,
                         dualTape_.phase.amountSamples,
                         dualTape_.phase.cycleSamples,
                         dualTape_.phase.direction,
                         dualTape_.phase.returnMode,
                         dualTape_.phase.returnSamples);
}

Result Engine::phaseReset() {
  if (!dualTape_.enabled) {
    return {ErrorCode::InvalidState};
  }
  const DualMachineState* reference = findMachine(dualTape_.phase.referenceMachineId);
  DualMachineState* target = findMachine(dualTape_.phase.targetMachineId);
  if (reference == nullptr || target == nullptr || reference->id == target->id) {
    return {ErrorCode::InvalidArgument};
  }
  const int64_t targetSample =
      static_cast<int64_t>(std::llround(wrapOrClampMachinePlayhead(*target, static_cast<double>(reference->playheadSample))));
  Result result = seekMachine(target->id, targetSample);
  if (!result.ok()) {
    return result;
  }
  dualTape_.phase.elapsedSamples = 0;
  dualTape_.phase.returning = false;
  dualTape_.phase.returnElapsedSamples = 0;
  dualTape_.phase.returnStartOffsetSamples = 0.0;
  return {};
}

Result Engine::phaseResync() {
  if (!dualTape_.enabled) {
    return {ErrorCode::InvalidState};
  }
  const DualMachineState* reference = findMachine(dualTape_.phase.referenceMachineId);
  const DualMachineState* target = findMachine(dualTape_.phase.targetMachineId);
  if (reference == nullptr || target == nullptr || reference->id == target->id) {
    return {ErrorCode::InvalidArgument};
  }
  dualTape_.phase.returning = true;
  dualTape_.phase.returnElapsedSamples = 0;
  dualTape_.phase.returnStartOffsetSamples =
      static_cast<double>(target->playheadSample) - static_cast<double>(reference->playheadSample);
  return {};
}

Result Engine::setLivePhase(bool enabled,
                            LivePhaseAssignment assignment,
                            LivePhaseTarget target,
                            PhaseWaveform waveform,
                            double valueA,
                            double valueB,
                            int64_t cycleSamples,
                            LivePhaseState::SyncMode syncMode,
                            double rate,
                            double depth) {
  const int waveformValue = static_cast<int>(waveform);
  if (!validLivePhaseAssignment(assignment) || !validLivePhaseTarget(target) || waveformValue < static_cast<int>(PhaseWaveform::Triangle) ||
      waveformValue > static_cast<int>(PhaseWaveform::Square) || !std::isfinite(valueA) || !std::isfinite(valueB) ||
      cycleSamples <= 0 || !std::isfinite(rate) || rate <= 0.0 || !std::isfinite(depth)) {
    return {ErrorCode::InvalidArgument};
  }
  phase_.enabled = enabled;
  phase_.assignment = assignment;
  phase_.target = assignment == LivePhaseAssignment::Normal && target == LivePhaseTarget::Drift ? LivePhaseTarget::ReadSpeed : target;
  phase_.waveform = waveform;
  phase_.valueA = valueA;
  phase_.valueB = valueB;
  phase_.syncMode = syncMode;
  phase_.rate = std::max(0.01, rate);
  phase_.cycleSamples =
      syncMode == LivePhaseState::SyncMode::Free
          ? std::max<int64_t>(1, static_cast<int64_t>(std::llround(static_cast<double>(tapeLengthSamples_) / phase_.rate)))
          : cycleSamples;
  phase_.depth = std::max(0.0, std::min(1.0, depth));
  return {};
}

Result Engine::setLivePhaseEnabled(bool enabled) {
  phase_.enabled = enabled;
  return {};
}

Result Engine::setLivePhaseAssignment(LivePhaseAssignment assignment) {
  if (!validLivePhaseAssignment(assignment)) {
    return {ErrorCode::InvalidArgument};
  }
  phase_.assignment = assignment;
  if (assignment == LivePhaseAssignment::Normal && phase_.target == LivePhaseTarget::Drift) {
    phase_.target = LivePhaseTarget::ReadSpeed;
  }
  return {};
}

Result Engine::resetLivePhase() {
  return {};
}

double Engine::livePhaseReadSpeedMultiplier(LivePhaseAssignment assignment, double positionSample) const {
  if (!phase_.enabled || phase_.assignment != assignment || !std::isfinite(positionSample)) {
    return 1.0;
  }
  if (phase_.target != LivePhaseTarget::ReadSpeed) {
    return 1.0;
  }
  const int64_t cycleSamples = livePhaseCycleSamples(assignment);
  const double phaseSample = positionSample - livePhaseOriginSample(assignment);
  const double value = livePhaseModValue(phase_, phaseSample, cycleSamples);
  return std::max(0.01, std::min(8.0, value));
}

double Engine::livePhaseOriginSample(LivePhaseAssignment assignment) const {
  if (phase_.syncMode != LivePhaseState::SyncMode::Loop) {
    return 0.0;
  }

  if (assignment == LivePhaseAssignment::Normal) {
    if (transport_.loopEnabled && transport_.loopEndSample > transport_.loopStartSample) {
      return static_cast<double>(transport_.loopStartSample);
    }
    return 0.0;
  }

  const char machineId = assignment == LivePhaseAssignment::MachineB ? 'B' : 'A';
  if (const DualMachineState* machine = findMachine(machineId);
      machine != nullptr && machine->loopEnabled && machine->loopEndSample > machine->loopStartSample) {
    return static_cast<double>(machine->loopStartSample);
  }
  return 0.0;
}

int64_t Engine::livePhaseCycleSamples(LivePhaseAssignment assignment) const {
  if (phase_.syncMode != LivePhaseState::SyncMode::Loop) {
    return std::max<int64_t>(1, phase_.cycleSamples);
  }

  int64_t loopLength = 0;
  if (assignment == LivePhaseAssignment::Normal) {
    if (transport_.loopEnabled && transport_.loopEndSample > transport_.loopStartSample) {
      loopLength = transport_.loopEndSample - transport_.loopStartSample;
    }
  } else {
    const char machineId = assignment == LivePhaseAssignment::MachineB ? 'B' : 'A';
    if (const DualMachineState* machine = findMachine(machineId);
        machine != nullptr && machine->loopEnabled && machine->loopEndSample > machine->loopStartSample) {
      loopLength = machine->loopEndSample - machine->loopStartSample;
    }
  }

  if (loopLength <= 0) {
    return std::max<int64_t>(1, phase_.cycleSamples);
  }
  const double cycles = std::max(0.01, phase_.rate);
  return std::max<int64_t>(1, static_cast<int64_t>(std::llround(static_cast<double>(loopLength) / cycles)));
}

std::pair<int64_t, double> Engine::phaseSegmentForMachine(const DualMachineState& machine, int64_t maxFrames) {
  DualPhaseState& phase = dualTape_.phase;
  if (!dualTape_.enabled || !phase.enabled || machine.id != phase.targetMachineId || maxFrames <= 0) {
    return {maxFrames, 0.0};
  }
  const DualMachineState* reference = findMachine(phase.referenceMachineId);
  const DualMachineState* target = findMachine(phase.targetMachineId);
  if (reference == nullptr || target == nullptr || reference->id == target->id || !reference->isPlaying ||
      !target->isPlaying) {
    return {maxFrames, 0.0};
  }
  if (phase.returning) {
    const int64_t remaining = std::max<int64_t>(1, phase.returnSamples - phase.returnElapsedSamples);
    const int64_t frames = std::min<int64_t>(maxFrames, remaining);
    const double speedOffset = -phase.returnStartOffsetSamples / static_cast<double>(remaining);
    phase.returnElapsedSamples += frames;
    if (phase.returnElapsedSamples >= phase.returnSamples) {
      phase.returning = false;
      phase.returnElapsedSamples = 0;
      phase.returnStartOffsetSamples = 0.0;
      phase.elapsedSamples = 0;
    }
    return {frames, speedOffset};
  }
  const int64_t cycleRemaining = std::max<int64_t>(0, phase.cycleSamples - phase.elapsedSamples);
  if (cycleRemaining <= 0) {
    return {maxFrames, 0.0};
  }
  const int64_t frames = std::min<int64_t>(maxFrames, cycleRemaining);
  const double speedOffset =
      static_cast<double>(phase.direction) * (static_cast<double>(phase.amountSamples) / static_cast<double>(phase.cycleSamples));
  phase.elapsedSamples += frames;
  if (phase.elapsedSamples >= phase.cycleSamples) {
    phase.elapsedSamples = phase.cycleSamples;
    if (phase.returnMode == PhaseReturnMode::Cycle) {
      phase.returning = true;
      phase.returnElapsedSamples = 0;
      phase.returnStartOffsetSamples = static_cast<double>(phase.direction * phase.amountSamples);
    }
  }
  return {frames, speedOffset};
}

Result Engine::advanceMachineTransport(char machineId, int64_t frames) {
  DualMachineState* machine = findMachine(machineId);
  if (machine == nullptr || frames < 0) {
    return {ErrorCode::InvalidArgument};
  }
  const int index = machine->id == 'A' ? 0 : 1;
  if (!dualMotors_[static_cast<size_t>(index)].motionActive() || frames == 0) {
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

  int64_t remaining = advanceFrames;
  while (remaining > 0 && dualMotors_[static_cast<size_t>(index)].motionActive()) {
    const auto segment = phaseSegmentForMachine(*machine, remaining);
    const int64_t segmentFrames = std::max<int64_t>(1, std::min<int64_t>(remaining, segment.first));
    const LivePhaseAssignment assignment = machine->id == 'A' ? LivePhaseAssignment::MachineA : LivePhaseAssignment::MachineB;
    const double phaseSpeed = livePhaseReadSpeedMultiplier(assignment, dualPlaybackPosition_[static_cast<size_t>(index)]);
    const double signedSpeed = advanceDualMotorPhysicalSpeed(static_cast<size_t>(index), segmentFrames);
    const double effectiveSpeed =
        (signedSpeed + segment.second * static_cast<double>(machine->direction)) * phaseSpeed;
    const double next = dualPlaybackPosition_[static_cast<size_t>(index)] +
                        static_cast<double>(segmentFrames) * effectiveSpeed;
    const double wrapped = wrapOrClampMachinePlayhead(*machine, next);
    dualPlaybackPosition_[static_cast<size_t>(index)] = wrapped;
    machine->playheadSample = static_cast<int64_t>(std::llround(wrapped));
    if (!machine->loopEnabled && (next <= 0.0 || next >= static_cast<double>(tapeLengthSamples_ - 1))) {
      machine->isPlaying = false;
      syncDualMotorRuntime(static_cast<size_t>(index));
    }
    remaining -= segmentFrames;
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
  const DualMachineState* machine = findMachine(machineIdForTrack(transport_.activeTrack));
  return machine != nullptr ? machine : findMachine(transport_.activeTrack < 2 ? 'A' : 'B');
}

DualMachineState* Engine::activeEditMachine() {
  if (!dualTape_.enabled) {
    return nullptr;
  }
  DualMachineState* machine = findMachine(machineIdForTrack(transport_.activeTrack));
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
    clampMachinePlayheadToLoop(*machine);
    dualPlaybackPosition_[static_cast<size_t>(machine->id == 'A' ? 0 : 1)] = static_cast<double>(machine->playheadSample);
    return;
  }
  transport_.playheadSample = clamped;
  clampMainPlayheadToLoop();
  syncPlaybackPositionToTransport();
}

void Engine::syncDualMachineDirections() {
  const bool globalReverse = dualTape_.globalDirection < 0;
  for (DualMachineState& machine : dualTape_.machines) {
    machine.direction = (globalReverse || machine.localDirection < 0) ? -1 : 1;
  }
}

} // namespace useless_taper
