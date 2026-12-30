#pragma once
#include <SDL3/SDL_timer.h>

namespace dc {
// Keep long waits asleep. Only the last few milliseconds of a focused
// raid need the tighter wake-up, which can briefly spin on some platforms.
inline void waitForFrame(Uint64 start,int cap,bool foreground) {
    if(cap<=0)return;
    const Uint64 period=1'000'000'000ULL/cap;
    const Uint64 elapsed=SDL_GetTicksNS()-start;
    if(elapsed>=period)return;
    const Uint64 left=period-elapsed;
    if(!foreground) {
        SDL_DelayNS(left);
        return;
    }
    constexpr Uint64 tail=4'000'000;
    if(left>tail)SDL_DelayNS(left-tail);
    const Uint64 used=SDL_GetTicksNS()-start;
    if(used<period)SDL_DelayPrecise(period-used);
}
} // namespace dc
