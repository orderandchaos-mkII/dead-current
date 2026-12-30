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
#ifdef DC_FULL_DISTRICTS
    if (trial::roof(p,bits.district)) return 2.f/64;
#endif
    if (room(p,bits)>=0) return mapSize::full?2.f/64:7.f/256;
    if (!bits.district && inside(p,apron)) return 1.f/256;
    return elevation(p,bits);
}
}
void FindArt::Tailoring::measure(Pool type,const vector<Vertex> &mesh) {
    const bool field=type==Pool::Field,casework=type==Pool::Suitcase;
    if(!field && !casework && type!=Pool::Duffel)return;
    // Intersect the mesh with a plane at the back seam, then sample the
    // outer contour. The lining, feet and handle stay clear of this cut.
    const V3 origin=field?V3{0,.15f,-.081f}:V3{0,casework?.053f:.048f,0};
    const auto axis=[&](V3 p){return field?p.z-origin.z:p.y-origin.y;};
    constexpr int count=16;
    array<float,count> far{};
    array<V3,count> ray{};
    for(int i=0;i<count;i++) {
        float phi=2*pi*i/count;
        ray[i]=field?V3{std::cos(phi),std::sin(phi),0}:V3{std::cos(phi),0,std::sin(phi)};
    }
    lid.assign(mesh.size()/3,0);
    for(size_t j=0;j<mesh.size();j+=3) {
        V3 tri[]{mesh[j].p,mesh[j+1].p,mesh[j+2].p};
        // The rear hinges are authored in tools/containers/forms.py.
        // Keep the feet, latch and front pockets fixed under the flap.
        auto lo=std::min({tri[0].y,tri[1].y,tri[2].y});
        auto hi=std::max({tri[0].y,tri[1].y,tri[2].y});
        auto depth=std::max({tri[0].z,tri[1].z,tri[2].z});
        if(field)lid[j/3]=lo>.2853f || (lo>.1794f && depth>.077f && depth<.14f);
        if(casework)lid[j/3]=lo>.1602f && depth<.245f && (hi>.166f || lo<.161f);
        V3 row[2];
        int n=0;
        for(int k=0;k<3;k++) {
            V3 a=tri[k],b=tri[(k+1)%3];
            float fa=axis(a),fb=axis(b);
            if((fa>0)!=(fb>0))row[n++]=a+(b-a)*(fa/(fa-fb))-origin;
        }
        if(n!=2)continue;
        for(int k=0;k<count;k++) {
            auto d=ray[k];
            auto cross=[&](V3 p){return field?d.x*p.y-d.y*p.x:d.x*p.z-d.z*p.x;};
            float a=cross(row[0]),b=cross(row[1]);
            if((a>0)==(b>0))continue;
            V3 p=row[0]+(row[1]-row[0])*(a/(a-b));
            far[k]=std::max(far[k],d.x*p.x+d.y*p.y+d.z*p.z);
        }
    }
    rim.clear();
    for(int i=0;i<count;i++) {
        if(far[i]<.01f){rim.clear();break;}
        rim.push_back(origin+ray[i]*far[i]);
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
            if(id>surfaceItems)model.seams[lod].measure(Pool(id-surfaceItems),mesh);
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
static V3 turnTo(V3 v,Vec f) {
    return {v.x*f.z+v.z*f.x,v.y,v.z*f.z-v.x*f.x};
}
void FindArt::place(vector<Vertex> &out,int id,bool searched,bool far,V3 base,int axis,const Site *site) const {
    auto &mesh=models[id][searched].detail[far];
    const Vec f=site ? site->facing() : Site::cardinal(axis);
    for (const auto &v:mesh)
        out.push_back({turnTo(v.p,f)+base,v.c,turnTo(v.n,f),v.material,v.paint});
}
// Mount the same unmodified weapon the player can pick up. Its origin is
// the grip, so measure the posed solid before settling it onto the fixture.
// Cache the eight source meshes lazily, shared between all districts.
void Renderer::placeFind(const Site &site,Find find,bool far) {
    if (!find.units) return;
    const V3 base{site.sx,site.sy,site.sz};
    if (!site.displayFrame() && find.item!=Buck) {
        if (find.item<surfaceItems)
            finds.place(data,find.item,false,far,base,site.axis,&site);
        return;
    }
    const size_t start=data.size();
    if (find.item==Buck && (site.pool==Pool::Rounds || site.pool==Pool::LooseAmmo)) {
        // Red paper shells in a shallow open carton.
        box(0,0,0,.147f,.024f,.091f,rust,13);
        box(0,.008f,.046f,.12f,.012f,.004f,white,13);
        for(int j=0;j<std::min(6,int(find.units));j++){
            const float x=(j%3-1)*.042f,z=j<3?-.021f:.021f;
            box(x,.024f,z,.032f,.061f,.032f,{.72f,.086f,.059f},13);
            box(x,.085f,z,.034f,.013f,.034f,gold,13);
            box(x,.098f,z,.012f,.002f,.012f,ink,13);
        }
    } else if (isFrame(find.item) && site.displayFrame()) {
        auto &mesh=finds.framesOnDisplay[frameIndex(find.item)];
        if (mesh.empty()) {
            deviceModel(*this,Kit{find.item},0,false,false);
            mesh.assign(data.begin()+start,data.end());
            data.resize(start);
        }
        if (mesh.empty()) return;
        const bool flat=site.pool==Pool::BenchGun;
        const bool lean=site.pool==Pool::WallGun;
        const float sn=lean?.269f:.039f,cs=std::sqrt(1-sn*sn);
        auto pose=[&](V3 v) {
            if (flat) return V3{v.z,v.x,v.y};
            return V3{v.y,v.z*cs+v.x*sn,v.x*cs-v.z*sn};
        };
        V3 low{10,10,10},high{-10,-10,-10};
        for(const auto &v:mesh) {
            V3 p=pose(v.p);
            low={std::min(low.x,p.x),std::min(low.y,p.y),std::min(low.z,p.z)};
            high={std::max(high.x,p.x),std::max(high.y,p.y),std::max(high.z,p.z)};
            data.push_back({p,v.c,pose(v.n),v.material,v.paint});
        }
        const V3 size=high-low;
        const float length=flat ? size.x : size.y;
        // Authored in metres. Keep the frame life size and reserve a
        // finger's clearance at the hinges, rails and edge of the bench.
        const float scale=std::min({1.f,1.11f/length,.308f/(flat?size.z:size.x)});
        V3 origin{(low.x+high.x)*.5f,low.y,flat ? (low.z+high.z)*.5f : low.z};
        V3 stop{0,0,flat ? 0.f : lean ? -.1875f : -.125f};
        for(size_t i=start;i<data.size();++i)
            data[i].p=(data[i].p-origin)*scale+stop;
    }
    const Vec f=site.facing();
    for(size_t i=start;i<data.size();++i){
        auto &v=data[i];
        v.p=turnTo(v.p,f)+base;
        v.n=turnTo(v.n,f);
    }
}

namespace {
constexpr int span=mapSize::half/2; // four-metre square cells
constexpr int quant=mapSize::units,maxCoord=mapSize::half*quant;
int cell(int coordinate) {return clamp((coordinate+maxCoord)/(4*quant),0,span-1);}
template<class Callback> void cells(int x1,int z1,int x2,int z2,Callback visit) {
    for(int x=cell(x1);x<=cell(x2);x++)for(int z=cell(z1);z<=cell(z2);z++)
        visit(z*span+x);
}
}
// Keep the positions of near, opaque scenery. Packing just nine shorts
// per triangle is cheaper than retaining the entire district buffer or
// synchronously reading a screen pixel. Windblown grass is not a wall.
void Renderer::collectCover(const vector<uint8_t> &vertices,size_t first,size_t total) {
    if(first==0)coverData.clear();
    const size_t last=first+vertices.size()/16;
    for(const auto &b:batches) {
        // Level 3 contains the permanent road courses and kerbs.
        // Exclude only the distant detail substitute, not the road.
        if(b.level==2 || (mapSize::full && b.level==4))continue;
        if(!(b.start>=0 && b.count>=0 && b.start+b.count<=total))
            assetError("Invalid district surface range");
        const size_t from=std::max(first,size_t(b.start)),to=std::min(last,size_t(b.start+b.count));
        if(from>=to)continue;
        const size_t end=(to-first)*16;
        for(size_t j=(from-first)*16;j+48<=end;j+=48) {
            int material=vertices[j+12];
            if(material==4 || material==2 || material==6)continue; // blades or terrain planes
            CoverTriangle t;
            for(int k=0;k<3;k++) {
                if constexpr (mapSize::full) {
                    int16_t raw[3];
                    std::memcpy(raw,vertices.data()+j+k*16,6);
                    constexpr float ratio=float(mapSize::units)/float(mapSize::localUnits);
                    t.p[3*k+0]=int16_t(std::lround(b.x*quant+raw[0]*ratio));
                    t.p[3*k+1]=int16_t(std::lround(b.originY()*quant+raw[1]*ratio));
                    t.p[3*k+2]=int16_t(std::lround(b.z*quant+raw[2]*ratio));
                } else {
                    std::memcpy(&t.p[3*k],vertices.data()+j+k*16,6);
                }
            }
            addCover(t);
        }
    }
}
void Renderer::collectProp(const array<V3,3> &points,int material) {
    if(material==4 || material==2 || material==6)return;
    CoverTriangle t;
    for(int k=0;k<3;k++) {
        t.p[3*k+0]=int16_t(std::lround(points[k].x*quant));
        t.p[3*k+1]=int16_t(std::lround(points[k].y*quant));
        t.p[3*k+2]=int16_t(std::lround(points[k].z*quant));
    }
    addCover(t);
}
void Renderer::addCover(const CoverTriangle &t) {
    auto bound=[&](int k) -> int {return std::min({t.p[k],t.p[k+3],t.p[k+6]});};
    auto high=[&](int k) -> int {return std::max({t.p[k],t.p[k+3],t.p[k+6]});};
    if(bound(1)>10*quant || high(0)<-maxCoord || high(2)<-maxCoord ||
       bound(0)>maxCoord || bound(2)>maxCoord)return;
    coverData.append(t);
}
void Renderer::buildCover(const vector<uint8_t> &vertices,int area) {
    collectCover(vertices,0,vertices.size()/16);
    indexCover(area);
}
void Renderer::indexCover(int area) {
    cover.assign(span*span,{});
    for(int pass=0;pass<2;pass++) {
        uint32_t ref=0;
        for(const auto &strip:coverData.pages)for(const auto &t:strip) {
            auto lo=[&](int k){return std::min({t.p[k],t.p[k+3],t.p[k+6]});};
            auto hi=[&](int k){return std::max({t.p[k],t.p[k+3],t.p[k+6]});};
            cells(lo(0),lo(2),hi(0),hi(2),[&](int k){
                if(!pass)cover[k].count++;
                else coverData.order[cover[k].begin+cover[k].count++]=ref;
            });
            ++ref;
        }
        if(!pass) {
            size_t n=0;
            for(auto &c:cover){c.begin=n;n+=c.count;c.count=0;}
            if(n>coverData.order.capacity())vector<uint32_t>().swap(coverData.order);
            coverData.order.resize(n);
        }
    }
    ruptures.clear();
    waterCut={};unplaced={};
    if (area<0) return;
    const auto &sites=world({0,uint8_t(area)}).sites;
    for(int i=0;i<int(sites.size());++i) if(sites[i].luggage()) {
        ruptures.push_back({i,{}});
        auto &surface=ruptures.back().floor;
        surface.survey(*this,sites[i].display(),area,3.875f);
        surface.prepare(.625f);
    }
}
void Renderer::blockOccluded() {
    if(lootFocus.index<0 || cover.empty())return;
    auto ray=lootFocus;
    // The cache lids are themselves part of the solid geometry. Allow
    // the same surface to tie its own hit to submillimetre accuracy.
    ray.depth-=.0008f;
    V3 a=ray.eye,b=a+ray.line*ray.depth;
    if(a.x>b.x)std::swap(a.x,b.x);
    if(a.z>b.z)std::swap(a.z,b.z);
    const int minY=int(quant*std::min(a.y,b.y))-1,maxY=int(quant*std::max(a.y,b.y))+1;
    cells(int(a.x*quant)-1,int(a.z*quant)-1,int(b.x*quant)+1,int(b.z*quant)+1,[&](int k){
        if(lootFocus.index<0)return;
        const auto &bucket=cover[k];
        for(unsigned i=bucket.begin;i<bucket.begin+bucket.count;i++) {
            const auto &p=coverData[i].p;
            if((p[1]<minY && p[4]<minY && p[7]<minY) ||
               (p[1]>maxY && p[4]>maxY && p[7]>maxY))continue;
            auto at=[&](int n){return V3{p[n]/float(quant),p[n+1]/float(quant),p[n+2]/float(quant)};};
            if(ray.hit(at(0),at(3),at(6))) {
                lootFocus.index=lootFocus.piece=-1;
                break;
            }
        }
    });
}
void Renderer::readLids(int area,const vector<uint8_t> &vertices,size_t first,size_t total) {
    const auto &sites=districts[area].sites;
    if(!total)total=vertices.size()/16;
    if(!first){
        lids.clear();
        lids.resize(sites.size());
#ifdef DC_FULL_DISTRICTS
        boots.clear();
        boots.resize(sites.size());
#endif
    }
    auto worldPos=[&](size_t j,const uint8_t *src) -> V3 {
        int16_t v[3];
        std::memcpy(v,src,6);
        if constexpr (mapSize::full) {
            auto it=std::upper_bound(batches.begin(),batches.end(),float(j),
                [](float idx,const Batch &b){return idx<b.start;});
            const Batch *owner=it!=batches.begin()?&*std::prev(it):nullptr;
            const float ox=owner?owner->x:0.f,oz=owner?owner->z:0.f;
            constexpr float inv=1.f/float(mapSize::localUnits);
            return {ox+v[0]*inv,(owner?owner->originY():0.f)+v[1]*inv,oz+v[2]*inv};
        }
        return {v[0]/float(quant),v[1]/float(quant),v[2]/float(quant)};
    };
    for(size_t i=0;i<sites.size();++i) {
        const auto &s=sites[i];
        if(!s.hidden() && !s.boot())continue;
        if(s.first<0 || s.vertices<=0 || s.vertices%3 || size_t(s.first+s.vertices)>total)
            assetError("Invalid cache surface");
        const size_t a=std::max(first,size_t(s.first));
        const size_t b=std::min(first+vertices.size()/16,size_t(s.first+s.vertices));
        if(a>=b)continue;
#ifdef DC_FULL_DISTRICTS
        if(s.boot()) {
            if(s.moving<=0 || s.moving>=s.vertices || s.moving%3)assetError("Invalid boot hinge");
            auto &faces=boots[i].faces;
            faces.reserve(s.vertices);
            for(size_t j=a;j<b;++j){
                auto src=vertices.data()+16*(j-first);
                int8_t n[3];
                std::memcpy(n,src+9,3);
                faces.push_back({worldPos(j,src),
                    {src[6]/255.f,src[7]/255.f,src[8]/255.f},
                    {n[0]/127.f,n[1]/127.f,n[2]/127.f},float(src[12])});
            }
            continue;
        }
#endif
        auto &out=lids[i];
        out.reserve(s.vertices);
        for(size_t j=a;j<b;j++) {
            out.push_back(worldPos(j,vertices.data()+16*(j-first)));
        }
    }
}
void Renderer::LootFocus::begin(const Game &g,V3 from,V3 aim) {
    eye=from; line=aim;
    depth=5.f; index=piece=-1;
    round=g.round; district=g.bits.district;
}
// Double sided, like the renderer. Use the triangles about to be submitted
// instead of reading the depth buffer or inflating small loot into a cone.
bool Renderer::LootFocus::hit(V3 a,V3 b,V3 c) {
    auto dot=[](V3 p,V3 q){return p.x*q.x+p.y*q.y+p.z*q.z;};
    V3 e=b-a,f=c-a,w=V3::cross(line,f);
    float det=dot(e,w);
    if(std::abs(det)<1.e-10f)return false;
    V3 d=eye-a;
    float u=dot(d,w)/det;
    if(u<0 || u>1)return false;
    V3 h=V3::cross(d,e);
    float v=dot(line,h)/det;
    if(v<0 || u+v>1)return false;
    float t=dot(f,h)/det;
    if(t<.035f || t>=depth)return false;
    depth=t;
    return true;
}
void Renderer::LootFocus::test(int box,const vector<Vertex> &mesh,size_t first,const Luggage *bags) {
    for(size_t i=first;i+2<mesh.size();i+=3) {
        if(!hit(mesh[i].p,mesh[i+1].p,mesh[i+2].p))continue;
        index=box;
        piece=-1;
        if(bags)for(int j=0;j<int(bags->size());++j) {
            auto [a,b]=(*bags)[j];
            if(i-first>=a && i-first<b)piece=j;
        }
    }
}
void Renderer::LootFocus::test(int box,const vector<V3> &lid) {
    for(size_t i=0;i+2<lid.size();i+=3)
        if(hit(lid[i],lid[i+1],lid[i+2])){index=box;piece=-1;}
}
int Renderer::LootFocus::target(const Game &g) const {
    if(round!=g.round || district!=g.bits.district || index<0 || index>=int(g.loot.size()))return -1;
    if(piece>=0 && piece<carriedBags && g.luggageBody(index)==index)
        return index-carriedBags+piece;
    return index;
}
#ifdef DC_FULL_DISTRICTS
void Renderer::drawBoot(const Game &g,int i,const Site &s,const View &v,float distance) {
    auto &boot=boots[i];
    const bool open=g.loot[i].searched;
    if (!open) boot.closed=v.time;
    else if (boot.round!=g.round) boot.closed=-1.f;
    boot.round=g.round;
    const auto first=data.size();
    const float t=open ? clamp((v.time-boot.closed)*2.7f,0.f,1.f) : 0.f;
    if (!t) data.insert(data.end(),boot.faces.begin(),boot.faces.end());
    else {
        const Vec out=Vec{s.x,s.z}-s.display();
        const Vec axis=out*(1.f/out.len());
        const V3 pivot{s.pivot.x,s.hinge,s.pivot.z};
        const float angle=1.31f*t*t*(3-2*t);
        const float c=std::cos(angle),sn=std::sin(angle);
        auto lift=[&](V3 p){
            const float along=p.x*axis.x+p.z*axis.z;
            const float delta=(c-1.f)*along-sn*p.y;
            return V3{p.x+axis.x*delta,c*p.y+along*sn,p.z+axis.z*delta};
        };
        auto hinge=boot.faces.end()-s.moving;
        data.insert(data.end(),boot.faces.begin(),hinge);
        for(auto j=hinge;j!=boot.faces.end();++j){
            auto vertex=*j;
            vertex.p=lift(vertex.p-pivot)+pivot;
            vertex.n=lift(vertex.n);
            data.push_back(vertex);
        }
    }
    // The lining, spare, latch and moving lid are valid targets. The
    // opaque bodywork stays in buildCover and wins nearer intersections.
    if(lootFocus.depth>0 && distance<5.f)lootFocus.test(i,data,first);
}
#endif
// Reuse the surface transform for both lid states. Dimensions and livery
// agree with the Studio preview, without reindexing the packed finds bank.
// The teal freight cases use a retracting lid. The visual silhouette and
// the solid rim stay at the same height in either state, including at LOD.
void Renderer::placeFreight(const Site &site,bool open,bool stocked,bool far) {
    const auto first=data.size();
    const Color body{.19f,.38f,.4f}, frame{.09f,.12f,.18f}, recess{.05f,.05f,.09f},
        brass{.67f,.5f,.39f}, strap{.91f,.18f,.38f}, locator{.47f,.95f,.71f};
    const V3 base{site.sx,site.sy,site.sz};
    const Vec f=site.facing();
    box(0,0,0,.943f,.074f,.616f,frame,13);
    box(0,.073f,0,.925f,.47f,.592f,body,13);
    for (float x:{-.433f,.433f}) {
        box(x,.065f,0,.051f,.492f,.602f,frame,13);
        if(!far) for(float y:{.052f,.489f})box(x,y,0,.067f,.064f,.619f,brass,13);
    }
    // Front and back retaining lips, handle and seal.
    for(float side:{-1.f,1.f}) {
        box(0,.54f,side*.28f,.945f,.105f,.064f,frame,13);
        if (!far) {
            box(0,.345f,side*.3f,.262f,.099f,.022f,recess,13);
            box(0,.398f,side*.313f,.188f,.029f,.019f,frame,13);
        }
    }
    for(float x:{-.45f,.45f})box(x,.54f,0,.045f,.105f,.495f,frame,13);
    for(float x:{-.308f,.308f}) {
        box(x,open?.402f:.464f,.313f,.072f,.145f,.034f,strap,13);
        if(!far)box(x,open?.414f:.476f,.333f,.052f,.041f,.009f,brass,13);
    }
    box(-.243f,.233f,.301f,.225f,.064f,.018f,frame,13);
    box(-.243f,.248f,.314f,.19f,.035f,.012f,stocked?locator:brass,stocked?1:13);
    if (open) {
        box(0,.541f,0,.856f,.012f,.498f,recess,13);
        box(0,.554f,-.208f,.85f,.085f,.079f,frame,13);
        if(stocked) {
            box(-.181f,.553f,.027f,.32f,.075f,.304f,brass,13);
            box(.169f,.553f,-.04f,.271f,.062f,.201f,steel,13);
            if(!far)box(-.181f,.628f,.03f,.044f,.003f,.299f,frame,13);
        }
    } else {
        box(0,.54f,0,.86f,.108f,.5f,frame,13);
        for(float x:{-.308f,.308f})box(x,.647f,0,.052f,.009f,.616f,strap,13);
        if(!far)for(int j=-2;j<=2;j++)box(0,.648f,j*.078f,.453f,.006f,.021f,recess,13);
    }
    for(size_t n=first;n<data.size();n++) {
        auto &v=data[n];
        v.p=turnTo(v.p,f)+base;
        v.n=turnTo(v.n,f);
    }
}

void Renderer::placeTin(const Site &site,bool open,bool stocked,bool far) {
    auto &r=*this;
    const auto first=r.data.size();
    const Color olive{.19f,.25f,.16f};
    const V3 base{site.sx,site.sy,site.sz};
    const Vec f=site.facing();
    r.box(0,0,0,.44f,.25f,.24f,olive,13);
    if(open) {
        r.box(0,.25f,0,.402f,.006f,.21f,ink,13);
        r.box(0,.25f,-.112f,.45f,.256f,.044f,steel,13);
        r.box(0,.265f,-.085f,.402f,.22f,.014f,olive,13);
        if(stocked) for(int j=-1;j<=1;j++) {
            r.box(j*.125f,.255f,.009f,.112f,.047f,.166f,gold,13);
            if(!far)r.box(j*.125f,.301f,.009f,.041f,.002f,.166f,white,13);
        }
    } else {
        r.box(0,.25f,0,.45f,.044f,.256f,steel,13);
        if(!far)r.box(0,.294f,0,.18f,.021f,.05f,ink,13);
    }
    for(float x:{-.17f,.17f}) r.box(x,.155f,.124f,.04f,.108f,.017f,steel,13);
    r.box(0,.085f,.122f,.31f,.022f,.008f,gold,13);
    if(!far)for(int j=-1;j<=1;j++)r.box(j*.05f,.135f,.122f,.022f,.072f,.008f,white,13);
    for(size_t n=first;n<r.data.size();n++) {
        auto &v=r.data[n];
        v.p=turnTo(v.p,f)+base;
        v.n=turnTo(v.n,f);
    }
}

void Renderer::drawLoot(const Game &g,Vec q,const View &v,float focal) {
    const auto &sites=world(g.bits).sites;
    const Vec axis=front(v.yaw);
    const float slope=displayAspect()/focal;
    const float tilt=std::abs(std::sin(v.pitch));
    const float range=v.quality ? 1.f : .73f;
    for (int i=0;i<int(g.loot.size());++i) {
        const auto &box=g.loot[i];
        const Site *s=i<int(sites.size()) ? &sites[i] : nullptr;
        if (g.bags.claimed(i) || box.parcel()) continue;
        if(s && s->hidden()) {
            if(lootFocus.depth>0 && dist(q,box.pos)<2.3f && i<int(lids.size()))
                lootFocus.test(i,lids[i]);
            continue;
        }
        const bool loose=s && s->loose();
        Vec at=s && (loose||mapSize::full) ? s->display() : box.pos;
        const auto d=at-q;
        const float distance=d.len();
        if (distance>(loose ? 17.f : s && s->boot() ? 91.f : 42.f)) continue;
        if (tilt<.65f) {
            const float ahead=d.x*axis.x+d.z*axis.z;
            const float side=std::abs(d.x*axis.z-d.z*axis.x);
            if (ahead < -2.5f || side>std::max(0.f,ahead)*slope+2.7f+tilt*5.f) continue;
        }
#ifdef DC_FULL_DISTRICTS
        if(s && s->boot()){
            drawBoot(g,i,*s,v,distance);
            continue;
        }
#endif
        if (loose) {
            auto find=box.find();
            if (find.units) {
                const size_t start=data.size();
                placeFind(*s,find,distance>3.7f*range);
                if(lootFocus.depth>0 && distance<3.f)lootFocus.test(i,data,start);
            }
            continue;
        }
        const auto kind=s ? s->pool : box.type==1 ? Pool::Body : Pool::Field;
        if (kind==Pool::Body) {
            // Human and Hollow remains use the existing articulated corpse.
            // The loose field satchel also marks unrigged remains.
            if (box.outfit || s || hasBody(i)) continue;
        }
        const float y=s ? s->sy : floorHeight(at,g.bits)+box.deck;
        const int index=surfaceItems+int(kind==Pool::Body ? Pool::Field : kind);
        const size_t start=data.size();
        if (kind==Pool::Freight && mapSize::full) placeFreight(*s,box.searched,box.stocked(),distance>7.5f*range);
        else if (kind==Pool::AmmoBox) placeTin(*s,box.searched,
            std::any_of(box.bag.begin(),box.bag.end(),[](int quantity){return quantity>0;}),distance>7.5f*range);
        else finds.place(data,index,box.searched,distance>7.5f*range,{at.x,y,at.z},s ? s->axis : 0,s);
        if (!s) {
            // Settle an ad-hoc drop onto the grade of the shared terrain
            // planes. Static cases and shelf finds use exact baked heights.
            for (size_t n=start;n<data.size();++n) {
                auto &p=data[n].p;
                if(!box.deck)p.y+=floorHeight({p.x,p.z},g.bits)-y;
            }
        }
        if(lootFocus.depth>0 && distance<4.5f)lootFocus.test(i,data,start);
    }
}
} // namespace dc
