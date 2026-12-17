#pragma once
#include "game.hpp"
#include "vocal.hpp"
namespace dc {
namespace dialogue {
constexpr int roles=11, slots=3, rate=24000;
enum Role { Runner, Lamp, Mire, Climber, Keeper, Veteran, Rookie, Clerk, Bully, Boatman, Night };
enum Line { Quiet, Challenge, Panic };

inline constexpr const char *cueNames[]={
    "Off duty","Searching","Heard noise","Investigate","Movement","All clear",
    "Contact","Pursuit","Lost contact","Under pressure","Wounded","Breathless",
    "Horror","Rasp","Venin","Halo","Canker","Panic","Loss","Question","Answer",
    "Signal","Last breath","Bluff","Plead","Taunt","Truce","Exit"
};
static_assert(std::size(cueNames)==cues);
struct Reading {
    uint32_t key=0, offset=0, bytes=0, samples=0;
    uint16_t delay=0, beat=0;
    uint8_t role=0, tone=0;
    Cue cue=Cue::Idle;
    bool pilot=false, mouth=false;
    string id, words;
    int ticks() const {return int((samples+rate/60-1)/(rate/60));}
};
struct Library {
    using List = vector<uint16_t>;
    uint32_t fingerprint=0;
    vector<Reading> entries;
    vector<uint8_t> packets;
    List sorted;
    array<array<List,cues>,roles> byCue;
    array<array<List,slots>,roles> byTone;
    const Reading *find(uint32_t key) const;
    const Reading *wheel(int role, int tone, int index=0) const;
    int count(int role,int tone) const;
    const Reading *select(int role,Cue cue,unsigned sequence,int beat=-1) const;
    bool matches(const Event &event) const;
    bool accepts(const Event &event) const;
    std::shared_ptr<const vector<float>> decode(uint32_t key) const;
};
std::shared_ptr<const Library> readLibrary(const string &path,bool server=false);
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
inline float reach(const Event &e) {return e.swallowed ? 19.f : carry(e.tone);}
inline bool valid(const Event &e) {
    return e.kind==Sound::Dialogue && e.who>=0 && e.who<actors && e.take<roles &&
           e.tone<slots && e.swallowed<=2 && (!e.swallowed || e.recording || e.tone==Panic) &&
           e.mass<=int(Cover::Pressure) && e.volume>0 && e.volume<=1.5f;
}
} // namespace dialogue
} // namespace dc
