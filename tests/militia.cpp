#include "militia.hpp"
#include "net.hpp"
#include <iostream>
#include <stdexcept>
using namespace dc;
#define CHECK(c) do { if(!(c))throw std::runtime_error(std::to_string(__LINE__)+" " #c); } while(0)

namespace {
struct Samples {
    int mods[5]{},packs=0,rigs=0,valuables=0,weave=0,carapace=0;
    array<int,frameCount> guns{};
};
Samples sample(int uniform) {
    Samples t;
    for(unsigned i=0;i<10000;++i) {
        Actor v{};
        Bot b{};
        v.faction=1;
        v.look=uint8_t(uniform<<4);
        garrison::issue(v,b,i*37u,false);
        const auto &kit=b.issued;
        CHECK(kit.valid() && isFrame(kit.frame) && kit.shots()==kit.fullShots());
        CHECK(v.weapon.frame==kit.frame && v.weapon.parts==kit.parts);
        const Kit base{kit.frame,{},0,kit.payload};
        CHECK(kit.ammo()<Aurora && kit.power()<=1.281f*base.power());
        ++t.guns[frameIndex(kit.frame)];
        int fitted=0;
        for(auto k:kit.parts)fitted+=k!=None;
        CHECK(fitted<=4);
        ++t.mods[fitted];
        b.firedRounds=int(i%(kit.fullShots()+1));
        Loot body{};
        garrison::remains(body,v,b,0);
        CHECK(body.bag.arrange() && body.packs.valid(body.bag));
        CHECK(body.bag[kit.frame]==1 && body.packs.kits.size()==1);
        const auto gun=body.packs.kitAt(Pockets::storeKey(kit.frame));
        CHECK(gun.frame==kit.frame && gun.parts==kit.parts && gun.ammo()==kit.ammo());
        CHECK(gun.shots()==kit.fullShots()-b.firedRounds);
        const bool pack=body.bag[Satchel] || body.bag[Courier] || body.bag[Survey] || body.bag[Hauler];
        CHECK(pack==bool(v.look&4));
        t.packs+=pack;
        t.rigs+=body.bag[Webbing];
        CHECK(body.bag[Weave]==(policeVest(v)==Weave));
        CHECK(body.bag[Carapace]==(policeVest(v)==Carapace));
        t.weave+=body.bag[Weave];
        t.carapace+=body.bag[Carapace];
        auto value=[](int k){return k==Amber || (k>=MatBraid && k<=MatFlask) || k==Oracle || k==NightGlass;};
        for(int k=0;k<Count;++k)if(value(k))t.valuables+=body.bag[k];
        for(const auto &[key,grid]:body.packs.nodes)for(auto part:grid.cells)if(value(part))++t.valuables;
    }
    for(int n:t.guns)CHECK(n>0);
    CHECK(t.mods[0]>1900 && t.mods[4]>10 && t.mods[4]<600 && t.mods[3]>t.mods[4]);
    CHECK(t.valuables<700 && t.valuables>30);
    std::cout<<"Uniform "<<uniform<<", bare through four fittings";
    for(int n:t.mods)std::cout<<" "<<n;
    std::cout<<", packs "<<t.packs<<", rigs "<<t.rigs<<", Weave "<<t.weave<<", Carapace "
             <<t.carapace<<", valuables "<<t.valuables<<" / 10000\n";
    return t;
}
void replication(int district) {
    auto host=std::make_unique<Game>(840),peer=std::make_unique<Game>(932);
    auto remote=std::make_unique<StorageSync>();
    auto sample=std::make_unique<Snapshot>();
    Replication writer;
    CHECK(host->selectDistrict(district) && host->command(0,{Action::Deploy}));
    auto &crew=host->a;
    int guard=-1;
    for(int i=clients;i<firstScav;++i)if(crew[i].faction==1) {
        crew[i].hp=70;
        if(crew[i].weapon.model().fitted())guard=i;
    }
    CHECK(guard>=0);
    auto same=[&]{
        CHECK(remote->ready());
        for(int i=clients;i<firstScav;++i)if(crew[i].faction==1 && crew[i].hp) {
            const auto &v=peer->a[i];
            CHECK(v.weapon.frame==crew[i].weapon.frame && v.weapon.parts==crew[i].weapon.parts);
            CHECK(policeVest(v)==policeVest(crew[i]));
            CHECK(v.swing.grip==crew[i].swing.grip);
        }
    };
    auto observe=[&]{
        auto packet=writer.motion(*host,0);
        CHECK(packet.size<1350 && remote->observe(packet,*sample,*peer,0));
    };
    CHECK(writer.refresh(*host,0));
    observe();
    CHECK(!remote->ready() && remote->receive(writer.contents,*peer,0));
    same();
    crew[guard].hp=0;
    CHECK(writer.refresh(*host,0));
    observe();
    CHECK(remote->receive(writer.contents,*peer,0));
    crew[guard].hp=70;
    CHECK(writer.refresh(*host,0));
    CHECK(remote->receive(writer.contents,*peer,0));
    observe();
    same();
    const auto previous=crew[guard].weapon;
    for(int i=1;i<25 && crew[guard].weapon.frame==previous.frame;i++)
        garrison::issue(crew[guard],host->bots[guard],i,false);
    CHECK(crew[guard].weapon.frame!=previous.frame && writer.refresh(*host,0));
    CHECK(remote->receive(writer.contents,*peer,0));
    CHECK(peer->a[guard].weapon.parts==previous.parts);
    observe();
    same();
    CHECK(!writer.refresh(*host,0));
    observe();
    same();
    CHECK(decodeSnapshot(encodeSnapshot(*host,0),*sample));
    CHECK(sample->a[guard].weapon.frame==crew[guard].weapon.frame);
}
void deaths(int district) {
    Game g(74258);
    CHECK(g.selectDistrict(district) && g.command(0,{Action::Deploy}));
    int dead=0;
    for(int id=clients;id<firstScav;++id) {
        auto &v=g.a[id];
        if(v.faction!=1)continue;
        auto &b=g.bots[id];
        v.hp=65;
        b.dutyAt=0;
        const auto kit=b.issued;
        CHECK(isFrame(kit.frame) && kit.valid());
        b.firedRounds=id%2 ? kit.fullShots() : 1;
        const auto count=g.loot.size();
        const Item vest=policeVest(v);
        const int before=b.wornLoss[1];
        g.damage(id,14,0,Zone::Abdomen,Impact::Standard);
        CHECK((b.wornLoss[1]>before)==(vest==Carapace));
        const int after=b.wornLoss[1];
        g.damage(id,14,0,Zone::Chest,Impact::Standard);
        CHECK((b.wornLoss[1]>after)==(vest!=None));
        g.damage(id,1000,0,Zone::LeftArm);
        CHECK(g.loot.size()==count+1);
        auto &body=g.loot.back();
        CHECK(body.packs.valid(body.bag) && body.bag[kit.frame]==1);
        if(vest!=None)CHECK(body.bag[vest]==1 && body.packs.lossAt(Pockets::storeKey(vest))==b.wornLoss[1]);
        CHECK(body.packs.kitAt(Pockets::storeKey(kit.frame)).parts==kit.parts);
        for(auto &mask:body.known)CHECK(mask.test(body.bag.anchor(kit.frame,0)));
        // Use the same inspect and quick-take commands as the inventory.
        // A visible weapon must survive projection and transfer, including
        // a partially discharged coil or an empty magazine during reload.
        g.a[0].pos=body.pos;
        g.a[0].deck=body.deck;
        auto &gear=g.p[0].gear;
        gear.arms={};
        CHECK(g.command(0,{Action::Inspect,int(count)}));
        CHECK(g.visibleBag(0)[kit.frame]==1);
        const auto shown=g.visiblePacks(0).kitAt(Pockets::storeKey(kit.frame));
        CHECK(shown.frame==kit.frame && shown.parts==kit.parts && shown.ammo()==kit.ammo());
        CHECK(shown.shots()==kit.fullShots()-b.firedRounds);
        CHECK(g.command(0,{Action::Take,kit.frame}));
        const auto &taken=gear.arms[fits(kit.frame)];
        CHECK(taken.frame==shown.frame && taken.parts==shown.parts && taken.ammo()==shown.ammo());
        CHECK(taken.charge==shown.charge && taken.spent==shown.spent);
        CHECK(!body.bag[kit.frame] && !g.visibleBag(0)[kit.frame]);
        CHECK(!g.command(0,{Action::Take,kit.frame}));
        CHECK(g.command(0,{Action::Close}));
        ++dead;
    }
    CHECK(dead>=firstShift);
}
}
int main() {
    try {
        const auto c=sample(1),m=sample(2),w=sample(0);
        CHECK(c.mods[0]>m.mods[0] && m.mods[0]>w.mods[0] && c.mods[4]<m.mods[4] && m.mods[4]<w.mods[4]);
        CHECK(c.packs<m.packs && m.packs<w.packs && c.valuables<m.valuables && m.valuables<w.valuables);
        CHECK(c.rigs<m.rigs && m.rigs<w.rigs && c.weave>1000 && c.weave<2500 && !c.carapace);
        CHECK(m.weave+m.carapace==10000 && w.weave+w.carapace==10000);
        CHECK(m.carapace>800 && m.carapace<1500 && w.carapace>2800 && w.carapace<3700);
        for(int district:mapSize::rotation){replication(district);deaths(district);}
    }catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
}
