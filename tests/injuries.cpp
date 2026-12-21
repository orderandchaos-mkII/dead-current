#include "return-fixture.hpp"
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
        h.injure(leg,58);
        CHECK(h.severity(leg)==2 && h.gait()==(2<<side));
        CHECK(h.canTreat(Bandage,leg) && h.valid());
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
    CHECK(g.a[0].hp==maxHealth && !b.health.gait());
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
            g.p[0].health={};g.a[0].hp=maxHealth;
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
        v.hp=110;v.pos={0,71};v.faction=j==clients?1:scavFaction;
        g.damage(j,56,0,Zone::LeftLeg,Impact::Standard,Harm::Bile);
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
void mobility() {
    for (auto side:{Zone::LeftLeg,Zone::RightLeg}) {
        auto g=enter();
        auto &b=g.p[0];
        auto &h=b.health;
        g.damage(0,85,clients,side,Impact::Standard,Harm::Bile);
        CHECK(!h.hp[zoneIndex(side)] && h.severity(side)==3);
        CHECK(h.treat(Bandage,side) && h.treat(Bandage,side) && !h.bleeding());
        CHECK(!h.canTreat(Patch,side) && h.pace()<.6f && g.a[0].hp==maxHealth-85);
        CHECK(g.command(0,{Action::Jump}));
        CHECK(b.vy>0 && b.vy<3.f && g.a[0].hp==maxHealth-91);
        CHECK(!h.bleeding() && g.reports[0].loss[zoneIndex(side)][int(Harm::Strain)]==6);
        CHECK(!g.command(0,{Action::Jump}) && g.a[0].hp==maxHealth-91);
        auto intact=enter();
        intact.landing(0,8.f);
        float before=g.a[0].hp;
        g.landing(0,8.f);
        CHECK(before-g.a[0].hp>1.3f*(maxHealth-intact.a[0].hp));
        CHECK(!h.bleeding() && g.a[0].hp==h.total());
    }
    Health arm;
    arm.injure(Zone::RightArm,70);
    CHECK(arm.instability()>.4f && arm.canTreat(Trauma,Zone::RightArm));
    CHECK(!arm.canTreat(Patch,Zone::RightArm));
    CHECK(arm.injure(Zone::RightArm,20)==14);
    CHECK(arm.treat(Trauma,Zone::RightArm) && arm.instability()>0);
    CHECK(arm.treat(Patch,Zone::RightArm) && arm.instability()==0);
    auto g=enter();
    g.p[0].venom=600;
    g.p[0].water=0;
    for(int j=0;j<600;++j)g.advanceWounds(0);
    CHECK(g.a[0].hp==maxHealth-30 && g.p[0].health.total()==g.a[0].hp);
    CHECK(g.reports[0].total()==30);
}
void lastLeg(Game &g,Vec start) {
    auto &h=g.p[0].health;
    auto &v=g.a[0];
    v.pos=start;
    g.damage(0,85,clients,Zone::RightLeg,Impact::Standard,Harm::Bite);
    g.reports[0].add(Zone::Auto,Harm::Exhaustion,h.drain(h.total()-10));
    v.hp=h.vitality();
    CHECK(h.danger() && h.worst()==Bleed::Heavy && v.hp==10 && h.hp[0]==1 && !h.hp[6]);
}
void retreat() {
    for(int district=0;district<districtCount;district++) for(bool treat:{false,true}) {
        Game g(1517);
        CHECK(g.selectDistrict(district) && g.command(0,{Action::Deploy}));
        for(int n=clients;n<actors;n++)g.a[n].hp=0;
        auto &b=g.p[0];
        auto &h=b.health;
        auto &v=g.a[0];
        int exit=0;
        while(exit<4 && !(b.exits&(1<<exit)))++exit;
        CHECK(exit<4);
        const auto &destination=world(g.bits).exits[exit];
        const Vec start=destination+Vec{0,destination.z>0 ? -3.26f:3.26f};
        lastLeg(g,start);
        if(treat) {
            CHECK(g.command(0,{Action::Quick,0}) && h.worst()==Bleed::Light);
            CHECK(g.command(0,{Action::Quick,0}) && !h.bleeding());
            CHECK(h.legs() && v.hp==10);
        }
        g.input[0].yaw=destination.z>0 ? pi : 0;
        g.input[0].z=1;
        for(int i=0;i<70 && v.hp>0;i++)g.step();
        CHECK(dist(start,v.pos)>.5f && dist(v.pos,destination)<dist(start,destination));
        g.input[0].z=0;
        for(int i=0;i<300 && v.hp>0;i++)g.step();
        if(treat)returnTest::cross(g);
        CHECK(g.reports[0].outcome==(treat ? End::Extracted : End::Killed));
        CHECK(b.result==(treat ? 1 : -1) && g.reports[0].bleeds()==(treat ? 0 : 9));
    }
}
// The short case above tests the hold itself. Here the player has to
// cover 25 metres first. Choose an open approach on each shipped map.
// Approach the marked rim first. A runner may need to round a
// projector instead of cutting across the equipment to reach the lane.
struct Retreat { Vec start,wait; };
Retreat approach(const Exit &exit,WorldState bits) {
    for(float side:{exit.z>0?-1.f:1.f,exit.z>0?1.f:-1.f}) {
        const Vec wait=exit+Vec{0,2.64f*side};
        for(int angle=0;angle<360;angle+=2) {
            const auto step=front(angle*pi/180.f)*.1f;
            if(step.z*side<0)continue;
            int j=1;
            while(j<=250 && !blocked(wait+step*j,bits,.40f)) ++j;
            if(j>250) return {wait+step*250,wait};
        }
    }
    throw std::runtime_error(string("No open retreat sample at ")+exit.name);
}
void walkHome() {
    for(int district=0;district<districtCount;++district) {
        Game original(1517);
        CHECK(original.selectDistrict(district) && original.command(0,{Action::Deploy}));
        const auto &exits=world(original.bits).exits;
        CHECK(exits.size()==4);
        for(int k=0;k<4;++k) {
            const auto &exit=exits[k];
            const auto [start,wait]=approach(exit,original.bits);
            for(int wraps=0;wraps<=2;++wraps) {
                Game g=original;
                auto &b=g.p[0];
                auto &v=g.a[0];
                b.exits=1<<k;
                lastLeg(g,start);
                int frame=0;
                for(;frame<40*60 && !b.result && v.hp>0;++frame) {
                    // Isolate movement and wound clocks, even after the watch starts.
                    for(int n=clients;n<actors;++n)g.a[n].hp=0;
                    if(frame==48 && wraps>0)
                        CHECK(g.command(0,{Action::Quick,0}) && b.health.worst()==Bleed::Light);
                    if(frame==108 && wraps==2)
                        CHECK(g.command(0,{Action::Quick,0}) && !b.health.bleeding() && v.hp==8);
                    const auto delta=wait-v.pos;
                    g.input[0].yaw=std::atan2(delta.x,-delta.z);
                    g.input[0].z=delta.len()>.21f ? 1 : 0;
                    g.step();
                    if(b.portal.open()){
                        CHECK(wraps==2);
                        returnTest::cross(g);
                        break;
                    }
                }
                CHECK(g.reports[0].outcome==(wraps==2 ? End::Extracted : End::Killed));
                CHECK(g.reports[0].bleeds()==(wraps==2 ? 2 : 9));
                if(!wraps)CHECK(frame==180);
                if(wraps==1)CHECK(frame==888);
                if(wraps==2)CHECK(b.result==1 && exit.contains(v.pos));
            }
        }
    }
}
void reports(){
    auto g=enter();
    auto &r=g.reports[0];
    g.damage(0,19,clients,Zone::LeftArm,Impact::Standard,Harm::Lace);
    g.damage(0,56,clients,Zone::RightLeg,Impact::Standard,Harm::Cinder);
    for(int j=0;j<120;j++) {++g.time;g.advanceWounds(0);}
    CHECK(near(r.bleeds(),7) && near(r.total(),82) && near(g.a[0].hp,maxHealth-82));
    CHECK(near(r.loss[3][int(Harm::Light)],1) && near(r.loss[6][int(Harm::Heavy)],6));
    Snapshot copy;
    CHECK(decodeSnapshot(encodeSnapshot(g,0),copy) && copy.report.total()==0);
    g.p[0].gear.set(0,Trauma);
    CHECK(g.use(0,0,int(Zone::RightLeg)) && near(g.a[0].hp,maxHealth-26));
    g.damage(0,135,clients,Zone::Abdomen,Impact::Standard,Harm::Bite);
    CHECK(g.live() && !g.p[0].health.hp[2]);
    CHECK(near(r.total(2),90+45*1.2f) && near(r.total(),maxHealth-g.a[0].hp+56));
    g.p[0].gear.worn[Head-Head]=None;
    g.damage(0,60,clients,Zone::Head,Impact::Standard,Harm::Bite);
    CHECK(r.outcome==End::Killed && !g.p[0].health.hp[0]);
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
    auto &h=b.p[0].health;
    b.reports[0].add(Zone::Auto,Harm::Exhaustion,h.drain(h.total()-2));
    b.a[0].hp=h.vitality();
    for(int i=0;i<31 && b.live();i++) b.step();
    CHECK(!b.live() && b.reports[0].outcome==End::Killed && near(b.reports[0].bleeds(),1));
    CHECK(near(b.reports[0].total(),maxHealth-1) && b.effects.back().kind==Fx::Fall);
}
}
int main() try {
    gaitAndTreatment();fractures();humanoids();reports();mobility();retreat();walkHome();
    std::cout<<"Fractures, gait, falls, care, bleed out and private after-action records passed\n";
} catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
