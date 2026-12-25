#pragma once
#include "game.hpp"

// Sighted from ground level in each shipped district. Both ends of the
// long range have a route back to a player entry, including in the docks.
namespace field {
inline constexpr dc::Vec yard{26,15};
// In Meridian the dodge drill starts east of the hotel vans. Keep the
// full 127 m ballistic shot just beside the shopping street delivery bay.
// Highcross runs under the Central Line viaduct, one lane off the median.
inline constexpr dc::Vec chase[]={{-86,-136},{6,13},{-56,128},{-5,-27}};
inline constexpr dc::Vec level[]={{18,-9},{0,7},{33,33},{-1,36}};
inline constexpr dc::Vec range[]={{-63,-2},{-47,-41},{-68.6f,-112},{-5,-50}};
inline constexpr dc::Vec target[]={{15.5323f,97.8082f},{79.9812f,-43.1834f},{-68.6f,15},{-5,77}};
static_assert(dc::districtCount<=std::size(level) && dc::districtCount<=std::size(chase) &&
              dc::districtCount<=std::size(range) && dc::districtCount<=std::size(target));
}
