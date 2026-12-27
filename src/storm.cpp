#include "storm.hpp"

namespace dc::storm {
namespace {
// The same seed always describes the same stretch of the raid. Keep choices
// independent so changing the lightning mix cannot move the next front.
Sky choose(uint32_t seed) {
    const unsigned roll=mix(seed+1)%100;
    if(roll<25)return Sky::Clear;
    if(roll<49)return Sky::Overcast;
    if(roll<69)return Sky::Rain;
    if(roll<86)return Sky::Rubine;
    if(roll<95)return Sky::Glass;
    return Sky::Aurora;
}

bool wet(Sky sky) {
    return sky==Sky::Rain || sky==Sky::Rubine || sky==Sky::Glass;
}

Cell passage(Sky from,Sky sky,uint32_t route,uint32_t seed,int start) {
    // Most conditions hold for 5–10 minutes. A shower can blow through
    // in two, and sometimes a front is already nearby on deployment.
    const auto duration=mix(seed+2),pace=mix(seed+3);
    int ticks=300*60+int(duration%(300*60+1));
    if(wet(sky) && mix(seed+4)%3==0)
        ticks=120*60+int(duration%(180*60));
    if(!start && !wet(sky) && mix(seed+5)%5==0)
        ticks=15*60+int(duration%(285*60));
    // Let short showers reach full strength before they start clearing.
    const float seconds=pace%3==0 ? 9+(pace>>8)%16 :
                        pace%3==1 ? 25+(pace>>8)%43 : 68+(pace>>8)%58;
    return {from,sky,route,seed,start,start+ticks,start?std::min(seconds,ticks*tick-60):0};
}

struct Climate {
    float cover,rain,water,wind;
};
Climate climate(Sky sky) {
    switch(sky) {
    case Sky::Clear:    return {0,0,.12f,.12f};
    case Sky::Overcast: return {.82f,0,.12f,.29f};
    case Sky::Rain:     return {.94f,.69f,.74f,.38f};
    case Sky::Rubine:   return {1,1,1,.69f};
    case Sky::Glass:    return {.98f,.91f,.9f,.56f};
    case Sky::Aurora:   return {.18f,0,.12f,.21f};
    }
    return {};
}

float blend(float a,float b,float t) {return a+(b-a)*t;}
float unit(uint32_t n) {return float(n>>8)*(1.f/16777216);}
float variation(uint32_t seed,float seconds,float span) {
    const float phase=seconds/span;
    const int i=int(std::floor(phase));
    return blend(unit(mix(seed+i)),unit(mix(seed+i+1)),Haunting::curve(phase-i));
}
// Occasionally a coherent gust pushes through the street. The pulse
// travels with the prevailing wind at 14 m/s, even in dry weather.
// Jitter its arrival within each band. The gaps leave time to settle.
float squall(uint32_t route,float seconds,float offset) {
    const uint32_t key=mix(route^0x18c77695u);
    const float period=22.f+float(key%11);
    const float time=seconds-offset/14.f+unit(key)*period;
    const int band=int(std::floor(time/period));
    const auto seed=mix(key+uint32_t(band));
    const float age=time-band*period-8.f*unit(seed);
    if(age<=0 || age>=10)return 0;
    const float strength=unit(mix(seed+1));
    const float fall=3.25f+2.4f*unit(mix(seed+2));
    return (.36f+.62f*strength*strength)*ease(0,2.87f,age)*(1-ease(fall,fall+4.15f,age));
}

// The bank starts upwind of all streets. Rain follows the cloud on the
// way in and lets up ahead of it on the way out. A wet-to-wet transition
// blends the two intensities directly, without a strip of dry pavement.
constexpr float approach=13.f, travel=40.f;
struct Ramp {
    float delay,span;
    float at(float age) const {return ease(delay,delay+span,age);}
};
Ramp shower(const Cell &c) {
    const float span=(.42f+.3f*unit(mix(c.seed+11)))*c.change;
    if(!wet(c.from) && wet(c.sky))return {c.change-span,span};
    if(wet(c.from) && !wet(c.sky))return {0,span};
    return {0,std::max(1.f,c.change)};
}
Ramp clouds(const Cell &c,Ramp rain) {
    // The shortest incoming edge has just over 2.52 s before the rain.
    // A cubic smoothstep needs at least 2.5 s to stay below one percent
    // per tick at 60 Hz. Hold its peak rate without delaying the drops.
    if(!wet(c.from) && wet(c.sky))return {0,std::min(rain.delay,std::max(2.56f,.9f*rain.delay))};
    if(wet(c.from) && !wet(c.sky))return {.66f*rain.span,c.change-.66f*rain.span};
    return {0,std::max(1.f,c.change)};
}

float bearing(uint32_t route) {return unit(mix(route+0xc6bc2797u))*2*pi;}

// Electrical activity has its own lifetime within a Rubine squall. It
// can die away minutes early or follow the rain through the outgoing edge.
int thunderUntil(const Cell &c,int onset) {
    if(mix(c.seed+7)&1)
        return onset+(c.end-onset)*int(35+mix(c.seed+8)%41)/100;
    const auto tail=shower(c.next());
    return c.end+int((approach+tail.delay+tail.span)*60);
}
StormStrike strike(const Cell &c,int frame,uint32_t key,int district) {
    const bool distant=mix(key+1)%3==0;
    const bool across=mix(key+2)%4==0;
    const float offset=(2*unit(key)-1)*(distant?.46f:1.31f);
    const float angle=bearing(c.route)+offset+(across?2.87f:0.f);
    const float radius=std::hypot(mapSize::depthLimit(district),mapSize::widthLimit(district))+
                       (distant?429.f:54.f)+float(mix(key+3)%193);
    const float strength=(distant?.72f:.89f)+.11f*unit(mix(key+4));
    return {frame,frame+int(std::round(radius*60/343)),key,front(angle)*radius,
            strength,across?Bolt::Crawler:Bolt::Fork};
}
} // namespace

Cell Cell::next() const {
    const auto s=mix(seed+0x9e3779b9u);
    auto nextSky=choose(s);
    // Dry weather may hold. Most wet spells break towards clear or
    // overcast, but steady rain can also build into a storm or follow one.
    if(wet(sky) && wet(nextSky) && (nextSky==sky || mix(s+6)%2))
        nextSky=mix(s+7)%2 ? Sky::Overcast : Sky::Clear;
    return passage(sky,nextSky,route,s,end);
}

Cell cell(WorldState bits,int now) {
    const auto route=mix(bits.weatherSeed^(0x9e3779b9u*(bits.district+1)));
    const auto sky=choose(route);
    auto c=passage(sky,sky,route,route,0);
    while(now>=c.end)c=c.next();
    return c;
}

float water(const Cell &c,int now) {
    const float a=climate(c.from).water,b=climate(c.sky).water;
    if(a==b)return a;
    auto rain=shower(c);
    float age=(now-c.start)*tick-approach;
    // Pools collect after the first drops and drain after the last ones.
    return blend(a,b,ease(rain.delay+5,rain.delay+rain.span+(b>a?17:39),age));
}

Weather sample(const Cell &c,int now,Vec p) {
    const auto a=climate(c.from),b=climate(c.sky);
    const Vec wind=front(bearing(c.route))*-1;
    const float elapsed=(now-c.start)*tick;
    const float offset=p.x*wind.x+p.z*wind.z;
    const float local=elapsed-approach-offset/travel;
    const auto rain=shower(c),cloud=clouds(c,rain);
    const float leading=(elapsed-approach-cloud.delay)*travel;
    // Fade in the distant horizon only. At street level the physical
    // front is still off the map for the first two seconds.
    const float target=blend(a.cover,b.cover,ease(0,2,elapsed));
    const float wetness=rain.at(local);
    const float sky=cloud.at(local);
    const float cover=blend(a.cover,target,sky);
    const float glass=blend(c.from==Sky::Glass,c.sky==Sky::Glass,sky);
    const float aurora=blend(c.from==Sky::Aurora,c.sky==Sky::Aurora,sky);
    const float surge=std::max(0.f,b.rain-a.rain)*ease(-2,rain.delay,local)*(1-wetness);
    // Small gusts ride through broader bands of heavier rain. Advect them
    // across streets even when the main front has passed. Both fields are
    // continuous across weather changes and independent of the waterline.
    const float t=now*tick;
    const float breeze=variation(c.route^0xb5ef8b41u,t-offset/15,5+c.route%7);
    const float swell=variation(c.route^0x6184ac1fu,t-offset/23,28+(c.route>>8)%29);
    const float gust=blend(a.wind,b.wind,sky)*(.65f+.35f*swell+.34f*breeze)+.33f*surge;
    const float drops=blend(a.rain,b.rain,wetness)*(.63f+.25f*swell+.12f*breeze);
    // Drift uses the raid clock across the join between two rainy skies.
    const float phase=unit(c.route)*2*pi;
    const float drift=4.8f*t-1.3f*std::cos(t*.63f+phase);
    const float velocity=4.8f+.819f*std::sin(t*.63f+phase);
    return {wind,leading,cloud.span*travel,a.cover,target,cover,drops,water(c,now),
            std::max(squall(c.route,t,offset),clamp(gust,0.f,1.f)),drift,velocity,glass,aurora};
}

StormStrike latest(WorldState bits,int now) {
    auto c=cell(bits,now);
    if(c.sky!=Sky::Rubine) {
        if(c.from!=Sky::Rubine)return {};
        c=cell(bits,c.start-1);
    }
    // Opening storms are already overhead. Later ones start after rain
    // reaches the centre. Never put two flashes closer than ten seconds.
    const auto rain=shower(c);
    const float charge=.34f+.42f*unit(mix(c.seed+12));
    const int onset=c.start ? c.start+int((approach+rain.delay+charge*rain.span)*60) : 0;
    const int until=thunderUntil(c,onset);
    int frame=onset+60+int(mix(c.seed+9)%(15*60));
    if(now<frame)return {};
    uint32_t key=mix(c.seed+10);
    for(;;) {
        const int gap=10*60+int(mix(key+5)%(key%5==0?53*60:25*60));
        if(frame+gap>now || frame+gap>=until)return strike(c,frame,key,bits.district);
        frame+=gap;
        key=mix(key+0x99381817u);
    }
}
} // namespace dc::storm
