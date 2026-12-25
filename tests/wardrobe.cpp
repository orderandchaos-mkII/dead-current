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
Command dress(int slot,w::Outfit look) {
    Command c{Action::Dress,slot};
    c.outfit=look;
    return c;
}
void catalogue() {
    w::Wardrobe stock;
    CHECK(stock.valid() && stock.untouched() && stock.count()==20);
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
    CHECK(!stock.grant(65535) && stock.count()==20);
    auto full=stock;
    CHECK(full.grant(w::item(w::Signal,w::Hat)) && full.grant(w::item(w::Signal,w::Hat)));
    CHECK(full.count()==21 && full.grant(w::bundle(w::Signal)) && full.count()==30);
    CHECK(full.grant(w::bundle(w::Signal)) && full.count()==30 && full.valid());
    for(int i=21;i<=w::total;++i) {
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
    w::Outfit malformed;
    for(int byte:{16,15,255,160,165}) {
        malformed.codes[0]=uint8_t(byte);
        CHECK(!stock.permits(malformed));
    }
}
void saves() {
    Profile u;
    for(int table:{0,1}) {
        if(table)CHECK(u.table.add(Patch));
        auto old=bytes(u);
        CHECK(old.find("WR01")==string::npos && (old.find("SORT")!=string::npos)==bool(table));
        Profile copy;
        copy.wardrobe.discover(5);
        std::istringstream legacy(old);
        CHECK(readProfile(legacy,copy) && copy.wardrobe.untouched() && bytes(copy)==old);
        CHECK(copy.wardrobe.grant(w::bundle(w::Wraith)));
        for(int i=0;i<raiderCount;++i)copy.wardrobe.looks[i].set(i,w::Wraith,i);
        copy.wardrobe.discover(47);
        auto file=bytes(copy);
        CHECK(file.substr(0,4)=="DC17" && file.find("WR01")!=string::npos);
        Profile restored;
        std::istringstream input(file);
        CHECK(readProfile(input,restored) && bytes(restored)==file);
        CHECK(restored.wardrobe.latest==copy.wardrobe.latest && restored.valid());
        file[file.find("WR01")+8]^=2;
        std::istringstream corrupt(file);
        CHECK(!readProfile(corrupt,restored) && bytes(restored)==bytes(copy));
        restored.wardrobe.looks[0].set(2,w::Lines);
        std::ostringstream sink;
        CHECK(!writeProfile(sink,restored));
    }
    // The LAN host recovers just the closet. Client-supplied keys cannot
    // provide a filename, grant anything or replace the host inventory.
    const auto dir=std::filesystem::temp_directory_path()/("dc-looks-"+std::to_string(std::random_device{}()));
    CHECK(std::filesystem::create_directory(dir));
    auto root=dir.string()+"/";
    auto key=w::bookmark(root+"key");
    CHECK(key!=w::Guest{} && key==w::bookmark(root+"key") && key!=w::bookmark(root+"visitor"));
    CHECK(w::guestFile("",key).empty() && w::guestFile(root,{}).empty());
    auto path=w::guestFile(root,key);
    w::GuestBook host;
    host.open(path,u.wardrobe);
    CHECK(u.wardrobe.untouched());
    CHECK(u.wardrobe.discover(8));
    u.wardrobe.looks[2].apply(w::Dock);
    CHECK(host.flush(u.wardrobe));
    w::Wardrobe persisted;
    w::GuestBook again;
    again.open(path,persisted);
    CHECK(persisted.owned==u.wardrobe.owned && persisted.looks[2].codes==u.wardrobe.looks[2].codes);
    CHECK(!persisted.owns(w::item(w::Wraith,w::Boots)));
    persisted.looks[2].apply(w::Wraith);
    CHECK(!again.flush(persisted));
    again.open(path,persisted);
    CHECK(persisted.valid() && persisted.looks[2].line(w::Jacket)==w::Dock);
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
        a.dress(role,look,head,true,true,true);
        CHECK(a.validDress() && a.raider()==role && a.faceShield==(head==Visor));
        a.hp=maxHealth;a.swing.grip=Grip::Fists;
        r.data.clear();
        r.human(a,0,{range,0},0,{},1,-1,nullptr,nullptr,false,fitting);
        return fingerprint(r);
    };
    for(int role=0;role<raiderCount;++role) {
        for(int hat=0;hat<w::Lines;++hat)for(int coat=0;coat<w::Lines;++coat) {
            w::Outfit style;
            style.set(w::Hat,hat,hat?w::Rose:0);
            style.set(w::Coat,coat);
            const auto saved=style.codes;
            const auto bare=style.worn(false,true,false).headwear(role,false);
            if(hat==w::Wraith)CHECK(bare.cover==Cover::Hood && !bare.folded());
            else if(hat || role==2)CHECK(bare.cover==Cover::Hat);
            else if(role<2 || coat==w::Dock || coat==w::Signal || coat==w::Wraith)
                CHECK(bare.cover==Cover::Hood);
            else CHECK(bare.cover==Cover::Bare);
            const auto dressed=style.worn(true,true,false);
            CHECK(dressed.matches(true,true) && style.codes==saved);
            const auto helmet=dressed.headwear(role,true);
            CHECK(helmet.cover==Cover::Helmet && helmet.folded()==(bare.hood>=0));
            CHECK(dressed.line(w::Hat)==(hat==w::Wraith?w::Wraith:0));
            if(hat==w::Wraith)CHECK(dressed.dye(w::Hat)==w::Rose);
            CHECK(style.worn(false,true,false).codes==saved);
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
// Compare the uppermost surfaces on a 2 mm grid in head space. A frame
// can go into the underside of a brim or behind a turned cuff. It must
// never become the outer surface of the hat.
struct CrownView {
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
    bool breaksThrough(const CrownView &cover,V3 &point) const {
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
    CrownView hat,under;
    constexpr const char *names[]={"collar","liner","cover","goggles","mask","shield","lamp","hose"};
    int count=0;
    auto draw=[&](int role,Item item,int cap,int lens,int mask,int coat,float range,float pitch) {
        const bool helmet=item!=None;
        w::Outfit look;
        look.set(helmet?w::Helmet:w::Hat,cap);
        look.set(w::Goggles,lens);
        look.set(w::Mask,mask);
        look.set(w::Coat,coat);
        Actor actor{};
        const bool lit=mask!=0;
        actor.dress(role,look,item,false,false,false,lit);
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
        const auto cover=look.headwear(role,helmet).cover;
        CHECK(present(G::HeadCover)==(cover!=w::Cover::Bare));
        CHECK(present(G::Eyewear)==(lens || role!=3 || cover==w::Cover::Bare));
        CHECK(present(G::Respirator)==(mask || role==1 || role==2 || (!role && range<10)));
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
    for(int role=0;role<raiderCount;++role)
        for(int cap=0;cap<w::Lines;++cap)
            for(Item item:{None,Shell,Visor})
                for(int lens=0;lens<w::Lines;++lens)
                    for(int mask=0;mask<w::Lines;++mask) {
                        int phase=role+cap+lens+mask;
                        for(float range:{0.f,10.f,24.f}) {
                            const float pitch=angles[phase++%3];
                            draw(role,item,cap,lens,mask,0,range,pitch);
                            // A lined coat can add either a raised or a folded hood.
                            if(cap==0 && role>=2)draw(role,item,cap,lens,mask,w::Dock,range,pitch);
                        }
                    }
    std::cout<<count<<" headgear fits checked\n";
}
void sleeves() {
    auto renderer=std::make_unique<Renderer>();
    auto &r=*renderer;
    r.width=1280;r.height=720;
    // Measure each arm section alone. A different hem, hood or open
    // jacket front can otherwise make a stale sleeve look like a pass.
    auto arms=[&](const w::Outfit &look,int role,float range) {
        Actor a{};
        a.dress(role,look,Shell,true,true,true);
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
        const w::Sleeves sleeves{look,role};
        if(pose==Thrown) {
            auto a=game->a[0];
            a.dress(role,look,Shell,true,true,true);
            r.thrownActor(a,game->bits,a.pos,true);
        } else if(pose==Phone) {
            r.receiveCall({},1,Receiver::cradle(0,0,game->bits),{},1.47f,sleeves);
        } else {
            Player p{};
            p.gear.active=Sling;p.gear.arms[Sling]=Kit{Lumen};
            p.holstered=pose==Unarmed;
            if(pose==Reload){p.reloadSpan=1;p.reload=.53f;}
            View v;
            v.ads=pose==Aiming?1.f:0.f;
            r.device(p,v,Swing{p.grip()},{},{},1.47f,sleeves);
        }
        return fingerprint(r);
    };
    std::set<size_t> issued,distinct;
    for(int role=0;role<raiderCount;++role)
        CHECK(issued.insert(firstPerson({},Ready,role)).second);
    for(int cut=1;cut<w::Lines;++cut) {
        w::Outfit look;
        look.set(w::Trousers,w::Dock);
        look.set(w::Coat,cut);
        auto under=look,dyed=look;
        under.set(w::Jacket,w::Courier,w::Cobalt);
        dyed.set(w::Coat,cut,w::Rose);
        for(int role=0;role<raiderCount;++role)for(float range:{-1.f,0.f,16.f,31.f}) {
            const auto original=arms(look,role,range),changed=arms(dyed,role,range);
            CHECK(arms(under,role,range)==original);
            for(int part=0;part<4;++part)CHECK(changed[part]!=original[part]);
        }
        for(auto pose:{Ready,Aiming,Reload,Unarmed,Phone,Thrown}) {
            const auto original=firstPerson(look,pose);
            CHECK(firstPerson(under,pose,4)==original);
            CHECK(firstPerson(dyed,pose)!=original);
        }
        for(int dye=0;dye<w::Dyes;++dye) {
            look.set(w::Coat,cut,dye);
            CHECK(distinct.insert(firstPerson(look,Ready)).second);
        }
    }
    w::Outfit jacket;
    jacket.set(w::Jacket,w::Courier);
    CHECK(!issued.count(firstPerson(jacket,Ready)));
}
void raids() {
    auto g=std::make_unique<Game>(216);
    auto &u=g->user[0];
    auto &a=g->a[0];
    const auto original=bytes(u);
    w::Outfit first,second;
    first.apply(w::Courier);
    first.set(w::Goggles,w::Dock,w::Cobalt);
    second.apply(w::Wraith);
    CHECK(!g->command(0,dress(0,second)) && !g->command(0,dress(raiderCount,first)));
    CHECK(!g->command(0,dress(-1,first)) && bytes(u)==original);
    CHECK(g->command(0,dress(0,first)));
    second.apply(w::Dock);
    CHECK(g->command(0,dress(1,second)) && u.raider==0);
    Profile same=u;
    same.wardrobe={};
    CHECK(bytes(same)==original);
    const auto weight=u.gear.weight();
    CHECK(g->command(0,{Action::Deploy}));
    CHECK(a.outfit.codes==first.worn(true,true,true).codes);
    CHECK(std::abs(g->p[0].gear.weight()-weight)<.001f && (a.look&3)==3);
    CHECK(!g->command(0,dress(0,second)));
    CHECK(g->command(0,{Action::Move,Shell,-1,{Place::Wear,Head},{Place::Auto}}));
    CHECK(!(a.look&1) && a.outfit.codes==first.worn(false,true,true).codes);
    int cell=0;
    while(cell<cellCount && g->p[0].gear.cells[cell]!=Shell)++cell;
    CHECK(cell<cellCount);
    CHECK(g->command(0,{Action::Move,Shell,-1,{Place::Cell,cell},{Place::Wear,Head}}));
    CHECK((a.look&1) && !a.outfit.line(w::Hat) && a.outfit.line(w::Helmet)==w::Courier);
    CHECK(u.wardrobe.looks[0].codes==first.codes);
    CHECK(g->command(0,{Action::Move,Shell,-1,{Place::Wear,Head},{Place::Auto}}));
    CHECK(!(a.look&1) && a.outfit.line(w::Hat)==w::Courier);
    g->settle(0,true);
    CHECK(u.wardrobe.count()==21 && u.wardrobe.latest && a.outfit.empty());
    auto acquired=u.wardrobe.owned;
    g->settle(0,true);
    CHECK(acquired==u.wardrobe.owned && u.wardrobe.looks[0].codes==first.codes);
    CHECK(g->command(0,{Action::ChooseRaider,1}) && g->command(0,{Action::Deploy}));
    CHECK(a.outfit.codes==second.worn(false,true,true).codes);
    g->settle(0,false);
    CHECK(u.gear.wear(Body)==None && u.gear.wear(Rig)==None && u.wardrobe.owned==acquired);
    CHECK(g->command(0,{Action::Deploy}));
    CHECK(a.outfit.codes==second.worn(false,false,false).codes && !(a.look&7));
    CHECK(!a.outfit.line(w::Armour) && !a.outfit.line(w::Helmet) && !a.outfit.line(w::Rig));
    CHECK(u.wardrobe.looks[1].codes==second.codes);
    g->settle(0,false);
    CHECK(u.wardrobe.owned==acquired && u.valid());
}
void wire() {
    auto server=std::make_unique<Game>(872);
    auto peer=std::make_unique<Game>(94);
    auto &g=*server;
    for(int id=0;id<clients;++id) {
        int line=id+1;
        if(id%2)g.user[id].gear.worn[0]=Visor;
        auto &stock=g.user[id].wardrobe;
        CHECK(stock.grant(w::bundle(line)));
        w::Outfit look;
        look.apply(line);
        look.set(w::Boots,line,id);
        CHECK(g.command(id,dress(0,look)));
        Replication tx;
        CHECK(tx.refreshMarket(g,id) && receiveMarket(tx.market,*peer,id));
        CHECK(peer->user[id].wardrobe.looks[0].codes==look.codes);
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
            CHECK(s.a[other].outfit.codes==g.a[other].outfit.codes && s.a[other].faceShield==bool(other%2));
            Strike fx{},copy{};
            fx.kind=Fx::Fall;fx.owner=other;fx.to=g.a[other].pos;fx.body=g.a[other];
            CHECK(decodeStrike(encodeStrike(fx),copy));
            CHECK(copy.body.outfit.codes==g.a[other].outfit.codes && copy.body.faceShield==bool(other%2));
            fx.body.outfit.codes[0]=255;
            CHECK(!decodeStrike(encodeStrike(fx),copy));
        }
    }
    const auto wearer=g.a[3];
    CHECK(wearer.faceShield);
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
    CHECK(reconstructed.raider()==wearer.raider() && reconstructed.faceShield &&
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
    auto dyed=wearer;dyed.outfit.set(w::Helmet,w::Signal,w::Kelp);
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
    g.user[0].wardrobe.looks[3].apply(w::Wraith);
    Replication invalidMarket;
    CHECK(invalidMarket.refreshMarket(g,0) && !receiveMarket(invalidMarket.market,*peer,0));
}
void controls() {
    auto app=std::make_unique<App>(1986);
    auto &a=*app;
    auto key=[&](SDL_Scancode code) {
        SDL_Event e{};e.type=SDL_EVENT_KEY_DOWN;e.key.scancode=code;a.event(e);
    };
    auto &stock=a.user().wardrobe;
    key(SDL_SCANCODE_W);
    CHECK(a.page==Closet);
    key(SDL_SCANCODE_RIGHT);key(SDL_SCANCODE_F);key(SDL_SCANCODE_C);
    CHECK(a.fitting.look.dye(w::Jacket)==1 && stock.untouched());
    for(int i=0;i<4;++i)key(SDL_SCANCODE_UP);
    CHECK(a.fitting.part==w::Hat && a.fitting.mode==0);
    auto subject=a.fittedActor(a.fitting.look);
    CHECK((subject.look&1) && !subject.outfit.line(w::Hat));
    key(SDL_SCANCODE_RIGHT);
    CHECK(a.fitting.mode==0 && a.fitting.look.line(w::Hat)==w::Dock);
    auto costume=a.fittedActor(a.fitting.look,2);
    CHECK(!(costume.look&1) && costume.outfit.line(w::Hat)==w::Dock && a.equipment().wear(Head)==Shell);
    key(SDL_SCANCODE_RETURN);
    CHECK(a.page==Base && stock.looks[0].dye(w::Jacket)==1);
    a.show(Briefing);key(SDL_SCANCODE_R);key(SDL_SCANCODE_RIGHT);key(SDL_SCANCODE_W);
    CHECK(a.page==Closet && a.casting==1 && a.fitting.look.empty());
    key(SDL_SCANCODE_LEFT);key(SDL_SCANCODE_F);key(SDL_SCANCODE_RETURN);
    CHECK(a.page==Closet && stock.looks[1].empty());
    key(SDL_SCANCODE_BACKSPACE);key(SDL_SCANCODE_RIGHT);key(SDL_SCANCODE_RETURN);
    CHECK(a.page==Roster && a.casting==1 && a.user().raider==0 && stock.looks[1].line(w::Jacket)==w::Courier);
    key(SDL_SCANCODE_ESCAPE);
    CHECK(a.page==Briefing);
    key(SDL_SCANCODE_W);key(SDL_SCANCODE_Z);key(SDL_SCANCODE_TAB);key(SDL_SCANCODE_RIGHT);
    CHECK(a.fitting.close && a.fitting.mode==1);
    key(SDL_SCANCODE_ESCAPE);
    CHECK(stock.looks[0].line(w::Jacket)==w::Courier && a.page==Briefing);
    a.alive=true;a.page=Raid;
    a.show(Closet);
    CHECK(a.page==Raid);
}
}
int main() {
    try {
        catalogue();saves();silhouettes();headgear();sleeves();raids();wire();controls();
        std::cout<<"Wardrobe catalogue, sleeves, saves, LAN guest books, gear gating, extraction and controls passed\n";
    } catch(const std::exception &e){std::cerr<<e.what()<<"\n";return 1;}
    return 0;
}
