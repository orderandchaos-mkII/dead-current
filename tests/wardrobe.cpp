#include "app.hpp"
#include "mesh-check.hpp"
#include "human-pose.hpp"
#include "receiver.hpp"
#include "wardrobe-save.hpp"
#include <filesystem>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <set>
#include <string_view>

namespace {
using namespace dc;
namespace w=dc::wear;
#define CHECK(x) do{if(!(x))throw std::runtime_error(string(__func__)+" line "+std::to_string(__LINE__)+" " #x);}while(false)

string bytes(const Profile &u) {
    std::ostringstream out;
    CHECK(writeProfile(out,u));
    return out.str();
}
void catalogue() {
    w::Wardrobe stock;
    CHECK(stock.valid() && stock.untouched() && stock.count()==14);
    std::set<w::Id> ids;
    std::set<string> names;
    for(int line=1;line<w::Lines;++line) {
        CHECK(!w::piece(w::bundle(line)) && ids.insert(w::bundle(line)).second);
        for(int part=0;part<w::Parts;++part) {
            auto id=w::item(line,part);
            CHECK(w::piece(id) && ids.insert(id).second);
            CHECK(names.insert(w::catalogue[line].pieces[part]).second);
            CHECK(stock.owns(id)==(line<=w::Dock));
            for(int dye=0;dye<w::Dyes;++dye) {
                w::Outfit look;
                look.set(part,line,dye);
                CHECK(look.valid() && look.line(part)==line && look.dye(part)==dye);
                CHECK(stock.permits(look)==stock.owns(id));
            }
        }
    }
    CHECK(!stock.grant(0) && !stock.grant(w::item(w::Signal,13)) && !stock.grant(w::bundle(0)));
    CHECK(!stock.grant(w::item(w::Lines,0)) && !stock.grant(w::bundle(w::Lines)));
    CHECK(!stock.grant(65535) && stock.count()==14);
    auto full=stock;
    CHECK(full.grant(w::item(w::Signal,w::Hat)) && full.grant(w::item(w::Signal,w::Hat)));
    CHECK(full.count()==15 && full.grant(w::bundle(w::Signal)) && full.count()==21);
    CHECK(full.grant(w::bundle(w::Signal)) && full.count()==21 && full.valid());
    for(int i=15;i<=w::total;++i) {
        auto before=stock;
        const auto key=stock.discover(91);
        CHECK(!before.owns(key) && stock.owns(key) && stock.count()==i && stock.valid());
    }
    CHECK(stock.owned==w::all && !stock.discover(0) && !stock.latest);
    auto broken=stock;
    broken.owned[w::Lines]=1;
    CHECK(!broken.valid());
    broken=stock;
    broken.owned[1]=0;
    CHECK(!broken.valid());
    CHECK(w::total==42);
    for(int retired:{1,6,7})CHECK(!stock.grant(w::Id((w::Signal<<4)|retired)));
    for(int i=0;i<raiderCount;++i) {
        auto look=w::Outfit::issue(i);
        CHECK(look.valid() && stock.permits(look) && look.torso()==i);
        look.set(w::Coat,w::Courier);
        CHECK(!look.choice(w::Jacket) && look.line(w::Coat)==w::Courier);
        look.set(w::Jacket,w::Dispatch);
        CHECK(!look.choice(w::Coat) && look.line(w::Jacket)==w::Dispatch);
        look.codes[w::Coat]=w::Courier;
        CHECK(!stock.permits(look));
    }
    w::Outfit malformed;
    for(int byte:{16,14,255,160,165}) {
        malformed.codes[0]=uint8_t(byte);
        CHECK(!stock.permits(malformed));
    }
}
void saves() {
    Profile u;
    for(int table:{0,1}) {
        if(table)CHECK(u.table.add(Patch));
        auto old=bytes(u);
        CHECK(old.find("WR02")==string::npos && (old.find("SORT")!=string::npos)==bool(table));
        Profile copy;
        copy.wardrobe.discover(5);
        std::istringstream legacy(old);
        CHECK(readProfile(legacy,copy) && copy.wardrobe.untouched() && bytes(copy)==old);
        CHECK(copy.wardrobe.grant(w::bundle(w::Wraith)));
        copy.wardrobe.voice=3;
        copy.wardrobe.look=w::Outfit::issue(2);
        copy.wardrobe.look.set(w::Coat,w::Wraith,w::Rose);
        copy.wardrobe.look.uncover();
        copy.wardrobe.discover(47);
        auto file=bytes(copy);
        CHECK(file.substr(0,4)=="DC17" && file.find("WR02")!=string::npos);
        Profile restored;
        std::istringstream input(file);
        CHECK(readProfile(input,restored) && bytes(restored)==file);
        CHECK(restored.wardrobe.latest==copy.wardrobe.latest && restored.valid());
        // Build a real legacy envelope including the optional sorting table.
        // Ownership bits and discovery IDs must survive the reduced catalogue.
        auto active=file;
        const auto at=active.find("WR02");
        active.replace(at,4,"WR01");
        const auto mask=at+4;
        for(int i:{1,2,6})active[mask+2*i]|=uint8_t((1<<1)|(1<<6)|(1<<7));
        std::array<uint8_t,50> presets{};
        presets[4]=w::Courier;
        presets[30]=w::Dock;
        presets[31]=w::Dock;
        presets[34]=w::Courier;
        presets[35]=w::Wraith+(w::Rose<<4);
        presets[36]=w::Courier;
        presets[37]=w::Dock;
        presets[39]=w::Courier;
        active.replace(mask+sizeof(w::Ownership)+2,sizeof(w::Outfit),
                       reinterpret_cast<const char *>(presets.data()),presets.size());
        auto checkLegacy=[&](string data) {
            uint32_t hash=2166136261u;
            for(size_t i=0;i+sizeof(hash)<data.size();++i)hash=(hash^uint8_t(data[i]))*16777619u;
            std::memcpy(data.data()+data.size()-sizeof(hash),&hash,sizeof(hash));
            std::istringstream input(data);
            Profile upgraded;
            CHECK(readProfile(input,upgraded) && upgraded.valid());
            CHECK(upgraded.table.slots()==copy.table.slots() && upgraded.gear.worn==copy.gear.worn);
            const auto &wardrobe=upgraded.wardrobe;
            CHECK(wardrobe.voice==3 && wardrobe.look.choice(w::Face)==3);
            CHECK(wardrobe.look.dye(w::Coat)==w::Rose && !wardrobe.look.choice(w::Jacket));
            CHECK(wardrobe.look.line(w::Hat)==w::Dock && wardrobe.look.line(w::Trousers)==w::Courier);
            CHECK(wardrobe.owned==copy.wardrobe.owned && bytes(upgraded).find("WR02")!=string::npos);
            return wardrobe.latest;
        };
        CHECK(checkLegacy(active)==copy.wardrobe.latest);
        active[mask+sizeof(w::Ownership)]=uint8_t((w::Wraith<<4)|1);
        CHECK(!checkLegacy(active));
        file[file.find("WR02")+8]^=2;
        std::istringstream corrupt(file);
        CHECK(!readProfile(corrupt,restored) && bytes(restored)==bytes(copy));
        restored.wardrobe.look.set(w::Mask,w::Lines);
        std::ostringstream sink;
        CHECK(!writeProfile(sink,restored));
    }
    // The LAN host recovers the closet and hunt totals. Client-supplied keys cannot
    // provide a filename, grant anything or replace the host inventory.
    const auto dir=std::filesystem::temp_directory_path()/("dc-looks-"+std::to_string(std::random_device{}()));
    CHECK(std::filesystem::create_directory(dir));
    auto root=dir.string()+"/";
    auto key=w::bookmark(root+"key");
    CHECK(key!=w::Guest{} && key==w::bookmark(root+"key") && key!=w::bookmark(root+"visitor"));
    CHECK(w::guestFile("",key).empty() && w::guestFile(root,{}).empty());
    auto path=w::guestFile(root,key);
    w::GuestBook host;
    host.open(path,u.wardrobe,u.horrorKills,u.tolerance);
    CHECK(u.wardrobe.untouched());
    CHECK(u.wardrobe.discover(8));
    u.wardrobe.voice=2;u.wardrobe.look.apply(w::Dock);
    CHECK(host.flush(u.wardrobe,u.horrorKills,u.tolerance));
    HuntRecord kills{};
    w::GuestBook prior;
    Tolerance tolerance;
    prior.open(path,u.wardrobe,kills,tolerance);
    CHECK(kills==HuntRecord{});
    kills[2]=312;
    CHECK(prior.flush(u.wardrobe,kills,tolerance)); // No wardrobe edits needed to save a kill.
    tolerance={65,2};
    CHECK(prior.flush(u.wardrobe,kills,tolerance));
    w::Wardrobe persisted;
    w::GuestBook again;
    again.open(path,persisted,u.horrorKills,u.tolerance);
    CHECK(kills==u.horrorKills && u.tolerance==tolerance);
    CHECK(persisted.owned==u.wardrobe.owned && persisted.voice==2 && persisted.look.codes==u.wardrobe.look.codes);
    CHECK(!persisted.owns(w::item(w::Wraith,w::Boots)));
    persisted.look.apply(w::Wraith);
    CHECK(!again.flush(persisted,HuntRecord{},u.tolerance));
    again.open(path,persisted,u.horrorKills,u.tolerance);
    CHECK(kills==u.horrorKills);
    CHECK(persisted.valid() && persisted.look.line(w::Jacket)==w::Dock);
    for(auto file:{root+"key",root+"visitor",path})std::filesystem::remove(file);
    std::filesystem::remove(dir);
}
size_t fingerprint(const Renderer &r) {
    CHECK(r.data.size()>100 && r.data.size()%3==0);
    for(const auto &v:r.data) {
        CHECK(std::isfinite(v.p.x+v.p.y+v.p.z+v.n.x+v.n.y+v.n.z+v.c.x+v.c.y+v.c.z));
    }
    const std::string_view mesh(reinterpret_cast<const char*>(r.data.data()),r.data.size()*sizeof(Vertex));
    return std::hash<std::string_view>{}(mesh);
}
void silhouettes() {
    using Cover=w::Cover;
    auto renderer=std::make_unique<Renderer>();
    auto &r=*renderer;
    auto render=[&](int role,const w::Outfit &look,Item head,float range=0,bool fitting=false) {
        Actor a{};
        a.dress(role,look,{head,Weave,Webbing,Courier});
        CHECK(a.validDress() && a.raider()==role && a.fit.shield()==(head==Visor));
        a.hp=maxHealth;a.swing.grip=Grip::Fists;
        r.data.clear();
        r.human(a,0,{range,0},0,{},1,-1,nullptr,nullptr,false,fitting);
        return fingerprint(r);
    };
    for(int role=0;role<raiderCount;++role) {
        for(int hat=0;hat<w::Lines;++hat)for(int coat=0;coat<w::Lines;++coat) {
            auto style=w::Outfit::issue(role);
            style.set(w::Hat,hat,hat?w::Rose:0);
            if(coat)style.set(w::Coat,coat);
            const auto saved=style.codes;
            const auto bare=style.worn(false).headwear(false);
            if(hat==w::Wraith)CHECK(bare.cover==Cover::Hood && !bare.folded());
            else if(hat)CHECK(bare.cover==Cover::Hat);
            else if((role<2 && !coat) || coat==w::Dock || coat==w::Signal || coat==w::Wraith)
                CHECK(bare.cover==Cover::Hood);
            else CHECK(bare.cover==Cover::Bare);
            const auto dressed=style.worn(true);
            CHECK(dressed.matches(true) && style.codes==saved);
            const auto helmet=dressed.headwear(true);
            CHECK(helmet.cover==Cover::Helmet && helmet.folded()==(bare.hood>=0));
            CHECK(dressed.line(w::Hat)==(hat==w::Wraith?w::Wraith:0));
            if(hat==w::Wraith)CHECK(dressed.dye(w::Hat)==w::Rose);
            CHECK(style.worn(false).codes==saved);
        }
        for(float range:{0.f,16.f,31.f,-1.f}) {
            auto mesh=[&](const w::Outfit &look,Item item){return render(role,look,item,std::abs(range),range<0);};
            w::Outfit standard;
            const auto shell=mesh(standard,Shell);
            CHECK(shell!=mesh(standard,None) && shell!=mesh(standard,Visor));
            for(int hat=1;hat<w::Wraith;++hat) {
                w::Outfit style;
                style.set(w::Hat,hat,w::Rose);
                CHECK(mesh(style,None)!=mesh(standard,None));
                // No stray peak, ear piece or colour from a hidden hat.
                CHECK(mesh(style,Shell)==shell);
            }
            standard.set(w::Hat,w::Wraith);
            CHECK(mesh(standard,Shell)!=shell);
        }
    }
    // Each catalogue choice and colour must visibly change the live
    // garment. This catches a valid save with missing draw calls.
    for(int part=0;part<w::Parts;++part) {
        const Item head=part==w::Hat?None:Shell;
        std::set<size_t> looks;
        for(int line=0;line<w::Lines;++line)for(int dye=0;dye<(line?w::Dyes:1);++dye) {
            w::Outfit style;
            style.set(part,line,dye);
            const auto result=render(1,style,head);
            if(!looks.insert(result).second)throw std::runtime_error(
                string("Duplicate render ")+w::catalogue[line].pieces[part]+" / "+w::dyeNames[dye]);
        }
    }
}
// Compare the uppermost surfaces sampled on a grid in the XZ plane.
struct DepthGrid {
    static constexpr int side=192;
    std::array<float,side*side> top;
    void draw(const meshcheck::Shape &piece) {
        top.fill(-1000);
        for(const auto &t:piece.faces) {
            const auto origin=t.v[0],a=t.v[1]-origin,b=t.v[2]-origin;
            const float area=a.x*b.z-a.z*b.x;
            if(std::abs(area)<.01f)continue; // edge on to the overhead view
            auto start=[](float v){return std::max(0,int((v+side-1)/2));};
            for(int j=start(t.bounds.lo.z);j<side && 2*j+1-side<=t.bounds.hi.z;++j)
                for(int i=start(t.bounds.lo.x);i<side && 2*i+1-side<=t.bounds.hi.x;++i) {
                    const float x=2*i+1-side-origin.x,z=2*j+1-side-origin.z;
                    const float u=(x*b.z-z*b.x)/area,v=(z*a.x-x*a.z)/area;
                    if(u<0 || v<0 || u+v>1)continue;
                    auto &h=top[j*side+i];
                    h=std::max(h,origin.y+a.y*u+b.y*v);
                }
        }
    }
    // A frame can sit inside a brim but must never become its top surface.
    bool breaksThrough(const DepthGrid &cover,V3 &point) const {
        for(int i=0;i<side*side;++i) {
            // Ignore the open space below the eye line and the neck.
            if(top[i]<0 || cover.top[i]<-40 || top[i]<=cover.top[i]+.1f)continue;
            point={float(2*(i%side)+1-side),top[i],float(2*(i/side)+1-side)};
            return true;
        }
        return false;
    }
};
// Keep internal mounting hardware with the liner. The exposed mask,
// shield, light and hose must clear the other hard parts of the kit.
void headgear() {
    using G=GarmentRange;
    auto renderer=std::make_unique<Renderer>();
    auto &r=*renderer;
    vector<G> seams;
    std::array<meshcheck::Shape,G::Hose+1> pieces;
    std::array<meshcheck::Box,6> seats;
    DepthGrid hat,under;
    constexpr const char *names[]={"collar","liner","cover","goggles","mask","shield","lamp","hose"};
    int count=0;
    auto draw=[&](int role,Item item,int cap,int lens,int mask,int coat,float range,float pitch) {
        const bool helmet=item!=None;
        w::Outfit look=w::Outfit::issue(role);
        look.set(w::Accessory,!mask?w::Radio:w::NoExtra);
        look.set(w::Hat,cap);
        look.set(w::Goggles,lens);
        look.set(w::Mask,mask);
        if(coat)look.set(w::Coat,coat);
        Actor actor{};
        const bool lit=mask!=0 && mask!=w::Off;
        actor.dress(role,look,{item,None,None,None},lit);
        actor.hp=maxHealth;
        actor.swing.grip=Grip::Fists;
        actor.pitch=pitch;
        CHECK(actor.validDress());
        r.data.clear();
        seams.clear();
        r.human(actor,0,{range,0},0,{},1,-1,nullptr,nullptr,false,true,&seams);
        // Undo head pitch so looking down cannot hide an exposed corner.
        const V3 head=HumanPose(actor,0,range<10).head;
        const V3 ahead{0,std::sin(.78f*pitch),std::cos(.78f*pitch)};
        const V3 up=V3::cross(ahead,{1,0,0});
        for(auto &piece:pieces)piece.clear();
        for(size_t i=0;i<seams.size();++i) {
            const auto &s=seams[i];
            if(s.part<G::Collar || (lit && s.part==G::Head))continue;
            const auto end=i+1<seams.size()?seams[i+1].begin:r.data.size();
            CHECK(s.begin<=end && (end-s.begin)%3==0);
            for(size_t j=s.begin;j<end;++j) {
                const auto d=r.data[j].p-head;
                r.data[j].p={d.x,meshcheck::dot3(d,up),meshcheck::dot3(d,ahead)};
            }
            pieces[s.part].append(r,s.begin,end);
        }
        auto present=[&](G::Part part){return !pieces[part].faces.empty();};
        const auto cover=look.headwear(helmet).cover;
        CHECK(present(G::HeadCover)==(cover!=w::Cover::Bare));
        CHECK(present(G::Eyewear)==(lens!=w::Off));
        CHECK(present(G::Respirator)==(mask!=w::Off));
        CHECK(present(G::Hose)==(!mask && range<10));
        CHECK(present(G::Guard)==(item==Visor));
        CHECK(present(G::Headlamp)==lit);
        auto failure=[&](G::Part a,G::Part b,V3 point) {
            std::ostringstream msg;
            msg<<names[a-G::Collar]<<" intersects "<<names[b-G::Collar]<<" at "
               <<point.x<<","<<point.y<<","<<point.z<<" mm, role "<<role<<", gear "<<int(item)
               <<", cap "<<cap<<", goggles "<<lens<<", mask "<<mask<<", coat "<<coat
               <<", range "<<range<<", pitch "<<pitch;
            throw std::runtime_error(msg.str());
        };
        auto clear=[&](G::Part a,G::Part b) {
            V3 point{};
            if(pieces[a].intersects(pieces[b],point))failure(a,b,point);
        };
        if(present(G::HeadCover)) {
            const auto &shell=pieces[G::HeadCover];
            // Compare each combination to the unadorned cap or shell,
            // including the same shell with its face shield fitted.
            auto &seat=seats[(coat?3:0)+(range<10?0:range<24?1:2)];
            if(!lens && !mask && item!=Visor)seat=shell.bounds;
            if(std::abs(shell.bounds.lo.y-seat.lo.y)>.1f || std::abs(shell.bounds.hi.y-seat.hi.y)>.1f) {
                std::ostringstream msg;
                msg<<"Headwear moved from "<<seat.lo.y<<".."<<seat.hi.y<<" to "<<shell.bounds.lo.y
                   <<".."<<shell.bounds.hi.y<<" mm, role "<<role<<", gear "<<int(item)<<", cap "<<cap
                   <<", goggles "<<lens<<", mask "<<mask<<", range "<<range<<", pitch "<<pitch;
                throw std::runtime_error(msg.str());
            }
            if(!lit) {
                hat.draw(shell);
                for(auto part:{G::Head,G::Eyewear}) {
                    under.draw(pieces[part]);
                    V3 point{};
                    if(under.breaksThrough(hat,point))failure(part,G::HeadCover,point);
                }
            }
            // Both pupils should remain visible under the low brow.
            for(float x:{-55.f,55.f})for(float y:{-12.f,12.f})
                CHECK(!shell.blocks({x,y,45},{x,y,320}));
        }
        for(auto part:{G::Respirator,G::Headlamp,G::Hose}) {
            clear(part,G::HeadCover);
            clear(part,G::Guard);
        }
        clear(G::Guard,G::HeadCover);
        clear(G::Eyewear,G::Guard);
        clear(G::Eyewear,G::Respirator);
        clear(G::Eyewear,G::Headlamp);
        clear(G::Eyewear,G::Hose);
        for(auto part:{G::Eyewear,G::Respirator,G::Guard})clear(part,G::Collar);
        // A brim could also completely hide the bulb without intersecting it.
        if(lit) {
            const auto &lamp=pieces[G::Headlamp].bounds;
            const V3 center=(lamp.lo+lamp.hi)*.5f;
            CHECK(!pieces[G::HeadCover].blocks(center,center+V3{0,0,300}));
        }
        ++count;
    };
    // Cross every head covering with both independent face slots.
    // Rotate through the three view angles at each distance threshold.
    constexpr float angles[]={-.62f,0,.64f};
    auto options=[](int slot) {
        std::vector<int> choices;
        for(int v=0;v<=w::Off;++v)if(v<w::Lines || w::classic(slot,v))choices.push_back(v);
        return choices;
    };
    for(int role=0;role<raiderCount;++role)
        for(int cap:options(w::Hat))
            for(Item item:{None,Shell,Visor}) {
                if(item!=None && cap)continue; // found helmets have one fixed cut
                for(int lens:options(w::Goggles))
                    for(int mask:options(w::Mask)) {
                        int phase=role+cap+lens+mask;
                        for(float range:{0.f,10.f,24.f}) {
                            const float pitch=angles[phase++%3];
                            draw(role,item,cap,lens,mask,0,range,pitch);
                            if(!cap && role>=2)draw(role,item,cap,lens,mask,w::Dock,range,pitch);
                        }
                    }
            }
    std::cout<<count<<" headgear fits checked\n";
}
// The last ring in garmentSleeve is 32 cm along the rest sleeve. Test
// the end faces themselves. Checking only the elbow joint misses a cap
// whose centre is below the screen but whose top edge is still visible.
void sleeveEnds(const Renderer &r,int expected=2) {
    int triangles=0;
    for(size_t i=0;i+2<r.data.size();i+=3){
        auto hem=[](const Vertex &v){return std::abs(v.paint.y+.52f)<.00001f;};
        if(!hem(r.data[i]) || !hem(r.data[i+1]) || !hem(r.data[i+2]))continue;
        ++triangles;
        for(int j=0;j<3;j++){
            const auto p=r.data[i+j].p;
            CHECK(View::deviceFocal*p.y+p.z<0.f);
        }
    }
    CHECK(triangles==6*expected);
}
void sleeveTravel(Renderer &r) {
    w::Outfit look;
    look.set(w::Coat,w::Courier,w::Pearl);
    for(auto frame:frames){
        Player p;
        p.gear.active=isSidearm(frame)?Holster:Sling;
        auto &k=p.gear.arms[p.gear.active];
        k=Kit{frame};
        p.reloadSpan=k.reloadSeconds(k.capacity());
        p.reloadCount=k.capacity();
        for(int i=0;i<=24;++i){
            const float t=i/24.f;
            View v;
            auto draw=[&]{
                r.data.clear();
                r.device(p,v,Swing{p.grip()},{},{},1.47f,look);
                sleeveEnds(r);
            };
            p.reload=0;
            v.ads=t;p.shotAge=2;draw();
            v.ads=0;p.shotAge=k.cooldown()*t;draw();
            p.shotAge=2;v.gait.phase=t*2*pi;v.gait.move=v.gait.run=1;draw();
            v.gait={};p.reload=p.reloadSpan*(1-t);draw();
        }
    }
}
// Project the same hip-fire triangles as scene.vert. A sleeve can have
// the right fabric in the vertex buffer but sit offscreen or behind a gun.
void visibleSleeves(Renderer &r) {
    DepthGrid cloth,other;
    meshcheck::Shape fabric,rest;
    constexpr int width=DepthGrid::side,height=width*9/16;
    constexpr int offset=(width-height)/2*width;
    for(auto frame:frames)for(int slot:{w::Coat,w::Jacket})for(int line=1;line<w::Lines;++line) {
        Player p{};
        p.gear.active=isSidearm(frame)?Holster:Sling;
        p.gear.arms[p.gear.active]=Kit{frame};
        auto draw=[&](int dye) {
            w::Outfit look;
            look.set(slot,line,dye);
            r.data.clear();
            r.device(p,{},Swing{p.grip()},{},{},1.47f,look);
        };
        draw(w::Ink);
        const auto carbon=r.data;
        draw(w::Pearl);
        sleeveEnds(r);
        CHECK(r.data.size()==carbon.size() && r.data.size()%3==0);
        fabric.clear();rest.clear();
        for(size_t i=0;i<r.data.size();i+=3) {
            // Only count whole triangles ahead of the near plane.
            // Interpolate reciprocal depth to find the nearest surface.
            meshcheck::Face face;
            bool behind=false;
            for(int j=0;j<3;++j) {
                const auto q=r.data[i+j].p;
                if(q.z<=.035f){behind=true;break;}
                const float scale=height*View::deviceFocal/q.z;
                face.v[j]={q.x*scale,1/q.z,q.y*scale};
                face.bounds.add(face.v[j]);
            }
            if(behind)continue;
            auto &part=r.data[i].c.x!=carbon[i].c.x?fabric:rest;
            part.faces.push_back(face);
        }
        cloth.draw(fabric);other.draw(rest);
        int visible=0;
        for(int i=offset;i<offset+width*height;++i)visible+=cloth.top[i]>other.top[i];
        // Even the shortest grip must show at least 0.5% of the frame
        // in the selected dye, excluding gloves, trim and bindings.
        if(visible*200<width*height)throw std::runtime_error(
            string("Hidden sleeve ")+w::catalogue[line].pieces[slot]+" / "+items[frame].name);
    }
}
void sleeves() {
    auto renderer=std::make_unique<Renderer>();
    auto &r=*renderer;
    r.width=1280;r.height=720;
    visibleSleeves(r);
    sleeveTravel(r);
    r.detailTier=3;
    visibleSleeves(r);
    sleeveTravel(r);
    r.detailTier=0;
    // Measure each arm section alone. A different hem, hood or open
    // jacket front can otherwise make a stale sleeve look like a pass.
    auto arms=[&](const w::Outfit &look,int role,float range) {
        Actor a{};
        a.dress(role,look,{Shell,Weave,Webbing,Courier});
        a.hp=maxHealth;
        a.swing.grip=Grip::Fists;
        r.data.clear();
        vector<GarmentRange> seams;
        r.human(a,0,{std::abs(range),0},0,{},1,-1,nullptr,nullptr,false,range<0,&seams);
        std::array<size_t,4> result{};
        for(size_t i=0;i+1<seams.size();++i) {
            const auto &s=seams[i];
            if(s.part!=GarmentRange::Upper && s.part!=GarmentRange::Sleeve)continue;
            auto &part=result[2*(s.side>0)+(s.part==GarmentRange::Sleeve)];
            if(part)continue;
            const auto count=seams[i+1].begin-s.begin;
            CHECK(count && count%3==0);
            part=std::hash<std::string_view>{}({reinterpret_cast<const char*>(r.data.data()+s.begin),count*sizeof(Vertex)});
        }
        for(auto h:result)CHECK(h);
        return result;
    };
    auto game=std::make_unique<Game>(86);
    CHECK(game->command(0,{Action::Deploy}));
    game->launch(0,{0,-1},false);
    CHECK(game->a[0].fall.active());
    enum Pose { Ready, Aiming, Reload, Unarmed, Phone, Thrown };
    auto firstPerson=[&](const w::Outfit &look,Pose pose,int role=0) {
        r.data.clear();
        const w::Sleeves sleeves{look};
        if(pose==Thrown) {
            auto a=game->a[0];
            a.dress(role,look,{Shell,Weave,Webbing,Courier});
            r.thrownActor(a,game->bits,a.pos,true);
        } else if(pose==Phone) {
            r.receiveCall({},1,Receiver::cradle(game->bits.district,0,game->bits),{},1.47f,sleeves);
            sleeveEnds(r,1);
        } else {
            Player p{};
            p.gear.active=Sling;p.gear.arms[Sling]=Kit{Lumen};
            p.holstered=pose==Unarmed;
            if(pose==Reload){p.reloadSpan=1;p.reload=.53f;}
            View v;
            v.ads=pose==Aiming?1.f:0.f;
            r.device(p,v,Swing{p.grip()},{},{},1.47f,sleeves);
            sleeveEnds(r);
        }
        return fingerprint(r);
    };
    for(int arm:{w::WorkCuffs,w::Prosthesis}) {
        w::Outfit look;
        look.set(w::Armwear,arm);
        std::set<size_t> fitted;
        for(int slot:{w::Coat,w::Jacket})for(int line=1;line<w::Lines;++line) {
            look.set(slot,line,w::Pearl);
            CHECK(fitted.insert(firstPerson(look,Ready)).second);
            auto plain=look;plain.set(w::Armwear,w::Plain);
            for(auto pose:{Ready,Aiming,Reload,Unarmed,Phone,Thrown})
                CHECK(firstPerson(plain,pose)!=firstPerson(look,pose));
        }
    }
    std::set<size_t> issued,distinct;
    for(int role=0;role<raiderCount;++role)
        CHECK(issued.insert(firstPerson(w::Outfit::issue(role),Ready,role)).second);
    for(int cut=1;cut<w::Lines;++cut) {
        w::Outfit look;
        look.set(w::Trousers,w::Dock);
        look.set(w::Coat,cut);
        auto under=look,dyed=look;
        under.set(w::Jacket,w::Courier,w::Cobalt);
        dyed.set(w::Coat,cut,w::Rose);
        for(int role=0;role<raiderCount;++role)for(float range:{-1.f,0.f,16.f,31.f}) {
            const auto original=arms(look,role,range),changed=arms(dyed,role,range);
            CHECK(arms(under,role,range)!=original);
            for(int part=0;part<4;++part)CHECK(changed[part]!=original[part]);
        }
        for(auto pose:{Ready,Aiming,Reload,Unarmed,Phone,Thrown}) {
            const auto original=firstPerson(look,pose);
            CHECK(firstPerson(under,pose,4)!=original);
            CHECK(firstPerson(dyed,pose)!=original);
        }
        for(int dye=0;dye<w::Dyes;++dye) {
            look.set(w::Coat,cut,dye);
            CHECK(distinct.insert(firstPerson(look,Ready)).second);
        }
    }
    for(int cut=1;cut<w::Lines;++cut)for(int tint=0;tint<w::Dyes;++tint) {
        w::Outfit jacket;
        jacket.set(w::Jacket,cut,tint);
        const auto mesh=firstPerson(jacket,Ready);
        CHECK(!issued.count(mesh) && distinct.insert(mesh).second);
    }
}
// A pocket or raised heel should never stick out through a side panel.
// A visible leg in the open front slit is fine.
void coatFit() {
    using G=GarmentRange;
    auto renderer=std::make_unique<Renderer>();
    auto &r=*renderer;
    vector<G> seams;
    meshcheck::Shape hem,leg;
    int checked=0;
    auto check=[&](w::Outfit style,int cut,float distance,float speed,bool crouch,float time) {
        style.set(w::Coat,cut);
        Actor a{};
        a.dress(0,style);
        a.hp=maxHealth;a.swing.grip=Grip::Long;
        a.speed=speed;a.pose=crouch;
        r.data.clear();seams.clear();
        r.human(a,time,{distance,0},0,{},1,-1,nullptr,nullptr,false,false,&seams);
        for(float side:{-1.f,1.f}) {
            hem.clear();leg.clear();
            for(size_t i=0;i+1<seams.size();++i) {
                const auto &s=seams[i];
                if(s.side!=side)continue;
                if(s.part==G::Hem)hem.append(r,s.begin,seams[i+1].begin);
                if(s.part==G::Thigh || s.part==G::Knee || s.part==G::Shin || s.part==G::Boot || s.part==G::Calf)
                    leg.append(r,s.begin,seams[i+1].begin);
            }
            CHECK(!hem.faces.empty() && !leg.faces.empty());
            V3 where;
            if(hem.intersects(leg,where))throw std::runtime_error(
                string("Coat intersects leg ")+w::catalogue[cut].pieces[w::Coat]+
                " at "+std::to_string(distance)+" m, speed "+std::to_string(speed)+
                ", time "+std::to_string(time)+", height "+std::to_string(where.y));
        }
        ++checked;
    };
    for(int cut=0;cut<w::Lines;++cut) {
        for(int i=0;i<raiderCount+w::Lines-1;++i) {
            w::Outfit style;
            const int value=i<raiderCount?(i?w::Classic+i:0):i-raiderCount+1;
            style.set(w::Trousers,value);style.set(w::Boots,value);
            for(float range:{0.f,14.f})for(bool crouch:{false,true})
                check(style,cut,range,0,crouch,1.5f);
        }
        // Sample both legs over a full walk, sprint and crouch cycle.
        for(float range:{0.f,14.f})for(float speed:{2.2f,5.7f,1.65f})for(int i=0;i<16;++i) {
            w::Outfit style;
            style.set(w::Trousers,w::Courier);
            style.set(w::Boots,i%w::Lines);
            const bool crouch=speed<2;
            const float rate=crouch?1.12f:1.25f+.45f*clamp((speed-3.5f)*.38f,0.f,1.f);
            check(style,cut,range,speed,crouch,i/(16*rate));
        }
    }
    std::cout<<checked<<" coat fits checked\n";
}
void equipment() {
    auto renderer=std::make_unique<Renderer>();
    auto &r=*renderer;
    using G=GarmentRange;
    for(int role=0;role<raiderCount;++role) {
        auto style=w::Outfit::issue(role);
        if(role%2)style.set(w::Coat,w::Wraith);
        if(role==4)style.set(w::Jacket,w::Courier);
        style.set(w::Accessory,w::NoExtra);
        style.set(w::BackTool,w::NoTool);
        style.uncover();
        auto render=[&](const Actor &a,float range) {
            r.data.clear();
            vector<G> seams;
            r.human(a,1.3f,{range,0},0,{},1,-1,nullptr,nullptr,false,true,&seams);
            const auto h=fingerprint(r);
            bool pack=false,chest=false;
            for(size_t i=0;i+1<seams.size();++i) {
                if(seams[i].begin>=seams[i+1].begin)continue;
                if(seams[i].part==G::Pack)pack=true;
                if(seams[i].part==G::Chest)chest=true;
            }
            CHECK(pack==bool(a.look&4));
            CHECK(chest==bool((a.look&2) || a.fit.rig()));
            return h;
        };
        for(float d:{0.f,10.f,24.f}) {
            std::set<size_t> models;
            for(Item body:{None,Weave,Carapace})for(Item rig:{None,Webbing})
                for(Item bag:{None,Satchel,Courier,Survey,Hauler})for(Item head:{None,Shell,Visor}) {
                    Actor a{};
                    a.hp=maxHealth;a.swing.grip=Grip::Fists;
                    a.dress(role,style,{head,body,rig,bag});
                    CHECK(a.fit.pack(a.look)==bag && a.fit.body(a.look)==body && a.fit.rig()==(rig!=None));
                    CHECK(a.validDress() && a.fit.shield()==(head==Visor));
                    const auto mesh=render(a,d);
                    CHECK(models.insert(mesh).second);
                    const auto fallen=FallenLook::capture(a);
                    CHECK(fallen.valid(a.costume()+1));
                    Actor restored{};
                    fallen.restore(restored,a.costume());
                    CHECK(restored.fit.bits==a.fit.bits && restored.outfit.codes==a.outfit.codes);
                    if(body==None && rig==None && bag==None) {
                        a.dress((role+1)%raiderCount,style,{head,body,rig,bag});
                        CHECK(render(a,d)==mesh); // changing voice never changes the model
                    }
                }
            CHECK(models.size()==90);
        }
    }
    w::Outfit suit;
    suit.uncover();
    for(int part:{w::Face,w::Hair,w::Collar,w::Accessory,w::BackTool,w::Armwear,w::Goggles,w::Mask,w::Hat,w::Boots,w::Trousers}) {
        std::set<size_t> shapes;
        for(int id=0;id<=w::Off;++id) {
            auto trial=suit;trial.set(part,id);
            if(!trial.valid())continue;
            Actor a{};a.hp=maxHealth;
            a.dress(0,trial);r.data.clear();
            r.human(a,0,{},0,{},1,-1,nullptr,nullptr,false,true);
            if(!shapes.insert(fingerprint(r)).second && !(part==w::Hat && id==w::Classic))
                throw std::runtime_error("Invisible option "+string(w::partNames[part])+" "+std::to_string(id));
        }
        CHECK(shapes.size()>=5);
    }
}
void raids() {
    auto g=std::make_unique<Game>(216);
    auto &u=g->user[0];
    auto &a=g->a[0];
    const auto original=bytes(u);
    w::Outfit first,second;
    first.apply(w::Courier,w::Coat);
    first.set(w::Goggles,w::Dock,w::Cobalt);
    first.set(w::Face,3);
    second.apply(w::Wraith);
    CHECK(!g->command(0,Command::dress(0,second)) && !g->command(0,Command::dress(raiderCount,first)));
    CHECK(!g->command(0,Command::dress(-1,first)) && bytes(u)==original);
    second=first;second.codes[w::Jacket]=w::Dock;
    CHECK(!g->command(0,Command::dress(0,second)) && bytes(u)==original);
    CHECK(g->command(0,Command::dress(1,first)));
    CHECK(u.wardrobe.voice==1 && u.wardrobe.look.codes==first.codes);
    Profile same=u;
    same.wardrobe={};
    CHECK(bytes(same)==original);
    const auto weight=u.gear.weight();
    CHECK(g->command(0,{Action::Deploy}));
    CHECK(a.outfit.codes==first.worn(true).codes);
    CHECK(std::abs(g->p[0].gear.weight()-weight)<.001f && (a.look&7)==7);
    CHECK(a.fit.body(a.look)==Weave && a.fit.rig() && a.fit.pack(a.look)==Courier);
    CHECK(!g->command(0,Command::dress(0,first)));
    CHECK(g->command(0,{Action::Move,Shell,-1,{Place::Wear,Head},{Place::Auto}}));
    CHECK(!(a.look&1) && a.outfit.codes==first.codes);
    int cell=0;
    while(cell<cellCount && g->p[0].gear.cells[cell]!=Shell)++cell;
    CHECK(cell<cellCount);
    CHECK(g->command(0,{Action::Move,Shell,-1,{Place::Cell,cell},{Place::Wear,Head}}));
    CHECK((a.look&1) && !a.outfit.line(w::Hat) && !a.fit.shield());
    auto remote=[&]() {
        Snapshot s;
        CHECK(decodeSnapshot(encodeSnapshot(*g,1),s));
        const auto &other=s.a[0];
        CHECK(other.fit.bits==a.fit.bits && other.look==a.look && other.outfit.codes==a.outfit.codes);
    };
    remote();
    for(int slot:{Body,Rig,Backpack,Head}) {
        const auto item=g->p[0].gear.wear(slot);
        CHECK(item!=None);
        CHECK(g->command(0,{Action::Move,item,-1,{Place::Wear,slot},{Place::Ground}}));
        CHECK(a.fit.body(a.look)==None && a.fit.rig()==(slot==Body));
        CHECK(a.fit.pack(a.look)==(slot==Body || slot==Rig?Courier:None));
        CHECK(a.outfit.codes==first.worn(slot!=Head).codes);
        remote();
    }
    CHECK(u.wardrobe.look.codes==first.codes && !(a.look&7) && !a.fit.bits);
    g->settle(0,true);
    CHECK(u.wardrobe.count()==15 && u.wardrobe.latest && a.outfit.empty());
    auto acquired=u.wardrobe.owned;
    g->settle(0,true);
    CHECK(acquired==u.wardrobe.owned && u.wardrobe.look.codes==first.codes);
    second=first;second.uncover();second.set(w::Jacket,w::Dock);
    CHECK(g->command(0,Command::dress(3,second)) && g->command(0,{Action::Deploy}));
    CHECK(a.outfit.codes==second.codes && !(a.look&7) && !a.fit.bits);
    g->settle(0,false);
    CHECK(u.gear.wear(Body)==None && u.gear.wear(Rig)==None && u.wardrobe.owned==acquired);
    CHECK(g->command(0,{Action::Deploy}));
    CHECK(a.outfit.codes==second.codes && !(a.look&7) && !a.fit.bits);
    CHECK(u.wardrobe.look.codes==second.codes);
    g->settle(0,false);
    CHECK(u.wardrobe.owned==acquired && u.valid());
}
void weaponSync() {
    auto game=std::make_unique<Game>(1986);
    auto &g=*game;
    CHECK(g.command(1,{Action::Deploy}));
    auto &p=g.p[1];
    auto &a=g.a[1];
    auto observe=[&] {
        Snapshot peer;
        CHECK(decodeSnapshot(encodeSnapshot(g,0),peer));
        return peer.a[1].weapon;
    };
    CHECK(observe().frame==Lumen);
    // Swap without firing, including between two long guns.
    p.gear.arms[Back]={Vesper};
    CHECK(g.command(1,{Action::Select,Back}) && observe().frame==Vesper);
    CHECK(g.command(1,{Action::Select,Holster}) && observe().frame==Kite);
    p.cd=0;
    CHECK(g.command(1,{Action::Holster}) && observe().frame==None);
    CHECK(g.command(1,{Action::Select,Sling}) && observe().frame==Lumen);
    p.cd=0;
    p.gear.arms[Sling].parts[coilSlot]=DuskCoil;
    g.appearance(1);
    CHECK(observe().parts[coilSlot]==DuskCoil);
    g.input[1].ads=1;
    g.step();
    CHECK(observe().raised);
    for(auto frame:frames) {
        const bool pistol=isSidearm(frame);
        p.gear.active=pistol?Holster:Sling;
        auto &k=p.gear.arms[p.gear.active];
        k={frame};
        g.appearance(1);
        CHECK(observe().frame==frame);
        const size_t base=encodeSnapshot(g,0).size;
        for(int i=0;i<Count;++i) {
            if(!frameAccepts(frame,i))continue;
            k.parts={};
            k.parts[items[i].slot]=Item(i);
            if(i==Echo)k.parts[1]=Flux;
            if(i==Glass)k.parts[0]=Prism;
            CHECK(k.valid());
            g.appearance(1);
            const auto model=observe();
            CHECK(model.frame==frame && model.parts==k.parts);
            CHECK(encodeSnapshot(g,0).size==base+(isCoil(i)?0:3));
        }
        const auto visible=encodeSnapshot(g,0);
        k.charge=k.capacity();
        g.appearance(1);
        CHECK(encodeSnapshot(g,0).data==visible.data);
    }
    // An incompatible coil or grip cannot enter the renderer.
    Snapshot bad;
    a.weapon.parts[coilSlot]=RedlineCoil; // Toll is a shotgun.
    CHECK(!decodeSnapshot(encodeSnapshot(g,0),bad));
    a.weapon.parts[coilSlot]=None;a.swing.grip=Grip::Short;
    CHECK(!decodeSnapshot(encodeSnapshot(g,0),bad));
}
void wire() {
    auto server=std::make_unique<Game>(872);
    auto peer=std::make_unique<Game>(94);
    auto &g=*server;
    for(int id=0;id<clients;++id) {
        int line=id+1;
        auto &worn=g.user[id].gear.worn;
        if(id%2)worn[0]=Visor;
        if(id>=2)worn[1]=Carapace;
        worn[3]=Item(Satchel+id%4);
        auto &stock=g.user[id].wardrobe;
        CHECK(stock.grant(w::bundle(line)));
        w::Outfit look;
        look.apply(line,id%2?w::Coat:w::Jacket);
        look.set(w::Face,(id+2)%raiderCount);
        look.set(w::Hair,(id+3)%raiderCount);
        look.set(w::Armwear,id%4+1);
        look.set(w::Accessory,(id+1)%4+1);
        look.set(w::BackTool,(id+2)%4+1);
        look.set(w::Boots,line,id);
        CHECK(g.command(id,Command::dress(id%raiderCount,look)));
        Replication tx;
        CHECK(tx.refreshMarket(g,id) && receiveMarket(tx.market,*peer,id));
        CHECK(peer->user[id].wardrobe.look.codes==look.codes);
        CHECK(peer->user[id].wardrobe.owned==stock.owned);
        auto bad=tx.market;
        --bad.size;
        CHECK(!receiveMarket(bad,*peer,id) && peer->user[id].wardrobe.owned==stock.owned);
        CHECK(g.command(id,{Action::Deploy}));
    }
    for(int id=0;id<clients;++id) {
        Snapshot s;
        CHECK(decodeSnapshot(encodeSnapshot(g,id),s));
        for(int other=0;other<clients;++other) {
            CHECK(s.a[other].outfit.codes==g.a[other].outfit.codes && s.a[other].fit.bits==g.a[other].fit.bits);
            Strike fx{},copy{};
            fx.kind=Fx::Fall;fx.owner=other;fx.to=g.a[other].pos;fx.body=g.a[other];
            CHECK(decodeStrike(encodeStrike(fx),copy));
            CHECK(copy.body.outfit.codes==g.a[other].outfit.codes && copy.body.fit.bits==g.a[other].fit.bits);
            fx.body.outfit.codes[0]=255;
            CHECK(!decodeStrike(encodeStrike(fx),copy));
        }
    }
    const auto wearer=g.a[3];
    CHECK(wearer.fit.shield() && wearer.fit.pack(wearer.look)==Hauler);
    const size_t body=g.loot.size();
    g.damage(3,9999,0,Zone::Chest);
    CHECK(g.loot.size()>body && !g.a[3].hp && g.loot[body].appearance.gear);
    g.loot[body].deck=3.5f;
    Snapshot late;
    CHECK(decodeSnapshot(encodeSnapshot(g,0),late));
    applySnapshot(late,*peer,0);
    const auto &drop=peer->loot.at(body);
    Actor reconstructed{};
    drop.appearance.restore(reconstructed,drop.outfit-1);
    CHECK(reconstructed.raider()==wearer.raider() && reconstructed.fit.bits==wearer.fit.bits &&
          reconstructed.outfit.codes==wearer.outfit.codes && std::abs(drop.deck-3.5f)<.01f);
    auto r=std::make_unique<Renderer>();
    auto corpse=[&](Actor a) {
        Ragdoll doll;
        doll.start(a,{},556,g.bits);
        r->data.clear();doll.draw(*r,a.pos);
        const auto visible=fingerprint(*r);
        for(int i=0;i<260 && !doll.asleep();++i)doll.advance(tick,g.bits);
        CHECK(doll.asleep());
        r->data.clear();doll.draw(*r,a.pos);
        const auto resting=fingerprint(*r);
        r->data.clear();doll.draw(*r,a.pos);
        CHECK(fingerprint(*r)==resting);
        return std::make_pair(visible,resting);
    };
    auto original=corpse(wearer);
    auto dyed=wearer;dyed.outfit.set(w::Coat,w::Signal,w::Kelp);
    auto replaced=corpse(dyed);
    CHECK(original.first!=replaced.first && original.second!=replaced.second);
    Snapshot invalid;
    g.loot[body].appearance.style.set(w::Hat,w::Courier);
    CHECK(!decodeSnapshot(encodeSnapshot(g,0),invalid));
    g.loot[body].appearance=FallenLook::capture(wearer);
    g.a[1].outfit.set(w::Hat,w::Courier);
    CHECK(!decodeSnapshot(encodeSnapshot(g,0),invalid));
    g.a[1].outfit.codes[0]=255;
    CHECK(!decodeSnapshot(encodeSnapshot(g,0),invalid));
    g.a[1]=wearer;g.a[1].fit.bits=32;
    CHECK(!decodeSnapshot(encodeSnapshot(g,0),invalid));
    g.a[1]=wearer;g.a[1].look&=~4;
    CHECK(!decodeSnapshot(encodeSnapshot(g,0),invalid));
    g.user[0].wardrobe.look.apply(w::Wraith);
    Replication invalidMarket;
    CHECK(invalidMarket.refreshMarket(g,0) && !receiveMarket(invalidMarket.market,*peer,0));
}
void clothingDetail() {
    auto renderer=std::make_unique<Renderer>();
    auto &r=*renderer;
    CHECK(Renderer::Portrait::fits(140,140));
    CHECK(!Renderer::Portrait::fits(140,141) && !Renderer::Portrait::fits(141,140));
    Actor a{};
    w::Outfit look;
    look.set(w::Coat,w::Dock);
    a.dress(0,look,{Visor,Carapace,Webbing,Courier});
    a.hp=maxHealth;
    a.swing.grip=Grip::Fists;
    auto model=[&](int tier,float range) {
        r.detailTier=tier;
        r.data.clear();
        r.human(a,.37f,{range,0},0,{},1,-1,nullptr,nullptr,false,true);
        return fingerprint(r);
    };
    // Match all triangles that can cross the face camera's lower edge,
    // including the shoulders, collar and any visible equipment.
    auto face=[&](bool bust) {
        r.data.clear();
        r.human(a,.37f,{},0,{},1,-1,nullptr,nullptr,false,true,nullptr,nullptr,bust);
        const auto size=r.data.size();
        size_t keep=0;
        for(size_t i=0;i<size;i+=3) {
            if(std::max({r.data[i].p.y,r.data[i+1].p.y,r.data[i+2].p.y})<1.31f)continue;
            if(i!=keep)std::copy_n(r.data.begin()+i,3,r.data.begin()+keep);
            keep+=3;
        }
        r.data.resize(keep);
        return std::make_pair(size,fingerprint(r));
    };
    for(int tier:{0,3}) {
        r.detailTier=tier;
        for(float yaw:{0.f,1.2f,pi}){
            a.yaw=yaw;
            const auto all=face(false),bust=face(true);
            CHECK(bust.first<all.first && bust.second==all.second);
        }
    }
    a.yaw=0;
    auto original=model(0,2);
    const auto base=r.data.size();
    auto previous=base;
    for(int tier=1;tier<=3;++tier) {
        const auto current=model(tier,2);
        CHECK(r.data.size()>previous && r.data.size()<=base+3*800);
        previous=r.data.size();
        CHECK(current!=original && current==model(tier,2));
    }
    // Finer stitching drops out before the original long-range silhouette.
    CHECK(model(3,5)==model(2,5));
    CHECK(model(3,8)==model(1,8));
    CHECK(model(3,11)==model(0,11));
    CHECK(original==model(0,2));
}
void controls() {
    auto app=std::make_unique<App>(1986);
    auto &a=*app;
    auto key=[&](SDL_Scancode code) {
        SDL_Event e{};e.type=SDL_EVENT_KEY_DOWN;e.key.scancode=code;a.event(e);
    };
    auto &stock=a.user().wardrobe;
    const auto gear=a.equipment().worn;
    key(SDL_SCANCODE_W);
    CHECK(a.page==Closet && a.fitting.part==w::Coat);
    auto &look=a.fitting.look;
    key(SDL_SCANCODE_RIGHT);key(SDL_SCANCODE_RIGHT);key(SDL_SCANCODE_F);key(SDL_SCANCODE_C);
    CHECK(look.dye(w::Coat)==1 && !look.choice(w::Jacket) && stock.untouched());
    key(SDL_SCANCODE_TAB);
    CHECK(a.fitting.part==w::Jacket && look.line(w::Coat)==w::Courier);
    for(int i=0;i<4;i++)key(SDL_SCANCODE_RIGHT);
    CHECK(look.line(w::Jacket)==w::Courier && !look.choice(w::Coat));
    key(SDL_SCANCODE_C);key(SDL_SCANCODE_U);
    auto subject=a.fittedActor();
    CHECK(!(subject.look&7) && !subject.fit.bits && subject.outfit.off(w::Hat) &&
          subject.outfit.off(w::Goggles) && subject.outfit.off(w::Mask));
    CHECK(subject.outfit.headwear(false).cover==w::Cover::Bare && gear==a.equipment().worn);
    key(SDL_SCANCODE_RETURN);
    CHECK(a.page==Base && stock.look.dye(w::Jacket)==1 && stock.look.off(w::Mask));
    const auto saved=stock.look;
    a.show(Briefing);key(SDL_SCANCODE_R);key(SDL_SCANCODE_RIGHT);
    CHECK(a.page==Closet && a.fitting.part==App::Fitting::Voice && a.fitting.voice==1);
    key(SDL_SCANCODE_UP);key(SDL_SCANCODE_UP);
    CHECK(a.fitting.part==w::Face && a.fitting.zoom());
    key(SDL_SCANCODE_Z);
    CHECK(a.fitting.part==w::Face && !a.fitting.zoom() && a.fitting.look.codes==saved.codes);
    key(SDL_SCANCODE_Z);key(SDL_SCANCODE_DOWN);
    CHECK(a.fitting.part==w::Hair && a.fitting.zoom());
    key(SDL_SCANCODE_DOWN);
    CHECK(a.fitting.part==App::Fitting::Voice && !a.fitting.zoom());
    key(SDL_SCANCODE_RETURN);
    CHECK(a.page==Briefing && stock.voice==1 && stock.look.codes==saved.codes);
    key(SDL_SCANCODE_W);key(SDL_SCANCODE_RIGHT);key(SDL_SCANCODE_RIGHT);key(SDL_SCANCODE_F);
    key(SDL_SCANCODE_RETURN);
    CHECK(a.page==Closet && stock.look.codes==saved.codes);
    key(SDL_SCANCODE_BACKSPACE);key(SDL_SCANCODE_TAB);
    key(SDL_SCANCODE_RIGHT);key(SDL_SCANCODE_RETURN);
    CHECK(a.page==Briefing && !stock.look.choice(w::Jacket) && !stock.look.choice(w::Coat));
    key(SDL_SCANCODE_W);key(SDL_SCANCODE_Z);key(SDL_SCANCODE_RIGHT);
    CHECK(a.fitting.close && look.torso()==2);
    key(SDL_SCANCODE_ESCAPE);
    CHECK(!stock.look.choice(w::Coat) && a.page==Briefing && a.equipment().worn==gear);
    for(int i=0;i<w::Parts;i++) {
        a.show(Debrief);
        a.pack().result=1;
        stock.latest=w::item(w::Wraith,i);
        CHECK(stock.grant(stock.latest));
        key(SDL_SCANCODE_W);
        CHECK(a.fitting.part==i && look.line(i)==w::Wraith && stock.permits(look));
        key(SDL_SCANCODE_ESCAPE);
        const auto current=stock.look;
        key(SDL_SCANCODE_R);key(SDL_SCANCODE_RIGHT);key(SDL_SCANCODE_RETURN);
        CHECK(a.page==Debrief && stock.look.codes==current.codes);
    }
    a.alive=true;a.page=Raid;
    a.show(Closet);
    CHECK(a.page==Raid);
}
}
int main() {
    try {
        clothingDetail();
        catalogue();saves();silhouettes();headgear();sleeves();coatFit();equipment();raids();weaponSync();wire();controls();
        std::cout<<"Wardrobe catalogue, sleeves, saves, LAN guest books, gear gating, extraction and controls passed\n";
    } catch(const std::exception &e){std::cerr<<e.what()<<"\n";return 1;}
    return 0;
}
