// Survey the native simulation. No actors are moved or forced into a
// pursuit. A silent player stays where they deploy, with the usual kit.
// Run one district per process. Each line is a full actor observation.
#include "navigation.hpp"
#include "contract-view.hpp"
#include "district-activity.hpp"
#include "../districts/field-journeys.hpp"
#include <cstdio>
#include <cstdlib>
using namespace dc;
int main(int argc,char** argv) {
    if(argc==2 && string(argv[1])=="--locks"){
        for(const auto &r:locks::plans){
            const auto area=contracts::searchArea(r);
            std::printf("%d\t%s\t%d\t%s\t%d\t%d\t%s\t%.5f\t%.5f\t%.5f\t%d\n",
                r.key-RadioKey+1,items[r.key].name,r.district,r.address,r.cache,r.source,
                r.area,area.centre.x,area.centre.z,area.radius,r.job);
        }
        return 0;
    }
    // Export just the fields displayed at the trader and on the street
    // plan. Use the live inventory and site indices, including upper decks.
    if(argc==3 && string(argv[1])=="--contracts"){
        const int area=std::atoi(argv[2]);
        if(!mapSize::playable(area))return 1;
        const auto &d=districts[area];
        for(int i=0;i<jobCount;++i)if(jobs[i].district==area){
            const auto &j=jobs[i];
            const auto &site=d.sites.at(j.site);
            if(site.loose() || site.hidden() ||
               (j.building>=0 && !inside(site.display(),d.rooms.at(j.building),.05f)))return 2;
            string required;
            for(int k=0;k<storyCount;++k)if(j.needs&(1<<k)) {
                if(!required.empty())required+=",";
                required+=contracts::code(k);
            }
            std::printf("%d\t%d\t%d\t%s\t%s\t%s\t%s\t%s\t%s\t%d\t%s\t%s\t%s\t%d\t%s\t%s\t%d\n",
                j.site,j.building,site.level,j.name,contracts::action(j).c_str(),traders[j.vendor],j.venue,site.name,
                contracts::code(i).c_str(),j.reward,contracts::reward(i).c_str(),j.address,j.brief,
                i>=storyCount,required.c_str(),combatJob(j)?"hunt":
                j.objective==Objective::Survey?"search":j.objective==Objective::Supply?"leave":"recover",
                combatJob(j)?contractRadius:0);
        }
        return 0;
    }
    // Two surveyed walks per entry. Export in walking order, including
    // the actual start. Neither line needs a powered door to open.
    if(argc==3 && string(argv[1])=="--journeys"){
        const int area=std::atoi(argv[2]);
        if(!mapSize::playable(area))return 1;
        const WorldState bits(0,area);
        const auto &starts=world(bits).spawns;
        for(int slot=0;slot<journey::starts;++slot)for(bool side:{false,true}){
            const int end=journey::walk(slot,area).end;
            vector<Vec> path;
            if(!journey::trace(slot,side,bits,path) || path.empty()){
                std::fprintf(stderr,"No %s route from %d to %d\n",side?"service":"street",slot,end);
                return 2;
            }
            Vec at=starts[slot];
            std::printf("%d %d %d %.3f %.3f",slot,end,int(side),at.x,at.z);
            for(auto i=path.rbegin();i!=path.rend();++i){
                if(!nav::walkable(at,*i,bits)){
                    std::fprintf(stderr,"Walk from %d stopped at %.3f %.3f\n",slot,at.x,at.z);
                    return 3;
                }
                std::printf(" %.3f %.3f",i->x,i->z);
                at=*i;
            }
            if(dist(at,starts[end])>.01f)return 4;
            std::puts("");
        }
        return 0;
    }
    // Report patrol destinations in the same order as the simulation.
    // A circuit may muster at any of its three stops.
    if(argc==3 && string(argv[1])=="--routes"){
        const int area=std::atoi(argv[2]);
        if(!mapSize::playable(area))return 1;
        const auto &plan=activity::plan(area);
        for(const auto &b:plan.beats)
            std::printf("beat %d %d %.2f %.2f %.2f %.2f %.2f %.2f\n",b.minimum,b.maximum,
                        b.a.x,b.a.z,b.b.x,b.b.z,b.c.x,b.c.z);
        for(Vec p:plan.nests)std::printf("roamer %.2f %.2f\n",p.x,p.z);
        return 0;
    }
    // Link cameras only when the live collision and terrain allow a
    // direct eye-level view with the district in its initial state.
    if(argc==3 && string(argv[1])=="--visible"){
        const int area=std::atoi(argv[2]);
        if(!mapSize::playable(area))return 1;
        Game g(1986);
        if(!g.selectDistrict(area))return 2;
        Vec p;
        vector<Vec> eyes;
        while(std::scanf("%f %f",&p.x,&p.z)==2)eyes.push_back(p);
        for(auto a:eyes){
            for(auto b:eyes)std::putchar(dist(a,b)<=130 && clear(a,b,g.bits)?'1':'0');
            std::putchar('\n');
        }
        return 0;
    }
    if(argc!=5)return 1;
    int area=std::atoi(argv[1]),start=std::atoi(argv[2]),count=std::atoi(argv[3]),duration=std::atoi(argv[4]);
    if(!mapSize::playable(area)||start<0||count<=0||duration<0||duration>480)return 1;
    for(int raid=start;raid<start+count;++raid){
        auto game=std::make_unique<Game>(144451u+unsigned(raid)*0x9e3779b9u);
        auto &g=*game;
        if(!g.selectDistrict(area)||!g.command(0,{Action::Deploy}))return 2;
        struct Step {Vec pos;float feet;int frame;};
        array<Step,firstScav> previous{};
        // Record the actual tick of a successful opening, separately
        // from the regular two-second dwell samples. A checked but
        // deferred approach is not a sighting.
        auto waiting=g.relief.opening;
        for(int t=0;t<=duration&&g.live();++t){
            if(t)for(int k=0;k<60&&g.live();k++) {
                // A ground footprint would count the wall below a leaping
                // Hollow as a collision. Sweep its actual body every tick.
                g.step();
                for(int id=clients;id<actors;++id) {
                    const auto &v=g.a[id];
                    if(v.hp<=0)continue;
                    if(g.time>=militiaStart && g.time<=militiaReady &&
                       id<firstVisitor && waiting[id] && !g.relief.opening[id]) {
                        waiting.reset(id);
                        std::printf("%d %.5f %d 0 %d %d %.3f %.3f 1\n",raid,g.time/60.,
                                    id,int((v.look>>4)&3),int(g.bots[id].post),v.pos.x,v.pos.z);
                    }
                    if(g.bots[id].crossing.moving && !nav::crossingClear(v,g.bits)) {
                        std::fprintf(stderr,"Blocked vault in district %d, raid %d, tick %d, actor %d\n",
                                     area,raid,g.time,id);
                        return 3;
                    }
                    if(id>=firstScav || !v.leap)continue;
                    const float h=v.floor(g.bits)+v.jump;
                    if(v.leap>1 && previous[id].frame+1==v.leap &&
                       !nav::leapClear(previous[id].pos,v.pos,previous[id].feet,h,g.bits,nav::body(v))) {
                        std::fprintf(stderr,"Blocked leap in district %d, raid %d, tick %d, actor %d\n",
                                     area,raid,g.time,id);
                        return 3;
                    }
                    previous[id]={v.pos,h,v.leap};
                }
            }
            if(t%2==0)for(int id=clients;id<actors;++id){
                // A particle fall can spawn a roaming Hollow outside the
                // atlas. It belongs to the event and has no nest to survey.
                if(mapSize::full && id==particleSlot)continue;
                const auto &v=g.a[id];
                if(v.hp<=0)continue;
                if(v.faction==2 && (!v.leap || !v.jump) && !nav::fits(v.pos,g.bits,nav::body(v).lifted(v.jump))){
                    std::fprintf(stderr,"Horror in a solid: district %d, raid %d, second %d, actor %d at %.3f %.3f\n",
                                 area,raid,t,id,v.pos.x,v.pos.z);
                    return 3;
                }
                const auto &b=g.bots[id];
                int type=id>=firstScav?3:id>=firstVisitor?2:v.faction==1?0:
                         id>=roamingStart?4:1;
                // Ignore transient poses such as listeningWalk. Match the costume bits
                // used by the native figure renderer, including street patrols.
                int form=type==0?int((v.look>>4)&3):(type==1||type==4)?int(hollow(v)):
                         type==2?int(v.visitor()):int((v.look>>4)&3);
                std::printf("%d %d %d %d %d %d %.3f %.3f 0\n",raid,t,id,type,form,
                            type==2?int(g.encounter[id-firstVisitor].territory):type==4?id-roamingStart:int(b.post),v.pos.x,v.pos.z);
            }
            g.events.clear();g.effects.clear();
        }
    }
}
