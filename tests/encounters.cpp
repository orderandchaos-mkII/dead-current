#include "net.hpp"
#include <iostream>
#include <stdexcept>
using namespace dc;
using Op=Action;
#define CHECK(expr) do { if (!(expr)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" " #expr); } while(false)
namespace {
constexpr int enemy=clients;
void step(Game &g,int n) { for (int i=0;i<n;i++) g.step(); }
bool heard(const Game &g,Sound kind) {
    return std::any_of(g.events.begin(),g.events.end(),[&](const auto &e) {return e.kind==kind;});
}
void start(Game &g,int kind,float separation=8.f) {
    g=Game(781);
    g.user[0].gear.worn[Head-Head]=g.user[0].gear.worn[Body-Head]=None; // Measure unprotected impacts.
    CHECK(g.command(0,{Op::Deploy}));
    g.events.clear();
    for (int i=clients;i<actors;i++) { g.a[i]={}; g.bots[i]={}; }
    auto &v=g.a[enemy];
    v.faction=kind<0 ? 1 : 2;
    v.look=uint8_t((kind<0 ? 0:kind)<<4);
    v.hp=100;
    v.pos={0,76};
    auto &b=g.bots[enemy];
    b.home=b.goal=v.pos;
    g.a[0].pos={0,76-separation};
    g.a[0].yaw=g.input[0].yaw=0;
    CHECK(!blocked(v.pos,g.bits) && !blocked(g.a[0].pos,g.bits) && clear(g.a[0].pos,v.pos,g.bits));
}
void guardSenses() {
    Game g;
    start(g,-1);
    auto &q=g.a[0];auto &v=g.a[enemy];auto &b=g.bots[enemy];
    auto lock=[&](int pose,bool torch,float speed) {
        b={};v.yaw=0;q.pose=pose;q.speed=speed;q.look=torch?8:0;
        for(int i=1;i<=20;i++) {
            g.perceive(enemy);
            if (b.target==0) return i;
        }
        return 21;
    };
    int upright=lock(0,false,0),low=lock(1,false,0),crawl=lock(2,false,0);
    CHECK(upright>1 && low>upright && crawl>low && crawl<21);
    CHECK(lock(0,false,6)<upright);
    b={};q.pose=0;q.look=0;q.speed=0;v.yaw=pi;
    for(int i=0;i<30;i++) g.perceive(enemy);
    CHECK(!b.alert && b.target<0);
    g.hear(q.pos,5,0);
    CHECK(!b.alert);
    g.hear(q.pos,16,0);
    CHECK(b.alert && b.target<0 && dist(b.goal,q.pos)<.01f);
    v.yaw=0;
    for (int i=0;i<6;++i) g.perceive(enemy);
    CHECK(b.target==0);
    Vec old=q.pos;
    g.beacons[0]={{0,72},536,FogCapsule};
    q.pos.x=1;
    CHECK(g.smoke(v.pos,q.pos));
    g.perceive(enemy);
    CHECK(b.target==-1 && !g.fireGuard(enemy,0,14) && dist(b.goal,old)<.01f);
    g.beacons={};
    g.night=true;
    for (float z=62;z>=59;z-=.5f) {
        q.pos.z=z;
        if(!g.lit(0)) break;
    }
    CHECK(!g.lit(0) && lock(0,false,0)==21 && lock(0,true,0)<21);
    std::cout<<"Detection scans at 8 m standing "<<upright<<", crouched "<<low<<", prone "<<crawl<<"\n";
}
void shouts() {
    Game g;
    start(g,-1);
    auto &b=g.bots[enemy];b.post=0;
    for (int j=1;j<4;j++) {
        g.a[enemy+j]=g.a[enemy];
        g.a[enemy+j].pos.x=j==3 ? 21 : float(j);
        g.a[enemy+j].yaw=pi;
        g.bots[enemy+j].post=j==2 ? 1 : 0;
    }
    for (int i=0;i<6;i++) g.perceive(enemy);
    CHECK(heard(g,Sound::Dialogue));
    auto &mate=g.bots[enemy+1];
    CHECK(b.target==0 && mate.target==-1 && mate.alert && dist(mate.goal,g.a[0].pos)<.01f);
    CHECK(!g.bots[enemy+2].alert && !g.bots[enemy+3].alert);
    g.a[0].pos.x+=2;
    g.perceive(enemy);
    CHECK(dist(mate.goal,g.a[0].pos)>1.9f);
}
void tell(Game &g,Hollow kind) {
    auto &b=g.bots[enemy];
    g.perceive(enemy);
    for(int i=0;i<16 && b.target<0;i++) g.perceive(enemy);
    CHECK(b.target==0 && g.hunt(enemy) && b.release==g.time+tellTicks[kind]);
    CHECK(heard(g,Sound(int(Sound::RushTell)+kind)));
    step(g,tellTicks[kind]-1);
    CHECK(!b.rushing && b.release && g.a[0].hp==maxHealth && (g.a[enemy].look&4));
    g.step();
    CHECK(!b.release);
}
void escape(Hollow kind) {
    Game g;
    start(g,kind,kind==Rasp?5:8);
    auto &b=g.bots[enemy];
    tell(g,kind);
    CHECK(kind==Rasp ? b.rushing>0 : g.bolts[0].live(g.time));
    auto old=b.aim;
    auto &q=g.a[0];q.pos.x=4;
    CHECK(!blocked(q.pos,g.bits));
    int wait=kind==Rasp ? 62 : 72;
    step(g,wait);
    CHECK(q.hp==maxHealth && !g.p[0].venom && !g.p[0].slick);
    CHECK(dist(b.aim,old)<.01f);
}
void hit(Hollow kind) {
    Game g;
    start(g,kind,kind==Rasp?5:8);
    tell(g,kind);
    auto &v=g.a[enemy];
    auto &q=g.a[0];
    auto &p=g.p[0];
    Snapshot snap;
    if (kind!=Rasp) {
        auto &bolt=g.bolts[0];
        CHECK(bolt.live(g.time) && bolt.kind==kind);
        CHECK(decodeSnapshot(encodeSnapshot(g,0),snap) && snap.bolts[0].kind==kind);
        auto arrival=bolt.arrival;
        bolt.arrival=bolt.fired+2;
        CHECK(!decodeSnapshot(encodeSnapshot(g,0),snap));
        bolt.arrival=arrival;
        v.hp=0;
    }
    for(int i=0;i<110 && q.hp==maxHealth;i++) g.step();
    CHECK(q.hp<maxHealth && heard(g,Sound::HollowHit));
    CHECK(decodeSnapshot(encodeSnapshot(g,0),snap));
    if (kind==Rasp) CHECK(q.hp==maxHealth-44 && !g.bots[enemy].rushing);
    if (kind==Halo) CHECK(q.hp==maxHealth-47 && p.stam<65);
    if (kind==Canker) {
        CHECK(q.hp==maxHealth-28 && p.slick && !p.venom && snap.player.slick==p.slick);
        Input in{}; in.x=1;
        auto a=q;
        auto b=p;
        movement(a,b,in,g.bits);
        CHECK(a.speed<2.5f);
        step(g,384);
        CHECK(!p.slick);
    }
    if (kind==Venin) {
        CHECK(q.hp<=maxHealth-19 && p.venom && snap.player.venom==p.venom);
        Game untreated=g;
        step(untreated,3300);
        CHECK(untreated.live() && !untreated.p[0].venom && untreated.a[0].hp<=q.hp-87);
        Game critical=g;
        auto &wound=critical.p[0].health;
        wound.drain(wound.total()-60);
        critical.a[0].hp=wound.vitality();
        step(critical,3300);
        CHECK(!critical.live() && critical.p[0].result==-1);
        step(g,100);
        p.gear.set(7,Antiserum);
        CHECK(g.command(0,{Op::Use,Antiserum}) && !p.venom && !p.gear.count(Antiserum));
        p.gear.set(7,Antiserum);
        CHECK(!g.command(0,{Op::Use,Antiserum}) && p.gear.count(Antiserum)==1);
        if (p.health.bleeding()) CHECK(g.command(0,{Op::Use,Bandage}));
        float hp=q.hp;
        step(g,3300);
        CHECK(q.hp==hp && g.live());
    }
}
void door() {
    Game g;
    start(g,Rasp);
    auto &v=g.a[enemy];
    auto &q=g.a[0];
    auto &b=g.bots[enemy];
    // Leave the Rasp clear of the closing leaves, within batter range.
    v.pos={-4,59.22f}; q.pos={-4,55.31f};
    g.bits|=1<<1;
    CHECK(g.sight(enemy,0));
    b.target=0;b.alert=true;b.seen=0;b.goal=q.pos;
    CHECK(g.command(0,{Op::Door,1}));
    CHECK(!open(g.bits,1) && g.sight(enemy,0) && b.target==0);
    // Isolate the closing interval from the Rasp's next decision.
    for (int j=0;j<WorldState::travel;j++) g.slideDoors();
    CHECK(!g.sight(enemy,0) && b.target<0);
    q.pos={1,53};
    g.step();
    CHECK(b.door==1 && heard(g,Sound::DoorBatter) && dist(b.goal,doors[1])<.01f);
    step(g,145);
    CHECK(!open(g.bits,1) && q.hp==maxHealth);
    step(g,15);
    CHECK(open(g.bits,1) && heard(g,Sound::Door));
    CHECK(g.command(0,{Op::Pose,1}));
    g.beacons[0]={{-4,57},g.time+560,FogCapsule};
    step(g,380);
    CHECK(!b.alert && b.target<0);
}
void blockProjectiles() {
    for (auto kind:{Venin,Halo,Canker}) {
        Game g;
        start(g,kind);
        auto &b=g.bots[enemy];
        auto &v=g.a[enemy];v.pos={-4,61};
        auto &q=g.a[0];q.pos={-4,55.8f};
        g.bits|=1<<1;
        b.aim=q.pos;
        b.aimHeight=kind==Canker?.07f:1.21f;
        CHECK(g.command(0,{Op::Door,1}));
        // The runner starts the door during the wind-up. There are still
        // four ticks of visible travel when this projectile leaves.
        for (int j=0;j<WorldState::travel-4;j++) g.slideDoors();
        g.releaseBolt(enemy);
        v.hp=0;
        step(g,80);
        CHECK(g.bolts[0].impact>0 && g.bolts[0].end.z>57);
        CHECK(q.hp==maxHealth && !g.p[0].venom && !g.p[0].slick);
    }
}
void tools() {
    for (auto k:{EchoLure,FlareBulb,TanglePad,FogCapsule}) {
        Game g;
        start(g,Halo);
        auto &b=g.bots[enemy];
        auto &v=g.a[enemy];
        auto &q=g.a[0];
        q.yaw=g.input[0].yaw=pi;
        b.target=b.suspect=0;b.alert=true;b.goal=q.pos;b.recognition=1;
        g.p[0].gear.set(7,k);
        CHECK(g.command(0,{Op::Quick,0})==false);
        CHECK(g.command(0,{Op::Use,k}));
        CHECK(!g.p[0].gear.count(k));
        if (k==EchoLure) {
            CHECK(b.target==-1 && b.distracted>g.time && dist(b.goal,g.beacons[0].pos)<.1f);
            step(g,100);
            CHECK(b.target==-1 && b.distracted>g.time);
        }
        if (k==FlareBulb) {
            CHECK(b.dazed>0 && b.target<0);
            auto old=v.pos;step(g,120);
            CHECK(!v.speed && dist(v.pos,old)<.01f && q.hp==maxHealth);
        }
        if (k==TanglePad) {
            v.pos=g.beacons[0].pos;
            g.step();
            CHECK(b.trapped>g.time && g.beacons[0].until==g.time);
            step(g,100);CHECK(q.hp==maxHealth && !v.speed);
        }
        if (k==FogCapsule) {
            step(g,20);CHECK(!g.sight(enemy,0));
            g.time=g.beacons[0].until;
            CHECK(!g.smoke(v.pos,q.pos));
        }
        Snapshot snap;
        CHECK(decodeSnapshot(encodeSnapshot(g,0),snap));
    }
}
void diversion() {
    Game g;
    start(g,Rasp);
    auto &b=g.bots[enemy];
    for(int i=0;i<6;i++) g.perceive(enemy);
    CHECK(b.target==0);
    auto &guard=g.a[enemy+1];
    guard.faction=1;guard.hp=65;guard.look=16;guard.yaw=pi;
    guard.pos={.5f,73};
    // Exercise standing and fighting. The escape path has separate coverage.
    g.bots[enemy+1].escape.reconsider=g.time+180;
    g.beacons[0]={{0,70},g.time+555,FogCapsule};
    g.perceive(enemy);
    // Place a wall of fog behind the militia, leaving the militia visible.
    g.beacons[0].pos.z=66;
    g.a[0].pos.z=64;
    for(int i=0;i<5;i++) g.perceive(enemy);
    CHECK(b.target==enemy+1 && !g.sight(enemy,0));
    step(g,175);
    CHECK(guard.hp<65 && g.a[0].hp==maxHealth && g.a[enemy].hp<100);
}
}
int main() try {
    guardSenses();shouts();door();blockProjectiles();tools();diversion();
    for (auto kind:{Rasp,Venin,Halo,Canker}) {escape(kind);hit(kind);}
    std::cout<<"Sight, hearing, squad alerts, refuge, distraction, four attacks, withdrawal and antiserum passed\n";
} catch(const std::exception &e) {std::cerr<<e.what()<<"\n";return 1;}
