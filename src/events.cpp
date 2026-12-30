#include "puddles.hpp"
#include "pitch.hpp"

namespace dc {
void Game::emit(Sound kind, int id, Vec pos, float volume, float mass, bool hit, bool landing) {
    if (events.size() >= 128)
        events.erase(events.begin(), events.begin()+32);
    const auto surface=kind==Sound::Step?rainfall::surface(pos,bits,time):ground(pos,bits);
    Event event{pos,volume,kind,int8_t(id),surface,uint8_t(clamp(mass,0.f,255.f)),uint8_t(hit)};
    if (id>=0 && id<actors) {
        const Actor &actor = a[id];
        bool presence = kind>=Sound::BreathRasp && kind<=Sound::BreathCanker;
        bool tell = kind>=Sound::RushTell && kind<=Sound::BileTell;
        if (kind==Sound::Step || kind==Sound::Pulse || presence || tell || kind==Sound::Scrape ||
            kind==Sound::Swipe || kind==Sound::Contact) {
            // One variation per emitted sound, identical for every listener. Do
            // not draw from gameplay RNG, or advance on unrelated sounds.
            unsigned family=kind==Sound::Swipe ? 4 : kind==Sound::Contact ? 5 : presence ? 3 : tell ? 2 : kind==Sound::Pulse ? 1 : 0;
            unsigned n=variations[id][family]++;
            unsigned word=(raidSeed ^ (id*0x79b9u+family*0x60abu+(n/4)*0xa341316cu))*0x9e3779b9u;
            // Permute each group of four. Alternate left and right contacts,
            // avoid back-to-back identical takes even at the bag boundary.
            event.take=uint8_t(((n+id+family)&1) | (((n>>1)^(word>>(27+(n&1))))&1)<<1);
            // Pitch is independent of the four-take permutation and the
            // alternating foot. One draw follows every route and reflection.
            if(kind==Sound::Step || kind==Sound::Pulse)
                event.pitchDraw=pitch::contact(raidSeed,id,family,n);
        }
        if (kind==Sound::Scrape) event.tone=hollow(actor);
        if (kind==Sound::Step) {
            event.tone=landing?4 : actor.pose==2?3 : (actor.pose==1 || actor.creeping())?1 : actor.speed>4?2 : 0;
            event.bearing=uint8_t(std::lround(clamp(actor.deck*4.f,0.f,255.f)));
        }
        if (kind==Sound::Pulse || kind==Sound::Mag)
            event.bearing=uint8_t(std::lround(std::remainder(actor.yaw,2*pi)*(128/pi)));
        if (kind==Sound::Mag) event.timbre=actor.pose;
        if (kind==Sound::Pulse) {
            const Loadout *gear=id<clients ? &p[id].gear : id>=firstScav ? &scavs[id-firstScav].gear : nullptr;
            const auto &kit=gear?gear->arms[gear->active]:bots[id].issued;
            const auto frame=kit.frame;
            if (isFrame(frame)) {
                event.timbre=kit.reportTone();
                event.muzzle=kit.parts[2];
            }
            int index=frameIndex(frame);
            event.tone=index>=0 ? index+(index>=3) : actor.faction==1 ? 3 : id>=firstScav ? 2 : 0;
        }
        if (actor.faction==2 && (kind==Sound::Scrape || kind==Sound::DoorBatter || tell || presence))
            warnPatrol(id,pos,kind,volume);
    }
    if (kind==Sound::PlateHit || kind==Sound::PlateBreak)
        event.take=uint8_t((time+id+round+1)%3);
    if (kind==Sound::Door || kind==Sound::Clink || kind==Sound::Breath ||
        kind==Sound::Mag || kind==Sound::Handling || kind==Sound::Zip)
        event.take=uint8_t((time/7+id+1)%4);
    if(kind==Sound::Mag || kind==Sound::Handling)
        event.pitchDraw=pitch::contact(raidSeed,id,unsigned(kind),unsigned(time));
    if (kind==Sound::Step && !landing && id>=clients && id<actors && a[id].hp>0 && a[id].faction!=2) {
        const float reach=volume*(surface==Timber ? 14.2f : surface==Waterway ? 16.f : 12.f);
        hear(pos,reach,id,false,Noise::Step);
    }
    events.push_back(event);
}
} // namespace dc
