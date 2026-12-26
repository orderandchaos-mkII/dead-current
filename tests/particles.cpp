#include "net.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
#define CHECK(e) do { if (!(e)) throw std::runtime_error(string(__func__)+" / "+std::to_string(__LINE__)+" " #e); } while(false)

namespace {
using Fall=ParticleFall;
static_assert(mapSize::full && firstVisitor==particleSlot+1);
static_assert(actors>64 && actors<=127);

void locations(int area) {
    unsigned quadrants=0, kinds=0;
    int count=0;
    for(int seed=0;seed<48;seed++) {
        auto host=std::make_unique<Game>(seed);
        Game &g=*host;
        CHECK(g.selectDistrict(area));
        CHECK(g.command(0,{Action::Deploy}));
        CHECK(g.nextParticle>=65*60 && g.nextParticle<=105*60);
        CHECK(g.a[particleSlot].hp==0);
        const auto rng=g.rng;
        const auto roster=g.a;
        int began=g.nextParticle;
        g.time=began-1;
        g.particleFall();
        CHECK(!g.particle.began);
        g.time=began;
        g.particleFall();
        CHECK(g.particle.active(began));
        const Vec at=g.particle.site;
        CHECK(Fall::onMap(at,g.bits) && !sheltered(at,g.bits) && !blocked(at,g.bits,1.48f));
        CHECK(dist(at,g.a[0].pos)>=17);
        for(int k=0;k<Portal::count;k++)CHECK(dist(at,g.aperture(k))>=9);
        quadrants|=1u<<((at.x>0)+2*(at.z>0));
        const int next=g.nextParticle;
        CHECK(next>=began+125*60 && next<=began+190*60);
        g.events.clear();
        for(int t=1;t<=Fall::end;++t) {
            g.time=began+t;
            g.particleFall();
            CHECK(bool(g.a[particleSlot].hp)==(t>=Fall::emerge));
            CHECK(g.particle.active(g.time)==(t<Fall::end));
            if(t<Fall::end)CHECK(dist(g.particle.site,at)==0);
            if(t==Fall::impact)CHECK(g.events.size()==1 && g.events.back().kind==Sound::PortalArc);
        }
        CHECK(g.events.size()==2 && g.events.back().kind==Sound::HollowHit);
        const auto &arrived=g.a[particleSlot];
        CHECK(dist(arrived.pos,at)==0 && dist(g.bots[particleSlot].home,at)==0);
        CHECK(arrived.faction==2 && !arrived.named() && arrived.hp==hollowHP[hollow(arrived)]);
        kinds|=1u<<hollow(arrived);
        CHECK(g.rng==rng && !g.relief.horrorsSent && g.bots[particleSlot].target<0);
        for(int j=0;j<actors;j++)if(j!=particleSlot) {
            CHECK(g.a[j].hp==roster[j].hp && g.a[j].faction==roster[j].faction);
            CHECK(g.a[j].look==roster[j].look && dist(g.a[j].pos,roster[j].pos)==0);
        }
        // A living arrival is never recycled by either replenishment path.
        g.time=next;
        g.particleFall();
        CHECK(!g.particle.began && dist(arrived.pos,at)==0 && arrived.hp>0);
        g.a[particleSlot].hp=0;
        g.time=g.nextParticle;
        g.particleFall();
        CHECK(g.particle.active(g.time));
        // Step onto the exact advertised site while the streak is in the air.
        g.a[0].pos=g.particle.site;
        g.time+=Fall::emerge;
        g.particleFall();
        CHECK(g.a[particleSlot].hp==0);
        g.relief.horrorAt=g.time;
        g.relieveHorrors();
        CHECK(g.a[particleSlot].hp==0);
        g.reset();
        CHECK(!g.particle.began && !g.a[particleSlot].hp);
        count++;
    }
    CHECK(kinds==15 && quadrants==15);
    std::cout<<world({0,uint8_t(area)}).name<<"   "<<count<<" strikes, four quadrants and four Hollow forms\n";
}

void replication() {
    auto game=std::make_unique<Game>(717);
    auto other=std::make_unique<Game>(555);
    auto record=std::make_unique<Snapshot>();
    Game &g=*game;
    CHECK(g.command(0,{Action::Deploy}));
    CHECK(g.command(1,{Action::Deploy}));
    g.time=66000;
    g.nextParticle=g.time;
    g.particleFall();
    CHECK(g.particle.active(g.time));
    auto same=g;
    same.particle={};
    same.particleFall(); // next occurrence already scheduled
    CHECK(!same.particle.began);
    same.nextParticle=g.time;
    same.particleFall();
    CHECK(same.particle.bearing==g.particle.bearing && dist(same.particle.site,g.particle.site)==0);
    const int started=g.time;
    g.bolts[0]={{1,2},{3,4},1,1,started-10,started+10,started,int8_t(roamingStart+1),Halo};
    for(int age:{0,80,Fall::impact,Fall::emerge,Fall::end-1,Fall::end}) {
        g.time=started+age;
        if(age)g.particleFall();
        for(int id:{0,1}){
            auto packet=encodeSnapshot(g,id);
            CHECK(decodeSnapshot(packet,*record));
            applySnapshot(*record,*other,id);
            const auto &r=other->particle;
            CHECK(r.began==g.particle.began && r.bearing==g.particle.bearing);
            CHECK(dist(r.site,g.particle.site)==0 && r.active(other->time)==(age<Fall::end));
            CHECK(other->a[particleSlot].hp==g.a[particleSlot].hp);
            CHECK(other->a[actors-1].hp==g.a[actors-1].hp);
            if (!age) CHECK(other->bolts[0].owner==roamingStart+1);
        }
    }
    CHECK(g.a[particleSlot].hp>0 && !other->particle.began);
    g.particle={{mapSize::widthLimit(g.bits.district)+4,0},g.time,21};
    CHECK(!decodeSnapshot(encodeSnapshot(g,0),*record));
}

// Use the live playtest channel. Drop the start and impact messages, then
// deliver an old streak packet after the Hollow and the end of the effect.
void liveChannel() {
    auto host=std::make_unique<Game>(115), replica=std::make_unique<Game>(88);
    auto &g=*host;
    CHECK(g.command(0,{Action::Deploy}));
    CHECK(g.command(1,{Action::Deploy}));
    g.p[1].portal={0,32};
    g.time=g.nextParticle;
    g.particleFall();
    const auto fall=g.particle;
    CHECK(fall.active(g.time));
    Replication tx;
    StorageSync rx;
    Snapshot sample;
    CHECK(tx.refresh(g,0));
    const auto delayed=tx.motion(g,0);
    for (int age:{79,Fall::impact+7,Fall::emerge,Fall::end}) {
        g.time=fall.began+age;
        g.particleFall();
        CHECK(rx.observe(tx.motion(g,0),sample,*replica,0));
        CHECK(replica->p[1].portal.station==0 && replica->p[1].portal.ticks==32);
        CHECK(!rx.observe(delayed,sample,*replica,0));
        CHECK(replica->particle.active(g.time)==(age<Fall::end));
        CHECK(replica->time==g.time && replica->particle.began==g.particle.began);
        CHECK(replica->a[particleSlot].hp==g.a[particleSlot].hp);
        if(age==79)CHECK(!rx.ready() && rx.receive(tx.contents,*replica,0));
        CHECK(rx.ready());
    }
    CHECK(!replica->particle.began && replica->a[particleSlot].hp>0);
}
void simulation() {
    auto host=std::make_unique<Game>(771);
    auto &g=*host;
    CHECK(g.command(0,{Action::Deploy}));
    const int start=g.nextParticle;
    g.time=start-1;
    for(int j=clients;j<actors;++j)g.a[j].hp=0;
    g.relief.musterAt=g.relief.horrorAt=g.relief.waveAt=g.relief.checkAt=limit+1;
    g.step();
    CHECK(g.particle.began==start);
    const Vec site=g.particle.site;
    for(int j=0;j<Fall::emerge;j++)g.step();
    CHECK(g.a[particleSlot].hp>0 && dist(site,g.a[particleSlot].pos)<.2f);
    g.time+=Fall::end;
    g.a[particleSlot].hp=0;
    g.loot.resize(g.lootCeiling());
    g.nextParticle=g.time;
    g.particleFall();
    CHECK(!g.particle.began && !g.a[particleSlot].hp);
}
}
int main() try {
    for(int i=0;i<districtCount;i++)locations(i);
    replication();
    liveChannel();
    simulation();
    std::cout<<"Particle strikes, gameplay and late joins passed\n";
} catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
