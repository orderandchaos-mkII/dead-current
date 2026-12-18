#include "rooms.hpp"
#include "foley.hpp"

namespace dc {
namespace {
constexpr float speedOfSound=343.f;
float absorption(int r,WorldState bits) {
    // Approximate effective broadband absorption including props. The wood
    // and canvas in a barn eat more of the return than the tiled sluice.
    constexpr float alpha[][7]={{.29f,.30f,.36f,.27f,.44f,.34f,.31f},
                                {.177f,.26f,.41f,.24f,.484f,.38f,.44f}};
    float a=alpha[bits.district==1][r];
    for(int j:{2*r,2*r+1}) a+=.022f*bits.aperture(j);
    return a;
}
}
Echoes earlyReturns(Vec ear,float yaw,Vec source,WorldState bits,Sound sound) {
    Echoes result;
    const bool loud=sound==Sound::Pulse;
    int zone=room(ear,bits);
    if((zone<0 && !loud) || zone!=room(source,bits)) return result;
    if(dist(ear,source)>36) return result;
    const auto &map=world(bits);
    const float direct=dist(ear,source);
    // Each side contributes its strongest specular arrival, with a third
    // return reserved for the ceiling. A reflection never outruns the direct sound.
    array<Reflection,3> best{};
    auto consider=[&](Vec at,float length,float gain,float hz,bool ceiling=false) {
        if(length<direct+.58f || length>68) return;
        Vec d=at-ear;
        float angle=std::atan2(d.x,-d.z)-yaw;
        float pan=d.len()<.05f?0.f:std::sin(angle);
        int slot=ceiling?2:pan<0?0:1;
        gain/=1+.13f*length;
        if(gain<best[slot].gain || gain<.009f) return;
        if(!ceiling && (!clear(source,at,bits) || !clear(at,ear,bits))) return;
        if(std::cos(angle)<0) hz=std::min(hz,3080.f);
        best[slot]={pan,gain,hz,length/speedOfSound,at,ceiling};
    };
    for(int index=0;index<int(map.rooms.size());index++) {
        if(zone>=0 && zone!=index) continue;
        const auto &r=map.rooms[index];
        if(zone<0 && (dist(ear,r)>49 || dist(source,r)>49)) continue;
        const float a=absorption(index,bits);
        float gain=(zone>=0?.53f:.405f)*(1-a);
        float cutoff=6350.f-5300*a;
        if(zone>=0) {
            float y=(sound==Sound::Step || sound==Sound::Scrape) ? .13f : 1.38f;
            float path=std::hypot(2*r.h-y-1.55f,direct);
            if(clear(source,ear,bits)) consider(source,path,.64f*gain,cutoff*.81f,true);
        }
        // Mirror the source at the four finite planes. Offset to the
        // listener side of the wall thickness before checking the two legs.
        for(int wall=0;wall<4;wall++) {
            bool x=wall<2;
            float side=(wall&1)?1.f:-1.f;
            float plane=(x?r.x:r.z)+side*(.5f*(x?r.w:r.d)+(zone<0?.51f:-.51f));
            float toEar=(x?ear.x:ear.z)-plane;
            float toSource=(x?source.x:source.z)-plane;
            if(toEar*toSource<=0 || (zone<0 && toEar*side<0)) continue;
            float t=toEar/(toEar+toSource);
            Vec bounce=ear+(source-ear)*t;
            if(x) bounce.x=plane; else bounce.z=plane;
            if(std::abs(x?bounce.z-r.z:bounce.x-r.x)>(x?r.d:r.w)*.5f-.17f) continue;
            bool hole=false;
            for(int j:{2*index,2*index+1}){
                const auto &door=map.doors[j];
                auto delta=bounce-door;
                if(door.crosswise)std::swap(delta.x,delta.z);
                if(bits.aperture(j)>.03f && std::abs(delta.x)<.5f*door.width*bits.aperture(j) &&
                   std::abs(delta.z)<.65f) hole=true;
            }
            if(hole) continue;
            consider(bounce,dist(ear,bounce)+dist(source,bounce),gain,cutoff);
        }
    }
    for(const auto &e:best) if(e.gain>0) result.echo[result.count++]=e;
    return result;
}

void RoomTail::select(Vec ear,WorldState bits) {
    int zone=shelterRoom(ear,bits);
    if(zone<0 && underCanopy(ear,bits)) zone=-2;
    int code=zone+int(bits.district)*16;
    if(zone>=0 && zone<int(world(bits).rooms.size())) {
        if(bits.aperture(2*zone)>.5f) code+=32;
        if(bits.aperture(2*zone+1)>.5f) code+=64;
    }
    if(lastZone==code) return;
    lastZone=code;
    if(zone<0) configure(zone==-2?.49f:.34f,zone==-2?3750.f:2200.f);
    else if(zone>=int(world(bits).rooms.size())) configure(.51f,3860);
    else {
        const auto &r=world(bits).rooms[zone];
        float volume=r.w*r.d*r.h, surface=2*(r.w*r.d+r.w*r.h+r.d*r.h);
        float a=absorption(zone,bits);
        configure(clamp(.161f*volume/(surface*a),.48f,1.75f),5550.f-6420.f*a);
    }
}
void RoomTail::configure(float seconds,float cutoff) {
    bool cold=rt60==0;
    rt60=seconds;
    targetDamping=1-std::exp(-2*pi*cutoff/foley::rate);
    for(int j=0;j<4;j++) target[j]=std::pow(.001f,length[j]/(foley::rate*rt60));
    if(cold) {coefficient=target;damping=targetDamping;}
}
array<float,2> RoomTail::Tank::tick(float x,const array<float,4> &gain,float damping) {
    if(std::abs(x)>1.e-8f) active=foley::rate*3;
    if(active==0) return {};
    --active;
    // A small allpass before the four unequal delays softens repeated
    // impulses without changing total energy.
    float shaped=spread[tap]-.61f*x;
    spread[tap]=x+.61f*shaped;
    if(++tap==int(spread.size())) tap=0;
    array<float,4> y;
    for(int k=0;k<4;k++) {
        float raw=delay[k][cursor[k]];
        low[k]+=damping*(raw-low[k]);
        if(std::abs(low[k])<1.e-16f) low[k]=0;
        y[k]=low[k]*gain[k];
    }
    // Orthogonal Hadamard feedback. Each line has a loss proportional
    // to its actual length for the same low-frequency 60 dB decay time.
    float a=y[0]+y[1],b=y[0]-y[1],c=y[2]+y[3],d=y[2]-y[3];
    array<float,4> input={a+c+shaped,b+d-shaped,a-c-shaped,b-d+shaped};
    for(int k=0;k<4;k++) {
        delay[k][cursor[k]]=.5f*input[k];
        if(++cursor[k]==length[k]) cursor[k]=0;
    }
    return {.68f*(low[0]+low[2]-low[1]),.68f*(low[1]+low[2]-low[3])};
}
array<float,2> RoomTail::render(const array<float,Buses> &input,const array<float,Buses> &volume) {
    for(int k=0;k<4;k++) coefficient[k]+=.00075f*(target[k]-coefficient[k]);
    damping+=.00075f*(targetDamping-damping);
    array<float,2> output{};
    for(int k=0;k<Buses;k++) {
        auto v=tank[k].tick(input[k],coefficient,damping);
        output[0]+=volume[k]*v[0];output[1]+=volume[k]*v[1];
    }
    return output;
}
} // namespace dc
