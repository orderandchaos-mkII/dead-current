#pragma once
#include "game.hpp"

// Sighted from ground level in each shipped district. Both ends of the
// long range have a route back to a player entry, including in the docks.
namespace field {
inline constexpr dc::Vec yard{-2,-30};
// The dodge and ejection tests need flat yards, with room for a sidestep.
// Highcross has that space along the east approach and Central Line.
// The Blackpine long shot uses the open south rail crossing.
inline constexpr dc::Vec chase[]={{-86,-136},{6,13},{-56,128},{254,-60},{-62,70}};
inline constexpr dc::Vec level[]={{18,-9},{0,7},{33,33},{-2,-30},{62,-46}};
inline constexpr dc::Vec range[]={{-63,-2},{-47,-41},{-68.6f,-112},{-4,-50},{-63,224}};
inline constexpr dc::Vec target[]={{15.5323f,97.8082f},{79.9812f,-43.1834f},{-68.6f,15},{-4,77},{64,224}};
static_assert(dc::districtCount<=std::size(level) && dc::districtCount<=std::size(chase) &&
              dc::districtCount<=std::size(range) && dc::districtCount<=std::size(target));
}
