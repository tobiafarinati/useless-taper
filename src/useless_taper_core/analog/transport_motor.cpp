#include "useless_taper_core/analog/transport_motor.hpp"

#include <algorithm>
#include <cmath>

namespace useless_taper::analog {

namespace {

constexpr double kAttackMs = 80.0;
constexpr double kReleaseMs = 160.0;
constexpr double kReverseBrakeMs = 220.0;
constexpr double kStopThreshold = 0.0001;

bool oppositeSigns(double a, double b) {
  return (a > kStopThreshold && b < -kStopThreshold) || (a < -kStopThreshold && b > kStopThreshold);
}

} // namespace

void TransportMotor::setRuntime(bool motorEnabled, bool motionActive, double physicalSpeed) {
  motorEnabled_ = motorEnabled;
  motionActive_ = motionActive;
  physicalSpeed_ = physicalSpeed;
}

void TransportMotor::setMotorEnabled(bool enabled) {
  motorEnabled_ = enabled;
  motionActive_ = enabled || std::abs(physicalSpeed_) > kStopThreshold;
}

void TransportMotor::stopImmediately() {
  motorEnabled_ = false;
  motionActive_ = false;
  physicalSpeed_ = 0.0;
}

double TransportMotor::advance(int64_t frames, int sampleRate, bool physicsEnabled, double targetPhysicalSpeed) {
  if (frames <= 0) {
    return physicalSpeed_;
  }
  if (!physicsEnabled) {
    physicalSpeed_ = targetPhysicalSpeed;
    motionActive_ = motorEnabled_;
    return physicalSpeed_;
  }

  const double resolvedTarget = motorEnabled_ ? targetPhysicalSpeed : 0.0;
  const double resolvedSampleRate = static_cast<double>(std::max(1, sampleRate));
  double signedSpeedSum = 0.0;
  for (int64_t i = 0; i < frames; ++i) {
    const double current = physicalSpeed_;
    const bool reversing = oppositeSigns(current, resolvedTarget);
    const bool accelerating = std::abs(resolvedTarget) > std::abs(current);
    const double tauMs = reversing ? kReverseBrakeMs : (accelerating ? kAttackMs : kReleaseMs);
    const double tauSamples = std::max(1.0, tauMs * resolvedSampleRate / 1000.0);
    const double alpha = 1.0 - std::exp(-1.0 / tauSamples);
    double next = current + alpha * (resolvedTarget - current);
    if (std::abs(next) < kStopThreshold && std::abs(resolvedTarget) < kStopThreshold) {
      next = 0.0;
    }
    signedSpeedSum += (current + next) * 0.5;
    physicalSpeed_ = next;
  }
  if (resolvedTarget == 0.0 && physicalSpeed_ == 0.0) {
    motionActive_ = false;
  }
  return signedSpeedSum / static_cast<double>(frames);
}

} // namespace useless_taper::analog
