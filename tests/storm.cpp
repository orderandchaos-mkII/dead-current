#include "mist.hpp"
#include "storm.hpp"
#include <stdexcept>
using namespace dc;
#define CHECK(x) do {if(!(x)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" " #x);} while(false)
namespace {
void schedule(int round,int district) {
    int last=-1,total=0;
    for(int t=0;t<limit;t++) {
        const auto strike=storm::latest(round,district,t);
        float intensity=storm::flash(strike,t);
        CHECK(intensity>=0 && intensity<=1);
        if(strike.frame<0) {CHECK(!intensity);continue;}
        if(strike.frame==last)continue;
        CHECK(strike.frame==t && !intensity);
        CHECK(last<0 ? t>=15*60 && t<=35*60 : t-last>=35*60 && t-last<=65*60);
        CHECK(strike.origin.len()>std::hypot(mapSize::edge,mapSize::across));
        int delay=int(std::round(strike.origin.len()*60/343));
        CHECK(strike.thunder==t+delay);
        const auto joined=storm::latest(round,district,t+delay);
        CHECK(joined.frame==t && joined.seed==strike.seed && dist(joined.origin,strike.origin)<.001f);
        CHECK(storm::flash(strike,t-1)==0 && storm::flash(strike,t+60)==0);
        float previous=0;
        for(int i=1;i<=60;++i) {
            float pulse=storm::flash(strike,t+i);
            CHECK(i<=6?pulse>=previous:pulse<=previous);
            if(i==6)CHECK(pulse>=.72f && pulse==strike.strength);
            previous=pulse;
        }
        last=t;
        ++total;
    }
    CHECK(total>=18 && total<=35);
}
void mask() {
    using namespace mist;
    Mask m;
    m.clear();
    auto lit=[&]{return std::count(m.pixels.begin(),m.pixels.end(),255);};
    m.triangle({-30,-100},{-50,153},{123,-5});
    CHECK(lit()>0 && lit()<Mask::width*Mask::height);
    m.clear();
    m.triangle({2,3},{9,11},{9,3});
    m.triangle({2,11},{2,3},{9,11});
    CHECK(lit()==7*8);
    m.triangle({9,3},{2,3},{9,11}); // overlapping armour
    m.triangle({8,9},{0,9},{9,9}); // edge on
    CHECK(lit()==7*8);
    Projector light{{-2,.31f,1},{0,1},1,1,1.5f};
    for(float z:{0.f,1.f,7.f})
        CHECK(dist(light.project(light.at(.5f,-.5f,z)),{.75f*Mask::width,.25f*Mask::height})<.001f);
    CHECK(light.at(1,1,6).z-light.at(-1,1,6).z==8);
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
    const auto strike=storm::latest(g.round,district,35*60);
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
        }
    }
    CHECK(sounds==1);
}
}
int main() {
    mask();
    for(int d=0;d<districtCount;d++) {
        occlusion(d);
        authority(d);
        for(int r:{1,17,261})schedule(r,d);
    }
}
