#include "net.hpp"
#include <iostream>
#include <stdexcept>
using namespace dc;
#define CHECK(x) do {if(!(x)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" " #x);} while (false)

namespace {
bool near(float a,float b){return std::abs(a-b)<.001f;}
Game enter(){
    Game g;
    CHECK(g.command(0,{Action::Deploy}));
    for(int i=clients;i<actors;i++) g.a[i].hp=0;
    g.a[0].pos={0,73};
    g.time=60;
    g.effects.clear();g.events.clear();
    return g;
}
void gaitAndTreatment(){
    Health clean;
    for(auto leg:{Zone::LeftLeg,Zone::RightLeg}){
        int side=leg==Zone::LeftLeg?0:2;
        auto h=clean;
        h.injure(leg,50);
        CHECK(h.severity(leg)==2 && h.gait()==(2<<side));
        CHECK(!h.treat(Bandage,leg) && h.valid());
        float heavy=h.pace();
        h.fracture(leg);
        CHECK(h.gait()==(3<<side) && h.pace()<heavy && h.instability()>0);
        CHECK(h.treat(Patch,leg) && h.fractured(leg) && h.bleeding());
        CHECK(h.treat(Trauma,leg) && !h.gait() && !h.bleeding() && h.valid());
        h.hp[zoneIndex(leg)]=12;
        CHECK(h.severity(leg)==1 && h.pace()>heavy && h.pace()<1);
    }
    for(auto hand:{Zone::LeftArm,Zone::RightArm}){
        auto g=enter();
        auto &b=g.p[0];
        b.health.fracture(hand);
        CHECK(b.health.valid() && !b.health.gait() && b.health.instability()>.4f);
        CHECK(shooterAngles(b,37).len()>.0001f && b.health.pace()<1);
        g.pulse(0);
        CHECK(g.command(0,{Action::Reload}) && b.reload>1.5f);
        // Treatment removes injury sway. The weapon is still recoiling.
        auto recoil=b.kick.shift;
        CHECK(b.health.treat(Trauma,hand) && near((shooterAngles(b,37)-recoil).len(),0));
    }
    auto g=enter();auto &b=g.p[0];
    g.landing(0,6.1f);
    CHECK(g.a[0].hp==100 && !b.health.gait());
    g.landing(0,10.5f);
    CHECK(g.live() && (b.health.fractured(Zone::LeftLeg)||b.health.fractured(Zone::RightLeg)));
    CHECK(b.health.legs()>=1 && b.stam<80 && g.reports[0].total(5)>0 && g.reports[0].total(6)>0);
    auto &v=g.a[0];
    CHECK(v.limp==b.health.gait() && v.limp);
    b.gear.set(3,Trauma);
    Zone bone=b.health.fractured(Zone::LeftLeg)?Zone::LeftLeg:Zone::RightLeg;
    CHECK(g.use(0,3,int(bone)) && !b.health.fractured(bone) && !b.health.severity(bone));
    CHECK(v.limp==b.health.gait());
}
void fractures(){
    auto g=enter();
    constexpr Harm charge[]{Harm::Cinder,Harm::Shard,Harm::Ribbon,Harm::Lace,Harm::Spark,Harm::Wisp};
    int prior=4096;
    for(auto type:charge) {
        int broken=0;
        for(unsigned seed=0;seed<4096;seed++) {
            g.raidSeed=seed;
            g.p[0].health={};g.a[0].hp=100;
            g.injure(0,Zone::LeftArm,20,type);
            broken+=g.p[0].health.fractured(Zone::LeftArm);
        }
        CHECK(broken<prior && broken>0);
        CHECK(std::abs(float(broken)/4096-fractureChance(type,20))<.03f);
        prior=broken;
        CHECK(fractureChance(type,8)==0);
    }
}
void humanoids(){
    for (int j:{clients,firstScav}) {
        auto g=enter();
        auto &v=g.a[j];
        auto &h=g.bots[j].injury;
        v.hp=100;v.pos={0,71};v.faction=j==clients?1:scavFaction;
        g.damage(j,48,0,Zone::LeftLeg,Impact::Standard,Harm::Bile);
        g.damage(j,10,0,Zone::RightArm,Impact::Standard,Harm::Bile);
        CHECK(v.limp==2 && h.valid());
        auto before=v.pos;
        g.walkNpc(j,{.1f,0});
        auto heavy=dist(v.pos,before);
        CHECK(heavy<.1f);
        g.damage(j,41,0,Zone::RightLeg,Impact::Standard,Harm::Fall);
        CHECK(v.limp==14 && h.valid() && v.hp>0);
        before=v.pos;
        g.walkNpc(j,{.1f,0});
        CHECK(dist(v.pos,before)<heavy && h.instability()>0);
        Snapshot copy;
        CHECK(decodeSnapshot(encodeSnapshot(g,0),copy));
        CHECK(copy.a[j].limp==v.limp && copy.a[j].stride==v.stride);
    }
}
void reports(){
    auto g=enter();
    auto &r=g.reports[0];
    g.damage(0,19,clients,Zone::LeftArm,Impact::Standard,Harm::Lace);
    g.damage(0,46,clients,Zone::RightLeg,Impact::Standard,Harm::Cinder);
    for(int j=0;j<120;j++) {++g.time;g.advanceWounds(0);}
    CHECK(near(r.bleeds(),5) && near(r.total(),70) && near(g.a[0].hp,30));
    CHECK(near(r.loss[3][int(Harm::Light)],1) && near(r.loss[6][int(Harm::Heavy)],4));
    Snapshot copy;
    CHECK(decodeSnapshot(encodeSnapshot(g,0),copy) && copy.report.total()==0);
    g.p[0].gear.set(0,Trauma);
    CHECK(g.use(0,0,int(Zone::RightLeg)) && near(g.a[0].hp,100));
    g.damage(0,135,clients,Zone::Abdomen,Impact::Standard,Harm::Bite);
    CHECK(r.outcome==End::Killed && near(r.total(),170) && near(r.total(2),100));
    CHECK(decodeSnapshot(encodeSnapshot(g,0),copy) && copy.report.loss==r.loss);
    CHECK(decodeSnapshot(encodeSnapshot(g,1),copy) && copy.report.total()==0);
    r.loss[0][0]=std::numeric_limits<float>::infinity();
    CHECK(!decodeSnapshot(encodeSnapshot(g,0),copy));
    r.loss[0][0]=0;
    r.outcome=End::Extracted;
    CHECK(!decodeSnapshot(encodeSnapshot(g,0),copy));
    for(auto end:{End::Abandoned,End::Extracted,End::TimedOut}) {
        auto h=enter();
        h.time=end==End::TimedOut ? limit : 270;
        h.settle(0,end==End::Extracted);
        CHECK(decodeSnapshot(encodeSnapshot(h,0),copy) && copy.report.outcome==end);
    }
    auto b=enter();
    b.damage(0,55,clients,Zone::LeftLeg,Impact::Standard,Harm::Bile);
    b.damage(0,44,clients,Zone::RightArm,Impact::Standard,Harm::Bile);
    for(int i=0;i<31 && b.live();i++) b.step();
    CHECK(!b.live() && b.reports[0].outcome==End::Killed && near(b.reports[0].bleeds(),1));
    CHECK(near(b.reports[0].total(),100) && b.effects.back().kind==Fx::Fall);
}
}
int main() try {
    gaitAndTreatment();fractures();humanoids();reports();
    std::cout<<"Fractures, gait, falls, care, bleed out and private after-action records passed\n";
} catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
