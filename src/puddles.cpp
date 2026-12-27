#include "puddles.hpp"
#include "acoustic-space.hpp"

namespace dc::rainfall {
namespace {
unsigned hash(unsigned x) {
    x=(x^(x>>16))*0x7feb352du;
    x=(x^(x>>15))*0x846ca68bu;
    return x^(x>>16);
}
vector<uint8_t> makeBasins(int district) {
    WorldState bits{0,uint8_t(district)};
    const auto &d=world(bits);
    vector<uint8_t> mask(side*side);
    unsigned key=0x3bf9a161u+unsigned(district);
    auto random=[&](){return (hash(++key)&65535u)/65536.f;};
    auto stain=[&](Vec p,Vec along,float length,float width,float high) {
        for (auto start:d.spawns)if(dist(p,start)<5.3f)return;
        const int cx=int((p.x+mapSize::half)/cell), cz=int((p.z+mapSize::half)/cell);
        const int extent=int(std::max(length,width)/cell)+2;
        for(int z=cz-extent;z<=cz+extent;++z)for(int x=cx-extent;x<=cx+extent;++x) {
            if (x<1 || x>=side-1 || z<1 || z>=side-1)continue;
            const Vec sample{(x+.5f)*cell-mapSize::half,(z+.5f)*cell-mapSize::half};
            const Vec delta=sample-p;
            const float u=(delta.x*along.x+delta.z*along.z)/length;
            const float v=(delta.x*along.z-delta.z*along.x)/width;
            const int i=z*side+x;
            const float rough=(int(hash(i)&255u)-128)*.00117f;
            const float level=high-.61f*(u*u+v*v)+rough;
            if(level<=0 || level*255<=mask[i])continue;
            mask[i]=uint8_t(std::min(255.f,level*255));
        }
    };
    // Shallow hollows and their smaller, connected lobes. No random draws
    // from the raid stream, no per-frame generation and no extra geometry.
    const int east=int(mapSize::widthLimit(district)/6),north=int(mapSize::depthLimit(district)/6);
    for(int j=-north;j<=north;++j)for(int i=-east;i<=east;++i) {
        const float px=(random()-.5f)*4, pz=(random()-.5f)*4;
        const Vec p{i*6.f+px,j*6.f+pz};
        const Vec f=front(random()*pi);
        const float length=1.5f+random()*1.57f, width=.78f+.76f*random(), high=.44f+.62f*random();
        stain(p,f,length,width,high);
        stain(p+f*(length*.71f)+Vec{f.z,-f.x}*(width*.37f),f,width*.94f,width*.86f,high*.89f);
    }
    // Longer ruts beside the crown of a lane. Alternate sides to leave a
    // dry line to walk, including on the approaches to narrow crossings.
    for(const auto &path:d.paths) {
        if(path.kind==3)continue;
        const Vec delta=Vec{path.endX,path.endZ}-path;
        const float span=delta.len();
        if(span<2)continue;
        const Vec f=delta*(1/span);
        for(float n=1.1f+random()*4;n<span;n+=6+random()*5) {
            const float sideSign=random()>.5f?1.f:-1.f;
            const float gutter=sideSign*path.r*(.28f+.39f*random());
            const Vec at=path+f*n+Vec{f.z,-f.x}*gutter;
            const float length=1.77f+random()*1.6f, width=.8f+.59f*random();
            stain(at,f,length,width,.64f+.44f*random());
        }
    }
    // Exclude roofs and timber, and keep puddles off steep slopes. Shrink
    // against edges before filtering to avoid a wet seam indoors.
    for(int i=0;i<side*side;++i)if(mask[i]) {
        const Vec p{(i%side+.5f)*cell-mapSize::half,(i/side+.5f)*cell-mapSize::half};
        if (!inDistrict(p,.35f,bits.district) || sheltered(p,bits) || ground(p,bits)==Timber) {
            mask[i]=0;
            continue;
        }
        const float rise=std::abs(elevation(p+Vec{.48f,0},bits)-elevation(p-Vec{.48f,0},bits))+
                         std::abs(elevation(p+Vec{0,.48f},bits)-elevation(p-Vec{0,.48f},bits));
        mask[i]=uint8_t(mask[i]*(1-Haunting::curve((rise-.054f)/.111f)));
    }
    return mask;
}
}
namespace {
std::array<vector<uint8_t>,districtCount> basinCache;
}
const vector<uint8_t> &basins(int district) {
    auto &mask=basinCache[district];
    if(mask.empty())mask=makeBasins(district);
    return mask;
}
void reset(int district) {
    if(unsigned(district)<districtCount)basinCache[district].clear();
}
int roomRoof(Vec p,WorldState bits) {
    const int id=acoustic::roomAt(p,bits);
    if(id<0)return canopyCode;
    const auto &space=acoustic::plan(bits).spaces[id];
    float top=elevation(space.centre,bits)+space.height;
#ifdef DC_FULL_DISTRICTS
    const auto &building=trial::layout(bits.district).interiors[id];
    if(!building.finishes.empty())
        top+=building.story*(building.upper.size()/building.finishes.size());
#endif
    return clamp(roofZero+int(std::round(top*4)),canopyCode+1,255);
}

// Interleave the basin field with the shelter footprint once at district load.
// A room viewed from a doorway stays sheltered even if the camera is outside.
vector<uint8_t> weatherMap(int district) {
    const auto &depth=basins(district);
    WorldState bits{0,uint8_t(district)};
    vector<uint8_t> out(2*depth.size());
    for(size_t i=0;i<depth.size();++i)out[i*2]=depth[i];
    auto roof=[&](Vec center,float w,float d,float s=1.f,float c=0.f) {
        auto index=[](float x){return clamp(int((x+mapSize::half)/cell),0,side-1);};
        float dx=(std::abs(s)*w+std::abs(c)*d)*.5f,dz=(std::abs(c)*w+std::abs(s)*d)*.5f;
        int x0=index(center.x-dx),x1=index(center.x+dx);
        int z0=index(center.z-dz),z1=index(center.z+dz);
        for(int z=z0;z<=z1;++z)for(int x=x0;x<=x1;++x){
            float u=(x+.5f)*cell-mapSize::half-center.x,v=(z+.5f)*cell-mapSize::half-center.z;
            if(std::abs(u*s-v*c)<w*.5f && std::abs(u*c+v*s)<d*.5f)
                out[2*(x+side*z)+1]=uint8_t(roomRoof({(x+.5f)*cell-mapSize::half,
                                                       (z+.5f)*cell-mapSize::half},bits));
        }
    };
    for(auto &r:world({0,uint8_t(district)}).rooms)roof(r,r.w,r.d);
    if(!district)roof(kioskArea,kioskArea.w,kioskArea.d);
#ifdef DC_FULL_DISTRICTS
    for(auto &r:trial::layout(district).cover)roof(r,r.w,r.d,r.s,r.c);
#else
    if(!district)roof(canopy,canopy.w,canopy.d);
#endif
    return out;
}
float depth(Vec p,int district) {
    if(!(std::abs(p.x)<mapSize::half-1 && std::abs(p.z)<mapSize::half-1))return 0;
    const auto &mask=basins(district);
    const float x=p.x/cell+side*.5f-.5f,z=p.z/cell+side*.5f-.5f;
    const int u=int(x), v=int(z), i=u+v*side;
    auto row=[&](int k){return mask[k]+(mask[k+1]-mask[k])*(x-u);};
    return (row(i)*(1-(z-v))+row(i+side)*(z-v))/255.f;
}
} // namespace dc::rainfall
