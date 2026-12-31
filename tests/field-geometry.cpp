// Check the final, compressed game meshes. Walkability alone cannot catch
// a visual barrier contributed after collision and navigation were baked.
#include "game.hpp"
#include "district-cull.hpp"
#include "district-instances.hpp"
#include "district-pages.hpp"
#include "district-fog.hpp"
#include "screen-lens.hpp"
#include <cmath>
#include <iostream>
#include <fstream>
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
    int material=0,faces=0,lastTriangle=-1;
    void test(P a,P ab,P ac,int mat,int index){
        // A triangle and a ray can straddle the same 4 m bin boundary.
        // Count that triangle once, even when both bins reference it.
        if(index==lastTriangle)return;
        lastTriangle=index;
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
        if(t>0 && t<1)++faces;
        if(t>0 && t<depth){depth=t;material=mat;}
    }
};
struct MeshInspection {
    static constexpr int half=int(mapSize::maxEdge/4)+1,side=2*half;
    vector<vector<int>> cells=vector<vector<int>>(side*side);
    vector<Sight> rays;
    static int cell(float s){return clamp(int(s*.25f+half),0,side-1);}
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
        // A visible opening must be clear of the final packed inner shell,
        // outer facade, decorations and hardware, including on upper floors.
        for(const auto &w:m.panes)for(float k:{-.35f,0.f,.35f}) {
            const Vec p=w.pos+w.axis()*(k*w.width),d=w.normal*.26f;
            P a{p.x+d.x,w.sill+w.height*.5f,p.z+d.z}, b{p.x-d.x,a.y,p.z-d.z};
            visit(a,b,a,[&](auto &group){group.push_back(int(rays.size()));});
            rays.push_back({"window",a,b-a});
        }
        // The finished reveal should give exactly one surface in the
        // packed mesh. Flush masonry behind a jamb, head or sill can pass
        // the opening test above and still flicker as the camera moves.
        for(const auto &w:m.panes) {
            auto reveal=[&](Vec center,float height,Vec dir,float rise) {
                const P a{center.x-dir.x,height-rise,center.z-dir.z};
                const P b{center.x+dir.x,height+rise,center.z+dir.z};
                visit(a,b,a,[&](auto &group){group.push_back(int(rays.size()));});
                rays.push_back({"window reveal",a,b-a});
            };
            const Vec face=w.pos+w.normal*.073f;
            for(float sign:{-1.f,1.f}) {
                reveal(face+w.axis()*(sign*w.width*.5f),w.sill+w.height*.43f,w.axis()*.012f,0);
                reveal(face+w.axis()*(w.width*.13f),w.sill+(sign>0?w.height:0),{},.012f);
            }
        }
        for(const auto &screen:m.receivers) {
            const Ray lens=screenLens(screen,bits);
            const P a{lens.a.x,lens.y,lens.a.z},b{lens.b.x,lens.h,lens.b.z};
            visit(a,b,a,[&](auto &group){group.push_back(int(rays.size()));});
            rays.push_back({"television",a,b-a});
        }
        // The deck perimeter and the cheeks of the staircase used to
        // put two triangles of different colours at the very same depth.
        // Check both sides and the back just below each upstairs floor.
        for(const auto &s:m.stairs)for(int level=1;level<s.levels;++level) {
            auto seam=[&](Vec center,Vec axis,float drop=.057f) {
                P a{center.x-axis.x*.011f,s.height(level)-drop,center.z-axis.z*.011f};
                P b{center.x+axis.x*.011f,a.y,center.z+axis.z*.011f};
                visit(a,b,a,[&](auto &group){group.push_back(int(rays.size()));});
                rays.push_back({"stair seam",a,b-a});
            };
            if(!s.runs.empty()){
                for(const auto &r:s.runs)if(r.hi==1) {
                    const Vec dir=s.side()*r.direction().x+s.axis*r.direction().z;
                    // The last nose is the edge of a single unbroken slab.
                    seam(s.point(r.b),dir);
                }
                continue;
            }
            for(float side:{-1.f,1.f})seam(s.point(side*1.08f,.618f),s.side()*side);
            seam(s.point(.411f,1.18f),s.axis);
            // The closing panel below the first landing and the uppermost
            // riser both reached the front of the stairwell.
            if(level==1) seam(s.point(-.52f,s.start),s.axis,.17f);
        }
        // Fire from a high window and back into it. The front panel
        // retracts, while the lintel, jamb and roof always provide cover.
        bits.liftTravel=44;
        const auto door=bits.shutter();
        const float floor=elevation(door,bits);
        auto liftRay=[&](P a,P b,bool cover){
            visit(a,b,a,[&](auto &group){group.push_back(int(rays.size()));});
            rays.push_back({cover?"cover":"lift opening",a,b-a});
            for(int pass=0;pass<2;++pass) {
                Ray ray{{a.x,a.z},{b.x,b.z},a.y,b.y};
                if((ray.loss(bits)>=1)!=cover) {
                    std::cerr<<area<<" lift "<<a.x<<", "<<a.y<<", "<<a.z<<" to "<<b.x<<", "<<b.y<<", "<<b.z<<" expected "<<cover<<"\n";
                    throw std::runtime_error("Lift cover mismatch");
                }
                std::swap(a,b);
            }
        };
        const auto pad=Exchange::cage(bits);
        for(float x:{-1.25f,0.f,1.25f}) {
            liftRay({pad.x+x,floor+5.f,pad.z+.12f},{pad.x+x,floor+1.6f,pad.z-.18f},true);
            for(float y:{1.56f,2.89f,2.97f,3.16f}) {
                const P a{pad.x+x,floor+y,door.z+.7f},b{pad.x+x,floor+y,door.z-.7f};
                liftRay(a,b,y>=2.91f);
                for(int travel=0;travel<=44;travel++) {
                    bits.liftTravel=uint8_t(travel);
                    Ray r{{a.x,a.z},{b.x,b.z},a.y,b.y};
                    if((r.loss(bits)>=1)!=(y>=2.91f || y>bits.shutter().y))
                        throw std::runtime_error("Lift shutter travel mismatch");
                }
            }
        }
        int n=0;
        for(const auto&t:m.thresholds)
            lane("door "+std::to_string(n++),t.at+t.out*.86f,t.at-t.out*.86f,.28f);
    }
    int placements(int area,const string &path) {
        WorldState bits(0x3fff,area);
        bits.liftTravel=44;
        auto game=std::make_unique<Game>();
        std::ifstream rows(path);
        if(!rows)throw std::runtime_error("Missing geometry checks "+path);
        int failed=0,cases=0,walks=0,solid=0,gaps=0,racks=0,points=0,street=0;
        auto check=[&](bool pass,const string &kind,P a){
            if (!pass && ++failed<=10)
                std::cerr<<path<<" / "<<kind<<" at "<<a.x<<", "<<a.y<<", "<<a.z<<"\n";
        };
        string kind;
        P a,b;
        const auto &sites=world(bits).sites;
        while(rows>>kind>>a.x>>a.y>>a.z>>b.x>>b.y>>b.z) {
            Vec u{a.x,a.z},v{b.x,b.z};
            if(kind=="case") {
                ++cases;
                // Check the game location and orientation, even when the
                // only usable approach was off to one side of the handle.
                check(std::count_if(sites.begin(),sites.end(),[&](auto &s){
                    return s.pool==Pool::Freight && dist(s.display(),u)<.005f &&
                           dist(s.facing(),v)<.001f && !blocked(s,bits);
                })==1,kind,a);
            } else if(kind=="rack") {
                ++racks;
                const float scale=b.y;
                int hits=0;
                for (const auto &s:sites) {
                    if (!s.rack) continue;
                    Vec q=(s.display()-u)*(1.f/scale);
                    if(q.len()>1)continue;
                    float deck=(s.sy-a.y)/scale;
                    check(s.loose() && s.shelf() && dist(s.facing(),v)<.001f &&
                          !blocked(s,bits) && std::abs(q.x*v.x+q.z*v.z-.16f)<.005f &&
                          std::abs(q.x*v.z-q.z*v.x)<.72f &&
                          std::min({std::abs(deck-.23f),std::abs(deck-.95f),std::abs(deck-1.67f)})<.005f,kind,a);
                    // A very short vertical probe through the feet of the find
                    // must meet a real deck in the packed, post-export mesh.
                    P top{s.sx,s.sy+.005f,s.sz},bottom{s.sx,s.sy-.005f,s.sz};
                    visit(top,bottom,top,[&](auto &group){group.push_back(int(rays.size()));});
                    rays.push_back({"rack support",top,bottom-top});
                    ++hits;
                }
                check(hits==1 || hits==2,"rack stock",a);
                points+=hits;
            } else if(kind.find("walk-")==0) {
                ++walks;
                for(int pass=0;pass<2;++pass) {
                    // A fixed 24-step crossing can advance a third of a metre
                    // in one frame through a long diagonal container. Test
                    // normal walk and full sprint at the simulation tick.
                    for (float speed : {3.85f,6.4f}) {
                        const int frames=std::max(24,int(std::ceil(dist(u,v)/(speed*tick))));
                        Vec at=u;
                        for(int j=0;j<frames;++j)move(at,(v-u)*(1.f/frames),bits);
                        check(!blocked(u,bits) && dist(at,v)<.002f,kind,a);
                    }
                    std::swap(u,v);
                }
            } else {
                const auto name=kind.substr(0,kind.find('-'));
                const bool cover=name=="cover",sheet=name=="sheet",prop=name!=kind;
                if(prop && (cover || sheet || name=="gap"))++street;
                else if(cover)++solid;
                else if(kind=="gap")++gaps;
                else throw std::runtime_error("Unknown test "+kind);
                visit(a,b,a,[&](auto &group){group.push_back(int(rays.size()));});
                rays.push_back({kind,a,b-a});
                const auto expected=[&](float loss) {
                    if(sheet)return loss>0 && loss<1;
                    if(cover)return loss>=1;
                    return prop ? loss==0 : loss<1;
                };
                for(int pass=0;pass<2;++pass) {
                    const Ray ray{u,v,a.y,b.y};
                    check(expected(ray.loss(bits)),"collision "+kind,a);
                    // A clear sightline must also be free of impact marks.
                    // Fire a zero-drop pulse along the same segment so glass
                    // can register a surface without stopping the shot.
                    if(prop) {
                        const auto shot=game->sweep(0,ray,{},bits,Game::NoTarget);
                        check((shot.trail.kind==Fx::Surface)==(sheet || cover) && expected(shot.loss),
                              "projectile "+kind,a);
                    }
                    std::swap(u,v);
                }
            }
        }
        const int expected=std::count_if(sites.begin(),sites.end(),[](auto &s){
            return s.rack;
        });
        if(!rows.eof() || !cases || !walks || !racks || !street || points!=expected || (area==1 && !(solid && gaps)))
            throw std::runtime_error("Incomplete geometry checks "+path);
        std::cout<<area<<" / "<<cases<<" freight cases, "<<walks<<" working aisles, "
                 <<points<<" shelf points on "<<racks<<" racks, "<<solid<<" bridge members, "<<gaps<<" openings, "
                 <<street<<" street sightlines\n";
        return failed;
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
        const bool shared=DistrictInstances::marked(reinterpret_cast<const uint8_t*>(part.data()));
        const bool paged=DistrictPageIndex::marked(reinterpret_cast<const uint8_t*>(part.data()));
        int cursor=3;
        for(size_t j=0;j<batches.size();j+=6){
            auto b=batches.data()+j;
            if(b[0]!=cursor || !(b[1]>0 && b[1]<=header[1]-cursor) || int(b[1])%3)
                throw std::runtime_error("Bad batch");
            auto point=[&](Packed v){
                return P{v.x/float(mapSize::localUnits)+b[2],v.y/float(mapSize::localUnits)+mapSize::batchOriginY(b[5]),v.z/float(mapSize::localUnits)+b[3]};
            };
            for(int left=int(b[1]);left>0;){
                int count=std::min(left,int(part.size()));
                read(part.data(),count*sizeof(Packed));
                cursor+=count;left-=count;
                if(b[5]==2 || b[5]==4)continue; // far proxy and animated boots
                for(int i=0;i<count;i+=3) {
                    // At the handoff even a wind-blown tip must already
                    // be fog-coloured and still have full coverage.
                    if(b[5]==0 && DistrictRanges::crown(part[i].material,part[i].extra[2])) {
                        for(int j=i;j<i+3;j++) {
                            const float r=std::hypot(float(part[j].x),float(part[j].z))/mapSize::localUnits+.7f;
                            const float handoff=fog::draw+b[4];
                            if(handoff-r<fog::horizon || handoff+r>fog::treeFade)
                                throw std::runtime_error("Uncovered tree at district cutoff in "+path);
                        }
                    }
                    P a=point(part[i]),u=point(part[i+1]),v=point(part[i+2]);
                    P ab=u-a,ac=v-a;
                    visit(a,u,v,[&](auto &group){
                        for(int k:group)rays[k].test(a,ab,ac,part[i].material,cursor-count+i);
                    });
                }
            }
        }
        if(cursor!=header[1])throw std::runtime_error("Incomplete mesh");
        if(shared){
            vector<uint8_t> surface(mapSize::surface*mapSize::surface*4);
            read(surface.data(),surface.size());
            DistrictInstances props;
            props.read(read,[&](const auto &points,const auto &v,const auto &){
                const auto pos=[](V3 p){return P{p.x,p.y,p.z};};
                const auto a=pos(points[0]),b=pos(points[1]),c=pos(points[2]);
                visit(a,b,c,[&](auto &group){
                    for(int k:group)rays[k].test(a,b-a,c-a,v.material,cursor);
                });
                cursor+=3;
            });
            if(paged)DistrictPageIndex{}.read(read,int(header[1]));
            if(!props.copyCount || gzgetc(data.get())!=-1 || !gzeof(data.get()))throw std::runtime_error("Bad mesh tail");
        }
    }
    int report(const string &map) const {
        int bad=0;
        for(const auto &r:rays)if(((r.name=="stair seam" || r.name=="window reveal")?r.faces!=1:(r.depth<1)!=(r.name=="cover" ||
            r.name.find("cover-")==0 || r.name.find("sheet-")==0 || r.name=="rack support")) && ++bad<=10)
            std::cerr<<map<<" / "<<r.name<<" hit "<<r.faces<<" faces, material "<<r.material
                     <<" at "<<r.at.x+r.depth*r.dir.x<<", "<<r.at.z+r.depth*r.dir.z<<"\n";
        std::cout<<map<<" / "<<rays.size()<<" rendered sightlines, "<<bad<<" obstructions\n";
        return bad;
    }
};
}
int main(int argc,char **argv)try {
    if(argc!=3)return 1;
    int errors=0;
    for(int i:dc::mapSize::rotation){
        const std::string name=dc::mapSize::slug(i);
        MeshInspection s(i);
        errors+=s.placements(i,argv[2]+name+".checks");
        s.scan(argv[1]+name+".bin.gz");
        errors+=s.report(name);
    }
    return errors?1:0;
} catch(const std::exception &e){
    std::cerr<<e.what()<<"\n";
    return 1;
}
