#include "game.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
namespace {
int district=0,seed=0;
#define CHECK(x) do { if(!(x)) throw std::runtime_error(std::to_string(district)+" seed "+std::to_string(seed)+" line "+std::to_string(__LINE__)+" " #x); } while(false)

Game raid() {
    Game g(seed);
    CHECK(g.selectDistrict(district));
    CHECK(g.command(0,{Action::Deploy}));
    g.time=20*60;
    return g;
}

void clearPost(Game &g,int post) {
    for (int id=clients;id<firstScav;++id)
        if (g.bots[id].post==post && g.a[id].hp>0)
            g.damage(id,1000,0,Zone::Head);
    CHECK(g.relief.lastLoss[post]==g.time);
}

void visibility() {
    auto g=raid();
    const auto &d=world(g.bits);
    for (int j=1;j<clients;j++) CHECK(g.command(j,{Action::Deploy}));
    for (Vec at:d.spawns) CHECK(!g.unseenEntry(at));
    for (int i=0;i<4;i++) clearPost(g,i);
    g.time=g.relief.checkAt;
    g.relieveWatch();
    CHECK(g.relief.sent==0);
    // Remove everyone except the last human. Even at range and looking
    // away, an unobstructed observer should rule out an arrival.
    for (int id=0;id<actors;id++) g.a[id].hp=0;
    const Vec edge=d.spawns[0];
    CHECK(g.unseenEntry(edge));
    auto &last=g.a[clients-1];
    last.hp=100;
    last.pos=edge+Vec{0,-39};
    CHECK(!g.unseenEntry(edge));
    last.pos=edge+Vec{0,-44};
    last.jump=38;
    last.yaw=0;
    CHECK(clear(last.pos,edge,g.bits) ||
          (Ray{last.view(),edge,last.eye(g.bits),elevation(edge,g.bits)+1.98f}.loss(g.bits,true)==0));
    CHECK(!g.unseenEntry(edge));
    last.hp=0;
    g.loot.push_back({edge,1});
    CHECK(!g.unseenEntry(edge));
}

void grace() {
    auto g=raid();
    const int post=g.conditions.surge;
    const int first=g.relief.checkAt;
    g.time=first-1;
    clearPost(g,post);
    g.relieveWatch();
    CHECK(!g.relief.sent);
    g.time=first+68*60;
    g.relieveWatch();
    CHECK(!g.relief.sent);
    auto full=g;
    full.time=first+116*60;
    const auto active=std::count_if(full.a.begin(),full.a.end(),[](const Actor &v){return v.hp>0;});
    full.loot.resize(lootLimit-active);
    full.relieveWatch();
    CHECK(!full.relief.sent);
    g.time=limit-90*60;
    g.relieveWatch();
    CHECK(!g.relief.sent);
    g.reset();
    CHECK(!g.relief.sent && !g.relief.patrols && g.relief.served.none() && g.relief.checkAt>=132*60);
    for(int t:g.relief.lastLoss) CHECK(!t);
}

void lateDeployment() {
    auto g=raid();
    clearPost(g,g.conditions.surge);
    g.time=g.relief.checkAt;
    g.relieveWatch();
    CHECK(g.relief.sent);
    CHECK(g.command(1,{Action::Deploy}));
    for (int id=clients;id<actors;id++) if (g.a[id].hp>0)
        CHECK(dist(g.a[id].pos,g.a[1].pos)>1.5f);
}

void sweep(int rounds) {
    int total=0,pairs=0,arrived=0;
    for (seed=0;seed<rounds;seed++) {
        auto g=raid();
        const int station=g.conditions.surge;
        clearPost(g,station);
        const int losses=int(g.loot.size())-int(world(g.bits).sites.size());
        CHECK(losses>=3 && losses<=5);
        const auto count=g.loot.size();
        const auto kit=g.loot.back().bag;
        const Vec corpse=g.loot.back().pos;
        const int first=g.relief.checkAt;
        g.time=first;
        const auto rng=g.rng;
        array<int,firstScav> role{};
        for(int j=clients;j<firstScav;j++) role[j]=g.speaker(j);
        g.relieveWatch();
        CHECK(g.rng==rng);
        for(int j=clients;j<firstScav;j++) CHECK(role[j]==g.speaker(j));
        CHECK(g.relief.sent>0 && g.relief.sent<=2 && g.relief.patrols==1);
        CHECK(g.relief.served.count()==1 && g.relief.served[station]);
        CHECK(g.relief.sent==1 || losses>=4);
        CHECK(g.relief.checkAt-first>=103*60);
        total+=g.relief.sent;
        pairs+=g.relief.sent==2;
        CHECK(g.loot.size()==count && dist(g.loot.back().pos,corpse)==0);
        CHECK(g.loot.back().bag==kit && g.loot.back().bag.places==kit.places);
        // Exercise the real patrol movement in isolation, with no other
        // live witnesses to pull the incoming watch off its assigned path.
        Game road=g;
        vector<int> ids;
        for (int j=0;j<actors;j++) {
            const auto &v=g.a[j]; const auto &b=g.bots[j];
            if (!b.joining) { road.a[j].hp=0; continue; }
            CHECK(v.hp==65 && v.faction==1 && b.post==station && b.target<0 && b.suspect<0);
            CHECK(dist(b.home,b.station)<=18);
            CHECK(!b.approach.empty() && !b.alert && b.leader<0 && b.underFire==0);
            CHECK(!blocked(v.pos,g.bits) && dist(v.pos,b.station)>=27);
            CHECK(dist(v.pos,g.a[0].pos)>=40 && !clear(v.pos,g.a[0].pos,g.bits));
            for (int other:ids) CHECK(dist(g.a[other].pos,v.pos)>2.6f);
            ids.push_back(j);
        }
        CHECK(int(ids.size())==g.relief.sent);
        int audible=0;
        for (int n=0;n<105*60;n++) {
            ++road.time;
            int walking=0;
            for (int id:ids) {
                if (!road.bots[id].joining) continue;
                ++walking;
                auto &v=road.a[id];
                Vec old=v.pos;
                road.think(id);
                CHECK(dist(old,v.pos)<.09f && !blocked(v.pos,road.bits));
            }
            for(auto &e:road.events) if(e.kind==Sound::Step) ++audible;
            road.events.clear();
            if (!walking) break;
        }
        CHECK(audible>10);
        for (int id:ids) {
            CHECK(!road.bots[id].joining);
            CHECK(dist(road.a[id].pos,road.bots[id].station)<19);
            ++arrived;
        }

        // Killing the relief party must never refill the same post.
        clearPost(g,station);
        auto quiet=g;
        quiet.time=quiet.relief.checkAt;
        quiet.relieveWatch();
        CHECK(quiet.relief.patrols==1);
        for(int post=0;post<4;post++) if(post!=station) clearPost(g,post);
        g.time=g.relief.checkAt;
        g.relieveWatch();
        CHECK(g.relief.patrols==2 && g.relief.sent<=3);
        const int sent=g.relief.sent;
        g.time=limit-91*60;
        g.relieveWatch();
        CHECK(g.relief.sent==sent && g.relief.patrols==2);
    }
    CHECK(pairs>0 && arrived==total);
    std::cout<<districts[district].name<<" / "<<pairs<<" pairs, "<<arrived<<" reached duty on foot\n";
}
}
int main(int argc,char **argv) try {
    for (;district<districtCount;district++) {
        seed=17;
        visibility();
        grace();
        lateDeployment();
        sweep(argc>1 ? std::stoi(argv[1]) : 32);
    }
} catch (const std::exception &e) { std::cerr<<e.what()<<'\n';return 1; }
