#include "net.hpp"
#include "hollow.hpp"
#include <iostream>
#include <stdexcept>
#include <set>

using namespace dc;
#define CHECK(e) do {if (!(e)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" " #e);} while(false)

namespace {
bool near(float a,float b,float tolerance=.0001f) {return std::abs(a-b)<tolerance;}
Game lane() {
    Game g;
    g.user[1].gear.worn[Head-Head]=g.user[1].gear.worn[Body-Head]=None; // Measure unprotected hits.
    for (int id:{0,1}) CHECK(g.command(id,{Action::Deploy}));
    for(int i=clients;i<actors;i++) g.a[i].hp=0;
    auto &one=g.a[0],&two=g.a[1];
    one.pos={68,74}; two.pos={68.10f,-26};
    one.yaw=0; two.yaw=pi;
    g.input[0].pitch=std::atan2(two.eye(g.bits)-.08f-one.eye(g.bits),100.f);
    g.effects.clear();
    return g;
}
// Compare exactly the same centre ray before and after the life change.
void centre(Game &g,float pitch) {
    auto &p=g.p[0];
    p.shoulder=1;
    p.kick={};
    p.bloom=0;
    const auto offset=shooterAngles(p,g.time);
    g.a[0].yaw=-offset.x;
    g.input[0].pitch=pitch-offset.z;
}
void curves() {
    for (Item frame:{Lumen,Vesper,Kite}) {
        Kit standard{frame}, rare{frame};
        rare.choose(rareAmmo(frame));
        CHECK(rare.valid() && chargeHarm(standard.ammo())!=chargeHarm(rare.ammo()));
        const auto s=standard.pulse(),r=rare.pulse();
        CHECK(s.range!=r.range && s.power!=r.power && s.drop(100)!=r.drop(100));
        for (auto p:{s,r}) {
            CHECK(p.range>60 && p.retained(0)==1 && p.retained(10)==1);
            CHECK(near(p.retained(p.range),.9f) && near(p.drop(p.range),p.arc));
            for (int d=11;d<=248;d++) {
                CHECK(p.drop(d)>p.drop(d-1) && p.retained(d)<p.retained(d-1));
                CHECK(p.retained(d)>.5f && p.drop(d)<20);
            }
        }
    }
    Kit frame{Lumen};
    auto before=frame.pulse();
    frame.parts[0]=Oracle;
    frame.parts[1]=Reservoir;
    frame.parts[3]=Glass;
    frame.parts[4]=Torch;
    CHECK(frame.valid() && frame.pulse().range==before.range && frame.pulse().drop(100)==before.drop(100));
    frame.parts[2]=Hush;
    CHECK(frame.valid() && frame.pulse().range<before.range && frame.pulse().drop(100)>before.drop(100));
    frame.parts[2]=Surge;
    CHECK(frame.valid() && frame.pulse().range>before.range && frame.pulse().drop(100)<before.drop(100));
    frame.parts[1]=Flux;
    frame.parts[2]=None;
    CHECK(frame.valid() && frame.pulse().range<before.range);
    frame.parts[3]=Echo;
    CHECK(frame.valid() && frame.pulse().range>before.range);
}
void hits() {
    auto base=lane();
    auto &a=base.a[0],&b=base.a[1];
    Ray r{a.pos,{68,-26},a.eye(base.bits),b.eye(base.bits)-.08f};
    Zone zone[6]{};
    for(int i=0;i<6;i++) {
        auto g=base;
        auto &gear=g.p[0].gear;
        Item frame=Item(Lumen+i%3);
        gear.active=fits(frame);
        auto &arm=gear.arms[gear.active];
        arm=Kit{frame};
        arm.charge=3;
        arm.choose(Item(LumenShard+i));
        const auto p=arm.pulse();
        auto s=g.sweep(0,r,p,g.bits);
        CHECK(s.target==1 && s.distance>99 && s.loss==0);
        zone[i]=s.zone;
        centre(g,g.input[0].pitch);
        g.pulse(0);
        const auto &trail=g.effects.back();
        CHECK(trail.valid() && trail.kind==Fx::Contact && arm.charge==2);
        CHECK(near(maxHealth-g.a[1].hp,std::round(p.power*p.retained(s.distance))));
        const auto &record=g.reports[1];
        CHECK(near(record.total(),record.loss[zoneIndex(s.zone)][int(chargeHarm(arm.ammo()))]));
        CHECK(near(record.total(),maxHealth-g.a[1].hp));
        for (float t:{0.f,.25f,.5f,.77f,1.f}) {
            float d=t*dist(trail.to,trail.from);
            CHECK(near(trail.height(t),r.y+(r.h-r.y)*d/100-p.drop(d),.005f));
        }
        Strike copy;
        auto m=encodeStrike(trail);
        CHECK(m.size<=64 && decodeStrike(m,copy) && copy.lift==trail.lift && copy.lift>0);
        for (float invalid:{-1.f,9.f,std::numeric_limits<float>::quiet_NaN()}) {
            copy.lift=invalid;
            CHECK(!decodeStrike(encodeStrike(copy),copy));
        }
    }
    CHECK(zone[0]!=zone[3] && zone[2]!=zone[5]);
    auto &other=base.a[clients];
    other=base.a[0];
    other.pos={68,72};
    CHECK(base.sweep(0,r,Kit{Lumen}.pulse(),base.bits).target==clients);
    auto s=base.sweep(0,{{0,60},{0,56},1.6f,1.6f},Kit{Kite}.pulse(),base.bits);
    CHECK(s.target<0 && s.trail.kind==Fx::Surface && s.trail.normal.z>.99f);
}
void hollowShots() {
    auto g=lane();
    auto &v=g.a[clients];
    v={};
    v.faction=2;
    v.pos={68,68};
    v.yaw=pi;
    v.hp=200;
    g.a[1].pos={68,62};
    for(auto form:{Rasp,Venin,Halo,Canker}) {
        v.look=uint8_t(form<<4);
        for(int i=0;i<20;i++){
            const int frame=17*i;
            v.yaw=pi+.37f*i;
            v.jump=i%3==1 ? 1.38f:0;
            v.speed=float(i%5);
            v.stride=(i*13)%64;
            v.animate(Gesture(i%8),(i%7)/6.f);
            const HollowRagdoll::Gait gait(v,frame*tick);
            auto line=[&](V3 a,V3 b) {
                auto start=gait.frame.place(a),end=gait.frame.place(b);
                float base=v.floor(g.bits);
                return Ray{{start.x,start.z},{end.x,end.z},base+start.y,base+end.y};
            };
            // Even with a closer contact already recorded, travelling in
            // either direction through the moving void cannot steal the hit.
            for(float sign:{-1.f,1.f}){
                float near=.88f;
                CHECK(bodyHit(v,line({.06f,0,3*sign},{-.06f,0,-3*sign}),g.bits,near,frame)==Zone::Auto);
                CHECK(near==.88f);
            }
            auto hit=[&](Ray r) {
                float near=1;
                CHECK(bodyHit(v,r,g.bits,near,frame)==Zone::Chest && near>0 && near<1);
                float shorter=near*.8f,limit=shorter;
                CHECK(bodyHit(v,r,g.bits,shorter,frame)==Zone::Auto && shorter==limit);
            };
            hit(line({-2,0,0},{2,0,0}));
            for(int j=0;j<HollowRagdoll::rim;j++){
                const auto p=gait.socket(j);
                hit(line(p+V3{0,0,3},p-V3{0,0,3}));
            }
            const auto knee=gait.plant(i%HollowRagdoll::legs,&g.bits)[1];
            hit(line(knee+V3{0,0,2},knee));
            for(int j=0;j<zoneCount;j++){
                auto mark=bodyPoint(v,zoneAt(j),frame);
                hit({v.pos+Vec{0,3},mark.pos,v.eye(g.bits),v.floor(g.bits)+mark.y});
            }
        }
        v.animate(Gesture::Rest,0);
        v.jump=v.speed=v.stride=0;
        v.yaw=pi;
        g.time=12;
        const Ray ray{{68,74},{68,60},1.54f,1.54f};
        const auto pulse=Kit{Lumen}.pulse();
        const auto open=g.sweep(0,ray,pulse,g.bits,clients);
        CHECK(open.target<0 && open.trail.kind==Fx::Flight);
        const auto behind=g.sweep(0,ray,pulse,g.bits);
        CHECK(behind.target==1 && behind.distance>11 && behind.trail.kind==Fx::Contact);
        // Fire the equipped weapon too. The empty opening must not
        // produce damage, a contact effect or the hit sound.
        for(bool occupied:{false,true}) {
            auto shot=std::make_unique<Game>(g);
            if(!occupied)shot->a[1].pos.x+=4;
            shot->events.clear();
            centre(*shot,std::atan2(1.54f-shot->a[0].eye(shot->bits),6.f));
            shot->pulse(0);
            CHECK(shot->a[clients].hp==v.hp && (shot->a[1].hp<maxHealth)==occupied);
            CHECK(!shot->effects.empty() && (shot->effects.back().kind==Fx::Contact)==occupied);
            const auto cue=std::find_if(shot->events.begin(),shot->events.end(),[](const Event &e) {
                return e.kind==Sound::Pulse && e.who==0;
            });
            CHECK(cue!=shot->events.end() && bool(cue->hit)==occupied);
        }
        // The host must use the orientation the shooter saw.
        History past{};
        past.frame=g.time;past.pose=g.a;past.life[1]=g.user[1].runs;
        v.yaw=pi*.5f;
        CHECK(g.sweep(0,ray,pulse,g.bits).target==clients);
        CHECK(g.sweep(0,ray,pulse,g.bits,Game::AllTargets,&past).target==1);
    }
}
// Compare the grid with a full district walk. A missed cell lets a pulse
// through a solid. Visiting a sheet twice charges two losses for one wall.
void coverage() {
    std::mt19937 rng(2256);
    auto coord=[&](){return float(int(rng()%18001)-9000)/100;};
    for(int district=0;district<districtCount;district++) {
        WorldState bits(0,district);
        const auto &d=world(bits);
        for(int i=0;i<2400;i++) {
            Vec a{coord(),coord()},b{coord(),coord()};
            if(i%3) b=a+(b-a)*.085f;
            if(i%5==0)b.z=a.z;
            if(i%7==0)b.x=a.x;
            if(i%9==0)a.x=std::floor(a.x/8)*8;
            if(i%11==0)a.z=std::floor(a.z/8)*8;
            std::set<const Block*> candidates;
            spatial(bits).visitSolids(a,b,[&](const Block &r){CHECK(candidates.insert(&r).second);});
            for(auto list:{&d.blocks,&d.trunks})for(auto &block:*list) {
                if(std::min(a.x,b.x)>block.x+block.w/2 || std::max(a.x,b.x)<block.x-block.w/2 ||
                   std::min(a.z,b.z)>block.z+block.d/2 || std::max(a.z,b.z)<block.z-block.d/2)continue;
                CHECK(candidates.count(&block)==1);
            }
        }
    }
}
void coverAndRewind() {
    auto g=lane();
    g.time=8;
    g.rewindTicks[0]=3;
    auto &past=g.history[5];
    past.frame=5;
    past.bits=g.bits;
    past.pose=g.a;
    past.life[0]=g.user[0].runs;
    past.life[1]=g.user[1].runs;
    const float initialPitch=g.input[0].pitch;
    g.a[1].pos.x+=7;
    centre(g,initialPitch);
    g.pulse(0);
    CHECK(g.a[1].hp<maxHealth && g.effects.back().kind==Fx::Contact);
    past.life[1]++;
    g.p[0].cd=0;
    centre(g,initialPitch);
    g.pulse(0);
    CHECK(g.effects.back().kind!=Fx::Contact);
    const auto &door=world(g.bits).doors[0];
    Ray line{door+Vec{0,1},door-Vec{0,1},1.48f,1.48f};
    auto state=g.bits;
    if (open(state,0)) state^=1;
    auto blocked=g.sweep(0,line,Kit{Vesper}.pulse(),state,Game::NoTarget);
    CHECK(blocked.loss==1 && blocked.trail.kind==Fx::Surface);
    state^=1;
    CHECK(g.sweep(0,line,Kit{Vesper}.pulse(),state,Game::NoTarget).loss==0);
    // Curvature alone causes an earlier floor contact along a horizontal corridor.
    Ray flat{{30,75},{65,75},.08f,.08f};
    auto floor=g.sweep(0,flat,Kit{Kite}.pulse(),state,Game::NoTarget);
    CHECK(floor.loss==1 && floor.trail.kind==Fx::Surface && floor.trail.ny==1);
    CHECK(g.sweep(0,flat,Kit{Lumen}.pulse(),state,Game::NoTarget).loss==0);
}
}
int main() try {
    curves();hits();hollowShots();coverage();coverAndRewind();
    std::cout<<"Six charge profiles, module effects, Hollow openings, 100 m contacts, packet arcs, terrain, doors and rewind passed\n";
} catch (const std::exception &e) {std::cerr<<e.what()<<"\n";return 1;}
