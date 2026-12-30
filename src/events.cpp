#include "puddles.hpp"
#include "pitch.hpp"
#include "foliage.hpp"

namespace dc {
void Game::brushPlants(int id,const Actor &before) {
#ifdef DC_FULL_DISTRICTS
    const auto &actor=a[id];
    auto &stroke=leafContact[id];
    const float moved=dist(before.pos,actor.pos);
    if(actor.hp<=0 || before.hp<=0 || actor.jump>0 || actor.vault.active() ||
       before.vault.active() || actor.deck>.91f || moved>.56f || bits.district>=districtCount) {
        stroke={};
        return;
    }
    if(moved<.0005f)return;
    const auto gait=actor.pose==2?leafSound::Crawl : (actor.pose==1 || actor.creeping())?leafSound::Sneak :
                    actor.speed>4 || moved>4*tick?leafSound::Run:leafSound::Walk;
    const auto &tiles=trial::layout(bits.district).planting;
    const auto hit=leafSound::sweep(tiles,before.pos,actor.pos,actor.deck,gait==leafSound::Crawl?.32f:.21f);
    if(!hit.level)return;
    // Sound on entry, then advance by distance travelled in the plants.
    // A brief gap between adjacent blades does not start another attack.
    if(time-stroke.last>9)stroke.remaining=0;
    stroke.last=time;
    stroke.remaining-=moved;
    if(stroke.remaining>0 || time<stroke.next)return;
    constexpr float stride[leafSound::Gaits]={1.28f,.87f,1.72f,.56f};
    constexpr float effort[leafSound::Gaits]={.78f,.45f,1.16f,.56f};
    emit(Sound::Foliage,id,actor.pos,hit.level*effort[gait],float(gait));
    Event &e=events.back();
    e.tone=uint8_t(hit.kind);
    stroke.remaining=stride[gait]*(1.f+.09f*e.pitchDraw/127.f);
    stroke.next=time+13;
    if(!walking)hear(actor.pos,leafSound::reach(e),id,false,Noise::Step);
#else
    (void)id;(void)before;
#endif
}

void Game::emit(Sound kind, int id, Vec pos, float volume, float mass, bool hit, bool landing) {
    if (events.size() >= 128)
        events.erase(events.begin(), events.begin()+32);
    const auto surface=kind==Sound::Step?rainfall::surface(pos,bits,time):ground(pos,bits);
    Event event{pos,volume,kind,int8_t(id),surface,uint8_t(clamp(mass,0.f,255.f)),uint8_t(hit)};
    if (id>=0 && id<actors) {
        const Actor &actor = a[id];
        bool presence = kind>=Sound::BreathRasp && kind<=Sound::BreathCanker;
        bool tell = kind>=Sound::RushTell && kind<=Sound::BileTell;
        if (kind==Sound::Step || kind==Sound::Foliage || kind==Sound::Pulse || presence || tell || kind==Sound::Scrape ||
            kind==Sound::Swipe || kind==Sound::Contact) {
            // One variation per emitted sound, identical for every listener. Do
            // not draw from gameplay RNG, or advance on unrelated sounds.
            unsigned family=kind==Sound::Foliage ? 6 : kind==Sound::Swipe ? 4 : kind==Sound::Contact ? 5 :
                            presence ? 3 : tell ? 2 : kind==Sound::Pulse ? 1 : 0;
            unsigned n=variations[id][family]++;
            unsigned word=(raidSeed ^ (id*0x79b9u+family*0x60abu+(n/4)*0xa341316cu))*0x9e3779b9u;
            // Permute each group of four. Alternate left and right contacts,
            // avoid back-to-back identical takes even at the bag boundary.
            event.take=uint8_t(((n+id+family)&1) | (((n>>1)^(word>>(27+(n&1))))&1)<<1);
            // Pitch is independent of the four-take permutation and the
            // alternating foot. One draw follows every route and reflection.
            if(kind==Sound::Step || kind==Sound::Pulse || kind==Sound::Foliage)
                event.pitchDraw=pitch::contact(raidSeed,id,family,n);
        }
        if (kind==Sound::Scrape) event.tone=hollow(actor);
        if (kind==Sound::Step)
            event.tone=landing?4 : actor.pose==2?3 : (actor.pose==1 || actor.creeping())?1 : actor.speed>4?2 : 0;
        if (kind==Sound::Step || kind==Sound::Foliage) {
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
