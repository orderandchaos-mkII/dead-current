#include "render.hpp"
#include "asset_error.hpp"
#include <zlib.h>

namespace dc {
namespace {
struct File {
    gzFile f;
    ~File() { if (f) gzclose(f); }
    void bytes(void *dst,int n) const {
        if (!f || gzread(f,dst,n)!=n) assetError("Truncated loot art");
    }
};
struct Facet {
    int16_t p[3][3];
    uint16_t uv[3][2];
    uint8_t rgb[3],material;
};
static_assert(sizeof(Facet)==34);
V3 normal(V3 u,V3 v) {
    V3 n{u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x};
    float l=std::sqrt(n.x*n.x+n.y*n.y+n.z*n.z);
    if (!(l>0)) assetError("Collapsed loot triangle");
    return n*(1/l);
}
float floorHeight(Vec p,WorldState bits) {
    if (room(p,bits)>=0) return 7.f/256;
    if (!bits.district && inside(p,apron)) return 1.f/256;
    return elevation(p,bits);
}
}
void FindArt::read(const string &path,bool comparisons) {
    File f{gzopen(path.c_str(),"rb")};
    char magic[4];
    uint16_t header[4];
    f.bytes(magic,4);
    f.bytes(header,sizeof(header));
    if (std::memcmp(magic,"DCF1",4) || header[0]!=surfaceItems || !header[1] || header[1]>2*findCount ||
        header[2]!=512 || header[3]!=(comparisons?0:5)) assetError("Invalid loot art header");
    pixels.resize(header[2]*header[2]*3*header[3]);
    if (!pixels.empty()) f.bytes(pixels.data(),int(pixels.size()));
    std::bitset<2*findCount> seen;
    int total=0;
    for (int row=0;row<header[1];++row) {
        uint16_t h[4];
        f.bytes(h,sizeof(h));
        const int id=h[0],state=h[1];
        if (id>=findCount || id==surfaceItems || state>1 || seen[2*id+state] ||
            (id<surfaceItems && (state || !isSurfaceItem(Item(id)))))
            assetError("Unknown or repeated loot model");
        seen.set(2*id+state);
        auto &model=models[id][state];
        for (int lod=0;lod<2;++lod) {
            const int count=h[2+lod];
            total+=count;
            if (count<=0 || count>4608 || total>150000) assetError("Invalid loot mesh budget");
            vector<Facet> packed(count);
            f.bytes(packed.data(),int(count*sizeof(Facet)));
            auto &mesh=model.detail[lod];
            mesh.clear();
            mesh.reserve(3*count);
            bool contact=false;
            for (auto &t:packed) {
                const int material=t.material;
                if (material!=1 && material!=13 && (material<45 || material>=45+header[3]))
                    assetError("Invalid loot material");
                const Color c{t.rgb[0]/255.f,t.rgb[1]/255.f,t.rgb[2]/255.f};
                V3 pos[3];
                for (int v=0;v<3;++v) {
                    auto p=t.p[v];
                    contact |= p[1]==0;
                    if (p[1]<0 || p[1]>12288 || std::abs(p[0])>8192 || std::abs(p[2])>8192)
                        assetError("Invalid loot model bounds");
                    pos[v]={p[0]/4096.f,p[1]/4096.f,p[2]/4096.f};
                }
                const auto n=normal(pos[1]+pos[0]*-1,pos[2]+pos[0]*-1);
                for (int v=0;v<3;++v) {
                    V3 paint=material>=45 ? V3{t.uv[v][0]/65535.f,t.uv[v][1]/65535.f,0} : pos[v];
                    mesh.push_back({pos[v],c,n,float(material),paint});
                }
            }
            if (!contact) assetError("Floating loot mesh");
        }
    }
    for (int id=0;id<findCount;++id) {
        const bool container=id>surfaceItems;
        const bool expected=comparisons ? container && id<=surfaceItems+5 : container || isSurfaceItem(Item(id));
        if (seen[2*id]!=expected || seen[2*id+1]!=(container && expected))
            assetError("Incomplete loot catalogue");
    }
    if (gzgetc(f.f)!=-1 || !gzeof(f.f)) assetError("Invalid trailing loot art");
}
void FindArt::place(vector<Vertex> &out,int id,bool searched,bool far,V3 base,int axis) const {
    auto &mesh=models[id][searched].detail[far];
    auto rotate=[axis](V3 v) {
        switch (axis) {
        case 1:return V3{v.z,v.y,-v.x};
        case 2:return V3{-v.x,v.y,-v.z};
        case 3:return V3{-v.z,v.y,v.x};
        default:return v;
        }
    };
    for (const auto &v:mesh)
        out.push_back({rotate(v.p)+base,v.c,rotate(v.n),v.material,v.paint});
}
void Renderer::drawLoot(const Game &g,Vec q,const View &v,float focal) {
    const auto &sites=world(g.bits).sites;
    const Vec axis=front(v.yaw);
    const float slope=width/(height*focal);
    const float tilt=std::abs(std::sin(v.pitch));
    const float range=v.quality ? 1.f : .73f;
    for (int i=0;i<int(g.loot.size());++i) {
        const auto &box=g.loot[i];
        const Site *s=i<int(sites.size()) ? &sites[i] : nullptr;
        if (s && s->hidden()) continue;
        const bool loose=s && s->loose();
        Vec at=loose ? s->display() : box.pos;
        const auto d=at-q;
        const float distance=d.len();
        if (distance>(loose ? 17.f : 42.f)) continue;
        if (tilt<.65f) {
            const float ahead=d.x*axis.x+d.z*axis.z;
            const float side=std::abs(d.x*axis.z-d.z*axis.x);
            if (ahead < -2.5f || side>std::max(0.f,ahead)*slope+2.7f+tilt*5.f) continue;
        }
        if (loose) {
            auto find=box.find();
            if (find.units && find.item<surfaceItems)
                finds.place(data,find.item,false,distance>3.7f*range,{at.x,s->sy,at.z},s->axis);
            continue;
        }
        const auto kind=s ? s->pool : box.type==1 ? Pool::Body : Pool::Field;
        if (kind==Pool::Body) {
            // Human and Hollow remains use the existing articulated corpse.
            // The loose field satchel also marks unrigged remains.
            if (box.outfit || s || hasBody(i)) continue;
        }
        const float y=s ? s->sy : floorHeight(at,g.bits);
        const int index=surfaceItems+int(kind==Pool::Body ? Pool::Field : kind);
        const size_t start=data.size();
        finds.place(data,index,box.searched,distance>7.5f*range,{at.x,y,at.z},s ? s->axis : 0);
        if (!s) {
            // Settle an ad-hoc drop onto the grade of the shared terrain
            // planes. Static cases and shelf finds use exact baked heights.
            for (size_t n=start;n<data.size();++n) {
                auto &p=data[n].p;
                p.y+=floorHeight({p.x,p.z},g.bits)-y;
            }
        }
    }
}
} // namespace dc
