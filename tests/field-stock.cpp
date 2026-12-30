#include "app.hpp"
#include "net.hpp"
#include "exchange-fx.hpp"
#include "gates.hpp"
#include <iostream>
#include <stdexcept>
#include <zlib.h>

using namespace dc;
#define CHECK(x) do { if (!(x)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" "+#x); } while (false)

namespace {
// Load the same packed scene used by a raid, without requiring a display.
void load(Renderer &r,const string &dir,int area) {
    r.width=960;
    r.height=540;
    r.finds.read(dir+"finds.bin.gz");
    auto f=gzopen((dir+mapSize::slug(area)+".bin.gz").c_str(),"rb");
    CHECK(f);
    float header[2];
    CHECK(gzread(f,header,sizeof header)==sizeof header);
    CHECK(header[0]>0 && header[0]<=mapSize::batches && header[1]>0 && header[1]<20000000);
    r.batches.resize(int(header[0]));
    int bytes=int(r.batches.size()*sizeof(Batch));
    CHECK(gzread(f,r.batches.data(),bytes)==bytes);
    vector<uint8_t> vertices;
    bool shared=false;
    constexpr size_t block=65536*3;
    for(size_t first=0,count=size_t(header[1]);first<count;first+=block) {
        vertices.resize(std::min(block,count-first)*16);
        CHECK(gzread(f,vertices.data(),vertices.size())==int(vertices.size()));
        if(!first)shared=DistrictInstances::marked(vertices.data());
        r.readLids(area,vertices,first,count);
        r.collectCover(vertices,first,count);
    }
    if(shared) {
        auto read=[&](void *dst,int n){CHECK(gzread(f,dst,n)==n);};
        vertices.resize(mapSize::surface*mapSize::surface*4);
        read(vertices.data(),int(vertices.size()));
        r.props.read(read,[&](const auto &points,const auto &v,const auto &){r.collectProp(points,v.material);});
        CHECK(r.props.copyCount>0);
    }
    CHECK(gzclose(f)==Z_OK);
    r.indexCover(area);
    r.loaded=area;
}
Command pointAt(App &app,V3 target) {
    auto &r=app.scene;
    const Vec q=app.me().view();
    const V3 eye{q.x,app.me().eye(app.game.bits),q.z};
    auto line=V3::unit(target-eye);
    app.v.yaw=std::atan2(line.x,-line.z);
    app.v.pitch=std::asin(line.y);
    r.data.clear();
    r.lootFocus.begin(app.game,eye,line);
    r.drawLoot(app.game,q,app.v,1.47f);
    r.blockOccluded();
    return app.nearby();
}
void pose(Renderer &r,const Site &s,Find find,bool far) {
    r.data.clear();
    r.placeFind(s,find,far);
    CHECK(!r.data.empty() && r.data.size()%3==0);
    float floor=1000,back=1000;
    const auto f=s.facing();
    for (const auto &v:r.data) {
        floor=std::min(floor,v.p.y);
        back=std::min(back,(v.p.x-s.sx)*f.x+(v.p.z-s.sz)*f.z);
    }
    CHECK(std::abs(floor-s.sy)<.01f);
    if(s.pool==Pool::WallGun) CHECK(std::abs(back+.1875f)<.002f);
    if(s.pool==Pool::RackGun) CHECK(std::abs(back+.125f)<.002f);
}
void gatePaint(Renderer &r,int area) {
    WorldState bits{0,uint8_t(area)};
    const auto &doors=world(bits).doors;
    for(int id=0;id<int(doors.size());++id)for(float range:{3.f,35.f}){
        const auto &door=doors[id];
        const Vec camera=door+Vec{range,0};
        r.data.clear();
        gateLeaves(r,bits,id,camera);
        const auto closed=r.data;
        CHECK(!closed.empty() && closed.size()%2==0);
        // The two leaves have opposite travel. Catch jaws move farther
        // than the panel. The signal light also lifts as it unlocks.
        for(int tick=0;tick<WorldState::travel;tick++){
            bits.position(id,tick);
            r.data.clear();
            gateLeaves(r,bits,id,camera);
            CHECK(r.data.size()==closed.size());
            int lifted=0,jaws=0;
            const float gap=bits.aperture(id),run=door.width*.5f*gap;
            for(size_t i=0;i<closed.size();++i){
                const auto &v=r.data[i];
                CHECK(int(v.material)&Vertex::anchored);
                const auto delta=v.paint-closed[i].p;
                CHECK(delta.x==0 && delta.y==0 && delta.z==0);
                const auto d=v.p-v.paint;
                const float along=(door.crosswise?d.z:d.x)*(i<closed.size()/2?-1:1);
                CHECK((door.crosswise?d.x:d.z)==0);
                CHECK(along>=run-.0001f);
                if(along>run+.0001f)++jaws;
                if(d.y>0)++lifted;
            }
            CHECK((jaws>0)==(range<25 && tick>0));
            CHECK((lifted>0)==(range<25 && tick>0));
        }
        bits.position(id,0);
        auto open=bits;
        open.doors|=1<<id;
        r.data.clear();
        gateLeaves(r,open,id,camera);
        CHECK(r.data.empty());
    }
}
#ifdef DC_FULL_DISTRICTS
void liftService(App &app) {
    auto &g=app.game;
    auto &r=app.scene;
    const Vec pad=Exchange::cage(g.bits);
    auto check=[&](int left,bool lit,bool ready) {
        g.switchboard.liftUntil=left ? g.time+left : 0;
        const LiftSignal signal(g);
        CHECK(signal.lit==lit && signal.service==ready);
        CHECK(signal.bulb.tint==(ready?2:3));
        r.data.clear();
        exchangeDetails(r,g,pad+Vec{0,6},0);
        int face=0;
        for(const auto &v:r.data) {
            if(std::abs(v.p.x-signal.bulb.x)>.46f || std::abs(v.p.y-signal.bulb.y)>.06f ||
               std::abs(v.p.z-signal.bulb.z)>.045f || v.material!=1)continue;
            CHECK((v.c.y>v.c.x)==ready);
            ++face;
        }
        CHECK(face==(lit?36:0));
    };
    for(int tick=0;tick<=44;tick++){
        g.bits.liftTravel=tick;
        r.data.clear();
        exchangeDetails(r,g,pad,0);
        int moving=0;
        const float rise=g.bits.shutter().y;
        for(const auto &v:r.data)if(int(v.material)&Vertex::anchored){
            CHECK(v.p.x==v.paint.x && v.p.z==v.paint.z);
            CHECK(std::abs(v.p.y-v.paint.y-rise)<.0001f);
            moving++;
        }
        CHECK((moving>0)==(tick<44));
    }
    g.bits.liftTravel=0;
    check(0,true,false);
    g.bits.liftTravel=44;
    check(750,true,true);
    check(40,false,true);
    check(20,true,true);
    check(0,true,false); // occupied after the extraction timer expired
    g.bits.liftTravel=0;
    r.data.clear();
}
#endif

void sights(App &app) {
    auto &g=app.game;
    auto &r=app.scene;
    const auto &sites=world(g.bits).sites;
    int examined=0,missed=0,offset=0,picks=0;
    // Also test the worst case for accidental occlusion. Fill every socket.
    for(int i=0;i<int(sites.size());++i) {
        const Site &s=sites[i];
        if(!s.loose() || !s.shelf())continue;
        if(!g.loot[i].stocked()) {
            Find f{};
            for(unsigned k=0;k<10000 && !f.units;++k) f=rollFind(k,g.bits,i,0);
            CHECK(f.units);
            CHECK(g.loot[i].bag.add(f.item,f.units));
        }
    }
    for(int i=0;i<int(sites.size());++i) {
        const Site &s=sites[i];
        if(!s.shelf() || s.boot() || s.pool==Pool::Body) continue;
        for(int state=0;state<(s.loose()?1:2);++state) {
            bool found=false,canReach=false;
            vector<Vertex> target;
            g.loot[i].searched=state!=0;
            if(s.loose()) {
                const auto find=g.loot[i].find();
                if(s.displayFrame() || s.pool==Pool::Rounds) pose(r,s,find,true);
                pose(r,s,find,false);
                target.swap(r.data);
            } else {
                if(s.pool==Pool::Freight) {
                    CHECK(g.loot[i].stocked());
                    r.data.clear();
                    r.placeFreight(s,state,true,false);
                    target.swap(r.data);
                } else if(s.pool==Pool::AmmoBox) {
                    r.data.clear();
                    r.placeTin(s,state,true,false);
                    target.swap(r.data);
                } else {
                    CHECK(surfaceItems+int(s.pool)<findCount);
                    r.finds.place(target,surfaceItems+int(s.pool),state,false,{s.sx,s.sy,s.sz},s.axis,&s);
                }
            }
            CHECK(!target.empty());
            for(int j=0;j<=16 && !found;j++) {
                app.me().pos=s+front(j*pi/8)*(.39f*(j!=0));
                app.me().deck=s.level ? s.standY()-elevation(app.me().pos,g.bits) : 0;
                if((!s.level && blocked(app.me().pos,g.bits)) || !g.reachable(0,i)) continue;
                canReach=true;
                for(int facet=0;facet<12;facet++) {
                    size_t n=3*((facet*317+1)%(target.size()/3));
                    const auto aim=(target[n].p+target[n+1].p+target[n+2].p)*(1.f/3);
                    const auto use=pointAt(app,aim);
                    if(use.k==i && use.op==(s.loose()?Action::Pickup:Action::Inspect)) {
                        if(s.rack) {
                            // Replay the real sight prompt with ordinary storage.
                            // The item, mesh and prompt all have to go away.
                            const auto gear=g.p[0].gear;
                            const auto original=g.loot[i];
                            CHECK(g.command(0,use));
                            CHECK(!g.loot[i].stocked() && !g.command(0,use));
                            CHECK(pointAt(app,aim).k!=i);
                            g.p[0].gear=gear;
                            g.loot[i]=original;
                            ++picks;
                        }
                        found=true;
                        offset+=(j!=0);
                        break;
                    }
                }
            }
            if(!found) {
                std::cout<<"Miss "<<i<<" "<<s.name<<" ("<<s.sx<<","<<s.sy<<","<<s.sz<<") state "<<state
                         <<" reachable "<<canReach<<"\n";
                ++missed;
            }
            ++examined;
        }
    }
    std::cout<<"District "<<int(g.bits.district)<<" surface aims "<<examined-missed<<"/"<<examined
             <<", needed a step "<<offset<<", rack pickups "<<picks<<std::endl;
    CHECK(!mapSize::full || picks>0);
    CHECK(examined>(mapSize::full?150:700) && !missed);
}
void inventory(Game &g,Renderer &r) {
    const auto &sites=world(g.bits).sites;
    int counter=-1,crate=-1;
    int large=0,small=0,pods=0,caches=0,draws=0,tins=0;
    std::array<bool,frameCount> seen{};
    std::array<bool,Count> rackItems{};
    // Verify the bench and adjacent carton share a roll but do not share
    // their inventory. Test the actual surface pose of every possible frame.
    for(int i=0;i<int(sites.size());++i) {
        const Site &s=sites[i];
        if(s.rack) {
            // Check rare substitutes too. At minimum rack scale the nearest
            // front edge is 19.26 cm away and the cross brace is at the back.
            for(unsigned seed=0;seed<256;++seed) {
                auto f=rollFind(seed,g.bits,i,seed%3);
                if(!f.units || rackItems[f.item])continue;
                rackItems[f.item]=true;
                for(bool far:{false,true}) {
                    pose(r,s,f,far);
                    const auto dir=s.facing();
                    for(const auto &v:r.data) {
                        const float dx=v.p.x-s.sx,dz=v.p.z-s.sz;
                        CHECK(std::abs(dx*dir.x+dz*dir.z)<.1926f);
                        CHECK(std::abs(dx*dir.z-dz*dir.x)<.309f);
                        CHECK(v.p.y<s.sy+.49f);
                    }
                }
            }
        }
        if(s.pool==Pool::AmmoBox) {
            CHECK(g.loot[i].stocked());
            for(int k=0;k<Count;k++)if(g.loot[i].bag[k]) CHECK(isAmmo(k));
            tins++; if(mapSize::full)crate=i;
        }
        if(s.pool==Pool::WeaponCrate) ++large;
        if(s.pool==Pool::WeaponCase) { ++small; crate=i; }
        if(s.pool==Pool::Pod) ++pods;
        if(s.hidden()) { ++caches; CHECK(g.loot[i].stocked()); }
        if(!s.displayFrame())continue;
        CHECK(g.loot[i].bag.validLayout());
        bool paired=i+1<int(sites.size()) && sites[i+1].pool==Pool::Rounds;
        if(paired)counter=i;
        int stocked=0;
        for(unsigned seed=0;seed<512;++seed) {
            auto f=rollFind(seed,g.bits,i,1);
            if(paired) {
                auto a=rollFind(seed,g.bits,i+1,1);
                CHECK(bool(f.units)==bool(a.units));
                if(a.units)CHECK(a.item==ammoFor(f.item) && a.units>=2 && a.units<=6);
            }
            if(!f.units) continue;
            ++stocked;
            CHECK(f.units==1 && isFrame(f.item));
            CHECK(s.pool==Pool::BenchGun || !isSidearm(f.item));
            seen[frameIndex(f.item)]=true;
        }
        for(auto k:frames) {
            if(s.pool!=Pool::BenchGun && isSidearm(k)) continue;
            for(bool far:{false,true}) {
                pose(r,s,{k,1},far);
                if(paired) pose(r,sites[i+1],{ammoFor(k),6},far);
            }
        }
        CHECK(stocked>55 && stocked<246);
        draws+=stocked;
    }
    if(mapSize::full) {
        const int guaranteedTins[]={8,12,3,18,28}, upstairsKits[]={5,4,10,8,7};
        static_assert(std::size(guaranteedTins)>=districtCount && std::size(upstairsKits)>=districtCount);
        CHECK(tins==guaranteedTins[g.bits.district] && caches==12 && counter>0 && crate>0);
        CHECK(std::count_if(sites.begin(),sites.end(),[](const Site &s) {
            return s.level && s.pool==Pool::Medic;
        })==upstairsKits[g.bits.district]);
        CHECK(rackItems[Cable] && rackItems[Tape] && rackItems[Motor] && rackItems[Cell]);
        std::cout<<std::count(rackItems.begin(),rackItems.end(),true)<<" shelf item types fit both meshes, ";
    } else {
        CHECK(large>=8 && small>=24 && pods>=5 && caches>=10 && caches<=12);
        CHECK(crate>512 && counter>255);
    }
    for(bool value:seen)CHECK(value);
    std::cout<<large<<" large, "<<small<<" small, "<<pods<<" pods, "<<caches
             <<" caches, "<<draws/512.f<<" loose weapons per raid"<<std::endl;

    // Sites beyond a single byte must survive both replication paths.
    // Move out of range and ensure a cached weapon vanishes at the peer.
    Replication host;
    Snapshot sample;
    StorageSync remote;
    Game replica(377);
    auto sync=[&] {
        CHECK(host.refresh(g,0));
        CHECK(remote.observe(host.motion(g,0),sample,replica,0));
        CHECK(remote.receive(host.contents,replica,0) && remote.ready());
        CHECK(!host.refresh(g,0));
        CHECK(replica.loot.size()==g.loot.size());
        CHECK(decodeSnapshot(encodeSnapshot(g,0),sample));
        CHECK(sample.count==g.loot.size());
        for(int i=0;i<int(sites.size());i++) {
            CHECK(replica.loot[i].stocked()==g.loot[i].stocked());
            CHECK(replica.loot[i].searched==g.loot[i].searched);
            CHECK(replica.loot[i].find().item==sample.shown[i].item);
        }
    };
    auto &gun=g.loot[counter];
    auto &rounds=g.loot[counter+1];
    gun.bag={}; rounds.bag={};
    CHECK(gun.bag.add(Toll) && rounds.bag.add(Buck,5));
    g.a[0].pos=sites[counter];
    sync();
    CHECK(host.contents.size<300);
    // Neither a non-weapon on the bench nor a whole stack in a
    // loose cartridge slot can be displayed by the remote renderer.
    gun.bag={};
    CHECK(gun.bag.add(Buck));
    CHECK(!decodeSnapshot(encodeSnapshot(g,0), sample));
    gun.bag={};
    CHECK(gun.bag.add(Toll));
    rounds.bag={};
    CHECK(rounds.bag.add(Buck,7));
    CHECK(!decodeSnapshot(encodeSnapshot(g,0), sample));
    rounds.bag={};
    CHECK(rounds.bag.add(Buck,5));
    CHECK(decodeSnapshot(encodeSnapshot(g,0),sample));
    std::cout<<"Reliable storage "<<host.contents.size<<" bytes"<<std::endl;
    CHECK(sample.shown[counter].item==Toll && sample.shown[counter+1].units==5);
    g.a[0].pos=sites[counter]+Vec{24,0};
    sync();
    CHECK(!sample.shown[counter].units && !replica.loot[counter+1].find().units);
    CHECK(!g.command(0,{Action::Pickup,counter,g.round,{},{},0,1,Toll}));
    g.a[0].pos=sites[counter];
    CHECK(!g.command(0,{Action::Inspect,counter}));
    CHECK(!g.command(0,{Action::Pickup,counter,g.round,{},{},0,1,Breaker}));
    CHECK(g.command(0,{Action::Pickup,counter,g.round,{},{},0,1,Toll}));
    CHECK(!g.command(0,{Action::Pickup,counter,g.round,{},{},0,1,Toll}));
    sync();
    CHECK(!sample.shown[counter].units && sample.shown[counter+1].units==5);
    g.a[0].pos=sites[counter+1];
    CHECK(g.command(0,{Action::Pickup,counter+1,g.round,{},{},0,5,Buck}));
    sync();
    CHECK(!sample.shown[counter+1].units);
    g.a[0].pos=sites[crate];
    CHECK(g.command(0,{Action::Inspect,crate}));
    sync();
    CHECK(sample.player.opened==crate && sample.inspected.slots()==0);
    CHECK(replica.loot[crate].searched && replica.loot[crate].stocked());

    // The first dynamic body shares the last partial occupancy byte
    // with the permanent sites on both maps.
    Loot body;
    body.pos=g.a[0].pos+Vec{1,1};
    body.type=1;
    body.outfit=2;
    CHECK(body.bag.add(Toll));
    g.loot.push_back(std::move(body));
    sync();
    CHECK(replica.loot.back().stocked() && replica.loot.back().outfit==2);
    CHECK(dist(replica.loot.back().pos,g.loot.back().pos)<.1f);
    g.loot.back().bag={};
    g.loot.back().searched=true;
    sync();
    CHECK(!replica.loot.back().stocked() && replica.loot.back().searched);
}
void checkDistrict(int area,const string &dir) {
    App app(1986);
    auto &g=app.game;
    CHECK(g.selectDistrict(area) && g.command(0,{Action::Deploy}));
    app.alive=true;
    app.show(Raid);
    load(app.scene,dir,area);
    gatePaint(app.scene,area);
#ifdef DC_FULL_DISTRICTS
    liftService(app);
#endif
    // Inspect every stock point, including the rooms after entry.
    g.bits.unlatched=7;
    sights(app);
    Game play(949);
    CHECK(play.selectDistrict(area) && play.command(0,{Action::Deploy}));
    inventory(play,app.scene);
}
}
int main(int argc,char **argv) {
    bool ok=true;
    for(int area:mapSize::rotation) try {
        CHECK(argc==2);
        checkDistrict(area,argv[1]);
    } catch(const std::exception &e) {
        std::cerr<<e.what()<<"\n";
        ok=false;
    }
    return !ok;
}
