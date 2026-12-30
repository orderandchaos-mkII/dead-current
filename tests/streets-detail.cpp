// Exercise the final district geometry without a GL context. Feed the
// same upload boundaries and prop instances as Renderer::loadDistrict.
#include "streets-detail.hpp"
#include <iostream>
#include <stdexcept>
#include <zlib.h>

using namespace dc;
#define CHECK(x) do { if(!(x))throw std::runtime_error(std::to_string(__LINE__)+" " #x); } while(false)

static void district(Renderer &r,const string &path,int area) {
    auto file=gzopen((path+mapSize::slug(area)+".bin.gz").c_str(),"rb");
    CHECK(file);
    auto bytes=[&](void *p,int n){CHECK(gzread(file,p,unsigned(n))==n);};
    float header[2];
    bytes(header,sizeof header);
    r.batches.resize(size_t(header[0]));
    bytes(r.batches.data(),int(r.batches.size()*sizeof(Batch)));
    auto &index=r.streetIndex;
    index.reset(area);
    vector<uint8_t> data;
    const size_t total=size_t(header[1]);
    bool shared=false;
    for(size_t first=0;first<total;first+=65536*3) {
        data.resize(std::min<size_t>(total-first,65536*3)*16);
        bytes(data.data(),int(data.size()));
        if(!first)shared=DistrictInstances::marked(data.data());
        r.collectCover(data,first,total);
        for(auto &b:r.batches)if(b.level==0) {
            size_t lo=std::max(first,size_t(b.start)),hi=std::min(first+data.size()/16,size_t(b.start+b.count));
            if(hi>lo)index.scan(data.data()+16*(lo-first),int(hi-lo),{b.x,0,b.z});
        }
    }
    if(shared) {
        data.resize(4*mapSize::surface*mapSize::surface);
        bytes(data.data(),int(data.size()));
        r.props.read(bytes,[&](auto &points,auto &v,auto &){r.collectProp(points,v.material);});
    }
    r.indexCover(-1);
    CHECK(gzclose(file)==Z_OK);
}

static void geometry(const Renderer &r) {
    CHECK(!r.data.empty() && r.data.size()%3==0);
    for(auto &v:r.data) {
        CHECK(std::isfinite(v.p.x+v.p.y+v.p.z+v.c.x+v.c.y+v.c.z));
        CHECK(street::dot(v.n,v.n)>.95f);
    }
}

// Check full service envelopes in building space. Account for angled
// streets, casing at both sides of every threshold and broken glazing.
static void facades(Renderer &r,int area) {
    auto &m=trial::layout(area);
    int narrow=0,wide=0;
    for(auto &w:r.streetIndex.walls) {
        w.clearance=street::mount(r,w);
        if(w.clearance<0)continue;
        if(w.clearance==1)++narrow;else ++wide;
        V3 n{w.normal.x,0,w.normal.z},side=V3::cross(street::up,n);
        r.data.clear();
        street::Services model{{r},w.at,side,n,3};
        model.draw(w,area==mapSize::blackpine);
        geometry(r);
        const float half=w.clearance==1?.145f:1.29f;
        for(const auto &v:r.data) {
            V3 d=v.p-w.at;
            CHECK(std::abs(street::dot(d,side))<half && half<w.width*.5f);
            CHECK(d.y>.19f && d.y<(w.clearance==1?2.1f:2.71f) && d.y<w.height);
            CHECK(street::dot(d,n)<.245f && street::dot(d,n)>-.01f);
        }
        auto clear=[&](Vec at,Vec normal,float width) {
            V3 d=w.at-V3{at.x,0,at.z};
            if(std::abs(street::dot(d,n)-.14f)>.04f || std::abs(normal.x*n.x+normal.z*n.z)<.99f)return;
            CHECK(std::abs(street::dot(d,side))>half+width*.5f+.03f);
        };
        for(auto &t:m.thresholds)clear(t.at,t.out,t.width);
        for(auto &p:m.panes)if(p.sill<w.at.y+2.71f)clear(p.pos,p.normal,p.width);
    }
    CHECK(narrow>0 && wide>0);
    std::cout<<mapSize::slug(area)<<" / "<<narrow<<" risers, "<<wide<<" service panels\n";
}

static void camera(Renderer &r,int area,Vec at,float yaw,float pitch,bool trees) {
    WorldState bits{0,uint8_t(area)};
    View v;
    v.menu=false;
    v.yaw=yaw;
    v.pitch=pitch;
    v.time=5.32f;
    V3 eye{at.x,elevation(at,bits)+1.62f,at.z};
    r.width=1280;
    r.height=800;
    size_t last=0;
    for(auto quality:{View::Eco,View::Low,View::Medium,View::Survey,View::Capture,
                      View::High,View::Ultra,View::Cinematic}) {
        v.quality=quality;
        r.detailTier=v.detailTier();
        r.data.clear();
        street::draw(r,bits,v,eye,1.47f);
        if(!r.detailTier) {
            CHECK(r.data.empty());
            continue;
        }
        // Even in the orchard and at the forest edge, the extra pass
        // draws only fittings. All foliage belongs to the district mesh.
        for(const auto &p:r.data)CHECK(p.material!=4 && p.material!=148);
        if(trees)continue;
        geometry(r);
        size_t matching=0;
        for(auto &p:r.data)matching+=p.material==3;
        CHECK(matching>last && r.data.size()<3*24000);
        last=matching;
        std::cout<<"services / "<<View::profileFor(quality).name<<" / "<<r.data.size()/3<<" triangles\n";
    }
    r.data.clear();
    street::draw(r,bits,v,{500,60,500},1.47f);
    CHECK(r.data.empty());
    v.menu=true;
    street::draw(r,bits,v,eye,1.47f);
    CHECK(r.data.empty());
}

