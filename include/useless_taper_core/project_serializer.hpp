#pragma once

#include "useless_taper_core/project_data.hpp"

#include <cstdint>
#include <vector>

namespace useless_taper {

[[nodiscard]] std::vector<uint8_t> serializeProjectBytes(const ProjectData& project);
Result deserializeProjectBytes(const std::vector<uint8_t>& bytes, ProjectData* projectOut);

} // namespace useless_taper
