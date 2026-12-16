#include "sculpt.hpp"
#include "asset_error.hpp"
#include <zlib.h>

namespace dc {
namespace {
struct Stream {
    gzFile f;
    ~Stream() {if (f) gzclose(f);}
    void bytes(void *p,int n) {
        if (!f || gzread(f,p,n)!=n) assetError("Truncated creature mesh");
    }
};
float norm(V3 v) { return v.x*v.x+v.y*v.y+v.z*v.z; }
}
void Anatomy::read(const string &path) {
    Stream f{gzopen(path.c_str(),"rb")};
    char header[4];
    uint16_t counts[2];
    f.bytes(header,4);
    f.bytes(counts,4);
    if (std::memcmp(header,"DCA1",4) || counts[0]!=Parts || counts[1]!=2)
        assetError("Invalid creature mesh header");
    int total=0;
    for (auto &part:pieces) for (auto &out:part) {
        f.bytes(counts,4);
        int n=counts[0], tris=counts[1];
        total+=tris;
        if (!n || n>2048 || !tris || tris>4096 || total>22000) assetError("Invalid anatomy budget");
        vector<Corner> points(n);
        for (auto &v:points) {
            int16_t p[3];
            int8_t a[3];
            f.bytes(p,6); f.bytes(a,3);
            v.p=V3{float(p[0]),float(p[1]),float(p[2])}*(1.f/12000);
            v.n=V3{float(a[0]),float(a[1]),float(a[2])}*(1.f/127);
            if (std::abs(norm(v.n)-1)>.02f) assetError("Invalid anatomy normal");
        }
        out.clear();
        out.reserve(3*tris);
        for (int j=0;j<tris;++j) {
            uint16_t index[3];
            uint8_t material[2];
            f.bytes(index,6);
            f.bytes(material,2);
            for (int k:index) {
                if (k>=n || material[0]>=12) assetError("Invalid anatomy face");
                Corner c=points[k];
                c.color=material[0]; c.shade=material[1];
                out.push_back(c);
            }
        }
    }
    char end;
    if (gzread(f.f,&end,1)!=0 || !gzeof(f.f)) assetError("Trailing anatomy data");
    int result=gzclose(f.f);
    f.f=nullptr;
    if (result!=Z_OK) assetError("Corrupt anatomy file");
}

void Anatomy::fit(vector<Vertex> &out,Part piece,bool close,V3 p,V3 x,V3 y,V3 z,Color hide,Color tissue) const {
    Color palette[]={{.038f,.019f,.05f},hide,{.613f,.143f,.184f},tissue,
                     {.976f,.816f,.61f},{.664f,.469f,.353f},{.194f,.054f,.112f},{.692f,.29f,.315f},
                     {.27f,.164f,.26f},{.226f,.20f,.361f},{.685f,.443f,.258f},{.242f,.373f,.337f}};
    // Reciprocal basis for normals. Limbs retain the same cross section
    // regardless of segment length or the final pose of the ragdoll.
    auto dual=[](V3 e){return e*(1/std::max(1e-8f,norm(e)));};
    const V3 a=dual(x),b=dual(y),c=dual(z);
    for (const auto &k:pieces[piece][close]) {
        const auto q=p+x*k.p.x+y*k.p.y+z*k.p.z;
        const auto n=Sculpt::unit(a*k.n.x+b*k.n.y+c*k.n.z);
        const auto col=palette[k.color]*(k.shade/180.f);
        const bool wet=k.color==2 || k.color==3 || k.color==7;
        out.push_back({q,col,n,wet?14.f:0.f,k.p});
    }
}
void Anatomy::limb(vector<Vertex> &out,Part piece,bool close,V3 a,V3 b,V3 pole,float w,float d,Color hide) const {
    const auto axis=Sculpt::minus(b,a);
    auto side=Sculpt::cross(axis,pole);
    if (norm(side)<.000001f)
        side=Sculpt::cross(axis,std::abs(axis.x)>std::abs(axis.z) ? V3{0,0,1} : V3{1,0,0});
    const auto x=Sculpt::unit(side);
    const auto z=Sculpt::unit(Sculpt::cross(x,axis));
    fit(out,piece,close,a,x*w,axis,z*d,hide);
}
} // namespace dc
