// Project the inked boughs into the same sunlight as the raid. Bake once
// when the packed district changes, without an extra mesh decode at launch.
#include "../../src/daylight.hpp"
#include "../../src/extent.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>
#include <zlib.h>

namespace {
using namespace dc;
constexpr int side=mapSize::surface;
struct Point {
    float x,z;
    Point operator-(Point b)const{return {x-b.x,z-b.z};}
};
struct Cell {float first,count,x,z,radius,level;};
struct Vertex {
    int16_t x,y,z;
    uint8_t paint[6],material,rest[3];
    Point project(const Cell &cell) const {
        constexpr float scale=side/(2.f*mapSize::half),origin=(side-1)*.5f;
        return {(cell.x+(x-y*daylight::slopeX)/mapSize::localUnits)*scale+origin,
                (cell.z+(z-y*daylight::slopeZ)/mapSize::localUnits)*scale+origin};
    }
};
static_assert(sizeof(Cell)==24 && sizeof(Vertex)==16);

float cross(Point a,Point b){return a.x*b.z-a.z*b.x;}
void cover(std::vector<uint8_t> &image,Point a,Point b,Point c) {
    const float area=cross(b-a,c-a);
    if(std::abs(area)<.0001f)return;
    const int left=std::max(0,int(std::ceil(std::min({a.x,b.x,c.x}))));
    const int right=std::min(side-1,int(std::floor(std::max({a.x,b.x,c.x}))));
    const int top=std::max(0,int(std::ceil(std::min({a.z,b.z,c.z}))));
    const int bottom=std::min(side-1,int(std::floor(std::max({a.z,b.z,c.z}))));
    for(int z=top;z<=bottom;++z)for(int x=left;x<=right;++x) {
        const Point q=Point{float(x),float(z)}-a;
        const float u=cross(q,c-a)/area,v=cross(b-a,q)/area;
        if(u<0 || v<0 || u+v>1)continue;
        // A single spray filters light. Several overlapping sprays darken
        // the canopy without turning the first triangle into a solid roof.
        auto &shade=image[z*side+x];
        shade+=(255-shade)/2;
    }
}

using File=std::unique_ptr<gzFile_s,decltype(&gzclose)>;
void bake(const char *input,const char *output) {
    File src(gzopen(input,"rb"),gzclose);
    auto read=[&](void *p,int n){
        if(!src || gzread(src.get(),p,n)!=n)throw std::runtime_error("Incomplete district mesh");
    };
    float head[2];read(head,sizeof head);
    if(!(head[0]>0 && head[0]<=mapSize::batches && head[0]==std::floor(head[0]) &&
         head[1]>=3 && head[1]<20000000))throw std::runtime_error("Invalid district header");
    std::vector<Cell> cells(static_cast<size_t>(head[0]));
    read(cells.data(),int(cells.size()*sizeof(Cell)));
    std::vector<uint8_t> mask(side*side);
    std::vector<Vertex> vertices;
    Vertex sky[3];read(sky,sizeof sky);
    int first=3,leaves=0;
    for(const auto &cell:cells){
        if(!(cell.first==first && cell.count>=0 && first+cell.count<=head[1] &&
             cell.count==std::floor(cell.count) && int(cell.count)%3==0 &&
             std::abs(cell.x)<=2*mapSize::half && std::abs(cell.z)<=2*mapSize::half))
            throw std::runtime_error("Invalid district cell");
        first+=int(cell.count);
        vertices.resize(int(cell.count));
        read(vertices.data(),int(vertices.size()*sizeof(Vertex)));
        if(cell.level!=0)continue;
        for(size_t i=0;i<vertices.size();i+=3)if(vertices[i].material==148) {
            cover(mask,vertices[i].project(cell),vertices[i+1].project(cell),vertices[i+2].project(cell));
            ++leaves;
        }
    }
    if(first!=head[1] || !leaves)throw std::runtime_error("Missing Blackpine boughs");
    File dst(gzopen(output,"wb9"),gzclose);
    if(!dst || gzwrite(dst.get(),mask.data(),int(mask.size()))!=int(mask.size()) ||
       gzclose(dst.release())!=Z_OK)throw std::runtime_error("Could not save the canopy map");
    std::cout<<"Blackpine canopy: "<<leaves<<" triangles on "<<side<<" x "<<side<<" texels\n";
}
}

int main(int argc,char **argv) try {
    if(argc!=3)throw std::runtime_error("Usage: dc-canopy blackpine.bin.gz blackpine-canopy.bin.gz");
    bake(argv[1],argv[2]);
    return 0;
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
