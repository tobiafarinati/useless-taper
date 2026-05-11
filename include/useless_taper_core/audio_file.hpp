#pragma once

#include "useless_taper_core/engine.hpp"

#include <string>

namespace useless_taper {

Result loadAudioFileAsStereo(const std::string& path, int targetSampleRate, StereoBuffer* output);

} // namespace useless_taper
