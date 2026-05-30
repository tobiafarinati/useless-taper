#pragma once

#include <cstdint>

namespace useless_taper::analog {

class TransportMotor {
public:
  void setRuntime(bool motorEnabled, bool motionActive, double physicalSpeed);
  void setMotorEnabled(bool enabled);
  void stopImmediately();

  [[nodiscard]] bool motorEnabled() const { return motorEnabled_; }
  [[nodiscard]] bool motionActive() const { return motionActive_; }
  [[nodiscard]] double physicalSpeed() const { return physicalSpeed_; }

  [[nodiscard]] double advance(int64_t frames, int sampleRate, bool physicsEnabled, double targetPhysicalSpeed);

private:
  bool motorEnabled_ = false;
  bool motionActive_ = false;
  double physicalSpeed_ = 1.0;
};

} // namespace useless_taper::analog
