#include "acoustic-space.hpp"
#include "foley.hpp"

namespace dc {
namespace acoustic {
Plan::Plan(WorldState bits) {
#ifdef DC_FULL_DISTRICTS
    auto &m=trial::layout(bits.district);
    for(auto &t:m.thresholds)portals.push_back({t.at,t.width,t.gate,t.out});
    for(auto &h:m.interiors) {
        int paired=-1;
        for(int i=0;i<h.doors;i++) {
            int gate=portals[h.first+i].gate;
            if(gate>=0 && gate<WorldState::gates)paired=gate/2;
        }
        // Shelter rectangles include a 35 cm transition at the entrance.
        // Reflect from the physical shell, clear of its inner lining.
        spaces.push_back({h.centre,{{h.s,-h.c},{h.c,h.s}},{h.w-.35f,h.d-.35f},h.ceiling,h.first,h.doors,paired});
    }
#else
    const auto &d=world(bits);
    for(int i=0;i<int(d.doors.size());i++)portals.push_back({d.doors[i],d.doors[i].width,i});
    for(int i=0;i<int(d.rooms.size());i++) {
        auto &r=d.rooms[i];
        spaces.push_back({r,{{1,0},{0,1}},{r.w*.5f,r.d*.5f},r.h,2*i,2,i});
    }
    if(!bits.district) {
        auto &r=kioskArea;
        spaces.push_back({r,{{1,0},{0,1}},{r.w*.5f,r.d*.5f},r.h,int(portals.size()),3,-1});
        for(Vec p:kioskOpenings)portals.push_back({p,2.f,-1});
    }
#endif
    for(int i=0;i<int(spaces.size());i++) {
        auto &r=spaces[i];
        float span=std::hypot(r.radius[0],r.radius[1]);
        for(int z=cell(r.centre.z-span);z<=cell(r.centre.z+span);z++)
            for(int x=cell(r.centre.x-span);x<=cell(r.centre.x+span);x++)
                nearby[z*side+x].push_back(i);
    }
}
#ifdef DC_FULL_DISTRICTS
namespace { std::array<std::unique_ptr<Plan>, districtCount> planPool; }
const Plan &plan(WorldState bits) {
    const int area = bits.district < districtCount ? bits.district : 0;
    if (!planPool[area]) planPool[area] = std::make_unique<Plan>(WorldState{0, uint8_t(area)});
    return *planPool[area];
}
void reset(int area) {
    if (area >= 0 && area < districtCount) planPool[area].reset();
}
#else
const Plan &plan(WorldState bits) {
    static const Plan maps[]{Plan({0,0}),Plan({0,1})};
    return maps[bits.district==1];
}
void reset(int) {}
#endif
int roomAt(Vec p,WorldState bits) {
    auto &m=plan(bits);
    for(int i:m.nearby[Plan::cell(p.z)*Plan::side+Plan::cell(p.x)]) {
        auto &r=m.spaces[i];
        if(std::abs(r.local(p,0))>=r.radius[0] || std::abs(r.local(p,1))>=r.radius[1])continue;
#ifdef DC_FULL_DISTRICTS
        if(!trial::layout(bits.district).interiors[i].contains(p))continue;
#endif
        return i;
    }
    return -1;
}
Floor stepFloor(Vec p,WorldState bits,Floor surface,float deck) {
#ifdef DC_FULL_DISTRICTS
    for(const auto *s:spatial(bits).get(p).stairs)
        if(s->tread && s->onTread(p))return s->tread==3 ? Metal : s->tread==55 ? Road : Timber;
    const int room=roomAt(p,bits);
    if(room>=0) {
        // Material IDs from the studio's room_floor_color. Zero denotes
        // an empty grid cell or an older layout with no finish metadata.
        switch(trial::layout(bits.district).interiors[room].finish(p,deck)) {
            case 71: return Timber;
            case 11: case 13: case 55: case 81: case 85: case 86: return Road;
        }
    }
    // Older Studio snapshots carry only the bare upper slab.
    if(deck>.2f)return Road;
#else
    (void)p; (void)bits; (void)deck;
#endif
    return surface;
}
} // namespace acoustic
namespace {
constexpr float speedOfSound=343.f;
float absorption(const acoustic::Space &r,WorldState bits) {
    // Effective broadband absorption. The Exchange tile and cold stores
    // keep more of the early return than soft goods and stocked shelves.
    constexpr float alpha[][7]={{.29f,.30f,.36f,.27f,.44f,.34f,.31f},
                                {.177f,.26f,.41f,.24f,.484f,.38f,.44f}};
    constexpr float material[][7]={
        {.31f,.22f,.25f,.35f,.34f,.32f,.29f},
        {.19f,.27f,.25f,.22f,.41f,.38f,.32f},
        {.16f,.28f,.39f,.34f,.31f,.21f,.37f},
        {.23f,.31f,.29f,.33f,.41f,.22f,.26f},
        // Blackpine control, glass, toolroom, scales, inspection, dispatch and quarters.
        {.24f,.22f,.26f,.34f,.23f,.31f,.43f},
    };
    static_assert(std::size(material)>=districtCount);
    float a=r.paired>=0 ? (mapSize::full ? material[bits.district][r.paired] : alpha[bits.district==1][r.paired]) : .33f;
    for(int j=0;j<r.count;j++)
        a+=.022f*acoustic::plan(bits).portals[r.first+j].opening(bits);
    return a;
}
}
Echoes earlyReturns(Vec ear,float yaw,Vec source,WorldState bits,Sound sound,float deck) {
    Echoes result;
    const bool loud=sound==Sound::Pulse;
    const float direct=dist(ear,source);
    if(direct>36) return result;
    int zone=acoustic::roomAt(ear,bits);
    if((zone<0 && !loud) || zone!=acoustic::roomAt(source,bits)) return result;
    const auto &map=acoustic::plan(bits);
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
        if(!ceiling && (!acoustic::audible(source,at,bits,deck,deck) || !acoustic::audible(at,ear,bits,deck,deck))) return;
        const float unshaded=hz;
        if(std::cos(angle)<0) hz=std::min(hz,3080.f);
        best[slot]={pan,gain,hz,length/speedOfSound,at,ceiling,unshaded};
    };
    const int end=zone>=0 ? zone+1 : int(map.spaces.size());
    for(int index=std::max(0,zone);index<end;index++) {
        const auto &r=map.spaces[index];
        if(zone<0 && (dist(ear,r.centre)>49 || dist(source,r.centre)>49)) continue;
        const float a=absorption(r,bits);
        float gain=(zone>=0?.53f:.405f)*(1-a);
        float cutoff=6350.f-5300*a;
        if(zone>=0) {
            float y=(sound==Sound::Step || sound==Sound::Scrape) ? .13f : 1.38f;
            float path=std::hypot(2*r.height-y-1.55f,direct);
            if(acoustic::audible(source,ear,bits,deck,deck)) consider(source,path,.64f*gain,cutoff*.81f,true);
        }
        // Mirror the source at the four finite planes. Offset to the
        // listener side of the wall thickness before checking the two legs.
        for(int wall=0;wall<4;wall++) {
            int axis=wall/2;
            float side=(wall&1)?1.f:-1.f;
            float plane=side*(r.radius[axis]+(zone<0?.51f:-.51f));
            float toEar=r.local(ear,axis)-plane;
            float toSource=r.local(source,axis)-plane;
            if(toEar*toSource<=0 || (zone<0 && toEar*side<0)) continue;
            float t=toEar/(toEar+toSource);
            Vec bounce=ear+(source-ear)*t;
            if(std::abs(r.local(bounce,1-axis))>r.radius[1-axis]-.17f) continue;
            bounce=bounce+r.axis[axis]*(plane-r.local(bounce,axis));
            bool hole=false;
            for(int j=0;j<r.count;j++){
                const auto &door=map.portals[r.first+j];
                float opening=door.opening(bits);
                if(opening>.03f && std::abs(r.local(door.at,axis)-plane)<.65f &&
                   std::abs(r.local(door.at,1-axis)-r.local(bounce,1-axis))<.5f*door.width*opening) hole=true;
            }
            if(hole) continue;
            consider(bounce,dist(ear,bounce)+dist(source,bounce),gain,cutoff);
        }
    }
    for(const auto &e:best) if(e.gain>0) result.echo[result.count++]=e;
    return result;
}

void RoomTail::select(Vec ear,WorldState bits) {
    int zone=acoustic::roomAt(ear,bits);
    if(zone<0 && underCanopy(ear,bits)) zone=-2;
    const auto &spaces=acoustic::plan(bits).spaces;
    int code=((zone+2)*districtCount+int(bits.district))*4;
    if(zone>=0 && spaces[zone].paired>=0)
        for(int i=0;i<2;i++)if(bits.aperture(2*spaces[zone].paired+i)>.5f)code+=1<<i;
    if(lastZone==code) return;
    lastZone=code;
    if(zone<0) configure(zone==-2?.49f:.34f,zone==-2?3750.f:2200.f);
    else if(!mapSize::full && spaces[zone].paired<0) configure(.51f,3860);
    else {
        const auto &r=spaces[zone];
        float w=2*r.radius[0],d=2*r.radius[1],h=r.height;
        float volume=w*d*h, surface=2*(w*d+w*h+d*h);
        float a=absorption(r,bits);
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
