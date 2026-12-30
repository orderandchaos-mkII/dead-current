// Exercise the final district geometry without a GL context. Feed the
// same upload boundaries and prop instances as Renderer::loadDistrict.
#include "streets-detail.hpp"
#include "foliage.hpp"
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

// The renderer and the AI load different files. Check the pairs in the
// actual release packs, including the datum of every raised planting bed.
static void vegetation(Renderer &r,int area) {
    const auto &m=trial::layout(area);
    const WorldState bits{0,uint8_t(area)};
    vector<bool> matched(m.bushes.size());
    array<int,5> kinds{};
    int thickets=0,raised=0;
    // Look up the sloping Blackpine bank along the perimeter fence. Small
    // plants at the camera used to give way to bare ground under the pines.
    array<int,6> bank{};
    const Vec uphill=front(4.15f);
    for(const auto &species:r.props.plants) {
        CHECK(species.material>=154 && species.material<=158);
        ++kinds[species.material-154];
        int next=0;
        for(const auto &patch:species.patches) {
            CHECK(patch.first==next && patch.count>0);
            for(int j=0;j<patch.count;++j) {
                const auto &root=species.copies.at(next++);
                const auto &t=root.transform;
                const auto v=root.box.centre-patch.box.centre;
                const auto e=patch.box.half-root.box.half;
                CHECK(std::abs(v.x)<=e.x && std::abs(v.y)<=e.y && std::abs(v.z)<=e.z);
                const Vec p{t.at.x,t.at.z};
                CHECK(t.room==-1 && t.scale>0);
                if(area==mapSize::blackpine && t.at.y>.04f && species.material!=158) {
                    const Vec d=p-Vec{-242.549f,-61.500f};
                    const float along=d.x*uphill.x+d.z*uphill.z;
                    const float side=std::abs(d.x*uphill.z-d.z*uphill.x);
                    const float height=root.box.centre.y+root.box.half.y-t.at.y;
                    if(along>=20 && along<80 && side<along*.3f && height>.3f)
                        ++bank[int(along/10)-2];
                }
                if(species.material==158) {
                    // Wall vines leave utility panels and all openings clear.
                    CHECK(std::any_of(r.streetIndex.walls.begin(),r.streetIndex.walls.end(),[&](const auto &w) {
                        return w.width>2.99f && w.clearance<0 &&
                            dist(Vec{w.at.x,w.at.z}+w.normal*.036f,p)<.004f &&
                            dist(w.normal,Vec{t.sine,t.cosine})<.001f;
                    }));
                    continue;
                }
                if(species.material>155)continue;
                const auto &cell=spatial(bits).get(p);
                auto it=std::find_if(cell.brush.begin(),cell.brush.end(),[&](const Block *b){return dist(p,*b)<.002f;});
                CHECK(it!=cell.brush.end());
                const auto &b=**it;
                const bool woody=species.material==154;
                const auto contact=leafSound::sweep(m.planting,p,p,b.y,.21f);
                if(b.y>1) {
                    // Hedges grow out of solid trays. Passing alongside
                    // the structure must never play an overhead rustle.
                    CHECK(area==mapSize::highcross && woody && !b.thicket());
                    CHECK(!contact.level && blocked(p,bits));
                    CHECK(std::any_of(cell.solid.begin(),cell.solid.end(),[&](const Block *box) {
                        // Each collider is relative to ground at its own
                        // centre. Compare in world space across the slope.
                        const float cap=elevation(*box,bits)+box->y+box->h;
                        return box->stopsWalk() && inside(p,*box,.08f) && std::abs(t.at.y-cap)<.08f;
                    }));
                    ++raised;
                } else {
                    for(const auto &s:m.spawns)CHECK(dist(s,p)>2.99f);
                    for(const auto &s:m.exits)CHECK(dist(s,p)>3.99f);
                    for(const auto &s:m.thresholds)CHECK(dist(s.at,p)>2.24f);
                    for(const auto &s:m.sites)CHECK(dist(s,p)>1.09f && dist(Vec{s.sx,s.sz},p)>1.34f);
                    CHECK(contact.level>.79f);
                    CHECK(!woody || contact.kind==leafSound::Brush);
                }
                CHECK(std::abs(b.y+elevation(b,bits)-t.at.y)<.003f);
                CHECK(std::abs(b.h-t.scale*(b.thicket()?1.24f:woody?1.13f:.92f))<.001f);
                CHECK(b.w==b.d && std::abs(b.w-t.scale*(b.thicket()?2.24f:woody?1.24f:1.06f))<.001f);
                if(b.thicket()) {
                    CHECK(woody && standingRoom(p,0,bits));
                    int approaches=0;
                    for(int k=0;k<12;++k) {
                        const Vec dir=front(k*pi/6);
                        bool free=true;
                        for(int l=1;l<=8;++l)free&=standingRoom(p+dir*(l*.2f),0,bits);
                        if(free)++approaches;
                    }
                    CHECK(approaches>=2);
                    ++thickets;
                }
                auto id=size_t(&b-m.bushes.data());
                CHECK(id<matched.size() && !matched[id]);
                matched[id]=true;
            }
        }
        CHECK(next==int(species.copies.size()) && next>0);
    }
    for(int n:kinds)CHECK(n>0);
    if(area==mapSize::blackpine)for(int count:bank)CHECK(count>=5);
    CHECK(!matched.empty() && std::find(matched.begin(),matched.end(),false)==matched.end());
    CHECK(thickets>0);
    CHECK(raised==(area==mapSize::highcross?65*7:0));
    auto game=std::make_unique<Game>(733);
    game->bits=bits;
    for(auto &a:game->a)a.hp=0;
    const auto &b=*std::find_if(m.bushes.begin(),m.bushes.end(),[](const Block &x){return x.thicket();});
    auto &a=game->a[1];
    a={}; a.hp=100; a.pos=b; a.speed=4;
    r.gatherBrush(*game);
    CHECK(r.brushTouches.size()==1 && dist(r.brushTouches[0].root,b)<.001f);
    CHECK(int(r.brushTouches[0].packed)==128+256*128+65536*255);
    a.jump=.33f;
    r.gatherBrush(*game);
    CHECK(r.brushTouches.empty());
    a.jump=a.speed=0;
    r.gatherBrush(*game);
    CHECK(r.brushTouches.empty());
    std::cout<<mapSize::slug(area)<<": "<<matched.size()<<" stands of soft cover including "
             <<thickets<<" accessible mature shrubs\n";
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
        vegetation(*r,area);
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