static void shadowHandoff() {
    for(int fps:{30,60,120}){
        LampHandoff fade;
        CHECK(fade.select(-1,2,{},0,true)==2 && fade.weight()==1);
        // Slot indices may change when nearer lights enter the list.
        CHECK(fade.select(0,0,{},.01f,false)==0 && fade.weight()==1);
        int active=0;
        for(int f=1;f<=fps/2;f++){
            const float last=fade.weight(),now=.01f+float(f)/fps;
            int next=fade.select(active,3,{},now,false);
            CHECK(std::abs(fade.weight()-last)<=11.f/fps);
            if(active!=next)CHECK(fade.weight()==0 && next==3);
            active=next;
        }
        CHECK(active==3 && fade.weight()==1);
        // Losing the old fitting entirely must never reuse its coordinates.
        CHECK(fade.select(-1,1,{},.52f,false)==1 && fade.weight()<.1f);
        CHECK(fade.select(1,2,{20,10},.53f,false)==2 && fade.weight()==1);
        CHECK(fade.select(-1,-1,{20,10},.54f,false)==-1 && fade.weight()==0);
        CHECK(fade.select(-1,1,{20,10},.1f,false)==1 && fade.weight()==1);
    }
}

static void projectedPools() {
    PoleLights poles;
    // Looking along -Z. The first lens is behind us but illuminates
    // visible ground. Moving it further back removes only its mist.
    poles.count=3;
    poles.bulb={0,6,6,1, 0,6,42,-1, 0,6,-23,1};
    poles.aim={0,1,1,4, 1,0,0,6, 0,-1,0,10};
    const DistrictRanges::Frustum view({0,1.6f,0},0,1,0,1,0,1,1);
    poles.project(view);
    CHECK(poles.surface.count==2 && poles.air.count==2);
    CHECK(poles.surface.aim[3]==4 && poles.air.aim[7]==10);
    poles.bulb[2]=14;
    poles.project(view);
    CHECK(poles.surface.count==2 && poles.air.count==1);
    CHECK(poles.air.bulb[2]==-23 && poles.air.aim[3]==10);
    poles.clip=false;
    poles.project(view);
    CHECK(poles.surface.count==3 && poles.air.count==3);
    poles.clearFrame();
    CHECK(!poles.surface.count && !poles.air.count);
}

static void lighting(int area) {
    const auto &district=trial::layout(area);
    CHECK(district.beams.size()==district.streetlights.size());
    unsigned floods=0;
    for(const auto &b:district.beams){
        CHECK(std::abs(b.direction.len()-1)<.001f);
        floods+=b.yard;
    }
    CHECK(floods==(area==mapSize::highcross ? 10u : 24u));
    PoleLights set;
    auto powered=[](Vec){return false;};
    for(auto id:district.streetlights){
        const auto &p=district.lamps.at(id);
        float live[16]{p.x,p.y,p.z,1};
        set.collect(district,p,3,live,powered);
        CHECK(set.count && set.count<=PoleLights::capacity && set.overlap[0]==1);
        CHECK(set.bulb[0]==p.x && set.bulb[1]==p.y && set.bulb[2]==p.z);
        const auto previous=set.aim;
        set.collect(district,p,3,live,powered);
        unsigned used=0;
        for(int i=0;i<set.count;i++){
            CHECK(!set.dirty[i]);
            const auto tile=unsigned(set.aim[4*i+3]);
            CHECK(tile<PoleLights::tiles && !(used&(1u<<tile)));
            used|=1u<<tile;
        }
        set.collect(district,p,3,live,[&](Vec q){return dist(p,q)<.1f;});
        CHECK(!set.overlap[0]);
        set.collect(district,p,3,live,powered);
        CHECK(!set.dirty[0] && previous==set.aim);
        set.collect(district,p,0,live,powered);
        CHECK(!set.count && !set.overlap[0]);
    }
}

int main(int argc,char **argv)try {
    CHECK(argc==2);
    shadowHandoff();
    projectedPools();
    auto r=std::make_unique<Renderer>();
    for(int area:mapSize::rotation) {
        lighting(area);
        district(*r,argv[1],area);
        facades(*r,area);
        if(area==mapSize::highcross) {
            camera(*r,area,{-384.803f,-358.592f},1.7254f,-.03f,false);
            camera(*r,area,{-142.008f,-373.003f},-1.5934f,.3328f,true);
        } else {
            camera(*r,area,{-298.185f,-337.137f},1.4466f,-.03f,false);
            camera(*r,area,{-271.351f,137.182f},2.6548f,.4662f,true);
        }
    }
    r->streetIndex.reset(2);
    CHECK(r->streetIndex.walls.empty());
    return 0;
}catch(const std::exception &e) {
    std::cerr<<e.what()<<"\n";
    return 1;
}
