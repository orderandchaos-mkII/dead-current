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
        constexpr Profile p[]={{1,0,0,1},{.49f,.34f,.06f,.99f},{.41f,.45f,.18f,.984f},
                               {.31f,.63f,.34f,.966f},{.256f,.71f,.408f,.945f}};
        const auto k=p[int(cover)];
        air+=k.alpha*(x-air);
        chamber+=.112f*(x-chamber);
        bass+=.034f*(x-bass);
        return k.trim*(x+k.damp*(air-x)+k.box*(chamber-bass));
    }

    // Keep the performances dry on disk. Add a little throat resonance,
    // air and overload on stressed syllables in the 48 kHz mixer only.
    // Never synthesise an inhale in the gaps or process the user's mic twice.
    float highpass=0, chest=0, edge=0, breath=0, noiseLP=0, noiseBase=0;
    uint32_t noise=0x87aed15u;
    float performance(float sample) {
        highpass+=.009f*(sample-highpass);
        float x=sample-highpass;
        chest+=.059f*(x-chest);
        edge+=.41f*(x-edge);
        // A little more turbulent air through enclosed facepieces. Key it
        // to consonants to avoid the continuous hiss of a radio insert.
        const bool sealed=cover>=Cover::Respirator;
        noise=1664525u*noise+1013904223u;
        float n=float(noise>>8)/8388608.f-1;
        noiseLP+=.38f*(n-noiseLP);
        noiseBase+=.092f*(n-noiseBase);
        float level=std::abs(x-edge)+.086f*std::abs(x);
        breath+=(level>breath?.042f:.0013f)*(level-breath);
        x+=breath*(noiseLP-noiseBase)*(sealed?.66f:.36f);
        x+=.227f*chest-.224f*(x-edge);
        // Parallel soft saturation. Retain peak contrast on a scream.
        const float driven=x*2.5f;
        x=.46f*x+.61f*x/std::sqrt(1+driven*driven);
        return filter(x);
    }
};
} // namespace dc
