#pragma once
#include "district-cull.hpp"
#include "asset_error.hpp"

namespace dc {
// DCI1 follows the surface image. Keep the CPU placement and the GPU
// transform together. Loot rays, geometry tests and shadows must all see
// the very same model, including props outside the current view.
struct DistrictInstances {
    using Box=DistrictRanges::Box;
    struct Vertex {
        V3 pos;
        int16_t normal[3];
        uint8_t rgb[3], material, crease, finish;
    };
    struct Transform {
        V3 at;
        float scale,sine,cosine,grade,room;
        V3 point(V3 local) const {
            const auto p=local*scale;
            const auto snap=[](float a){return std::round(a*512.f)/512.f;};
            return {snap(at.x+p.x*cosine+p.z*sine),snap(at.y+p.y),snap(at.z-p.x*sine+p.z*cosine)};
        }
    };
    static_assert(sizeof(Vertex)==24 && sizeof(Transform)==32);
    struct Copy {Transform transform;Box box;};
    struct Model {int first,count;std::vector<Copy> copies;};
    std::vector<Model> models;
    // Plants are soft sight cover. Never insert their faces into the hard
    // collision, loot-ray or room-occluder lists. Index the whole district
    // once, including the growth behind the camera.
    struct Patch {int first,count;Box box;};
    struct Plant : Model {
        uint8_t material;
        std::vector<Patch> patches;
        void index() {
            auto cell=[](const Copy &c){
                const auto p=c.transform.at;
                return int((p.x+512)/16)+64*int((p.z+512)/16);
            };
            std::sort(copies.begin(),copies.end(),[&](const Copy &a,const Copy &b){return cell(a)<cell(b);});
            for(int i=0;i<int(copies.size());) {
                const int begin=i,key=cell(copies[i]);
                V3 lo{512,512,512},hi{-512,-512,-512};
                do {
                    const auto &b=copies[i++].box;
                    const V3 a=b.centre-b.half,z=b.centre+b.half;
                    lo={std::min(lo.x,a.x),std::min(lo.y,a.y),std::min(lo.z,a.z)};
                    hi={std::max(hi.x,z.x),std::max(hi.y,z.y),std::max(hi.z,z.z)};
                } while(i<int(copies.size()) && cell(copies[i])==key);
                patches.push_back({begin,i-begin,{(lo+hi)*.5f,(hi-lo)*.5f+V3{.01f,.01f,.01f}}});
            }
        }
    };
    std::vector<Plant> plants;
    uint32_t vertexCount=0,copyCount=0;

    static bool marked(const uint8_t *sky) {
        return !std::memcmp(sky+13,"DCI",3) || !std::memcmp(sky+13,"DCP",3);
    }
    template<class Read,class Triangle>
    std::vector<Vertex> read(const Read &bytes,const Triangle &triangle) {
        uint32_t head[4];
        bytes(head,sizeof head);
        if(std::memcmp(head,"DCI1",4) || head[1]>4096 || head[2]>3000000 || head[3]>131072)
            assetError("Invalid district models");
        vertexCount=head[2];copyCount=head[3];
        models.clear();plants.clear();
        std::vector<Vertex> vertices(vertexCount);
        uint32_t first=0,copies=0;
        uint64_t expanded=0;
        for(uint32_t i=0;i<head[1];i++) {
            uint32_t n[2];bytes(n,sizeof n);
            expanded+=uint64_t(n[0])*n[1];
            if(!n[0] || n[0]%3 || !n[1] || n[0]>vertexCount-first || n[1]>copyCount-copies || expanded>20000000)
                assetError("Invalid district model range");
            auto *local=vertices.data()+first;
            bytes(local,n[0]*sizeof(Vertex));
            const auto material=local->material;
            const bool rooted=material>=154 && material<=158;
            float radius=0,top=0,bottom=0;
            if(rooted) {
                // Compute one yaw-independent envelope per source mesh. The
                // extra radius covers the strongest gust in scene.vert.
                for(uint32_t k=0;k<n[0];++k) {
                    const V3 p=local[k].pos;
                    if(!(local[k].material==material && std::abs(p.x)<4 && std::abs(p.z)<4 && std::abs(p.y)<5))
                        assetError("Invalid plant mesh");
                    radius=std::max(radius,std::hypot(p.x,p.z));
                    top=std::max(top,p.y);bottom=std::min(bottom,p.y);
                }
                plants.push_back({{int(first),int(n[0]),{}},material,{}});
            } else models.push_back({int(first),int(n[0]),{}});
            auto &placements=rooted?plants.back().copies:models.back().copies;
            placements.reserve(n[1]);
            for(uint32_t j=0;j<n[1];j++) {
                Transform t;bytes(&t,sizeof t);
                if(!(t.scale>0 && t.scale<=32 && std::abs(t.sine*t.sine+t.cosine*t.cosine-1)<.001f &&
                     t.grade>=0 && t.grade<=255 && t.room>=-1 && t.room<65536 && t.room==float(int(t.room))))
                    assetError("Invalid district transform");
                if(rooted) {
                    if(!(std::abs(t.at.x)<490 && std::abs(t.at.z)<490 && std::abs(t.at.y)<50 &&
                         t.room==-1 && t.grade<=1 && t.scale<=2))
                        assetError("Invalid plant root");
                    const float r=radius*t.scale+(material==158?.01f:.36f);
                    const float low=std::min(-.15f,bottom*t.scale);
                    placements.push_back({t,{t.at+V3{0,(top*t.scale+low)*.5f,0},
                                             {r,(top*t.scale-low)*.5f+.01f,r}}});
                    continue;
                }
                V3 lo{512,512,512},hi{-512,-512,-512};
                for(uint32_t k=0;k<n[0];k+=3) {
                    std::array<V3,3> points;
                    for(int u=0;u<3;u++) {
                        const auto p=points[u]=t.point(local[k+u].pos);
                        if(!(std::abs(p.x)<500 && std::abs(p.z)<500 && std::abs(p.y)<64))
                            assetError("Invalid prop coordinate");
                        lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
                        hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
                    }
                    triangle(points,local[k],t);
                }
                placements.push_back({t,{(lo+hi)*.5f,(hi-lo)*.5f+V3{.02f,.02f,.02f}}});
            }
            if(rooted)plants.back().index();
            first+=n[0];copies+=n[1];
        }
        if(first!=vertexCount || copies!=copyCount)assetError("Incomplete district models");
        return vertices;
    }
};
} // namespace dc
