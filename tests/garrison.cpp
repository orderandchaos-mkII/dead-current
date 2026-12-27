#include "dialogue.hpp"
#include "navigation.hpp"
#include "district-activity.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
#define CHECK(e) do { if (!(e)) throw std::runtime_error(std::to_string(district)+" / seed "+std::to_string(seed)+" / "+std::to_string(__LINE__)+" " #e); } while(false)

namespace {
std::shared_ptr<const dialogue::Library> cast;
bool relief=true;
void placement(int district,int rounds) {
    const auto &plan=activity::plan(district);
    int small=0,big=0,roving=0,second=0,gate=0,escort=0,outer=0;
    for (int seed=0;seed<rounds;++seed) {
        Game g(seed);
        CHECK(g.selectDistrict(district));
        array<int,watchPosts> count{},watch{},patrol{},pending{};
        int guards=0,scheduled=0;
        int beasts=0,kinds=0;
        for (int j=clients;j<firstVisitor;++j) {
            const auto &v=g.a[j];
            const auto &bot=g.bots[j];
            if (!v.faction) {
                CHECK(j>=patrolStart && j<particleSlot && !v.hp && !bot.dutyAt && !g.relief.opening[j]);
                continue;
            }
            if (v.faction==2) {
                if (v.hp<=0) continue; // dormant reserve Hollow
                CHECK(!blocked(v.pos,g.bits));
                for (auto spawn:world(g.bits).spawns) CHECK(dist(v.pos,spawn)>=23);
                for (int i=firstScav;i<actors;i++) CHECK(dist(v.pos,g.a[i].pos)>24);
                for (int i=clients;i<j;++i) if (g.a[i].hp>0) CHECK(dist(v.pos,g.a[i].pos)>=2.69f);
                ++beasts; kinds|=1<<hollow(v);
                continue;
            }
            CHECK(v.faction==1 && bot.post>=0 && bot.post<watchPosts);
            CHECK(v.hp==0 && bot.dutyAt>=militiaStart);
            CHECK(g.relief.opening[j]==(bot.dutyAt<=militiaReady));
            CHECK(!blocked(v.pos,g.bits));
            for (auto spawn:world(g.bits).spawns) CHECK(dist(v.pos,spawn)>=23);
            for (int i=firstScav;i<actors;i++) if (g.relief.opening[j]) CHECK(dist(v.pos,g.a[i].pos)>24);
            for (int i=clients;i<j;++i) if (g.relief.opening[j] && (g.a[i].hp>0 || g.relief.opening[i])) CHECK(dist(v.pos,g.a[i].pos)>=2.69f);
            if (!g.relief.opening[j]) {
                CHECK(bot.dutyAt>=35*60 && bot.dutyAt<8*3600);
                CHECK(++pending[bot.post]==1);
                ++scheduled;
            } else ++guards;
            CHECK(dist(v.pos,bot.station)<=18.5f && dist(v.pos,bot.home)<.01f);
            if (bot.post>=originalPosts) {
                CHECK(!bot.sentry && !blocked(bot.via,g.bits,.57f));
                for (Vec p:world(g.bits).spawns)
                    CHECK(dist(bot.home,p)>=patrolClearance && dist(bot.patrol,p)>=28 && dist(bot.via,p)>=28);
                // Verify the authored circuit with closed gates in both
                // directions, including the actual, seed-dependent start.
                if (seed<4) {
                    vector<Vec> path;
                    CHECK(nav::path(bot.home,bot.patrol,g.bits,path));
                    CHECK(nav::path(bot.patrol,bot.via,g.bits,path));
                    CHECK(nav::path(bot.via,bot.home,g.bits,path));
                }
            } else if (bot.post>=fixedPosts) {
                CHECK(!bot.sentry);
                CHECK(nav::walkable(bot.home,bot.patrol,g.bits,.45f));
                for (Vec p:world(g.bits).spawns)
                    CHECK(dist(bot.home,p)>60 && dist(bot.patrol,p)>60);
            }
            if (g.relief.opening[j]) ++count[bot.post];
            if (bot.sentry) ++watch[bot.post];
            else {
                ++roving; if (g.relief.opening[j]) ++patrol[bot.post];
                CHECK(dist(bot.home,bot.patrol)>2.4f && !blocked(bot.patrol,g.bits));
            }
        }
        CHECK(beasts==plan.hollows() && kinds==15);
        CHECK(guards==plan.guards(g.raidSeed) && scheduled==secondShift);
        CHECK(g.relief.musterAt==militiaStart && int(g.relief.opening.count())==plan.guards(g.raidSeed));
        int activeInspections=0;
        for (int i=0;i<watchPosts;++i) {
            CHECK(count[i]==g.relief.staffing[i]);
            if (i>=originalPosts) {
                const size_t index=i-originalPosts;
                if (index<plan.beats.size()) {
                    const auto &beat=plan.beats[index];
                    if (beat.maximum==5) escort|=1<<count[i];
                    if (beat.maximum==4) outer|=1<<count[i];
                }
                CHECK(count[i]==(index<plan.beats.size()?plan.beats[index].strength(g.raidSeed,int(index)):0));
                CHECK(count[i]==patrol[i]);
                continue;
            }
            if (i>=fixedPosts) {
                if (count[i]>0) {++activeInspections; CHECK(patrol[i]>0);}
                continue;
            }
            if (i<4 || count[i]>2) CHECK(watch[i]>=1);
            else CHECK(patrol[i]>0);
            CHECK(count[i]==1 || patrol[i]>0);
            if (i==g.conditions.surge) {
                CHECK(count[i]>=4 && count[i]<=6);
                big|=1<<count[i];
            } else if(i==1 || i==3) {
                CHECK(count[i]>=2 && count[i]<=6);
                second|=1<<count[i];
            } else if(i==(district==mapSize::blackpine?10:12)) {
                CHECK(count[i]>=2 && count[i]<=4);
                gate|=1<<count[i];
            } else {
                CHECK(count[i]>=1 && count[i]+pending[i]<=3);
                small|=1<<count[i];
            }
        }
        CHECK(activeInspections==4);
    }
    std::cout<<districts[district].name<<" "<<rounds<<" garrisons / "<<roving<<" patrols\n";
    auto seen=[](int low,int high){return (1<<(high+1))-(1<<low);};
    if (rounds>=32 && (small!=seen(1,3) || big!=seen(4,6) || second!=seen(2,6) ||
                       gate!=seen(2,4) || escort!=seen(1,5) || outer!=seen(2,4)))
        throw std::runtime_error("Missing deployment sizes");
}
struct Sample {
    int militia=0,atPost=0,groups=0,complete=0,scavs=0,beasts=0;
    int sent=0,enRoute=0,waves=0,relieved=0;
    int none=0,thinnest=actors,escaped=0,posts=0,fewestPosts=watchPosts,thin=0,arrived=0;
    array<int,watchPosts> occupied{};
};
void pacing(int district,int runs,bool full) {
    constexpr int seconds[]={0,15,60,120,180,300,465};
    array<Sample,std::size(seconds)> data{};
    const int samples=full?int(data.size()):5;
    for (int seed=0;seed<runs;seed++) {
        Game g(seed);
        g.night=seed&1;
        CHECK(g.selectDistrict(district));
        CHECK(g.command(0,{Action::Deploy}));
        g.cast=cast;
        if (!relief) g.relief.checkAt=g.relief.waveAt=g.relief.horrorAt=limit+1;
        // An out-of-play observer cannot change a patrol by being seen or heard.
        g.a[0].pos={-440,-450};
        for (int i=0;i<samples;i++) {
            while (g.time<seconds[i]*60 && g.live()) {
                g.step();
                g.effects.clear();g.events.clear();
            }
            CHECK(g.live());
            auto &sample=data[i];
            int present=0;
            sample.sent+=g.relief.sent;
            sample.arrived+=g.relief.arrived;
            if (i==0) CHECK(!g.relief.arrived);
            if (seconds[i]>=465) CHECK(g.relief.arrived==secondShift);
            sample.waves+=g.relief.patrols;
            sample.relieved+=g.relief.sent>0;
            CHECK(g.relief.sent<=24 && g.relief.patrols<=10);
            sample.escaped+=g.departures;
            array<int,watchPosts> groups{};
            for (int j=clients;j<actors;++j) {
                auto &b=g.bots[j];
                auto &v=g.a[j];
                if (v.hp<=0) continue;
                if(v.leap || b.crossing.moving)CHECK(nav::crossingClear(v,g.bits));
                else CHECK(!blocked(v.pos,g.bits));
                if (v.faction==scavFaction) ++sample.scavs;
                if (v.faction==2) ++sample.beasts;
                if (v.faction!=1) continue;
                ++sample.militia; ++present;
                sample.enRoute+=b.joining;
                if (dist(v.pos,b.station)<19) {++sample.atPost;++groups[b.post];}
            }
            if (!i) CHECK(present==0);
            int staffed=0;
            for (int k=0;k<watchPosts;k++) {
                staffed+=groups[k]>0;
                sample.groups+=groups[k]>=2;
                sample.posts+=groups[k]>0;
                sample.occupied[k]+=groups[k]>0;
            }
            sample.fewestPosts=std::min(sample.fewestPosts,staffed);
            sample.thin+=staffed<2;
            sample.none+=present==0;
            sample.thinnest=std::min(sample.thinnest,present);
            sample.complete+=std::all_of(groups.begin(),groups.end(),[](int n){return n>0;});
        }
    }
    for (int i=0;i<samples;++i) {
        Sample s=data[i];
        std::cout<<districts[district].name<<" / "<<seconds[i]<<"s / "<<runs<<" seeds / "
                 <<float(s.militia)/runs<<" militia, "<<float(s.atPost)/runs<<" near post, "
                 <<float(s.groups)/runs<<" groups of 2+, "<<float(s.complete)*100/runs
                 <<"% all posts occupied, "<<float(s.beasts)/runs<<" horrors, "<<float(s.scavs)/runs<<" rivals"
                 <<", "<<float(s.escaped)/runs<<" escaped"
                 <<", minimum "<<s.thinnest<<" guards, "<<s.none<<" empty maps, "<<float(s.posts)/runs
                 <<" occupied, minimum "<<s.fewestPosts<<" posts, "<<s.thin<<" with <2, by post";
        for(int n:s.occupied)std::cout<<" "<<n;
        std::cout<<" / "<<float(s.arrived)/runs<<" second shift, "<<s.waves<<" patrols, "<<s.sent<<" dispatched in "<<s.relieved
                 <<" raids, "<<s.enRoute<<" en route"<<std::endl;
    }
    // Protect early encounters without requiring every individual outpost
    // to survive every raid. A raider can still win the fight on arrival.
    if (data[1].atPost<15*runs || data[2].atPost<12*runs || data[4].groups<2*runs ||
        data[2].posts<8*runs || data[4].none || (runs>=32 && data[4].posts<7*runs))
        throw std::runtime_error("Patrol depletion");
    if (full && runs>=32 && (data.back().posts<6*runs || data.back().thin*10>runs))
        throw std::runtime_error("Late patrol depletion");
}
}
int main(int argc,char **argv) try {
    for (int i=4;i<argc;i++) {
        if (string(argv[i])=="--no-reserve") relief=false;
        else {
            cast=dialogue::readLibrary(argv[i],true);
            if (!cast) throw std::runtime_error("Missing voice bank");
        }
    }
    for(int d:dc::mapSize::rotation) {
        placement(d,argc>1 ? std::stoi(argv[1]):64);
        pacing(d,argc>2 ? std::stoi(argv[2]):4,argc>3 && string(argv[3])=="--full");
    }
} catch (const std::exception &e) { std::cerr<<e.what()<<"\n";return 1; }
