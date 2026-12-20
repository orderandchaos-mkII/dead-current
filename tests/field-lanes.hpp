#pragma once
#include "game.hpp"

// Sighted from ground level in each shipped district. Both ends of the
// long range have a route back to a player entry, including in the docks.
namespace field {
inline constexpr dc::Vec yard{26,15};
inline constexpr dc::Vec chase[]={{-99,-131},{6,13},{-97,131}};
inline constexpr dc::Vec level[]={{18,-9},{0,7},{33,33}};
inline constexpr dc::Vec range[]={{-60,-4},{-47,-41},{-66,-112}};
inline constexpr dc::Vec target[]={{18.5323f,95.8082f},{79.9812f,-43.1834f},{-66,15}};
}
