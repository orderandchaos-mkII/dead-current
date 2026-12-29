#pragma once
#include "game.hpp"
#include "vocal.hpp"
#include "heave.hpp"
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
    // One-based private edit indices. Zero means the take was excluded.
    array<array<uint16_t,int(Bark::Count)>,roles> byAction{};
    const Reading *action(int role,int call) const;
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
constexpr int wheelEnd=int(Bark::Taken), rivalEnd=int(Bark::Run), guardEnd=int(Bark::Count)-1;
inline constexpr Take orders[]={
#include "patrol-lines.inc"
};
constexpr int orderIndex(int role,int command) {
    return (role==Runner ? 0 : wheelEnd + (std::min(role,int(Veteran))-1)*rivalEnd +
            std::max(0,role-int(Veteran))*guardEnd) + command-1;
}
static_assert(std::size(orders)==orderIndex(roles,1));
constexpr int limitFor(int role) { return role==Runner ? wheelEnd : role<Veteran ? rivalEnd : guardEnd; }
inline bool eligible(int who,int role,int command) {
    if (role<0 || role>=roles || command<=0 || command>limitFor(role) || who<0 || who>=actors) return false;
    if (who<clients)return role<Veteran && command<=wheelEnd;
    if (who>=firstScav)return role>=Lamp && role<Veteran;
    return who<firstVisitor && role>=Veteran;
}
constexpr int toneFor(Bark call) {
    return call==Bark::Steps ? Quiet : call==Bark::Grab || call==Bark::Taken ||
           call==Bark::Bitten || call==Bark::Wound ? Panic : Challenge;
}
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
// The recorded voice and the object covering the mouth are independent.
inline Cover wearing(const wear::Outfit &look,Item head) {
    if(head==Visor)return Cover::Pressure;
    if(look.off(wear::Mask))return head==Shell?Cover::Helmet:Cover::Open;
    const int mask=look.line(wear::Mask);
    if(!mask || mask==wear::Courier || mask==wear::Dock || mask==wear::Furnace)
        return Cover::Respirator;
    return head==Shell?Cover::Helmet:Cover::Cloth;
}
// One-shot barks and live microphone packets sample the actual face cover.
inline Cover voiceCover(const Actor &a,Item head) {
    const Cover cover=wearing(a.outfit,head);
    if(!a.heave || cover==Cover::Open || cover==Cover::Helmet)return cover;
    const float open=cover==Cover::Pressure?HeavePose::guardOpen(a.heave):HeavePose::unsealed(a.heave);
    return open>.5f?Cover::Open:cover;
}
inline const Take &take(int role,int line) {return takes[role*slots+line];}
inline const Take &take(const Event &e) {
    return e.bearing ? orders[orderIndex(e.take,e.bearing)] : take(e.take,e.tone);
}
inline float carry(int line) {return line==Quiet ? 7.5f : line==Panic ? 34.f : 20.f;}
inline float reach(const Event &e) {return e.swallowed ? 19.f : carry(e.tone);}
inline bool valid(const Event &e) {
    if(e.bearing && (!eligible(e.who,e.take,e.bearing) || e.tone!=toneFor(Bark(e.bearing)) ||
       e.recording || (e.swallowed && e.bearing>wheelEnd)))return false;
    return e.kind==Sound::Dialogue && e.who>=0 && e.who<actors && e.take<roles &&
           e.tone<slots && e.swallowed<=2 && (!e.swallowed || e.recording || e.tone==Panic) &&
           e.mass<=int(Cover::Pressure) && e.volume>0 && e.volume<=1.5f;
}
} // namespace dialogue
} // namespace dc
