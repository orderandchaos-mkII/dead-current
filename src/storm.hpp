#pragma once
#include "game.hpp"

namespace dc::storm {
// The front and the strikes are functions of replicated state. No incremental
// simulation, local clock, random draws from the game or join-time history.
inline uint32_t mix(uint32_t x) {
    x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;
    return x^(x>>16);
}
inline float ease(float lo,float hi,float x) {return Haunting::curve((x-lo)/(hi-lo));}

enum class Sky { Clear, Overcast, Rain, Rubine, Glass, Aurora };
enum class Bolt { Fork, Crawler };
struct StormStrike {
    int frame=-1,thunder=-1;
    uint32_t seed=0;
    Vec origin{};
    float strength=0;
    Bolt shape=Bolt::Fork;
};

// Use the event's existing tone and take fields. Each listener schedules the
// wave against their own position, even if the snapshot is a few ticks late.
inline void discharge(Game &game,const StormStrike &strike) {
    game.emit(Sound::Thunder,-1,strike.origin,strike.strength);
    game.events.back().tone=uint8_t(strike.shape);
    game.events.back().take=uint8_t((strike.seed>>8)&3);
}

// Each interval describes a change from the previous sky and the weather
// that follows. A raid begins in settled conditions (from == sky).
struct Cell {
    Sky from,sky;
    uint32_t route,seed;
    int start,end;                   // simulation ticks
    float change;                    // seconds to pass a given street
    Cell next() const;
};

struct Weather {
    Vec wind;                        // downwind unit vector
    float leading,width;             // cloud edge and depth along the wind, metres
    float fromCover,toCover,cover;   // endpoints for the shader, local cloud fraction
    float rain,level,gust;           // local rain, district water, local wind
    float drift,speed,glass,aurora;  // drop displacement, speed and colour blends
};

Cell cell(WorldState bits,int now);
float water(const Cell &c,int now);
Weather sample(const Cell &c,int now,Vec p);
inline Weather sample(WorldState bits,int now,Vec p) {
    return sample(cell(bits,now),now,p);
}
StormStrike latest(WorldState bits,int now);
inline float flash(const StormStrike &strike,int now) {
    if(strike.frame<0 || now<strike.frame || now-strike.frame>=60)return 0;
    float t=float(now-strike.frame);
    // A single rounded pulse keeps the storm free of rapid flashes.
    float u=t<6?t/6:(60-t)/54;
    return strike.strength*u*u*(3-2*u);
}
}
