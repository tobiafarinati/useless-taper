#pragma once

#include "useless_taper_core/engine_types.hpp"

namespace useless_taper::analog {

[[nodiscard]] TapeHeadPosition computeTapeHeadPosition(double nominalPosition,
                                                       const TapePathContext& context,
                                                       double speed);

} // namespace useless_taper::analog
