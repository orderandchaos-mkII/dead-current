#include "navigation.hpp"
#include "district-fog.hpp"
#include "field-lanes.hpp"
#include "net.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
namespace {
using V=Visitor;
const char *common[]={"Rasp","Venin","Halo","Canker"};
#define CHECK(test) do { if(!(test)) throw std::runtime_error(std::to_string(__LINE__)+" " #test); }while(false)

// A long stretch of street in each production district. Remove
// bystanders before the trial, then drive the actual simulation with input.
void prepare(Game &g,int area) {
    CHECK(g.selectDistrict(area) && g.command(0,{Action::Deploy}));
    g.night=false;
    // The timing trials need an uninterrupted view even as the player
    // retreats past 30 m. Keep the original sky and select normal haze.
    // The separate storm test requires loss of contact in a dense bank.
    const auto sky=storm::cell(g.bits,0).sky;
    for(unsigned n=0;fog::forecast(g.bits,0).ground!=1.f || storm::cell(g.bits,0).sky!=sky;n++){
        CHECK(n<4096);
        g.bits.weatherSeed=n;
    }
    g.events.clear();
    g.encounter={};
    for (int i=clients;i<actors;i++) {g.a[i]={};g.bots[i]={};}
    g.nextRival=g.relief.checkAt=limit;
    g.a[0].yaw=g.input[0].yaw=-pi*.5f;
}
Vec street(int area) {
    // The live ballistic lanes pass beside vans and lamp standards.
    // Use a stretch with room for the Ox, the airborne shell and a dodge.
    constexpr Vec lanes[]={{-63,-191},{6,13},{-40,192},{-140,286},{-156,-165}};
    static_assert(std::size(lanes)>=districtCount);
    return lanes[area];
}
void spawn(Game &g,int id,int kind,Vec base) {
    auto &v=g.a[id];
    v.faction=2;v.hp=255;v.pos=base;v.yaw=pi*.5f;
    v.look=kind<4?kind<<4:((kind-4)<<4)|8;
    auto &b=g.bots[id];
    b.home=b.goal=base;
    b.until=400;
    if (kind>=4) {
        g.encounter[id-firstVisitor].start=base;
        if (v.visitor()==V::Moth || v.visitor()==V::Negative) {
            g.a[0].look|=8;
            g.p[0].torch=1;
        }
        if (v.visitor()==V::Kiln) g.seepUntil[0]=500;
        g.provoke(id,0,g.a[0].pos);
    }
}
enum class Run { Stand, Back, Break, Cross, Brake, Sprint };
struct Result {int warning=0,strike=0,hit=0;bool fork=false;};
Result attempt(const Game &seed,int kind,float range,Run how) {
    auto simulation=std::make_unique<Game>(seed);
    Game &g=*simulation;
    const Vec base=street(g.bits.district);
    const int id=kind<4 ? clients:firstVisitor;
    auto &q=g.a[0], &v=g.a[id];
    auto &in=g.input[0];
    q.pos=base+Vec{range,0};
    spawn(g,id,kind,base);
    CHECK(!blocked(q.pos,g.bits) && nav::fits(base,g.bits,nav::body(v)) && clear(base,q.pos,g.bits));
    if (how==Run::Cross || how==Run::Brake) in.x=1;
    else if (how!=Run::Stand) in.z=-1;
    if (how==Run::Sprint) in.sprint=1;
    Result r;
    Vec locked;
    while (g.time<360) {
        if (r.warning && g.time==r.warning+12) {
            if (how==Run::Break) {
                in.z=0;
                if (v.visitor()!=V::Bell) {in.x=1;in.sprint=1;}
            }
            if (how==Run::Brake) in.x=0;
        }
        if (v.visitor()==V::Bell && how==Run::Break && r.strike &&
            (g.time==r.strike+4 || g.time==r.strike+4+threat::bellPeriod))
            CHECK(g.command(0,{Action::Jump}));
        g.step();
        if (v.action()==Gesture::Coil) {
            if (!r.warning) {
                r.warning=g.time;
                r.fork=kind==Venin && (v.look&1);
                locked=g.bots[id].aim;
            } else if (kind<4) {
                CHECK(dist(locked,g.bots[id].aim)<.0001f);
            }
        }
        if (!r.strike && v.action()==Gesture::Strike) r.strike=g.time;
        if (q.hp<maxHealth) { r.hit=g.time; break; }
        if (r.strike) {
            if (kind>=4 || kind==Rasp) {
                if (v.action()==Gesture::Land) break;
            } else if (g.bolts[0].impact && (!r.fork || g.bolts[1].impact)) break;
        }
    }
    return r;
}
void pairsAndPools(Game &g) {
    const Vec base=street(g.bits.district);
    auto &q=g.a[0];
    q.pos=base+Vec{9.f,0};
    spawn(g,clients,Venin,base);
    spawn(g,clients+1,Halo,base+Vec{0,1.7f});
    int first=0,second=0;
    while(g.time<65) {
        g.step();
        if (!first && g.bots[clients].release) first=g.time;
        if (!second && g.bots[clients+1].release) second=g.time;
    }
    CHECK(first && second && std::abs(first-second)>=tellSpacing);
    while (g.time<100) g.step();
    CHECK(dist(g.a[clients].pos,base)>1.f);
    // A witness that loses line of sight cannot reuse motion after
    // reacquisition or apply it to the next person.
    SightTrack observation;
    CHECK(!observation.observe(0,1,base));
    CHECK(observation.observe(3,1,base+Vec{.15f,0}) && observation.pace.len()>2.9f);
    CHECK(!observation.observe(6,2,base) && !observation.pace.len());
    CHECK(!observation.observe(13,2,base+Vec{.2f,0}) && !observation.pace.len());
}
void puddle(Game &g) {
    auto &q=g.a[0];
    q.pos=street(g.bits.district);
    g.time=80;
    // A double pool, an early jump and leaving the edge. No second
    // creature can deal a duplicate burn on the same pulse.
    for (int i=0;i<2;i++)
        g.bolts[i]={q.pos,q.pos,1,.035f,60,80,80,int8_t(clients+i),Canker};
    g.hazards();
    CHECK(q.hp==maxHealth && g.p[0].slick);
    g.time+=bilePulse;
    q.jump=.32f;
    g.hazards();
    CHECK(q.hp==maxHealth);
    q.jump=0;
    g.time+=15;
    g.hazards();
    CHECK(q.hp==maxHealth-5);
    g.time+=bilePulse;
    q.pos.x+=poolRadius+.1f;
    g.hazards();
    CHECK(q.hp==maxHealth-5);
}
void tide(Game &g,bool dodge) {
    using H=Haunting;
    g.haunt.breach=street(g.bits.district);
    g.haunt.breachAt=g.time;
    g.a[0].pos=g.haunt.breach+Vec{6,0};
    while (g.time<H::commit-15) g.step();
    g.input[0].z=-1;
    while (g.time<H::commit) g.step();
    auto &h=g.haunt;
    CHECK(h.leapAt && dist(h.jaws(),g.a[0].pos)>2.f);
    const Vec at=h.jaws();
    while(g.time<H::commit+H::bite) {
        if (dodge && g.time==H::commit+12) {
            g.input[0].z=0;g.input[0].x=1;
        }
        g.step();
    }
    CHECK(h.holds(0)!=dodge && dist(at,h.jaws())<.01f);
}
// Start a chase facing down a real street. The two lights are separate
// swan-neck fittings, not a bright sign or a fixture inside a shop.
void moths(const Game &seed) {
    const auto &lamps=world(seed.bits).lamps;
    const auto &road=trial::layout(seed.bits.district).streetlights;
    CHECK(!road.empty() && road.size()<lamps.size());
    int pairs=0;
    bool checkedHome=false;
    for(auto a:road)for(auto b:road) {
        CHECK(a<lamps.size() && b<lamps.size());
        const Vec from=lamps[a],to=lamps[b];
        const float d=dist(from,to);
        if(d<20.6f || d>29.6f)continue;
        const Vec line=(to-from)*(1/d);
        if(!nav::walkable(from,to+line*6.f,seed.bits,.4f) || !clear(from,to,seed.bits))continue;
        // Place the running lane inside both light pools. A clear line
        // down the centre is sometimes too close to a van for the wings.
        const auto wings=nav::body(V::Moth).lifted(threat::moth::altitude);
        Vec start{};
        bool runway=false;
        for(float x:{0.f,.75f,-.75f,1.5f,-1.5f,2.25f,-2.25f}) {
            const Vec side=Vec{-line.z,line.x}*x;
            const float inside=std::sqrt(threat::moth::pool*threat::moth::pool-x*x);
            start=to+side-line*(inside+.6f);
            const Vec launch=start-line*14.8f;
            if(!nav::walkable(start,to+side+line*6,seed.bits,.4f) ||
               !nav::horrorWalk(launch,to+side,seed.bits,wings))continue;
            runway=true;
            break;
        }
        if(!runway)continue;
        auto copy=std::make_unique<Game>(seed);
        auto &g=*copy;
        constexpr int id=firstVisitor;
        auto &v=g.a[id];auto &p=g.a[0];auto &e=g.encounter[0];auto &bot=g.bots[id];
        g.time=800;
        g.relief.musterAt=g.relief.horrorAt=g.relief.waveAt=limit;
        // Spacing varies around corners. Start the runner just outside
        // the second pool of light, always 14.8 m ahead of the Moth.
        p.pos=start;
        v.pos=p.pos-line*14.8f;v.hp=255;v.faction=2;v.look=8|(int(V::Moth)<<4);
        v.yaw=std::atan2(line.x,-line.z);
        e.start=bot.goal=bot.home=v.pos;e.nextCall=g.time+330;
        p.yaw=g.input[0].yaw=v.yaw;
        g.user[0].wardrobe.voice=4;g.p[0].torch=0;
        g.appearance(0);
        // No provocation, noisy step or torch. Sight alone starts flight.
        // In a long gap an idle Moth flies back to its own lamp, even
        // in fog. Test the low hover from a launch inside the first pool.
        if(!checkedHome && dist(v.pos,from)<=threat::moth::pool){
            checkedHome=true;
            auto hidden=std::make_unique<Game>(g);
            hidden->beacons[0]={(p.pos+v.pos)*.5f,g.time+120,FogCapsule};
            for(int i=0;i<28;i++){++hidden->time;hidden->visitorTurn(id);}
            CHECK(hidden->encounter[0].quarry==-1 && hidden->a[id].jump<.4f);
            auto home=std::make_unique<Game>(g);
            home->a[0].pos=from+line*3.6f;
            for(int i=0;i<40;i++){++home->time;home->visitorTurn(id);}
            CHECK(home->encounter[0].streetlight==int(a) && home->encounter[0].baskUntil==0);
            CHECK(home->a[id].action()==Gesture::Coil && home->a[id].jump>1.f);
            auto dark=std::make_unique<Game>(g);
            auto &other=dark->a[id+1];
            other=v;other.pos=to+line*5.f;other.animate(Gesture::Strike,.6f);
            CHECK(dark->outage(to) && !dark->outage(from));
            dark->a[0].pos=to;
            dark->provoke(id,0,to);
            for(int i=0;i<129;i++){++dark->time;dark->visitorTurn(id);}
            CHECK(dark->encounter[0].streetlight==int(a) && !dark->encounter[0].baskUntil);
        }
        // Alternate a running start with a delayed sprint. If the dive
        // launches, its own blackout postpones the lure until recovery.
        const bool delayed=pairs%2;
        if(!delayed)g.input[0].z=g.input[0].sprint=1;
        for(int i=0;i<21;i++)g.step();
        CHECK(bot.target==0 && e.streetlight==int(a) && !e.baskUntil);
        CHECK(v.jump>1 && v.stride==63 && v.action()==Gesture::Challenge);
        Snapshot s{};
        CHECK(decodeSnapshot(encodeSnapshot(g,0),s));
        CHECK(std::abs(s.a[id].jump-v.jump)<.011f && s.a[id].stride==v.stride);
        g.input[0].z=1;g.input[0].sprint=1;
        int bound=0;float travel=0;
        bool launched=false;
        for(int i=0;i<500 && (!bound || g.time-bound<threat::moth::bask-1);i++) {
            if(i==100)g.input[0].z=g.input[0].sprint=0;
            Vec previous=v.pos;
            g.step();
            CHECK(nav::fits(v.pos,g.bits,nav::body(v).lifted(v.jump)));
            if(v.action()==Gesture::Strike) {
                launched=true;
                CHECK(!e.baskUntil && g.outage(v.pos));
            }
            if(!e.baskUntil)continue;
            if(!bound)bound=g.time;
            CHECK(e.baskUntil-bound==threat::moth::bask && e.streetlight==int(b));
            CHECK(bot.target<0 && e.quarry<0 && !bot.alert && !g.huntingRaiders(id));
            CHECK(dist(bot.home,to)<.01f && dist(bot.goal,to)<threat::moth::pool);
            if(g.time-bound>183){
                CHECK(dist(v.pos,to)<threat::moth::pool);
                travel+=dist(previous,v.pos);
            }
        }
        CHECK(bound && travel>1 && p.hp==maxHealth);
        CHECK(delayed==launched);
        if(!pairs){
            // Direct aggression overrides the distraction. A player who
            // simply stays under the new lamp gets the full grace period.
            auto hit=std::make_unique<Game>(g);
            hit->provoke(id,0,p.pos);
            CHECK(!hit->encounter[0].baskUntil && hit->encounter[0].quarry==0);
            CHECK(hit->a[id].action()==Gesture::Challenge);
            CHECK(g.time==bound+threat::moth::bask-1);
            p.pos=to;
            g.night=true;
            CHECK(!g.outage(to) && !(p.look&8));
            for(int i=0;i<6;i++)g.step();
            CHECK(e.quarry==0 && bot.target==0 && bot.alert && e.streetlight==int(b));
        }
        ++pairs;
    }
    CHECK(pairs>0 && checkedHome);
    std::cout<<pairs<<" streetlight escapes\n";
}
void openings(const Game &seed) {
    constexpr float original[]={8,19,29,21};
    for (int k=0;k<4;k++) {
        // Old reach, new reach and an up-close challenge. All tests start
        // facing the animal. A deliberate break follows the cue by 200 ms.
        const float ranges[]={5.5f,.88f*original[k],.88f*attackReach[k]};
        for (int n=0;n<(k==Rasp ? 2:3);n++) {
            const float d=ranges[n];
            auto stand=attempt(seed,k,d,Run::Stand);
            auto back=attempt(seed,k,d,Run::Back);
            auto dodge=attempt(seed,k,d,Run::Break);
            std::cout<<common[k]<<" "<<d<<"m / still, retreat, break "<<stand.hit<<" "
                     <<back.hit<<" "<<dodge.hit<<"\n";
            CHECK(stand.hit && back.hit && !dodge.hit);
            for (auto r:{stand,back,dodge})
                CHECK(r.warning && r.strike==r.warning+tellTicks[k] && (!r.hit || r.hit>=r.strike));
        }
    }
    for (int i=0;i<visitorCount;i++) {
        auto back=attempt(seed,4+i,5.5f,Run::Back);
        auto dodge=attempt(seed,4+i,5.5f,Run::Break);
        std::cout<<profile(V(i)).name<<" / retreat, break "<<back.hit<<" "<<dodge.hit<<"\n";
        CHECK(back.warning && back.hit && dodge.warning && dodge.strike && !dodge.hit);
    }
    int splitHits=0;
    for (int metres=6;metres<=20;metres++) {
        const auto across=attempt(seed,Venin,float(metres),Run::Cross);
        const auto brake=attempt(seed,Venin,float(metres),Run::Brake);
        CHECK(across.fork && brake.fork && !brake.hit);
        splitHits+=across.hit>0;
    }
    // A change in footing after commitment can spoil a good lead.
    std::cout<<"Venin continuous strafe "<<splitHits<<"/15, stop 0/15\n";
    CHECK(splitHits>=11);

}
}
int main() try {
    for (int d=0;d<districtCount;d++) {
        Game seed(882);
        prepare(seed,d);
        std::cout<<districts[d].name<<" / "<<seed.p[0].load()<<" kg\n";
        openings(seed);
        moths(seed);
        auto copy=[&]{return std::make_unique<Game>(seed);};
        pairsAndPools(*copy());
        puddle(*copy());
        tide(*copy(),false);
        tide(*copy(),true);
    }
} catch (const std::exception &e) {
    std::cerr<<e.what()<<"\n";
    return 1;
}
