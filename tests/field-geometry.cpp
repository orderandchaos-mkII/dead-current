// Check the final, compressed game meshes. Walkability alone cannot catch
// a visual barrier contributed after collision and navigation were baked.
#include "game.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <zlib.h>

namespace {
using namespace dc;
struct P {
    float x,y,z;
    P operator-(P b)const{return{x-b.x,y-b.y,z-b.z};}
    float dot(P b)const{return x*b.x+y*b.y+z*b.z;}
    P cross(P b)const{return{y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
};
struct Packed{int16_t x,y,z;uint8_t colour[3];int8_t normal[3];uint8_t material,extra[3];};
static_assert(sizeof(Packed)==16);
struct Sight {
    string name;
    P at,dir;
    float depth=1;
    int material=0;
    void test(P a,P ab,P ac,int mat){
        P h=dir.cross(ac);
        float det=ab.dot(h);
        if(std::abs(det)<1e-7f)return;
        P s=at-a;
        float u=s.dot(h)/det;
        if(u<0 || u>1)return;
        P q=s.cross(ab);
        float v=dir.dot(q)/det;
        if(v<0 || u+v>1)return;
        float t=ac.dot(q)/det;
        if(t>0 && t<depth){depth=t;material=mat;}
    }
};
struct MeshInspection {
    static constexpr int side=128;
    vector<vector<int>> cells=vector<vector<int>>(side*side);
    vector<Sight> rays;
    static int cell(float s){return clamp(int((s+256)*.25f),0,side-1);}
    template<typename F>void visit(P a,P b,P c,F fn){
        const int x0=cell(std::min({a.x,b.x,c.x})),x1=cell(std::max({a.x,b.x,c.x}));
        const int z0=cell(std::min({a.z,b.z,c.z})),z1=cell(std::max({a.z,b.z,c.z}));
        for(int z=z0;z<=z1;z++)for(int x=x0;x<=x1;x++)fn(cells[x+side*z]);
    }
    explicit MeshInspection(int area) {
        WorldState bits(0x3fff,area);
        const auto &m=trial::layout(area);
        auto lane=[&](string name,Vec from,Vec to,float offset){
            const auto d=to-from;
            const Vec lateral=Vec{-d.z,d.x}*(offset/d.len());
            for(float height:{1.05f,1.56f}) for(int j=-1;j<=1;j++) {
                const Vec u=from+lateral*j,v=to+lateral*j;
                P a{u.x,elevation(u,bits)+height,u.z},b{v.x,elevation(v,bits)+height,v.z};
                visit(a,b,a,[&](auto &group){group.push_back(int(rays.size()));});
                rays.push_back({name,a,b-a});
            }
        };
        for(int i=0;i<4;i++){
            auto &e=m.exits.at(i);
            lane(e.name,e+Vec{0,e.z<0?6.5f:-6.5f},e,.65f);
        }
        for(int i=0;i<clients;i++)
            lane("entry "+std::to_string(i),m.spawns.at(i),m.approaches.at(i),.26f);
        int n=0;
        for(const auto&t:m.thresholds)
            lane("door "+std::to_string(n++),t.at+t.out*.86f,t.at-t.out*.86f,.28f);
    }
    void scan(const string &path) {
        std::unique_ptr<gzFile_s,decltype(&gzclose)> data(gzopen(path.c_str(),"rb"),gzclose);
        auto read=[&](void *a,unsigned bytes){
            if(!data || gzread(data.get(),a,bytes)!=int(bytes))throw std::runtime_error("Short district mesh "+path);
        };
        float header[2];
        read(header,sizeof header);
        if(!(header[0]>0 && header[0]<=4096 && header[1]>3 && header[1]<=16777216))
            throw std::runtime_error("Bad mesh header");
        vector<float> batches(int(header[0])*6);
        read(batches.data(),unsigned(batches.size()*4));
        vector<Packed> part(3*8192);
        read(part.data(),3*sizeof(Packed));
        int cursor=3;
        for(size_t j=0;j<batches.size();j+=6){
            auto b=batches.data()+j;
            if(b[0]!=cursor || !(b[1]>0 && b[1]<=header[1]-cursor) || int(b[1])%3)
                throw std::runtime_error("Bad batch");
            auto point=[&](Packed v){
                return P{v.x/float(mapSize::localUnits)+b[2],v.y/float(mapSize::localUnits),v.z/float(mapSize::localUnits)+b[3]};
            };
            for(int left=int(b[1]);left>0;){
                int count=std::min(left,int(part.size()));
                read(part.data(),count*sizeof(Packed));
                cursor+=count;left-=count;
                if(b[5]==2 || b[5]==4)continue; // far proxy and animated boots
                for(int i=0;i<count;i+=3) {
                    P a=point(part[i]),u=point(part[i+1]),v=point(part[i+2]);
                    P ab=u-a,ac=v-a;
                    visit(a,u,v,[&](auto &group){
                        for(int k:group)rays[k].test(a,ab,ac,part[i].material);
                    });
                }
            }
        }
        if(cursor!=header[1])throw std::runtime_error("Incomplete mesh");
    }
    int report(const string &map) const {
        int bad=0;
        for(const auto &r:rays)if(r.depth<1 && ++bad<=10)
            std::cerr<<map<<" / "<<r.name<<" obstructed by material "<<r.material
                     <<" at "<<r.at.x+r.depth*r.dir.x<<", "<<r.at.z+r.depth*r.dir.z<<"\n";
        std::cout<<map<<" / "<<rays.size()<<" rendered sightlines, "<<bad<<" obstructions\n";
        return bad;
    }
};
}
int main(int argc,char **argv)try {
    if(argc!=2)return 1;
    int errors=0,i=0;
    for(std::string name:{"switchyard","breakwater","meridian"}){
        MeshInspection s(i++);
        s.scan(argv[1]+name+".bin.gz");
        errors+=s.report(name);
    }
    return errors?1:0;
} catch(const std::exception &e){
    std::cerr<<e.what()<<"\n";
    return 1;
}
