#pragma once
#include "game.hpp"

namespace dc {
// The host tick is the sole time source. Round up so 00:00 is never shown
// while there is still part of the last second left to extract.
struct RaidClock {
    static constexpr int rate = int(1.f/tick+.5f);
    static constexpr int alert = 120*rate;
    static constexpr int notice = 5*rate;
    int left;

    explicit constexpr RaidClock(int elapsed) : left(limit-std::clamp(elapsed,0,limit)) {}
    constexpr int seconds() const { return (left+rate-1)/rate; }
    constexpr bool urgent() const { return left>0 && left<=alert; }
    constexpr bool warning() const { return urgent() && left>alert-notice; }
    constexpr bool finalSeconds() const { return left>0 && left<=30*rate; }
    constexpr bool crossed(RaidClock previous) const { return previous.left>alert && warning(); }
    static std::string digits(int seconds) {
        seconds=std::clamp(seconds,0,99*60+59);
        std::string value="00:00";
        value[0]+=seconds/600;
        value[1]+=seconds/60%10;
        value[3]+=seconds%60/10;
        value[4]+=seconds%10;
        return value;
    }
    std::string text() const { return digits(seconds()); }
};
} // namespace dc
