#pragma once
#include "game.hpp"
#include "vocal.hpp"
namespace dc {
namespace dialogue {
constexpr int roles=11, slots=3, rate=24000;
enum Role { Runner, Lamp, Mire, Climber, Keeper, Veteran, Rookie, Clerk, Bully, Boatman, Night };
enum Line { Quiet, Challenge, Panic };
struct Take {
    int samples;
    const char *cue,*words;
    constexpr int ticks() const {return (samples+rate/60-1)/(rate/60);}
};
inline constexpr Take takes[]={
#include "performances.inc"
};
static_assert(std::size(takes)==roles*slots);
inline constexpr const char *names[]={"Wire Runner","Lamplighter","Mire Runner","Switchback","Linekeeper"};
constexpr int plate(int raider) {return raider>0 && raider<raiderCount ? raider+4 : 3;}
inline constexpr Cover covers[]={Cover::Cloth,Cover::Respirator,Cover::Respirator,Cover::Cloth,Cover::Cloth,
    Cover::Pressure,Cover::Pressure,Cover::Helmet,Cover::Helmet,Cover::Pressure,Cover::Pressure};
static_assert(std::size(names)==raiderCount && std::size(covers)==roles);
inline Cover wearing(int role,Item head) {
    if(head==Visor)return Cover::Pressure;
    Cover cover=covers[role];
    return head==Shell && cover==Cover::Cloth ? Cover::Helmet : cover;
}
inline const Take &take(int role,int line) {return takes[role*slots+line];}
inline float carry(int line) {return line==Quiet ? 7.5f : line==Panic ? 34.f : 20.f;}
inline bool valid(const Event &e) {
    return e.kind==Sound::Dialogue && e.who>=0 && e.who<actors && e.take<roles &&
           e.tone<slots && e.mass<=int(Cover::Pressure) && e.volume>0 && e.volume<=1.5f;
}
} // namespace dialogue
} // namespace dc
