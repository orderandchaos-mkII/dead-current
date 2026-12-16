#pragma once

#include <cstdint>
#include <vector>

namespace dc::impacts {
constexpr int rate = 48000, takes = 3;
// First five entries match Floor. Flyby is the common pulse pass. The
// following three are the distinct travelling Hollow sounds before impact.
enum class Kind : uint8_t {
    Stone, Sheet, Water, Soil, Wood, Contact, Plate, Break,
    Flyby, Venin, Halo, Canker, Fall, Collapse, Spurt, Count
};
// Construct the shared mono bank during Mixer initialization. References
// stay valid for the mixer lifetime. No RNG, allocation or DSP at playback.
void prepare();
const std::vector<float> &clip(Kind kind, uint32_t seed = 0);
} // namespace dc::impacts
