#pragma once
#include <cmath>
#include <cstdint>

namespace dc::pitch {
// A difference of two uniform draws gives a triangular distribution.
// Index it by the source and contact, without advancing any shared RNG.
constexpr int8_t draw(uint32_t key) {
    key^=key>>16; key*=0x7feb352du;
    key^=key>>15; key*=0x846ca68bu;
    key^=key>>16;
    return int8_t(int(key>>25)-int((key>>9)&127));
}
constexpr int8_t contact(uint32_t raid,int actor,unsigned family,unsigned index) {
    return draw(raid ^ ((actor+1)*0x79b9u+family*0x60abu+index*0xa341316du));
}

constexpr int click=19, boot=33, pistol=14, automatic=10;
inline float rate(int8_t offset,int cents) {
    // The unused code can arrive from a peer that sent this byte as padding.
    if(!offset || offset < -127 || !cents)return 1.f;
    return std::exp2(float(offset)*float(cents)/(127.f*1200.f));
}
} // namespace dc::pitch
