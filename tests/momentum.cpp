#include "net.hpp"
#include "render.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
#define CHECK(x) do { if (!(x)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" "+#x); } while(false)
namespace {
using P=Ragdoll::Point;
Vec horizontal(P p) {return {p.x,p.z};}
float distance(P a,P b) {return std::hypot(dist(horizontal(a),horizontal(b)),a.y-b.y);}
template<class T> P center(const T &body) {
    P sum{};
    constexpr int n=T::count==Ragdoll::count?6:HollowRagdoll::rim;
    for(int i=0;i<n;++i) sum=sum+body.pose()[i];
    return sum*(1.f/n);
}
Game raid() {
    Game g(1986);
    CHECK(g.command(0,{Action::Deploy}));
    for(int i=clients;i<actors;++i) g.a[i]={};
    g.time=90;
    g.a[0].pos={0,76};
    g.effects.clear();
    return g;
}
template<class T> void resting(Game &g,Renderer &renderer,Renderer::Fallen &slot,T &body) {
    for(int j=0;j<260 && !body.asleep();++j) body.advance(tick,g.bits);
    CHECK(body.asleep());
    auto point=[&] {return body.pose()[T::count==Ragdoll::count?6:0];};
    auto across=[&] {
        const auto p=point();
        Strike hit{};
        hit.kind=Fx::Flight;hit.frame=g.time;hit.round=g.round;hit.owner=0;
        hit.from={p.x-1.1f,p.z};hit.to={p.x+1.1f,p.z};
        hit.lift=.34f;
        hit.y=hit.h=p.y-hit.lift;
        hit.strength=100;
        return hit;
    };
    auto sample=across();
    Strike copy;
    CHECK(decodeStrike(encodeStrike(sample),copy) && copy.strength==sample.strength);
    auto old=copy;old.frame=slot.frame;
    renderer.touchFallen(old,g.bits);
    CHECK(body.asleep()); // Same impact delivered out of order.
    auto shortPath=copy;shortPath.from.x-=6;shortPath.to.x-=6;
    renderer.touchFallen(shortPath,g.bits);
    CHECK(body.asleep());
    auto bad=copy;bad.strength=255;
    Strike discard;
    CHECK(!decodeStrike(encodeStrike(bad),discard));
    const auto original=body.pose();
    renderer.touchFallen(copy,g.bits);
    CHECK(!body.asleep() && slot.lastImpact==g.time);
    for(int j=0;j<4;++j) body.advance(tick,g.bits);
    float moved=0;
    for(int k=0;k<T::count;++k) moved=std::max(moved,distance(original[k],body.pose()[k]));
    CHECK(moved>.003f && moved<.25f);
    for(int k=0;k<160;++k) {
        g.time+=8;
        renderer.touchFallen(across(),g.bits);
        for(int j=0;j<8;++j) body.advance(tick,g.bits);
        CHECK(dist(horizontal(center(body)),slot.origin)<1.92f);
        CHECK(center(body).y<1.42f);
    }
    for(int j=0;j<260 && !body.asleep();++j) body.advance(tick,g.bits);
    CHECK(body.asleep());
    CHECK(dist(g.loot[slot.index].pos,slot.origin)<.0001f);
    std::cout<<"Resting joint response "<<moved<<" m / repeated-hit displacement from bag "
             <<dist(horizontal(center(body)),slot.origin)<<" m\n";
}
void network(bool beast) {
    auto g=raid();
    auto &v=g.a[clients];
    v.pos={0,68};v.faction=beast?2:1;v.hp=1;v.yaw=pi;
    v.look=beast?uint8_t(Halo<<4):32;
    Ray axis{g.a[0].pos,{0,65},1.61f,1.17f};
    if(beast) {
        // The human chest line passes through the Halo's open centre.
        CHECK(g.sweep(0,axis,Kit{Lumen}.pulse(),g.bits).target<0);
        CHECK(g.sweep(0,axis,Kit{Kite}.pulse(),g.bits).target<0);
        const auto rim=bodyPoint(v,Zone::Abdomen,g.time);
        axis.h=axis.y+(rim.y-axis.y)*(axis.b.z-axis.a.z)/(rim.pos.z-axis.a.z);
    }
    auto strong=g.sweep(0,axis,Kit{Lumen}.pulse(),g.bits);
    auto weak=g.sweep(0,axis,Kit{Kite}.pulse(),g.bits);
    CHECK(strong.target==clients && weak.target==clients && strong.impulse.active());
    CHECK(strong.impulse.y<0 && strong.impulse.z<weak.impulse.z && weak.impulse.z<0);
    CHECK(strong.impulse.x==0 && strong.impulse.zone==strong.zone);
    // Neither the shooter's current location nor the visible end of the
    // trail (which may be glass) determines the delivered velocity.
    g.a[0].pos={0,64};
    g.pulseDamage(0,strong,32,Impact::Standard,Harm::Shard);
    CHECK(!v.hp && g.effects.back().kind==Fx::Fall);
    Strike s=g.effects.back(),copy{};
    CHECK(s.valid() && s.impulse.z==strong.impulse.z && s.impulse.y==strong.impulse.y);
    CHECK(s.impulse.height()==s.h && dist(s.to+s.impulse.offset(),strong.trail.to)<.012f);
    const auto data=encodeStrike(s);
    CHECK(data.size<=64 && decodeStrike(data,copy));
    CHECK(std::memcmp(&copy.impulse,&s.impulse,sizeof(FallImpulse))==0);
    CHECK(copy.body.pos.x==s.body.pos.x && copy.h==s.h);
    for(int which=0;which<5;++which) {
        auto bad=s;
        if(which==0) bad.impulse.zone=Zone(255);
        if(which==1) bad.impulse.x=127;
        if(which==2) bad.impulse.rise=2048;
        if(which==3) bad.impulse.dx=127;
        if(which==4) bad.impulse.zone=Zone::Auto;
        Strike discarded{};
        CHECK(!bad.valid() && !decodeStrike(encodeStrike(bad),discarded));
    }
    Renderer local,remote;
    const auto origin=g.loot[s.index].pos;
    for(int j=0;j<145;++j) {
        if(j==0) g.effects={s};
        local.updateEffects(g,tick,0);
        if(j==0) g.effects={copy};
        remote.updateEffects(g,tick,0);
        g.effects.clear();
        ++g.time;
    }
    CHECK(local.hasBody(s.index) && remote.hasBody(s.index));
    CHECK(dist(g.loot[s.index].pos,origin)<.0001f);
    for(size_t j=0;j<local.fallen.size();++j) if(local.fallen[j].index==s.index) {
        auto &a=local.fallen[j],&b=remote.fallen[j];
        CHECK(a.index==b.index && bool(a.beast)==beast && bool(b.beast)==beast);
        if(beast) CHECK(distance(center(*a.beast),center(*b.beast))<.001f);
        else CHECK(distance(center(a.pose),center(b.pose))<.001f);
        if(beast) resting(g,local,a,*a.beast);
        else resting(g,local,a,a.pose);
    }
    std::cout<<(beast?"Hollow":"Humanoid")<<" fall "<<data.size<<" bytes\n";
}
void bolts() {
    for(Hollow kind:{Venin,Halo,Canker}) {
        auto g=raid();
        auto &v=g.a[clients];
        v.hp=55;v.pos={0,68};v.faction=2;v.look=uint8_t(kind<<4);
        auto &b=g.bots[clients];b.aim=g.a[0].pos;b.aimHeight=1.24f;
        auto &health=g.p[0].health;
        health.drain(health.total()-2);
        g.a[0].hp=health.vitality();
        g.releaseBolt(clients);
        v.pos={0,79}; // Move behind the victim while the bolt is in flight.
        for(int j=0;j<100 && g.a[0].hp>0;++j) {++g.time;g.hazards();}
        CHECK(g.a[0].hp==0 && g.effects.back().kind==Fx::Fall);
        const auto &hit=g.effects.back().impulse;
        CHECK(hit.active() && hit.z>0 && hit.y<0);
    }
    auto g=raid();
    g.damage(0,1000,0,Zone::Chest,Impact::Standard,Harm::Heavy);
    CHECK(g.effects.back().kind==Fx::Fall && !g.effects.back().impulse.active());
}
template<class T> T start(const Actor &v,FallImpulse kick,WorldState state={}) {
    T body;
    if constexpr(T::count==Ragdoll::count)
        body.start(v,{0,1},77,state,90,clients,nullptr,kick);
    else body.start(v,{0,1},77,state,1.5f,kick);
    return body;
}
template<class T> void response() {
    constexpr bool beast=T::count!=Ragdoll::count;
    Actor a;
    a.pos={0,70};a.faction=beast?2:1;
    auto reaction=[&](float speed,float x,Zone zone) {
        auto motion=FallImpulse::contact({0,-1},-.04f,speed,zone,{x,.15f},1.22f);
        auto body=start<T>(a,motion);
        P origin=center(body);
        for(int i=0;i<10;++i) body.advance(tick,{});
        return center(body)-origin;
    };
    const auto light=reaction(1,0,Zone::Chest);
    const auto heavy=reaction(3.4f,0,Zone::Chest);
    std::cout<<(beast?"Hollow":"Human")<<" forward travel at 10 ticks "<<-light.z<<" / "<<-heavy.z<<" m\n";
    CHECK(heavy.z<light.z-.065f && light.z<-.018f);
    auto side=[&](float x) {
        auto motion=FallImpulse::contact({0,1},0,3.25f,x<0?Zone::LeftArm:Zone::RightArm,{x,-.25f},1.21f);
        auto body=start<T>(a,motion);
        int left=2,right=3;
        if constexpr(beast) {
            for(int k=0;k<HollowRagdoll::rim;k++) {
                if(body.pose()[k].x<body.pose()[left].x) left=k;
                if(body.pose()[k].x>body.pose()[right].x) right=k;
            }
        }
        auto difference=[&]{return body.pose()[right].z-body.pose()[left].z;};
        const float before=difference();
        for(int j=0;j<6;++j) body.advance(tick,{});
        return difference()-before;
    };
    const float left=side(-.38f),right=side(.38f);
    std::cout<<"Relative side travel "<<left<<" / "<<right<<" m\n";
    CHECK(left<-.01f && right>.01f);
}
template<class T> void stability(int rounds) {
    constexpr bool beast=T::count!=Ragdoll::count;
    float rise=0,grounded=0,travel=0,step=0;
    const Vec scenes[]={{0,70},{12.35f,0},{4,43.58f},{-73.43f,30.63f},{-71.43f,-37.37f}};
    for(int j=0;j<rounds;++j) {
        const int scene=j%5;
        WorldState state{0,uint8_t(scene==4)};
        Actor a;
        a.pos=scenes[scene];a.yaw=j*.514f;a.faction=beast?2:1;
        a.look=uint8_t((j%4)<<4);
        a.pose=beast?0:j%3;
        a.jump=j%7==0?1.21f:0;
        a.speed=j%13;
        a.ascent=int8_t(j%2?45:-69);a.bearing=int8_t((j*157)%250-125);
        auto zone=zoneAt(j%7);
        auto p=bodyPoint(a,zone);
        const auto axis=scene==1?Vec{1,0}:scene==2?Vec{0,-1}:front(j*2.312f);
        const auto motion=FallImpulse::contact(axis,(j%9-4)*.26f,90,zone,p.pos-a.pos,p.y);
        CHECK(motion.active() && motion.valid());
        auto body=start<T>(a,motion,state);
        const auto origin=center(body);
        for(int k=0;k<251 && !body.asleep();++k) {
            auto prior=body.pose();
            body.advance(tick,state);
            const auto c=center(body);
            rise=std::max(rise,c.y-origin.y);
            if(!a.jump) grounded=std::max(grounded,c.y-origin.y);
            CHECK(c.y-origin.y<(a.jump>0?.65f:.34f));
            travel=std::max(travel,dist(horizontal(c),a.pos));
            CHECK(travel<2.75f);
            for(size_t i=0;i<prior.size();++i) {
                const auto q=body.pose()[i];
                CHECK(std::isfinite(q.x+q.y+q.z));
                CHECK(q.y>=elevation(horizontal(q),state)-.001f);
                if(scene==1) CHECK(q.x<12.81f);
                if(scene==2 && q.z<43.13f) {
                    auto old=prior[i];
                    std::cerr<<"Fall "<<j<<" frame "<<k<<" joint "<<i<<" / "<<old.x<<","<<old.y<<","<<old.z<<" -> "<<q.x<<","<<q.y<<","<<q.z<<'\n';
                    CHECK(q.z>=43.13f);
                }
                step=std::max(step,distance(q,prior[i]));
                CHECK(step<.45f);
            }
        }
        CHECK(body.asleep());
    }
    std::cout<<rounds<<" falls / grounded lift "<<grounded<<" m / airborne rise "<<rise<<" m / max centre offset "<<travel<<" m / max joint step "<<step<<" m\n";
}
}
int main(int argc,char **argv) {
    try {
        const int rounds=argc>1?std::max(1,std::stoi(argv[1])):80;
        network(false);network(true);bolts();
        response<Ragdoll>();response<HollowRagdoll>();
        stability<Ragdoll>(rounds);stability<HollowRagdoll>(rounds);
    } catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
}
