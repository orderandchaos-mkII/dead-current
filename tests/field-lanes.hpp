#pragma once
#include "game.hpp"

// Clear lanes in the production districts. Use the same distances and
// bearings across combat tests when a new block closes an old sightline.
namespace field {
inline constexpr dc::Vec yard{5,63}; // clear from 13 m north to 9 m south
inline constexpr dc::Vec chase[]={{105,-223},{-167,89}};
inline constexpr dc::Vec range[]={{-12,-303},{-142,-331}};
}
