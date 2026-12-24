#pragma once
#include <cmath>
#include <cstdint>
namespace dc {
enum class Cover : uint8_t { Open, Cloth, Helmet, Respirator, Pressure };
// A parallel low shelf and a short, damped cavity. Filter before room
// paths and head shadow so an uncovered mic stays completely transparent.
struct Vocal {
    Cover cover=Cover::Open;
    float air=0, chamber=0, bass=0;
    float filter(float x) {
        if(cover==Cover::Open)return x;
        struct Profile { float alpha, damp, box, trim; };
        // Let the fricatives that distinguish "split", "stay" and "shots"
        // through the seal. Keep the audible box resonance below speech.
        constexpr Profile p[]={{1,0,0,1},{.51f,.30f,.06f,.995f},{.46f,.38f,.15f,.988f},
                               {.36f,.48f,.23f,.98f},{.31f,.53f,.285f,.972f}};
        const auto k=p[int(cover)];
        air+=k.alpha*(x-air);
        chamber+=.112f*(x-chamber);
        bass+=.034f*(x-bass);
        return k.trim*(x+k.damp*(air-x)+k.box*(chamber-bass));
    }

    // Keep the performances dry on disk. Add a little throat resonance,
    // air and overload on stressed syllables in the 48 kHz mixer only.
    // Never synthesise an inhale in the gaps or process the user's mic twice.
    float highpass=0, chest=0, edge=0;
    float performance(float sample) {
        highpass+=.009f*(sample-highpass);
        float x=sample-highpass;
        chest+=.059f*(x-chest);
        edge+=.41f*(x-edge);
        // Preserve recorded breaths and consonants without adding hiss.
        x+=.14f*chest-.05f*(x-edge);
        // Parallel soft saturation. Retain peak contrast on a scream.
        const float driven=x*2.5f;
        x=.46f*x+.61f*x/std::sqrt(1+driven*driven);
        return filter(x);
    }
};
} // namespace dc
