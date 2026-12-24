// Node supplies stations and unit directions in survey coordinates.
// Test the same solids and 72 cm body clearance used by the running game.
#include "navigation.hpp"
#include <iostream>

using namespace dc;

namespace {
constexpr float sprint=6.4f;
constexpr float spacing=.3f;
constexpr float reach=4.f;

struct Candidate { Vec offset; float distance; };

vector<Candidate> searchOrder() {
    vector<Candidate> choices;
    constexpr int rings=int(sprint/spacing);
    for(int x=-rings;x<=rings;++x)for(int z=-rings;z<=rings;++z) {
        const Vec offset=Vec{float(x),float(z)}*spacing;
        if(offset.len()<=sprint)choices.push_back({offset,offset.len()});
    }
    std::stable_sort(choices.begin(),choices.end(),[](auto a,auto b){return a.distance<b.distance;});
    return choices;
}

// Glass, corrugated sheet and small visual obstructions don't count.
// A shot from up the street rises slightly towards the shooter's eye.
bool shield(Vec p,Vec threat,WorldState state,float height) {
    const float y=elevation(p,state)+height;
    const Ray ray{p,p+threat*reach,y,y+.11f};
    bool hit=false;
    spatial(state).visitSolids(ray.a,ray.b,[&](const Block &b) {
        if(hit || b.penetrable())return;
        float lo,hi;
        hit=ray.intersectWorld(b,state,lo,hi);
    });
    return hit;
}
}

int main(int argc,char **argv) {
    if(argc!=2)return 1;
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    const char* files[]={"switchyard","breakwater","meridian"};
    for(int d=0;d<3;++d) {
        const auto path=string(argv[1])+"/"+files[d]+".layout.bin";
        if(!trial::loadLiveLayout(d,path)){
            std::cerr<<"Cannot read "<<path<<"\n";
            return 2;
        }
    }
    const auto offsets=searchOrder();
    int id,area;
    Vec origin,axis;
    while(std::cin>>id>>area>>origin.x>>origin.z>>axis.x>>axis.z) {
        if(area<0 || area>=3 || std::abs(axis.len()-1.f)>.001f)return 3;
        const WorldState state(0,area);
        if(blocked(origin,state))continue;
        std::cout<<id;
        const Vec side{-axis.z,axis.x};
        for(float sign:{-1.f,1.f}) {
            const Vec threat=axis*sign;
            float crouched=-1,prone=-1;
            for(const auto &step:offsets) {
                const Vec p=origin+axis*step.offset.x+side*step.offset.z;
                auto protectedAt=[&](float h) {
                    return shield(p,threat,state,h)
                        && shield(p+side*.19f,threat,state,h)
                        && shield(p-side*.19f,threat,state,h)
                        && !blocked(p,state)
                        && (step.distance==0 || nav::walkable(origin,p,state));
                };
                // Include a few centimetres above the eyes for the head.
                if(prone<0 && protectedAt(.42f))prone=step.distance;
                if(crouched<0 && protectedAt(1.06f) && shield(p,threat,state,.72f))
                    crouched=step.distance;
                if(crouched>=0 && prone>=0)break;
            }
            std::cout<<" "<<crouched<<" "<<prone;
        }
        std::cout<<"\n";
    }
    return std::cin.eof()?0:4;
}
