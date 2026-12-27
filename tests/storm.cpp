#include "mist.hpp"
#include "weather-fixture.hpp"
#include "district-fog.hpp"
#include "puddles.hpp"
#include "net.hpp"
#include "acoustic-space.hpp"
#include <iostream>
#include <stdexcept>
using namespace dc;
#define CHECK(x) do {if(!(x)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" " #x);} while(false)
namespace {
using storm::Sky;

void banks(int district) {
    WorldState bits{0,uint8_t(district)};
    unsigned still=0,dense=0;
    for(unsigned seed=1;seed<=1024;++seed){
        bits.weatherSeed=seed;
        auto cell=storm::cell(bits,0);
        auto front=fog::forecast(cell,0);
        if(front.ground==0)still=seed;
        if(front.dense==1)dense=seed;
        for(int i=0;i<5;++i){
            const auto next=cell.next();
            const auto a=fog::forecast(cell,cell.end-1),b=fog::forecast(next,cell.end);
            CHECK(std::abs(a.ground-b.ground)<.00001f && std::abs(a.dense-b.dense)<.00001f);
            const auto middle=fog::forecast(next,next.start+21*60);
            const auto join=fog::forecast(bits,next.start+21*60);
            CHECK(middle.ground==join.ground && middle.dense==join.dense);
            cell=next;
        }
    }
    CHECK(still && dense);
    bits.weatherSeed=dense;
    auto front=fog::forecast(bits,3);
    const auto &hall=world(bits).rooms.front();
    auto indoors=fog::atPoint(bits,front,hall,elevation(hall,bits)+1.62f);
    CHECK(indoors.ground==0 && indoors.dense==0);
#ifdef DC_FULL_DISTRICTS
    int shops=0;
    for(auto &space:trial::layout(district).interiors){
        if(room(space.centre,bits)>=0 || acoustic::roomAt(space.centre,bits)<0)continue;
        auto inside=fog::atPoint(bits,front,space.centre,elevation(space.centre,bits)+1.62f);
        CHECK(inside.ground==0 && inside.dense==0);
        ++shops;
    }
    CHECK(shops>0);
    // Walk a sightline through a real open doorway. The dense front
    // should attenuate the exposed portion equally from both sides.
    WorldState open=bits;
    open.doors=(1u<<WorldState::gates)-1;
    int openings=0;
    for(const auto &door:acoustic::plan(open).portals){
        const Vec a=door.at-door.outward*3.2f,b=door.at+door.outward*5.2f;
        const float y=elevation(a,open)+1.62f;
        if(!rainfall::indoors(a,y,open) || rainfall::indoors(b,y,open) ||
           Ray{a,b,y,y}.loss(open))continue;
        const float mixed=fog::contrast(a,b,y,y,0,front,&open);
        CHECK(mixed>fog::contrast(a,b,y,y,0,front));
        CHECK(mixed<fog::contrast(a,b,y,y,0,{0,0}));
        CHECK(std::abs(mixed-fog::contrast(b,a,y,y,0,front,&open))<.0001f);
        ++openings;
    }
    CHECK(openings>0);
#endif
    for(int i=0;i<96;i++){
        const Vec a={i*.12f,24.f},b=a+dc::front(i*.82f)*38;
        const float t=i*.6f;
        CHECK(fog::recognition(a,a+Vec{5,0},1.65f,1.65f,t,front)>.95f);
        CHECK(fog::recognition(a,b,1.65f,1.65f,t,front)==0);
        CHECK(fog::recognition(a,b,1.65f,1.65f,t,{0,0})>.99f);
        CHECK(std::abs(fog::contrast(a,b,1.64f,.87f,t,front)-
                       fog::contrast(b,a,.87f,1.64f,t,front))<.0001f);
    }
    if constexpr(!mapSize::full)return;
    // One genuinely clear lane per district. Only the forecast changes.
    auto game=std::make_unique<Game>(390);
    auto &g=*game;
    CHECK(g.selectDistrict(district));
    g.a={};g.night=false;
    g.bits.weatherSeed=still;
    constexpr int watch=clients+hollowCount;
    auto &v=g.a[watch],&q=g.a[0];
    v.hp=q.hp=100;
    for(auto spawn:world(bits).spawns)for(int i=0;i<64;++i){
        v.pos=spawn;
        v.yaw=2*pi*i/64;
        q.pos=spawn+dc::front(v.yaw)*38;
        q.yaw=v.yaw+pi;
        if(blocked(q.pos,g.bits) || sheltered(q.pos,g.bits) || sheltered(v.pos,g.bits))continue;
        bool clear=true;
        for(auto faction:{1,2,int(scavFaction)}){
            v.faction=faction;
            if(!g.sight(watch,0))clear=false;
        }
        if(!clear)continue;
        g.bits.weatherSeed=dense;
        for(auto faction:{1,2,int(scavFaction)}){
            v.faction=faction;
            CHECK(!g.sight(watch,0));
            g.bots[watch].target=0;
            g.perceive(watch);
            CHECK(g.bots[watch].target<0);
        }
        return;
    }
    CHECK(false && "No clear 38 metre lane");
}

// A fresh raid can begin in any of these conditions. Check the weather
// itself, including the first tick, rather than only the forecast labels.
void forecasts(int district) {
    int openings[6]{},slots=0,usual=0,shortRain=0,longRain=0;
    int fast=0,slow=0,cloudOnly=0,quietRain=0,early=0,through=0,dryRaids=0;
    for(unsigned seed=0;seed<1024;++seed) {
        WorldState bits{0,uint8_t(district),seed};
        auto c=storm::cell(bits,0);
        auto w=storm::sample(bits,0,{});
        ++openings[int(c.sky)];
        CHECK(c.from==c.sky);
        if(c.sky==Sky::Clear)CHECK(w.cover==0 && w.rain==0);
        if(c.sky==Sky::Overcast)CHECK(w.cover>.7f && w.rain==0);
        if(c.sky==Sky::Rain)CHECK(w.rain>0 && w.level>.5f);
        if(c.sky==Sky::Glass)CHECK(w.glass==1 && w.rain>0);
        if(c.sky==Sky::Aurora)CHECK(w.rain==0 && w.aurora==1);
        if(c.sky==Sky::Rubine)CHECK(w.rain>.6f && w.level==1);
        CHECK((storm::latest(bits,16*60).frame>0)==(c.sky==Sky::Rubine));
        bool dry=true;
        while(c.start<limit) {
            const int duration=c.end-c.start;
            CHECK(duration>0 && duration<=600*60);
            ++slots;
            if(duration>=300*60)++usual;
            auto next=c.next();
            CHECK(c.end==next.start && next.from==c.sky);
            CHECK(storm::cell(bits,c.end).seed==next.seed);
            auto settled=storm::sample(bits,c.end-1,{});
            if(storm::sample(bits,std::min(limit,c.end)-1,{}).rain>0)dry=false;
            if(settled.rain>0) {
                shortRain+=duration<240*60;
                longRain+=duration>540*60;
            }
            if(c.from==Sky::Clear && c.sky==Sky::Overcast) {
                CHECK(settled.cover>.7f && settled.rain==0 && settled.level==.12f);
                CHECK(storm::latest(bits,c.end-1).frame<0);
                ++cloudOnly;
            }
            if(c.sky==Sky::Rain && c.from!=Sky::Rubine) {
                CHECK(settled.rain>.3f && storm::latest(bits,c.end-1).frame<0);
                auto upwind=storm::sample(bits,c.end-1,settled.wind*-140);
                CHECK(upwind.level==settled.level);
                if(std::abs(upwind.rain-settled.rain)>.03f)++quietRain;
            }
            if(c.from==Sky::Clear && c.sky==Sky::Rubine) {
                // A single passage can go clear -> overcast -> ordinary
                // rain -> thunder. Look up the same front at two streets.
                CHECK(storm::sample(bits,c.start,{}).cover==0);
                const int first=weatherTest::first(bits,c.start).frame;
                int cloud=-1,rain=-1,upwind=-1,downwind=-1;
                for(int t=c.start;t<first;t+=6) {
                    auto air=storm::sample(bits,t,{});
                    if(cloud<0 && air.cover>.85f && air.rain==0 && air.level==.12f)cloud=t;
                    if(rain<0 && air.rain>.05f)rain=t;
                    if(upwind<0 && storm::sample(bits,t,air.wind*-127).rain>0)upwind=t;
                    if(downwind<0 && storm::sample(bits,t,air.wind*127).rain>0)downwind=t;
                }
                CHECK(c.start<cloud && cloud<rain && rain<first);
                CHECK(upwind>=c.start && (downwind<0 || upwind<downwind));
                CHECK(storm::sample(bits,first,{}).rain>0);
                fast+=first-c.start<45*60;
                slow+=first-c.start>90*60;
            }
            if(c.sky==Sky::Rubine && (next.sky==Sky::Clear || next.sky==Sky::Overcast)) {
                // Look for both a long quiet tail and actual flashes while
                // the departing storm is still dropping rain.
                int end=c.end;
                while(end<next.end && storm::sample(bits,end,{}).rain>0)end+=60;
                CHECK(end<next.end && storm::sample(bits,end,{}).level>.12f);
                const int last=storm::latest(bits,end).frame;
                CHECK(last>c.start && last<end);
                CHECK(storm::latest(bits,next.end-1).frame==last);
                early+=last<c.end-60*60;
                through+=last>=end-10*60;
            }
            c=next;
        }
        dryRaids+=dry;
    }
    for(int count:openings)CHECK(count>15);
    CHECK(usual>slots*2/3 && usual<slots);
    CHECK(shortRain && longRain && fast && slow && cloudOnly && quietRain && early && through && dryRaids);
    std::cout<<districts[district].name<<" / 1024 starts, clear "<<openings[0]
             <<", overcast "<<openings[1]<<", rain "<<openings[2]<<", storms "<<openings[3]
             <<", glass "<<openings[4]<<", aurora "<<openings[5]<<", dry raids "<<dryRaids
             <<", thunder ended early "<<early<<", through the last ten seconds "<<through<<"\n";
}

void continuity(int district) {
    int forks=0,crawlers=0;
    for(unsigned seed=0;seed<16;++seed) {
        WorldState bits{0,uint8_t(district),seed};
        auto previous=storm::sample(bits,0,{});
        int last=-1;
        for(int t=0;t<limit;++t) {
            auto w=storm::sample(bits,t,{});
            CHECK(w.rain>=0 && w.rain<=1 && w.level>=.119f && w.level<=1);
            CHECK(w.cover>=0 && w.cover<=1 && w.gust>=0 && w.gust<=1);
            CHECK(w.aurora>=0 && w.aurora<=1 && std::abs(w.wind.len()-1)<.0001f);
            CHECK(w.glass>=0 && w.glass<=1 && w.width>0);
            CHECK(std::abs(w.level-previous.level)<.002f);
            CHECK(std::abs(w.rain-previous.rain)<.01f && std::abs(w.cover-previous.cover)<.01f);
            CHECK(std::abs(w.aurora-previous.aurora)<.01f && std::abs(w.glass-previous.glass)<.01f);
            CHECK(std::abs(w.gust-previous.gust)<.01f);
            if(w.rain>0 && previous.rain>0)CHECK(std::abs(w.drift-previous.drift)<.11f);
            previous=w;
            const auto strike=storm::latest(bits,t);
            const float intensity=storm::flash(strike,t);
            CHECK(intensity>=0 && intensity<=1);
            if(strike.frame<0) {CHECK(!intensity);continue;}
            if(strike.frame==last)continue;
            CHECK(strike.frame==t && !intensity && w.rain>0);
            CHECK(last<0 || t-last>=9*60);
            if(strike.shape==storm::Bolt::Fork)++forks;
            else ++crawlers;
            CHECK(strike.origin.len()>std::hypot(mapSize::depthLimit(district),mapSize::widthLimit(district)));
            int delay=int(std::round(strike.origin.len()*60/343));
            CHECK(strike.thunder==t+delay);
            const auto joined=storm::latest(bits,t+delay);
            CHECK(joined.frame==t && joined.seed==strike.seed && dist(joined.origin,strike.origin)<.001f);
            CHECK(storm::flash(strike,t-1)==0 && storm::flash(strike,t+60)==0);
            float pulse=0;
            for(int i=1;i<=60;++i) {
                float v=storm::flash(strike,t+i);
                CHECK(i<=6?v>=pulse:v<=pulse);
                if(i==6)CHECK(v>=.72f && v==strike.strength);
                pulse=v;
            }
            last=t;
        }
    }
    CHECK(forks && crawlers);
}
void roofs(int district){
    WorldState bits{0,uint8_t(district)};
    auto mask=rainfall::weatherMap(district);
    auto &depth=rainfall::basins(district);
    CHECK(mask.size()==2*depth.size());
    int inside=0;
    for(int z=5;z<rainfall::side;z+=13)for(int x=4;x<rainfall::side;x+=11){
        Vec p{(x+.5f)*rainfall::cell-mapSize::half,(z+.5f)*rainfall::cell-mapSize::half};
        int i=x+z*rainfall::side;
        CHECK(depth[i]==mask[2*i]);
        CHECK(mask[2*i+1]==(sheltered(p,bits)?rainfall::roomRoof(p,bits):0));
        CHECK((mask[2*i+1]>rainfall::canopyCode)==(acoustic::roomAt(p,bits)>=0));
        inside+=mask[2*i+1]!=0;
    }
    CHECK(inside>60);
}
void occlusion(int district) {
    WorldState bits{0,uint8_t(district)};
    int swung=0;
    const auto &doors=world(bits).doors;
    for(int i=0;i<int(doors.size());i++){
        const auto &d=doors[i];
        V3 p=mist::point(d,elevation(d,bits)+1);
        V3 off=d.crosswise?V3{.53f,0,0}:V3{0,0,.53f};
        bits.doors=0;
        CHECK(!mist::exposed(p-off,p+off,bits));
        bits.doors=uint16_t(1<<i);
        swung+=mist::exposed(p-off,p+off,bits);
        CHECK(!mist::exposed(p,p-V3{0,2,0},bits));
    }
    CHECK(swung>int(doors.size())/2);
}
void authority(int district) {
    Game g(1234);
    CHECK(g.selectDistrict(district));
    CHECK(g.command(0,{Action::Deploy}));
    auto other=std::make_unique<Game>(5678);
    CHECK(other->selectDistrict(district) && g.round==other->round);
    CHECK(other->bits.weatherSeed!=g.bits.weatherSeed);
    const auto original=other->bits.weatherSeed;
    other->reset();
    CHECK(other->bits.weatherSeed!=original);
    const auto c=weatherTest::squall(g.bits);
    const auto strike=weatherTest::first(g.bits,c.start);
    const auto before=g.rng;
    (void)storm::sample(g.bits,strike.frame,{});
    CHECK(before==g.rng);
    int sounds=0;
    // The event is emitted at the light. Each listener delays it once
    // according to the distance to the source.
    for(int frame:{strike.frame-1,strike.frame,strike.frame+1,strike.thunder}) {
        g.events.clear();
        g.time=frame-1;
        g.step();
        CHECK(g.time==frame);
        for(auto &e:g.events)if(e.kind==Sound::Thunder) {
            CHECK(frame==strike.frame && ++sounds==1);
            CHECK(dist(e.pos,strike.origin)<.01f && e.volume==strike.strength);
            CHECK(e.take==((strike.seed>>8)&3));
            CHECK(e.tone==uint8_t(strike.shape));
        }
    }
    CHECK(sounds==1);
    Snapshot joined;
    CHECK(decodeSnapshot(encodeSnapshot(g,0),joined));
    CHECK(joined.bits.weatherSeed==g.bits.weatherSeed && joined.tick==g.time);
    applySnapshot(joined,*other,0);
    CHECK(other->bits.weatherSeed==g.bits.weatherSeed);
    auto a=storm::sample(g.bits,g.time,g.a[0].pos);
    auto b=storm::sample(other->bits,other->time,g.a[0].pos);
    CHECK(a.rain==b.rain && a.leading==b.leading && a.level==b.level);
}
}
int main() {
    for(int d:dc::mapSize::rotation) {
        banks(d);
        occlusion(d);
        authority(d);
        roofs(d);
        forecasts(d);
        continuity(d);
    }
}
