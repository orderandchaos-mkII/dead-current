// Check the actual raid collision after packing. Count open space where
// people can walk, excluding roofs and the unreachable side of the quay.
#include "game.hpp"
#include <cstdio>

namespace {
using namespace dc;

struct Exposure {
    int samples=0, exposed=0, isolated=0, pairs=0, views=0;

    void count(bool bare,bool remote,int tested,int visible) {
        ++samples;
        exposed+=bare;
        isolated+=remote;
        pairs+=tested;
        views+=visible;
    }

    bool check(const char *name,int minSamples,int maxViewPercent) const {
        if(samples<minSamples || pairs<samples) {
            std::fprintf(stderr,"%s has too few accessible samples (%d) or sightlines (%d)\n",name,samples,pairs);
            return false;
        }
        std::printf("%s  %d samples  %.2f%% beyond 8 m  %.2f%% beyond 12 m  %.2f%% open at 32 m\n",
                    name,samples,100.*exposed/samples,100.*isolated/samples,100.*views/pairs);
        // Allow an occasional long crossing. A whole open yard or the
        // loss of street parking must fail even if the other maps improve.
        return exposed*10<=samples && isolated*100<=samples*2 && views*100<=pairs*maxViewPercent;
    }
};

bool stops(Vec p,Vec delta,WorldState bits) {
    float y=elevation(p,bits)+1.1f;
    Ray ray{p,p+delta,y,y};
    bool hit=false;
    spatial(bits).visitSolids(p,p+delta,[&](const Block &b){
        float lo,hi;
        if(!hit && !b.penetrable() && ray.intersectWorld(b,bits,lo,hi))hit=true;
    },false); // Ignore foliage and trunks.
    return hit;
}

bool cover(Vec p,WorldState bits,float radius) {
    // Three parallel rays across a torso. A lamp post on its own won't do.
    for(int i=0;i<24;++i) {
        const float a=i*pi/12;
        const Vec delta=front(a)*radius, side=right(a)*.32f;
        if(stops(p,delta,bits) && stops(p+side,delta,bits) && stops(p-side,delta,bits))return true;
    }
    return false;
}

bool audit(uint8_t district) {
    const WorldState bits{0x3fff,district}; // Open all the shutters.
    const auto &map=trial::layout(district);
    std::printf("%s\n",world(bits).name);
    // Flood from every insertion on a 50 cm grid aligned to world zero.
    // The bank itself is blocked, but the water behind it can look empty.
    float x0=0,x1=0,z0=0,z1=0;
    for(const auto &edge:map.perimeter)for(Vec p:{edge.a,edge.b}) {
        x0=std::min(x0,std::floor(p.x)); x1=std::max(x1,std::ceil(p.x));
        z0=std::min(z0,std::floor(p.z)); z1=std::max(z1,std::ceil(p.z));
    }
    int stride=int(x1-x0)*2+1;
    vector<unsigned char> reached(stride*(int(z1-z0)*2+1));
    auto inBounds=[&](Vec p){return p.x>x0 && p.x<x1 && p.z>z0 && p.z<z1;};
    auto cell=[&](Vec p){return int(std::round((p.z-z0)*2))*stride+int(std::round((p.x-x0)*2));};
    vector<Vec> queue;
    auto push=[&](Vec p) {
        if(!inBounds(p))return;
        auto &state=reached[cell(p)];
        if(state)return;
        state=1;
        if(blocked(p,bits)||elevation(p,bits)<-.6f)return;
        state=2;
        queue.push_back(p);
    };
    for(Vec p:map.spawns)push({std::round(p.x*2)*.5f,std::round(p.z*2)*.5f});
    for(size_t i=0;i<queue.size();++i)
        for(Vec d:{Vec{.5,0},Vec{-.5,0},Vec{0,.5},Vec{0,-.5}})push(queue[i]+d);

    auto outside=[&](Vec p){
        return inBounds(p) && reached[cell(p)]==2 && !trial::roof(p,district);
    };
    Exposure all,street;
    for(float z=std::ceil(z0*.5f)*2;z<z1;z+=2)for(float x=std::ceil(x0*.5f)*2;x<x1;x+=2) {
        Vec p{x,z};
        if(!outside(p))continue;
        bool bare=!cover(p,bits,8), remote=bare && !cover(p,bits,12);
        int pairs=0,seen=0;
        // Sample one half-circle to avoid counting both ends of a view.
        for(int j=0;j<8;++j) {
            Vec q=p+front(pi*j/8)*32;
            if(!outside(q) || blocked(q,bits))continue;
            ++pairs;
            seen+=clear(p,q,bits);
        }
        all.count(bare,remote,pairs,seen);
        // Entirely paved districts still need the narrower carriageway audit.
        if(pathSurface(p,bits)==Road)street.count(bare,remote,pairs,seen);
    }
    bool openAir=all.check("Outdoors",14000,42);
    // A kerb full of low shells can pass the outdoor average yet leave
    // whole streets bare at crouch height. Also keep some longer shots
    // between cover, so a wall across every road cannot pass this check.
    if(!street.check("Carriageway",1400,46) || !openAir)return false;
    if(street.exposed*100>street.samples*6 || street.isolated*100>street.samples
       || street.views*5<street.pairs) {
        std::fprintf(stderr,"%s lost road cover or its longer sightlines\n",world(bits).name);
        return false;
    }
    return true;
}
}

int main() {
    bool pass=true;
    for(int i=0;i<dc::districtCount;++i)pass&=audit(uint8_t(i));
    return pass?0:1;
}
