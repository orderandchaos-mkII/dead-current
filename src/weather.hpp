#pragma once
#include "foley.hpp"

namespace dc::foley {
// A continuous stereo bed. One instance per mixer, advanced exactly once
// per frame regardless of device buffer size. Inputs are smoothed by Mixer.
struct Weather {
    std::array<float,2> tick(float shelter,float gust,float rainfall,float crosswind,float aurora);
    std::array<float,2> tick(float shelter,float gust) {
        return tick(shelter,gust,gust,0,0);
    }
private:
    struct Ring {
        float x=0, y=0;
        float step(float impulse,float frequency,float decay) {
            y+=impulse-frequency*x;
            x=(x+frequency*y)*decay;
            y*=decay;
            return x;
        }
    };
    struct Side {
        float spray=0, mist=0, draft=0;
        Ring fabric,glass,wire,carrier;
    } side[2];
    uint32_t seed=0x6146a755u;
    float random();
    float wind=0, pressure=0, pan=0, drift=0, density=1, shift=0;
    int change=0, untilDrop=9457, remaining=0;
    bool doublet=false;
    float pitch=0, glide=0, left=0, right=0, splash=0;
    Ring drop;
};

} // namespace dc::foley
