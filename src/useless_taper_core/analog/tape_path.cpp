#include "useless_taper_core/analog/tape_path.hpp"

namespace useless_taper::analog {

TapeHeadPosition computeTapeHeadPosition(double nominalPosition, const TapePathContext& context, double speed) {
  (void)context;
  TapeHeadPosition head;
  head.nominalPosition = nominalPosition;
  head.physicalPosition = nominalPosition;
  head.speed = speed;
  head.transportOffset = 0.0;
  return head;
}

} // namespace useless_taper::analog
