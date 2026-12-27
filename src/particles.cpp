#include "navigation.hpp"
#include "orders.hpp"
#include "rooms.hpp"

namespace dc {
namespace {
bool spaceForHollow(const Game &g) {
    const auto living=std::count_if(g.a.begin(),g.a.end(),[](const Actor &v){return v.hp>0;});
    return g.a[particleSlot].hp<=0 && g.loot.size()+living<g.lootCeiling();
}

// Exits belong to the extraction system. An arrival never doubles as an
// exit, lands in a building or materialises on top of a moving character.
bool validImpactSite(const Game &g,Vec site,bool arriving) {
    // Reserve enough room when the streak is announced, before it
    // chooses which of the four Hollows will emerge.
    constexpr auto hull=nav::hollowBodies[Halo];
    if(!ParticleFall::onMap(site,g.bits) || blocked(site,g.bits,1.48f) || !nav::fits(site,g.bits,hull) ||
       sheltered(site,g.bits) || acoustic::roomAt(site,g.bits)>=0)return false;
    for(int i=0;i<Portal::count;++i)if(dist(site,g.aperture(i))<9)return false;
    for(int i=0;i<actors;i++){
        if(g.a[i].hp<=0)continue;
        const float gap=i<clients?(arriving?5.f:17.f):3.f;
        if(dist(site,g.a[i].pos)<gap)return false;
    }
    // Ensure the opening is on playable ground with a way out.
    for(int i=0;i<8;i++){
        const Vec edge=site+front(i*pi/4)*4;
        if(ParticleFall::onMap(edge,g.bits) && nav::horrorWalk(site,edge,g.bits,hull))return true;
    }
    return false;
}

// The seed is separate from supplies, AI decisions, shot spread and weather
// evolution. Some strikes favour the occupied part of a large district.
// All remaining draws cover the whole outdoor map, including empty streets.
bool chooseSite(const Game &g,unsigned seed,Vec &site) {
    array<Vec,clients> local{};
    int count=0;
    for(int i=0;i<clients;i++)if(g.a[i].hp>0 && ParticleFall::onMap(g.a[i].pos,g.bits))
        local[count++]=g.a[i].pos;
    for(int i=0;i<64;i++) {
        const unsigned roll=orders::decision(seed,i,192);
        float u=float(roll&65535)/65535.f, v=float(roll>>16)/65535.f;
        if(count && i<32 && (seed&3))
            site=local[(seed>>2)%count]+front(u*2*pi)*(27+v*53);
        else site={(u*2-1)*(mapSize::widthLimit(g.bits.district)-2),
                   (v*2-1)*(mapSize::depthLimit(g.bits.district)-2)};
        // Same exact landing on the host and every peer.
        site={std::round(site.x*mapSize::units)/mapSize::units,
              std::round(site.z*mapSize::units)/mapSize::units};
        if(validImpactSite(g,site,false))return true;
    }
    return false;
}
}

void Game::particleFall() {
    if constexpr(!mapSize::full)return;
    if(particle.began && !particle.active(time))particle={};
    if(!particle.began) {
        if(time<nextParticle || time>=limit-30*60 || walking || !live())return;
        const unsigned roll=orders::decision(bits.weatherSeed,time,143+bits.district);
        nextParticle=time+(125+int(roll%66))*60;
        Vec site;
        if(!spaceForHollow(*this) || !chooseSite(*this,roll,site))return;
        particle={site,time,uint8_t(roll>>24)};
        return;
    }
    const int age=particle.age(time);
    if(age==ParticleFall::impact)emit(Sound::PortalArc,-1,particle.site,1.f);
    if(age!=ParticleFall::emerge)return;
    // A runner may have moved onto the marked spot. The tear can close
    // empty, but never silently move the arrival away from the streak.
    if(!spaceForHollow(*this) || !validImpactSite(*this,particle.site,true))return;
    const int id=particleSlot;
    const auto roll=orders::decision(bits.weatherSeed,particle.began,297);
    const int type=int(roll%4);
    auto &v=a[id];
    v={};
    v.faction=2;
    v.pos=particle.site;
    v.hp=hollowHP[type];
    v.look=uint8_t(type<<4);
    v.yaw=float((roll>>8)&255)*pi/128;
    bots[id]={};
    bots[id].home=bots[id].goal=v.pos;
    bots[id].cd=.85f;
    chatter[id]={};
    variations[id]={};
    knock[id]={};
    bileDue[id]=0;
    emit(Sound::HollowHit,id,v.pos,.92f);
}
} // namespace dc
