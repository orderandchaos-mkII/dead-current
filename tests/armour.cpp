#include "net.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
#define CHECK(e) do { if (!(e)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" " #e); } while(false)
namespace {
bool near(float a,float b) { return std::abs(a-b)<.001f; }
Game raid(Item hat,Item vest,bool insert=false) {
    Game g;
    auto &l=g.user[0].gear;
    l.worn[0]=hat;
    l.worn[1]=vest;
    if (insert) l.armourMod=Liner;
    CHECK(g.command(0,{Action::Deploy}));
    for(int i=clients;i<actors;++i) g.a[i].hp=0;
    return g;
}
void isolatedDamage() {
    for (Item vest:{None,Weave,Carapace}) for(Item hat:{None,Shell,Visor}) for (int i=0;i<zoneCount;++i) {
        Zone z=zoneAt(i);
        for (auto type:{Impact::Militia,Impact::Standard}) {
            auto g=raid(hat,vest,vest!=None);
            g.damage(0,20,clients,z,type);
            auto &p=g.p[0];
            bool head=z==Zone::Head && hat!=None;
            bool covered=(z==Zone::Chest && vest!=None) || (z==Zone::Abdomen && vest==Carapace);
            CHECK((p.gear.wornLoss[0]>0)==head);
            CHECK((p.gear.wornLoss[1]>0)==covered);
            CHECK(g.a[0].hp>=80 && g.a[0].hp<100);
            CHECK(near(g.a[0].hp,80)==(!head && !covered));
            for (int j=0;j<zoneCount;++j) CHECK((p.health.hp[j]<zoneMax[j])==(i==j));
            bool noise=std::any_of(g.events.begin(),g.events.end(),[](auto &e){return e.kind==Sound::PlateHit;});
            CHECK(noise==(head||covered));
            if (type==Impact::Militia && (head||covered)) {
                CHECK(g.a[0].hp>95 && !p.health.bleeding() && g.effects.empty());
            }
        }
    }
    auto h=raid(None,Carapace,true);
    h.damage(0,51,clients,Zone::Head,Impact::Militia);
    CHECK(h.p[0].result==-1 && !h.a[0].hp);
    CHECK(h.loot.back().bag[Carapace] && h.loot.back().packs.damage.empty());
    for (auto k:{Shell,Visor}) {
        auto g=raid(k,None);
        g.damage(0,51,clients,Zone::Head,Impact::Militia);
        CHECK(g.p[0].gear.condition(Head)<100 && g.a[0].hp>90 && !g.p[0].result);
        g.p[0].gear.wornLoss[0]=94;
        g.damage(0,51,clients,Zone::Head,Impact::Militia);
        CHECK(g.p[0].result==-1 && g.loot.back().packs.lossAt(Pockets::storeKey(k))==100);
    }
}
void wear() {
    for (auto vest:{Weave,Carapace}) {
        auto g=raid(Shell,vest,true);
        auto &b=g.p[0];
        float previous=0;
        int impacts=0;
        while (b.gear.condition(Body)) {
            ++impacts;
            CHECK(impacts<22);
            int before=b.gear.condition(Body);
            g.a[0].hp=100;
            b.health={};
            g.damage(0,14,clients,Zone::Chest,Impact::Militia);
            float loss=100-g.a[0].hp;
            CHECK(loss>=previous-.001f && loss>0);
            CHECK(b.gear.condition(Body)<before && b.gear.condition(Head)==100);
            if (impacts==1) CHECK(loss<2);
            previous=loss;
        }
        CHECK(previous>10);
        CHECK(impacts==(vest==Weave ? 9 : 15));
        CHECK(std::count_if(g.events.begin(),g.events.end(),[](auto &e){return e.kind==Sound::PlateBreak;})==1);
        float before=g.a[0].hp;
        auto events=g.events.size();
        g.damage(0,14,clients,Zone::Chest,Impact::Militia);
        CHECK(near(before-g.a[0].hp,14) && g.events.size()==events);
        Snapshot s;
        CHECK(decodeSnapshot(encodeSnapshot(g,0),s) && s.player.gear.wornLoss==b.gear.wornLoss);
        g.settle(0,true);
        CHECK(g.user[0].gear.condition(Body)==0 && g.user[0].gear.wear(Body)==vest);
    }
}
void geometry() {
    Actor v{};
    v.pos={3,70};
    for (int pose=0;pose<3;++pose) for (float yaw:{0.f,1.6f,-2.92f}) for (float lean:{-.29f,0.f,.29f}) {
        v.pose=pose;v.yaw=yaw;v.lean=lean;v.jump=pose?0:.25f;
        float y=elevation(v.pos,{});
        for (int j=0;j<zoneCount;++j) {
            auto z=zoneAt(j);
            auto mark=bodyPoint(v,z);
            Ray test{mark.pos+front(yaw)*4,mark.pos,y+mark.y,y+mark.y};
            if (pose==2) { test.a=mark.pos;test.y=y+4; }
            float nearest=1;
            CHECK(bodyHit(v,test,{},nearest)==z && nearest>0 && nearest<1);
        }
        auto mark=bodyPoint(v,Zone::Chest);
        float nearest=1;
        Ray side{mark.pos+right(yaw)*4,mark.pos,y+mark.y,y+mark.y};
        CHECK(bodyHit(v,side,{},nearest)==Zone::RightArm);
        nearest=1;
        auto head=bodyPoint(v,Zone::Head);
        Ray air{head.pos,head.pos,y+head.y+.28f,y+head.y+.3f};
        CHECK(bodyHit(v,air,{},nearest)==Zone::Auto && nearest==1);
    }
}
void pulseCases() {
    for (float x:{0.f,.28f}) {
        auto g=raid(Shell,Weave);
        CHECK(g.command(1,{Action::Deploy}));
        auto &v=g.a[0];
        v.pos={0,70};v.yaw=0;
        auto &other=g.a[1];other.pos={x,74};other.yaw=0;
        g.input[1].pitch=std::atan2(elevation(v.pos,g.bits)+1.26f-other.eye(g.bits),4.f);
        g.pulse(1);
        auto &b=g.p[0];
        CHECK(b.gear.wornLoss[Head-Head]==0);
        CHECK((b.gear.wornLoss[Body-Head]>0)==(x==0));
        CHECK((b.health.hp[1]<zoneMax[1])==(x==0));
        CHECK((b.health.hp[4]<zoneMax[4])==(x!=0));
        CHECK(g.effects.back().kind==Fx::Contact);
    }
}
void guards() {
    auto g=raid(Shell,Weave);
    auto &v=g.a[clients];v.pos={0,74};v.yaw=0;v.hp=65;v.faction=1;
    auto &b=g.bots[clients];b={};
    auto &q=g.a[0]; q.pos={0,70};
    int misses=0,heads=0,chest=0,limbs=0;
    for (int n=0;n<300;n++) {
        g.events.clear();g.effects.clear();
        q.hp=100;g.p[0].health={};g.p[0].gear.wornLoss={};
        b.cd=0; b.target=0;
        g.time=n<60?1:300;
        CHECK(g.fireGuard(clients,0,14));
        CHECK(g.p[0].result==0);
        if (q.hp==100) {++misses;continue;}
        auto &l=g.p[0].gear;
        if (l.wornLoss[0]) {++heads;CHECK(n>=60 && q.hp>90);}
        else if (l.wornLoss[1]) {++chest;CHECK(q.hp>97);}
        else {++limbs;CHECK(near(q.hp,86));}
        auto &s=g.effects[0];
        CHECK(s.kind==Fx::Contact);
    }
    CHECK(misses>=20 && heads>=3 && chest>=30 && limbs>=30);
}
}
int main() try {
    isolatedDamage();wear();geometry();pulseCases();guards();
    std::cout<<"Seven body regions, two impact classes, independent condition, pose hits and 300 militia trials passed\n";
} catch(const std::exception &e) { std::cerr<<e.what()<<'\n';return 1; }
