#pragma once
#include "game.hpp"

namespace dc {
// One clock for the impact sound and the visible ripple. The thresholds are
// simulation ticks. Positions follow the three hems on the western wall in
// tools/interiors.cjs: x=42-7+.228+.199, z=51-1.667*j plus a small seam offset.
#ifdef DC_DISTRICT_TRIAL
inline const auto ferryDrops=[]{
    std::array<Vec,3> drops;
    for(int j=0;j<3;j++)drops[j]=trial::layout(1).drips[j].pos;
    return drops;
}();
#else
inline constexpr Vec ferryDrops[]{{35.428f,52.887f},{35.428f,50.81f},{35.428f,49.546f}};
#endif
inline constexpr int ferryPeriod[]{137,181,251};
inline constexpr int ferryImpact[]{14,91,186};

} // namespace dc
