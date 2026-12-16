#pragma once
#include "game.hpp"

namespace dc {
// One clock for the impact sound and the visible ripple. The thresholds are
// simulation ticks. Positions follow the three hems on the western wall in
// tools/interiors.cjs: x=42-7+.228+.199, z=51-1.667*j plus a small seam offset.
inline constexpr Vec ferryDrops[]{{35.428f,52.887f},{35.428f,50.81f},{35.428f,49.546f}};
inline constexpr int ferryPeriod[]{137,181,251};
inline constexpr int ferryImpact[]{14,91,186};

} // namespace dc
