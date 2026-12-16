#include "game.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
#define CHECK(e) do { if (!(e)) throw std::runtime_error(std::to_string(district)+" / seed "+std::to_string(seed)+" / "+std::to_string(__LINE__)+" " #e); } while(false)

namespace {
void placement(int district,int rounds) {
    int small=0,big=0,roving=0;
    for (int seed=0;seed<rounds;++seed) {
        Game g(seed);
        CHECK(g.selectDistrict(district));
        array<int,4> count{},watch{},patrol{};
        int beasts=0,kinds=0;
        for (int j=clients;j<firstScav;++j) {
            const auto &v=g.a[j];
            const auto &bot=g.bots[j];
            CHECK(!blocked(v.pos,g.bits));
            for (auto spawn:world(g.bits).spawns) CHECK(dist(v.pos,spawn)>=23);
            for (int i=firstScav;i<actors;i++) CHECK(dist(v.pos,g.a[i].pos)>24);
            for (int i=clients;i<j;++i) CHECK(dist(v.pos,g.a[i].pos)>=2.69f);
            if (v.faction==2) { ++beasts; kinds|=1<<hollow(v); continue; }
            CHECK(v.faction==1 && v.hp>0 && bot.post>=0 && bot.post<4);
            CHECK(dist(v.pos,bot.station)<=18 && dist(v.pos,bot.home)<.01f);
            ++count[bot.post];
            if (bot.sentry) ++watch[bot.post];
            else {
                ++roving; ++patrol[bot.post];
                CHECK(dist(bot.home,bot.patrol)>2.4f && !blocked(bot.patrol,g.bits));
            }
        }
        CHECK(beasts==6 && kinds==15);
        for (int i=0;i<4;++i) {
            CHECK(watch[i]>=1);
            CHECK(count[i]==1 || patrol[i]>0);
            if (i==g.conditions.surge) {
                CHECK(count[i]>=3 && count[i]<=5);
                big|=1<<count[i];
            } else {
                CHECK(count[i]>=1 && count[i]<=3);
                small|=1<<count[i];
            }
        }
    }
    std::cout<<districts[district].name<<" "<<rounds<<" garrisons / "<<roving<<" patrols\n";
    if (small!=14 || big!=56) throw std::runtime_error("Missing deployment sizes");
}
struct Sample { int militia=0,atPost=0,groups=0,complete=0,scavs=0,beasts=0; };
void pacing(int district,int runs) {
    array<Sample,4> data{};
    constexpr int seconds[]={0,15,60,180};
    for (int seed=0;seed<runs;seed++) {
        Game g(seed);
        g.night=seed&1;
        CHECK(g.selectDistrict(district));
        CHECK(g.command(0,{Action::Deploy}));
        // An out-of-play observer cannot change a patrol by being seen or heard.
        g.a[0].pos={-125,125};
        for (int i=0;i<4;i++) {
            while (g.time<seconds[i]*60 && g.live()) {
                g.step();
                g.effects.clear();g.events.clear();
            }
            CHECK(g.live());
            auto &sample=data[i];
            array<int,4> groups{};
            for (int j=clients;j<actors;++j) {
                auto &b=g.bots[j];
                auto &v=g.a[j];
                if (v.hp<=0) continue;
                CHECK(!blocked(v.pos,g.bits));
                if (v.faction==scavFaction) ++sample.scavs;
                if (v.faction==2) ++sample.beasts;
                if (v.faction!=1) continue;
                ++sample.militia;
                if (dist(v.pos,b.station)<19) {++sample.atPost;++groups[b.post];}
            }
            for (int n:groups) if (n>=2) ++sample.groups;
            sample.complete+=std::all_of(groups.begin(),groups.end(),[](int n){return n>0;});
        }
    }
    for (int i=0;i<4;++i) {
        Sample s=data[i];
        std::cout<<districts[district].name<<" / "<<seconds[i]<<"s / "<<runs<<" seeds / "
                 <<float(s.militia)/runs<<" militia, "<<float(s.atPost)/runs<<" near post, "
                 <<float(s.groups)/runs<<" groups of 2+, "<<float(s.complete)*100/runs
                 <<"% all four occupied, "<<float(s.beasts)/runs<<" Hollows, "<<float(s.scavs)/runs<<" rivals\n";
    }
    if (data[1].atPost<6*runs || data[2].atPost<4*runs || data[3].groups<runs)
        throw std::runtime_error("Patrol depletion");
}
}
int main(int argc,char **argv) try {
    for (int d=0;d<districtCount;++d) {
        placement(d,argc>1 ? std::stoi(argv[1]):64);
        pacing(d,argc>2 ? std::stoi(argv[2]):4);
    }
} catch (const std::exception &e) { std::cerr<<e.what()<<"\n";return 1; }
