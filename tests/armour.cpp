#include "net.hpp"
#include "field-lanes.hpp"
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
            CHECK(g.a[0].hp>=maxHealth-20 && g.a[0].hp<maxHealth);
            CHECK(near(g.a[0].hp,maxHealth-20)==(!head && !covered));
            for (int j=0;j<zoneCount;++j) CHECK((p.health.hp[j]<zoneMax[j])==(i==j));
            bool noise=std::any_of(g.events.begin(),g.events.end(),[](auto &e){return e.kind==Sound::PlateHit;});
            CHECK(noise==(head||covered));
            if (type==Impact::Militia && (head||covered)) {
                CHECK(g.a[0].hp>maxHealth-5 && !p.health.bleeding() && g.effects.empty());
            }
        }
    }
    auto h=raid(None,Carapace,true);
    h.damage(0,65,clients,Zone::Head,Impact::Militia);
    CHECK(h.p[0].result==-1 && !h.a[0].hp);
    CHECK(h.loot.back().bag[Carapace] && h.loot.back().packs.damage.empty());
    for (auto k:{Shell,Visor}) {
        auto g=raid(k,None);
        g.damage(0,65,clients,Zone::Head,Impact::Militia);
        CHECK(g.p[0].gear.condition(Head)<100 && g.a[0].hp==maxHealth-(k==Shell ? 12 : 6) && !g.p[0].result);
        g.p[0].gear.wornLoss[0]=94;
        g.damage(0,65,clients,Zone::Head,Impact::Militia);
        CHECK(g.p[0].result==-1 && g.loot.back().packs.lossAt(Pockets::storeKey(k))==100);
    }
}
void armourWear() {
    for (auto vest:{Weave,Carapace}) {
        auto g=raid(Shell,vest,true);
        auto &b=g.p[0];
        float previous=0;
        int impacts=0;
        while (b.gear.condition(Body)) {
            ++impacts;
            CHECK(impacts<22);
            int before=b.gear.condition(Body);
            g.a[0].hp=maxHealth;
            b.health={};
            g.damage(0,14,clients,Zone::Chest,Impact::Militia);
            float loss=maxHealth-g.a[0].hp;
            CHECK(loss>=previous-.001f && loss>0);
            CHECK(b.gear.condition(Body)<before && b.gear.condition(Head)==100);
            if (impacts==1) CHECK(loss==(vest==Weave ? 2 : 1));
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
        v.pos=field::yard;v.yaw=0;
        auto &other=g.a[1];other.pos=field::yard+Vec{x,4};other.yaw=0;
        CHECK(clear(v.pos,other.pos,g.bits));
        // Deliberately aim on opposite sides of the armour seam.
        g.p[1].shoulder=1;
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
void headgear() {
    for (int pose=0;pose<3;pose++) for (float yaw:{0.f,.81f,-2.57f}) {
        Actor a;
        a.pos=field::yard;a.yaw=yaw;a.lean=.25f;a.pose=pose;
        auto loc=bodyPoint(a,Zone::Head);
        const float y=loc.y+elevation(a.pos,{});
        for(int side:{-1,1}) {
            Vec p=loc.pos+right(yaw)*(.175f*side);
            CHECK(headContact(a,p,y,{})==HeadPart::Ear);
        }
        Vec face=loc.pos+front(yaw)*(pose==2?.19f:.175f);
        CHECK(headContact(a,face,y,{})==HeadPart::Face);
        CHECK(headContact(a,face,y+.09f,{})==HeadPart::Crown);
        CHECK(headContact(a,loc.pos-front(yaw)*.175f,y,{})==HeadPart::Crown);
    }
    for(int direction=0;direction<4;direction++)
    for(auto hat:{None,Shell,Visor})for(int loss:{0,100}) {
        if(hat==None && loss)continue;
        auto g=raid(hat,Weave);
        CHECK(g.command(1,{Action::Deploy}));
        g.a[0].pos=field::yard;g.a[0].yaw=pi;
        g.p[0].gear.wornLoss[0]=uint8_t(loss);
        g.a[1].pos=g.a[0].pos+front(pi+direction*pi/2)*3.2f;
        const float y=g.a[0].eye(g.bits);
        auto hit=g.sweep(1,{g.a[1].pos,g.a[0].pos,y,y},Kit{Kite}.pulse(),g.bits);
        CHECK(hit.target==0 && hit.zone==Zone::Head);
        CHECK(hit.part==(direction==0?HeadPart::Face:direction==2?HeadPart::Crown:HeadPart::Ear));
        if(hat==None) {
            g.pulseDamage(1,hit,17,Impact::Standard,Harm::Spark);
            const auto &h=g.p[0].health;
            CHECK(h.hp[0]==6 && h.worst()==Bleed::Light);
            CHECK(g.a[0].hp==546 && !g.p[0].result);
        }
        g.pulseDamage(1,hit,65,Impact::Standard,Harm::Spark);
        const bool protectedHit=!loss && (hat==Visor || (hat==Shell && direction!=0));
        CHECK((g.a[0].hp>0)==protectedHit);
        bool plate=false;
        for(auto &e:g.events) plate|=e.kind==Sound::PlateHit;
        CHECK(plate==protectedHit);
        if(protectedHit)CHECK(g.p[0].gear.wornLoss[0]>0);
        CHECK(g.reports[0].loss[0][int(Harm::Spark)]>0);
    }
    for (int id:{clients,firstScav}) {
        auto g=raid(None,None);
        g.enterScav(0,field::yard);
        if(id==clients){g.a[clients]=g.a[firstScav];g.a[clients].faction=1;g.a[firstScav].hp=0;}
        g.a[0].pos=field::yard+Vec{0,4};
        auto &v=g.a[id];v.pos=field::yard;v.yaw=0;
        History old;old.pose=g.a;old.pose[id].yaw=pi;
        const float y=v.eye(g.bits);
        Ray line{g.a[0].pos,v.pos,y,y};
        auto back=g.sweep(0,line,{},g.bits);
        CHECK(back.target==id && back.part==HeadPart::Crown);
        auto face=g.sweep(0,line,{},g.bits,Game::AllTargets,&old);
        CHECK(face.target==id && face.part==HeadPart::Face);
        auto wear=g.bots[id].wornLoss;
        auto cut=face;cut.loss=.6f;
        g.pulseDamage(0,cut,17,Impact::Standard,Harm::Spark);
        CHECK(v.hp>0 && g.bots[id].wornLoss==wear && g.scavs[0].gear.wornLoss[0]==0);
        g.pulseDamage(0,face,17,Impact::Standard,Harm::Spark);
        CHECK(v.hp==0);
    }
}
void guards() {
    auto g=raid(Shell,Weave);
    auto &v=g.a[clients];v.pos=field::yard+Vec{0,4};v.yaw=0;v.hp=65;v.faction=1;
    auto &b=g.bots[clients];b={};
    auto &q=g.a[0]; q.pos=field::yard;
    // Back to the sentry so Shell covers head hits. Initial insertion
    // azimuth may expose an unprotected face or put an arm over the vest.
    q.yaw=0;
    int misses=0,heads=0,chest=0,limbs=0;
    for (int n=0;n<300;n++) {
        g.events.clear();g.effects.clear();
        q.hp=maxHealth;g.p[0].health={};g.p[0].gear.wornLoss={};
        b.cd=0; b.target=0;
        g.time=n<60?1:300;
        CHECK(g.fireGuard(clients,0,14));
        CHECK(g.p[0].result==0);
        if (q.hp==maxHealth) {++misses;continue;}
        auto &l=g.p[0].gear;
        if (l.wornLoss[0]) {++heads;CHECK(n>=60 && q.hp==maxHealth-10);}
        else if (l.wornLoss[1]) {++chest;CHECK(q.hp==maxHealth-3);}
        else {++limbs;CHECK(near(q.hp,maxHealth-14));}
        auto &s=g.effects[0];
        CHECK(s.kind==Fx::Contact);
    }
    std::cout<<"Guard results  "<<misses<<" missed, "<<heads<<" head, "<<chest<<" chest, "<<limbs<<" limbs"<<std::endl;
    CHECK(misses>=20 && heads>=3 && chest>=30 && limbs>=30);
}
}
int main() try {
    isolatedDamage();armourWear();geometry();pulseCases();headgear();guards();
    std::cout<<"Seven body regions, two impact classes, independent condition, pose hits and 300 militia trials passed\n";
} catch(const std::exception &e) { std::cerr<<e.what()<<'\n';return 1; }
