#include "app.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
using Op=Action;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(string(__func__)+" line "+std::to_string(__LINE__)+" "+#test); } while(false)
namespace {
void enter(Game &g) {
    CHECK(g.command(0,{Op::Deploy}));
    for(int i=clients;i<actors;++i) g.a[i].hp=0;
    g.events.clear();
    g.effects.clear();
}
void advance(Game &g,int n) {
    for (int j=0;j<n;++j) g.step();
}
void parts() {
    Actor a{};
    a.jump=.5f;
    for(int pose : {0,1}) {
        a.pose=pose;
        float h=a.eye()-a.jump+.23f;
        CHECK(region(a,{},a.jump+.91f*h)==Zone::Head);
        CHECK(region(a,{},a.jump+.7f*h)==Zone::Chest);
        CHECK(region(a,{},a.jump+.51f*h)==Zone::Abdomen);
        CHECK(region(a,{-.31f,0},a.jump+.73f*h)==Zone::LeftArm);
        CHECK(region(a,{.31f,0},a.jump+.73f*h)==Zone::RightArm);
        CHECK(region(a,{-.09f,0},a.jump+.15f*h)==Zone::LeftLeg);
        CHECK(region(a,{.09f,0},a.jump+.15f*h)==Zone::RightLeg);
    }
    a.pose=2;
    a.yaw=pi/2;
    CHECK(region(a,{.5f,0},.8f)==Zone::Head);
    CHECK(region(a,{-.51f,-.15f},.8f)==Zone::LeftLeg);
    CHECK(region(a,{-.5f,.13f},.8f)==Zone::RightLeg);
    for(int amount:{17,18,37,38,54,55}) {
        Health sample;
        sample.injure(Zone::Chest,amount);
        CHECK(sample.worst()==(amount>=55 ? Bleed::Heavy : amount>=18 ? Bleed::Light : Bleed::None));
        Health repeat;
        repeat.injure(Zone::LeftArm,33);
        repeat.injure(Zone::LeftArm,amount);
        CHECK(repeat.worst()==(amount>=38?Bleed::Heavy:Bleed::Light));
    }
    Health h{};
    CHECK(h.valid() && !h.critical() && !h.bleeding());
    h.injure(Zone::LeftLeg,21);
    for(int i=0;i<115;i++) CHECK(!h.tick());
    h.injure(Zone::LeftLeg,12);
    CHECK(h.worst()==Bleed::Light && h.clock[5]==5);
    for(int i=0;i<4;i++) CHECK(!h.tick());
    CHECK(h.tick()==1 && h.clock[5]==120 && h.total()==maxHealth-34);
    h.injure(Zone::LeftLeg,55);
    CHECK(h.worst()==Bleed::Heavy && h.clock[5]==20 && !h.hp[5]);
    CHECK(!h.treat(Patch,Zone::LeftLeg));
    CHECK(h.treat(Bandage,Zone::LeftLeg) && h.worst()==Bleed::Light && !h.hp[5]);
    CHECK(h.treat(Bandage,Zone::LeftLeg) && !h.bleeding() && !h.hp[5]);
    CHECK(h.treat(Trauma,Zone::LeftLeg) && h.hp[5]==15 && h.impaired(Zone::LeftLeg));
    CHECK(h.treat(Patch,Zone::LeftLeg) && h.hp[5]==55 && !h.impaired(Zone::LeftLeg));
    CHECK(h.valid() && !h.treat(Patch,Zone::Auto));
}
void retreatWindow() {
    // No attacker, starvation or armour. Lock down the actual time bought by
    // pressure at full and critical health, independent of the render clock.
    for (int start:{545,10}) for (int wraps:{0,1,2}) {
        Health h;
        h.injure(Zone::RightLeg,55);
        CHECK(h.vitality()==545 && h.worst()==Bleed::Heavy);
        h.drain(545-start);
        for(int k=0;k<wraps;++k)CHECK(h.treat(Bandage,Zone::RightLeg));
        if(wraps==2) {
            const int stable=h.vitality();
            for (int t=0;t<limit;++t) CHECK(!h.tick());
            CHECK(h.vitality()==stable && !h.bleeding());
            continue;
        }
        const int due=(start-1)*(wraps?120:20);
        for(int t=1;t<due;++t)h.tick();
        CHECK(h.vitality()==2 && h.hp[0]==1 && h.hp[1]==1 && !h.critical());
        CHECK(h.tick()==1 && !h.vitality() && h.critical());
    }
}
void treat() {
    Game g;
    enter(g);
    auto &p=g.p[0];
    auto &h=p.health;
    p.gear.set(0,Bandage);
    p.gear.set(7,Trauma);
    CHECK(p.gear.valid());
    g.damage(0,23,6,Zone::RightArm);
    g.damage(0,58,6,Zone::LeftLeg);
    CHECK(h.wounds(Bleed::Heavy)==1 && h.wounds(Bleed::Light)==1 && h.valid());
    CHECK(h.choose(Trauma)==Zone::LeftLeg && h.choose(Bandage)==Zone::LeftLeg);
    CHECK(h.legs()==1 && h.jumpScale()<1);
    CHECK(!g.command(0,{Op::Use,Patch,int(Zone::Head)}) && p.gear.count(Patch)==maxStack(Patch));
    CHECK(!g.command(0,{Op::Use,Trauma,257}));
    CHECK(!g.command(0,{Op::Quick,0,8}));
    CHECK(!g.command(0,{Op::Quick,0,-1}));
    CHECK(!g.command(0,{Op::Use,Water,int(Zone::RightArm)}));
    CHECK(p.gear.count(Trauma)==1 && p.gear.count(Bandage)==1);
    advance(g,120);
    CHECK(g.a[0].hp==maxHealth-81-7);
    CHECK(g.command(0,{Op::Quick,0,int(Zone::RightArm)}));
    CHECK(h.bleed[4]==Bleed::None && h.bleed[5]==Bleed::Heavy);
    advance(g,20);
    CHECK(g.a[0].hp==maxHealth-81-8+12);
    CHECK(g.command(0,{Op::Use,Trauma,int(Zone::LeftLeg)}));
    CHECK(h.valid() && !h.bleeding() && !h.legs() && g.a[0].hp==maxHealth-19);
    CHECK(g.command(0,{Op::Jump}));
    advance(g,180);
    CHECK(g.a[0].hp==maxHealth-19);
    CHECK(g.command(0,{Op::Use,Patch,int(Zone::RightArm)}));
    CHECK(h.hp[4]==zoneMax[4] && h.valid() && p.gear.count(Patch)==maxStack(Patch)-1);
}
void fatal() {
    for(auto zone : {Zone::Head,Zone::Chest,Zone::Abdomen,Zone::RightArm}) {
        Game g;
        g.user[0].gear.worn[Head-Head]=g.user[0].gear.worn[Body-Head]=None;
        enter(g);
        size_t original=g.loot.size();
        bool instant=zone==Zone::Head||zone==Zone::Chest;
        g.damage(0,instant?zoneMax[zoneIndex(zone)]:zone==Zone::Abdomen?20:46,6,zone);
        if (!instant) {
            CHECK(g.a[0].hp>0);
            auto &h=g.p[0].health;
            CHECK(h.drain(h.total()-5)>0);
            g.a[0].hp=h.vitality();
            int ticks=4*bleedPeriod(h.worst());
            advance(g,ticks-1);
            CHECK(g.a[0].hp==2 && !g.p[0].result);
            g.step();
        }
        CHECK(g.a[0].hp==0 && g.p[0].result==-1);
        CHECK(g.loot.size()==original+1 && g.loot.back().outfit==5 && g.loot.back().type==1);
        CHECK(g.loot.back().bag[Bandage] && !g.p[0].gear.count(Bandage));
        CHECK(g.effects.back().kind==Fx::Fall && g.effects.back().index==int(original));
        g.damage(0,100,6);
        advance(g,100);
        CHECK(g.loot.size()==original+1);
        CHECK(g.command(0,{Op::Deploy}));
        CHECK(!g.p[0].health.bleeding() && g.p[0].health.hp[zoneIndex(zone)]==zoneMax[zoneIndex(zone)]);
    }
}
void throughput() {
    Game g;
    enter(g);
    auto &p=g.p[0];
    p.health.injure(Zone::LeftArm,19);
    p.health.injure(Zone::RightLeg,59);
    g.a[0].hp=p.health.vitality();
    Snapshot snap{};
    p.opened=0;
    CHECK(decodeSnapshot(encodeSnapshot(g,0),snap));
    CHECK(snap.a[0].hp==maxHealth-78 && snap.a[0].hp==snap.player.health.total());
    CHECK(snap.player.health.wounds(Bleed::Light)==1 && snap.player.health.wounds(Bleed::Heavy)==1);
    auto saved=p.health;
    p.health.clock[0]=1;
    CHECK(!decodeSnapshot(encodeSnapshot(g,0),snap));
    p.health=saved;
    p.health.bleed[0]=Bleed(255);
    CHECK(!decodeSnapshot(encodeSnapshot(g,0),snap));
    p.health=saved;
    p.health.hp[0]=255;
    CHECK(!decodeSnapshot(encodeSnapshot(g,0),snap));
    p.health=saved;
    p.opened=-1;
    g.a[6]={};
    g.a[6].pos={.62f,58.4f};
    g.a[6].faction=1;
    g.a[6].look=0x17;
    g.a[6].hp=65;
    g.a[0].pos={1.1f,61.9f};
    g.trace(0,{{0,60},{0,56},1.5f,1.5f},false,g.bits);
    CHECK(g.effects.back().kind==Fx::Surface && g.effects.back().normal.z>.99f);
    g.trace(0,{{0,60},{0,59},1.5f,-1},false,g.bits);
    CHECK(g.effects.back().kind==Fx::Surface && g.effects.back().ny>.99f);
    g.trace(0,{{0,60},{0,59},1.5f,11},false,g.bits);
    CHECK(g.effects.back().kind==Fx::Flight);
    g.npcAttack(0,6,30,true);
    g.damage(6,80,0,Zone::Chest); // A prior helmet hit can now be partly absorbed.
    CHECK(g.effects.size()==6 && g.effects[3].kind==Fx::Contact && g.effects[4].kind==Fx::Blood);
    CHECK(g.effects[5].kind==Fx::Fall && g.p[0].kills==1 && g.loot.back().outfit==7);
    for (auto &s:g.effects) {
        CHECK(s.valid());
        Packet raw=encodeStrike(s);
        CHECK(raw.size<=64);
        Strike copy{};
        CHECK(decodeStrike(raw,copy));
        CHECK(copy.kind==s.kind && copy.seed==s.seed && copy.index==s.index && copy.body.look==s.body.look);
        for(size_t n=0;n<raw.size;n++) CHECK(!decodeStrike(Packet(raw.data.data(),n),copy));
        raw.put(uint8_t(0));
        CHECK(!decodeStrike(raw,copy));
        Strike bad=s;
        bad.to.x=std::numeric_limits<float>::quiet_NaN();
        CHECK(!decodeStrike(encodeStrike(bad),copy));
        bad=s; bad.owner=-1;
        CHECK(!decodeStrike(encodeStrike(bad),copy));
    }
    Renderer local;
    local.updateEffects(g,tick,0);
    int drop=int(g.loot.size()-1);
    CHECK(local.hasBody(drop));
    // Simulate a reliable effect arriving ahead of a map snapshot.
    Game pending = g;
    pending.loot.pop_back();
    Renderer early;
    early.updateEffects(pending, tick, 0);
    pending.effects.clear();
    for (int i=0;i<12;++i) {
        ++pending.time;
        early.updateEffects(pending, tick, 0);
        CHECK(early.hasBody(drop));
    }
    ++pending.time;
    pending.loot = g.loot;
    early.updateEffects(pending, tick, 0);
    CHECK(early.hasBody(drop));
    pending.loot.pop_back();
    pending.time += 61;
    early.updateEffects(pending, tick, 0);
    CHECK(!early.hasBody(drop));
    g.effects.clear();
    for(int j=0;j<300;j++) local.updateEffects(g,tick,0);
    local.drawFallen(g.a[0].pos);
    CHECK(!local.data.empty() && local.data.size()%3==0);
    Game client;
    CHECK(decodeSnapshot(encodeSnapshot(g,0),snap));
    applySnapshot(snap,client,0);
    CHECK(client.loot.back().outfit==7);
    Renderer remote;
    remote.updateEffects(client,tick,0);
    // The abandoned courier at site 29 is closer to this client. The
    // catch-up budget restores one corpse at a time, nearest first.
    CHECK(remote.hasBody(29) && !remote.hasBody(drop));
    remote.updateEffects(client,tick,0);
    CHECK(remote.hasBody(drop));
    client.reset();
    remote.updateEffects(client,tick,0);
    CHECK(!remote.hasBody(drop));
    for(int j=0;j<300;j++) g.trace(0,{{0,75},{0,72},1,1},false,g.bits);
    CHECK(g.effects.size()<=128);
}
void instruments() {
    App app(1986);
    enter(app.game);
    app.alive=true;
    app.show(Raid);
    auto &health=app.pack().health;
    auto &ui=app.ui;
    struct Readout {int red=0,amber=0,sight=0; float x=0,y=0;};
    auto draw=[&](Action action=Op::Close) {
        ui.data.clear();
        app.raidInstruments(action);
        Readout out;
        for(const auto &v:ui.data) {
            float x=(v.x+1)*ui.w*.5f,y=(1-v.y)*ui.h*.5f;
            CHECK(std::isfinite(x) && std::isfinite(y));
            if(std::abs(x-ui.w*.5f)<16 && std::abs(y-360)<16)++out.sight;
            if(x>145 || y>192 || v.r<.99f)continue;
            if(v.g<.4f) {
                ++out.red;
                out.x+=x;
                out.y+=y;
            } else if(v.g<.8f)++out.amber;
        }
        if(out.red){out.x/=out.red;out.y/=out.red;}
        return out;
    };
    const auto normal=draw();
    CHECK(!normal.red && !normal.amber && normal.sight);
    CHECK(draw(Op::Pickup).sight>normal.sight);
    app.v.ads=1;
    CHECK(!draw().sight);
    app.v.ads=0;
    // Positions of the seven regions in a front-facing silhouette.
    // A player's left arm and leg appear on the viewer's right.
    constexpr float x[]={93,93,93,119,67,103,83};
    constexpr float y[]={47,74,100,92,92,144,144};
    for(int i=0;i<zoneCount;++i) {
        health={};
        health.bleed[i]=Bleed::Light;
        CHECK(draw().amber);
        health.bleed[i]=Bleed::Heavy;
        const auto urgent=draw();
        CHECK(urgent.red && !urgent.amber);
        CHECK(std::abs(urgent.x-x[i])<7 && std::abs(urgent.y-y[i])<9);
        health.bleed[i]=Bleed::None;
        health.hp[i]=zoneMax[i]/2;
        CHECK(draw().amber);
        health.hp[i]=zoneMax[i]/4;
        const auto impaired=draw();
        CHECK(impaired.red && !impaired.amber);
        health.hp[i]=0;
        const auto empty=draw();
        CHECK(empty.red && empty.red<impaired.red);
    }
    health={};
    health.fracture(Zone::LeftLeg);
    CHECK(draw().amber);
    health.bleed.fill(Bleed::Heavy);
    CHECK(!draw().amber);
}
void input() {
    App app(1986);
    enter(app.game);
    app.alive=true;
    app.show(Raid);
    auto key=[&](SDL_Scancode k){SDL_Event e{}; e.type=SDL_EVENT_KEY_DOWN; e.key.scancode=k; app.event(e);};
    app.game.damage(0,20,6,Zone::RightArm);
    key(SDL_SCANCODE_X);
    CHECK(app.page==Triage && app.focusZone==Zone::Auto);
    app.mx=455;app.my=413;app.click=true;
    app.triage();
    CHECK(app.focusZone==Zone::RightArm);
    key(SDL_SCANCODE_4);
    CHECK(!app.pack().health.bleeding());
    key(SDL_SCANCODE_TAB);
    CHECK(app.page==Pack);
    key(SDL_SCANCODE_X);
    CHECK(app.page==Triage);
    key(SDL_SCANCODE_ESCAPE);
    CHECK(app.page==Raid);
    app.game.damage(0,56,6,Zone::LeftLeg);
    key(SDL_SCANCODE_X);
    app.pack().gear.set(7,Trauma);
    app.mx=1000;app.my=321;app.click=true;
    app.triage();
    CHECK(!app.pack().health.bleeding() && app.pack().gear.ready(Trauma)==0);
}
}
int main() {
    try { parts(); retreatWindow(); treat(); fatal(); throughput(); instruments(); input(); }
    catch (const std::exception &e) { std::cerr<<e.what()<<'\n'; return 1; }
    std::cout<<"Injuries, independent bleeding, treatment, authority, effects and late join passed.\n";
}
