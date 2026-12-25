// Exercise the client-side solver and both mesh paths without a graphics context.
#include "ragdoll.hpp"
#include "net.hpp"
#include "render.hpp"
#include <cstdio>
#include <filesystem>
#include <stdexcept>

using namespace dc;
namespace {
using P = Ragdoll::Point;
void check(bool pass, const char *message) {
    if (!pass)
        throw std::runtime_error(message);
}
float length(P d) {
    return std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
}
template<class Body> void samePose(const Body &a, const Body &b) {
    for (size_t i = 0; i < a.pose().size(); i++)
        check(length(a.pose()[i] - b.pose()[i]) < .00001f, "inconsistent pose");
}
template<class Body> void stepUntilRest(Body &doll, WorldState bits) {
    float limit=4.f;
    if constexpr(std::is_same_v<Body,VisitorFall>) {
        // A fully raised Moth spar already clears four metres in the
        // middle of a dive. Never let it climb above that starting arc.
        if(doll.animal.visitor()==Visitor::Moth)for(P p:doll.pose())
            limit=std::max(limit,std::min(5.41f,p.y-elevation({p.x,p.z},bits)+.15f));
    }
    for (int i = 0; i < 248 && !doll.asleep(); i++) {
        doll.advance(tick, bits);
        for (P p : doll.pose()) {
            float local = p.y - elevation({p.x, p.z}, bits);
            if(!(std::isfinite(length(p)) && local >= 0 && local < limit)) {
                string details;
                if constexpr(std::is_same_v<Body,VisitorFall>)
                    details=string(profile(doll.animal.visitor()).name)+" jump "+
                            std::to_string(doll.animal.jump)+" turn "+std::to_string(doll.animal.yaw);
                throw std::runtime_error("unbounded particle "+details+" frame "+std::to_string(i)+
                                         " height "+std::to_string(local));
            }
            check(std::abs(p.x) < 86 && std::abs(p.z) < 86, "left playable bounds");
            for (auto b : spatial(bits).get({p.x, p.z}).solid) {
                float y = p.y - elevation(*b, bits);
                check(!inside({p.x, p.z}, *b) || y < b->y || y >= b->y + b->h, "inside solid");
            }
            const auto &doors = world(bits).doors;
            for (int j = 0; j < int(doors.size()); ++j)
                check(!gateContact(bits,j,doors[j],[&](const Block &leaf) {
                    return inside({p.x,p.z},leaf);
                }),"inside sliding door");
        }
    }
    check(doll.asleep(), "never settled");
    auto copy = doll;
    for (int i = 0; i < 30; i++)
        doll.advance(tick, bits);
    samePose(copy, doll);
}

template<class Body> void sweepDoor(Body body,int stride) {
    WorldState bits{1};
    stepUntilRest(body,bits);
    auto still=body;
    bits.reverse(0);
    body.advance(tick,bits);
    samePose(body,still);
    for(int t=WorldState::travel;t>0;t-=stride) {
        bits.position(0,std::max(0,t-stride));
        const auto last=body.pose();
        body.advance(tick,bits);
        for(size_t k=0;k<last.size();++k) {
            const auto p=body.pose()[k];
            check(length(last[k]-p)<.45f,"moving gate launched a limb");
            check(p.y>=0 && p.y<3,"sliding gate lifted a body");
        }
    }
    stepUntilRest(body,bits);
    for(auto p:body.pose())
        check(!inside({p.x,p.z},world(bits).doors[0].shape()),"gate closed through sleeping body");
}
void budget() {
    Actor a;
    Ragdoll small, large;
    small.start(a, {1, 0}, 47);
    large.start(a, {1, 0}, 47);
    const auto initial = small;
    large.advance(0, {});
    large.advance(-1, {});
    large.advance(std::numeric_limits<float>::quiet_NaN(), {});
    samePose(initial, large);
    large.advance(30, {});
    for (int i = 0; i < 6; ++i)
        small.advance(tick, {});
    samePose(small, large);
    for (int i = 0; i < 32; ++i) {
        small.advance(tick / 2, {});
        small.advance(tick / 2, {});
        large.advance(tick, {});
    }
    samePose(small, large);
    check(length(small.pose()[6] - initial.pose()[6]) > .2f, "impulse had no effect");
}
void contacts() {
    Actor a;
    Ragdoll doll;
    // Interior face of Kestrel's central block.
    a.pos = {12.35f, 0};
    a.yaw = pi * .5f;
    doll.start(a, {3, 0}, 16);
    stepUntilRest(doll, {});
    for (P p : doll.pose())
        check(p.x < 12.81f, "went through wall");
    // Facing away from the wall in prone would place the feet on its other
    // side if the point-sized actor were used directly for the bind pose.
    a.yaw = -pi * .5f;
    a.pose = 2;
    doll.start(a, {2, 0}, 23);
    stepUntilRest(doll, {});
    for (P p : doll.pose())
        check(p.x < 12.81f, "prone pose straddled wall");
    a.pose = 0;
    a.pos = {4, 43.58f};
    a.yaw = 0;
    doll.start(a, {0, -2}, 31);
    stepUntilRest(doll, {});
    for (P p : doll.pose())
        check(p.z >= 43.13f, "went through closed door");
    doll.start(a, {0, -2}, 31);
    stepUntilRest(doll, {1});
    bool outside = false;
    for (P p : doll.pose())
        outside |= p.z < 43;
    check(outside, "open doorway still obstructed");
    for(int stride:{1,3,13,31}) sweepDoor(doll,stride);
    doll.advance(tick, {});
    stepUntilRest(doll, {});
    // An elevated landing on a low crate must settle on top, not on the floor.
    a.pos = {-4.86f, 46.7f};
    a.jump = 1.2f;
    doll.start(a, {1, 0}, 8);
    stepUntilRest(doll, {});
    bool supported = false;
    for (P p : doll.pose())
        supported |= p.y > 1;
    check(supported, "fell through crate");

    for (int area = 0; area < districtCount; ++area) {
        WorldState bits{0, uint8_t(area)};
        int i = 0;
        for (auto spawn : world(bits).spawns) {
            a.pos = spawn;
            a.jump = 0;
            a.pose = i % 3;
            a.yaw = float(i);
            doll.start(a, front(a.yaw), 17 + i++, bits);
            stepUntilRest(doll, bits);
        }
    }
}
void hillside(Renderer &r) {
    for (int area = 0; area < districtCount; ++area) {
        WorldState bits{0, uint8_t(area)};
        Actor a{};
        a.pos = area ? Vec{-72, -38} : Vec{-74, 30};
        const float base = elevation(a.pos, bits);
        check(std::abs(base) > .25f, "missing hillside");
        for (int pose = 0; pose < 3; ++pose) {
            Ragdoll doll;
            a.pose = pose;
            a.yaw = pi * .5f;
            a.jump = pose ? 0 : .57f;
            doll.start(a, {.84f, -.2f}, 117 + pose, bits);
            if (!pose)
                check(std::abs(doll.pose()[0].y - (base + a.jump + .9f)) < .001f, "jump height");
            stepUntilRest(doll, bits);
            float clearance = 4;
            for (P p : doll.pose())
                clearance = std::min(clearance, p.y - elevation({p.x, p.z}, bits));
            check(clearance < .18f, "body floating above the hillside");
            for (float dx : {0.f, 20.f}) {
                r.data.clear();
                doll.draw(r, a.pos + Vec{dx, 0});
                check(!r.data.empty(), "hillside body missing");
                for (auto &v : r.data)
                    check(v.p.y >= elevation({v.p.x, v.p.z}, bits), "hillside skin below grade");
            }
        }
    }
}
void outfits(const char *path) {
    constexpr uint8_t faction[]{3, 3, 3, 3, 0, 1, 1, 1};
    constexpr uint8_t look[]{5, 22, 36, 55, 7, 0, 16, 32};
    Renderer r;
    Ragdoll doll;
    Actor a;
    doll.draw(r, {});
    check(r.data.empty() && doll.asleep(), "unstarted body active");
    doll.start(a, {}, 1);
    doll.draw(r, {});
    check(!r.data.empty() && r.data.size() < 1000, "fallback missing");
    check(r.motions.load(path), "could not read native skins");
    for(int role=0;role<4;++role)for(float time:{.0f,.63f,1.3f,2.06f}) {
        Actor search{};
        search.faction=scavFaction;
        search.pos={7,-12};
        search.yaw=role*.92f;
        search.look=uint8_t((role<<4)|scavSearch|4);
        r.data.clear();
        check(r.searchActor(search,time,2.f),"missing looting animation");
        const auto original=r.data.size();
        r.data.clear();
        search.look|=1;
        check(r.searchActor(search,time,2.f),"missing helmeted looting animation");
        check(r.data.size()!=original && r.data.size()>3000,"rival reverted to baked headwear");
        for(const auto &v:r.data)
            check(dist({v.p.x,v.p.z},search.pos)<2 && v.p.y>1.6f && v.p.y<4.5f,
                  "looting equipment detached");
    }
    r.data.clear();
    hillside(r);
    r.data.clear();
    for (int i = 0; i < 8; ++i) {
        a.faction = faction[i];
        a.look = look[i];
        for (int stance = 0; stance < 3; ++stance) {
            a.pose = stance;
            a.yaw = i * .72f;
            doll.start(a, front(i * .39f) * 2, unsigned(87 + i));
            check(!doll.asleep(), "restart stayed asleep");
            stepUntilRest(doll, {});
            const auto &p = doll.pose();
            check(p[6].y < .64f, "head never fell");
            check(dist(a.pos, {p[0].x, p[0].z}) < 1.8f, "drifted away from loot");
            for (int side = 0; side < 2; ++side) {
                check(std::abs(length(p[side] - p[7 + side]) - .418f) < .02f, "thigh stretch");
                check(std::abs(length(p[7 + side] - p[9 + side]) - .418f) < .02f, "shin stretch");
            }
            r.data.clear();
            doll.draw(r, {});
            auto mesh = r.data;
            check(mesh.size() > 3000 && mesh.size() < 20000 && mesh.size() % 3 == 0, "bad close skin");
            for (auto &v : mesh) {
                check(std::isfinite(v.p.x + v.p.y + v.p.z + v.n.x + v.n.y + v.n.z), "invalid vertex");
                check(v.p.y >= 0 && v.p.y < 2, "mesh below floor or detached");
            }
            r.data.clear();
            doll.draw(r, {});
            check(mesh.size() == r.data.size() &&
                      !std::memcmp(mesh.data(), r.data.data(), mesh.size() * sizeof(Vertex)),
                  "sleeping mesh changed");
            r.data.clear();
            doll.draw(r, {24, 0});
            check(!r.data.empty() && r.data.size() <= 1000, "bad distant silhouette");
            r.data.clear();
            doll.draw(r, {70, 0});
            check(r.data.empty(), "distant body not culled");
        }
    }
}
// Check the actual skinned mesh at both distances. An IK target can
// be above the floor while a rolled toe, thumb or front pad goes through it.
void kilnSupport(Renderer &r) {
    const auto &ox=profile(Visitor::Kiln);
    View low;low.quality=0;
    const float budget=low.visitorDetail(Visitor::Kiln,432,1.47f);
    check(budget>9 && budget<10,"Ox economy distance");
    check(low.visitorDetail(Visitor::Kiln,432,1.47f*2)>18,"Ox scope fidelity");
    check(low.visitorDetail(Visitor::Moth,432,1.47f)==15,"unrelated visitor LOD");
    Actor a{};
    a.faction=2;a.hp=255;a.yaw=pi;
    for(Gesture mode:{Gesture::Listen,Gesture::Coil,Gesture::Strike,Gesture::Land})
        for(int i=0;i<32;++i) {
            a.look=uint8_t(8|(int(Visitor::Kiln)<<4));
            if(i%2 && mode==Gesture::Land)a.look|=2;
            a.speed=mode==Gesture::Listen ? (i%2?ox.charge:ox.pace) : 0;
            a.stride=(13*i)%64;
            a.focusHeight=0;
            a.animate(mode,i/31.f);
            for(float range:{5.f,10.f,19.f}) {
                float split=range==10?budget:15;
                r.visitor(a,i*.371f,{range,0},nullptr,{},nullptr,split);
                check(!r.data.empty() && r.data.size()%3==0,"missing Ox triangles");
                check(r.data.size()/3<=(range<split?5700:2300),"Ox detail budget");
                if(range<split)check(r.data.size()/3>3800,"Ox lost close detail");
                for(size_t k=0;k<r.data.size();k+=3) {
                    auto p=r.data[k].p,q=r.data[k+1].p,s=r.data[k+2].p;
                    check(std::min({p.y,q.y,s.y})>=-.001f,"Ox below floor");
                    for(P corner:{p,q,s})if(corner.y<.39f)
                        check(corner.x*corner.x+corner.z*corner.z<2.5f*2.5f,"Ox beyond terrain check");
                    check(length(V3::cross(q-p,s-p))>1.e-8f,"Ox collapsed triangle");
                }
                r.data.clear();
            }
        }
    // A shot at exposed coals rolls the Ox in either direction.
    // Palms should slide across the rim, staying outside the firebox.
    for(int j=0;j<12;++j) {
        a.pos={0,70.35f};a.look=8|(int(Visitor::Kiln)<<4);
        a.animate(Gesture::Land,.14f+.044f*j);
        Vec force{j&1?.234f:-.234f,-.91f};
        auto hit=FallImpulse::contact(force,-.04f,1.17f,Zone::Chest,{},1.13f);
        VisitorFall body;
        body.start(r,a,force,481+j,{},j*.393f,hit);
        stepUntilRest(body,{});
        auto frame=body.frame();
        P core=frame.center+frame.z*.88f-frame.y*.17f;
        for(int k:{2,3}) {
            auto palm=body.pose()[VisitorFall::core+2*k+1];
            check(length(palm-core)>.76f,"Ox palm inside firebox");
        }
        r.visitor(a,body.seconds,a.pos,&body,{});
        for(auto &v:r.data)check(v.material!=1 && v.material!=70,"burning Ox remains");
        r.data.clear();
    }
}
// Exercise attachments, moving jaws and open lids as well as the rest pose.
// A mesh which only looks cheap in the field guide still costs us in a raid.
void visitorBudgets(Renderer &r) {
    struct Cost { Visitor kind; size_t close,distant; };
    constexpr Cost limits[]={
        {Visitor::Operator,3700,1550},{Visitor::Listener,2900,1650},
        {Visitor::Hart,4200,2800},{Visitor::Porter,11200,3200},
        {Visitor::Bell,5700,3100},{Visitor::Moth,7200,3400},
        {Visitor::Collector,2800,1400},{Visitor::Negative,6600,3700},
        {Visitor::Kiln,5700,2300}
    };
    static_assert(std::size(limits)==visitorCount);
    for(int k=0;k<visitorCount;++k) {
        const auto limit=limits[k];
        check(int(limit.kind)==k,"missing visitor budget");
        const auto &spec=profile(limit.kind);
        Actor a{};
        a.faction=2;a.hp=255;a.yaw=pi;
        a.look=uint8_t(8|(k<<4));
        size_t peaks[2]{};
        for(int g=0;g<8;++g)for(int sample=0;sample<=8;++sample) {
            a.stride=uint8_t((13*sample+g)%64);
            a.speed=g==1?spec.pace:g==6?spec.charge:0;
            a.animate(Gesture(g),sample/8.f);
            for(int tier:{0,1}) {
                r.data.clear();
                r.visitor(a,.371f*sample,{tier?17.f:6.f,0},nullptr,{});
                check(!r.data.empty() && r.data.size()%3==0,"missing visitor triangles");
                peaks[tier]=std::max(peaks[tier],r.data.size()/3);
                for(const auto &v:r.data)
                    check(std::isfinite(v.p.x+v.p.y+v.p.z+v.n.x+v.n.y+v.n.z),"nonfinite visitor vertex");
            }
        }
        r.data.clear();
        std::printf("%s peak triangles %zu / %zu\n",spec.name,peaks[0],peaks[1]);
        check(peaks[0]>peaks[1] && peaks[0]<=limit.close && peaks[1]<=limit.distant,
              "visitor mesh exceeded its detail budget");
    }
}
void throughborn(const char *file) {
    Renderer r;
    r.anatomy.read(file);
    kilnSupport(r);
    r.finds.read((std::filesystem::path(file).parent_path()/"finds.bin.gz").string());
    visitorBudgets(r);
    // A close-range burst can kill the Porter during the lift. Test the
    // full range of partially exposed poses at all three kinds of bag.
    float peak=0,lift=0;
    int placements=0;
    for(int area=0;area<districtCount;area++) {
        Game g;
        check(g.selectDistrict(area) && g.command(0,{Action::Deploy}),"bag deployment");
        for(auto &v:g.a)if(v.faction)v={};
        const auto &sites=world(g.bits).sites;
        for(int index=0;index<int(sites.size());index++) {
            const auto &site=sites[index];
            if(!site.luggage())continue;
            placements++;
            g.bags={};g.a[BagWake::slot]={};
            g.a[0].pos=site;
            for(int j=0;j<24;j++) {
                Vec p=site+front(.211f+j*pi/12)*1.19f;
                if(!blocked(p,g.bits,.34f) && clear(site,p,g.bits)){g.a[0].pos=p;break;}
            }
            while(!BagWake::triggers(g.raidSeed,area,index))++g.raidSeed;
            check(g.snareBag(0,index),"no clear ambush site");
            // On the first frame even the stitching and atlas coordinates
            // match. Compare the original display mesh in world metres.
            const auto &porter=g.a[BagWake::slot];
            const auto bits=g.bits;
            r.visitor(porter,0,site,nullptr,bits);
            vector<Vertex> closed;
            r.finds.place(closed,surfaceItems+int(site.pool),false,false,{site.x,site.sy,site.z},site.axis);
            check(r.data.size()==closed.size(),"wrong closed bag");
            auto same=[](V3 a,V3 b){return std::abs(a.x-b.x)+std::abs(a.y-b.y)+std::abs(a.z-b.z)<.00003f;};
            for(size_t j=0;j<closed.size();j++) {
                auto v=r.data[j],w=closed[j];
                v.p.y+=elevation(porter.pos,bits);
                check(same(v.p,w.p)&&same(v.n,w.n)&&same(v.c,w.c)&&same(v.paint,w.paint)&&v.material==w.material,
                      "mesh changed at the first search frame");
            }
            r.data.clear();
            for(int age=0;age<BagWake::duration;age+=3) {
                Actor v=porter;
                v.focusHeight=int8_t(-1-age);
                v.animate(Gesture::Forage,age/float(BagWake::duration));
                const auto push=FallImpulse::contact({.03f,-1},.15f,1.49f,Zone::Chest,{},1.64f);
                VisitorFall body;body.start(r,v,{0,-1},481+age,bits,age*tick,push);
                r.visitor(v,age*tick,site,nullptr,bits);
                check(r.data.size()>=160*3 && (age<15 || r.data.size()>12000) &&
                      r.data.size()<56000,"invalid carrier detail budget");
                for(auto &c:r.data)check(std::isfinite(c.p.y+c.n.x+c.p.z),"invalid lift");
                r.data.clear();
                for(int frame=0;frame<93;++frame) {
                    float y=body.center().y;body.advance(tick,bits);
                    lift=std::max(lift,body.center().y-y);
                    for(auto p:body.pose())peak=std::max(peak,p.y);
                }
                stepUntilRest(body,bits);
            }
        }
    }
    check(placements==10,"missing luggage models");
    std::printf("Porter early deaths, peak %.3f m, max rise %.3f m per tick\n",peak,lift);
    check(lift<.16f,"explosive release from bag");
    for(int k=0;k<visitorCount;k++) {
        Actor a{};
        a.faction=2;a.look=uint8_t(8|(k<<4));
        a.speed=profile(Visitor(k)).pace;
        a.stride=33;
        const float t=6.1f+k*.7f;
        for(int scene=0;scene<5;++scene) {
            WorldState bits{0,uint8_t(scene==3)};
            const Vec places[]={{11.87f,0},{4,44.09f},{0,70.35f},{-72,-38},{0,70.35f}};
            a.pos=places[scene];
            a.jump=scene==4?1.11f:0;
            for(int j=0;j<4;j++) {
                a.yaw=pi*j*.5f;
                a.animate(scene==4?Gesture::Strike:Gesture::Listen,.47f);
                auto push=FallImpulse::contact({.52f,-.82f},.15f,1.68f,Zone::Chest,{},1.32f);
                VisitorFall body;
                body.start(r,a,{.52f,-.82f},188+j,bits,t,push);
                check(!body.asleep() && r.data.empty(),"bind pose emitted stray vertices");
                if(k==int(Visitor::Negative) && scene==2) {
                    const auto &pose=body.pose();
                    for(int n=0;n<VisitorFall::limbs;++n) {
                        int tip=VisitorFall::core+2*n+1;
                        check(length(pose[tip]-pose[tip-1])>.37f,"missing leg or razor");
                        for(int o=0;o<n;++o)
                            check(length(pose[tip]-pose[VisitorFall::core+2*o+1])>.21f,"shared limb mass");
                        if(n==2 || n==3)check(pose[tip].y>pose[VisitorFall::core+1].y+.73f,
                                               "razor treated as a leg");
                    }
                }
                auto half=body;
                for(int n=0;n<6;++n) {
                    half.advance(tick*.5f,bits);
                    half.advance(tick*.5f,bits);
                }
                body.advance(20,bits);
                samePose(body,half);
                stepUntilRest(body,bits);
                const P rest=body.center();
                if(dist({rest.x,rest.z},a.pos)>2.55f)
                    throw std::runtime_error(string(profile(Visitor(k)).name)+" left its remains");
                for(auto p:body.pose()) {
                    if(scene==0)check(p.x<12.802f,"crossed concrete");
                    if(scene==1)check(p.z>43.12f,"crossed gate");
                }
                if(scene==2 || scene==4) {
                    r.visitor(a,t,a.pos,&body,bits);
                    check(r.data.size()>512,"empty visitor remains");
                    size_t flat=0;
                    for(auto &v:r.data) {
                        auto p=v.p;
                        float h=p.y-elevation({p.x,p.z},bits);
                        check(std::isfinite(h+v.n.x+v.n.y+v.n.z) && h>.009f && h<4.2f,"bad surface");
                        flat+=h<.022f;
                    }
                    if(flat*10>=r.data.size())throw std::runtime_error(
                        string(profile(Visitor(k)).name)+" resting on a flattened shell, scene "+
                        std::to_string(scene)+" turn "+std::to_string(j)+", "+
                        std::to_string(flat)+" of "+std::to_string(r.data.size())+" vertices");
                    r.data.clear();
                    auto before=body;
                    body.jolt(0,{-.5f,-.1f,1.4f});
                    check(!body.asleep(),"failed to wake");
                    body.advance(tick,bits);
                    check(length(body.pose()[0]-before.pose()[0])<.14f,"explosive impact");
                    stepUntilRest(body,bits);
                }
            }
        }
        a.pos={4,43};a.jump=0;a.yaw=0;
        a.animate(Gesture::Rest,0);
        VisitorFall body;
        body.start(r,a,{0,-1},817,{1},t,{});
        for(int stride:{1,5,31})sweepDoor(body,stride);
    }
}
void hollowPhysics(const char *file) {
    Renderer r;
    r.anatomy.read(file);
    Actor a{};
    a.faction = 2;
    a.speed = .87f;
    a.yaw = .87f;
    constexpr float t = 4.7f;
    HollowRagdoll whole, split;
    whole.start(a, {0,1}, 42, {}, t);
    split = whole;
    auto gait = HollowRagdoll::Gait(a,t);
    auto initial = whole.frame();
    for (int leg=0; leg<6; ++leg) {
        auto limb = gait.limb(leg);
        for (int j=0; j<5; ++j)
            check(length(whole.pose()[whole.leg(leg)+j]-initial.place(limb[j])) < .001f,
                  "fall did not start in the walking pose");
    }
    whole.advance(std::numeric_limits<float>::quiet_NaN(), {});
    samePose(whole,split);
    whole.advance(30,{});
    for (int j=0; j<12; ++j) split.advance(tick/2,{});
    samePose(whole,split);
    for (int j=0; j<16; ++j) whole.advance(tick,{});
    check(whole.frame().center.y < initial.center.y-.39f, "mouth did not collapse");
    stepUntilRest(whole,{});
    check(whole.frame().center.y < .8f, "mouth left standing");
    for (int scene=0; scene<5; ++scene) {
        const Vec positions[]{{12.35f,0},{4,43.58f},{-74,30},{-72,-38},{-4.86f,46.7f}};
        WorldState bits{0,uint8_t(scene==3)};
        a.pos = positions[scene];
        a.jump = scene==4 ? 1.2f : 0;
        for (int j=0; j<4; ++j) {
            a.yaw = .77f*j;
            a.look = uint8_t(j<<4);
            whole.start(a,scene==1 ? Vec{0,-1} : Vec{1,0}, j+1,bits,t);
            stepUntilRest(whole,bits);
            const auto &p = whole.pose();
            auto center = whole.frame().center;
            check(dist({center.x,center.z},a.pos)<2.5f,"mouth too far from loot");
            float low=4;
            for (P point : p) {
                low=std::min(low,point.y-elevation({point.x,point.z},bits));
                if (scene==0) check(point.x<12.81f,"leg crossed wall");
                if (scene==1) check(point.z>=43.13f,"leg crossed closed door");
            }
            if (scene!=4) check(low<.08f,"animal floating above terrain");
            for (int k=0; k<6; ++k) {
                auto rest=HollowRagdoll::Gait(a,t).limb(k);
                check(length(p[k+6]-p[k])>.84f,"collapsed aperture");
                for (int n=1; n<5; ++n) {
                    int id=whole.leg(k)+n;
                    check(std::abs(length(p[id]-p[id-1])-length(rest[n]-rest[n-1]))<.075f,
                          "stretched Hollow limb");
                }
            }
            r.data.clear();
            whole.draw(r,a.pos);
            auto mesh=r.data;
            check(mesh.size()>3000 && mesh.size()<16000 && mesh.size()%3==0,"invalid Hollow mesh");
            for (const auto &v:mesh) {
                check(std::isfinite(v.p.x+v.p.y+v.p.z+v.n.x+v.n.y+v.n.z),"invalid Hollow vertex");
                check(v.p.y>=elevation({v.p.x,v.p.z},bits),"Hollow skin through terrain");
                check(v.material!=1,"dead Hollow still charged");
            }
            r.data.clear();
            whole.draw(r,a.pos);
            check(r.data.size()==mesh.size() && !std::memcmp(r.data.data(),mesh.data(),mesh.size()*sizeof(Vertex)),
                  "settled Hollow moved");
            r.data.clear();
            whole.draw(r,a.pos+Vec{24,0});
            check(!r.data.empty() && r.data.size()<2000,"missing or costly distant Hollow");
            r.data.clear();
            whole.draw(r,a.pos+Vec{70,0});
            check(r.data.empty(),"distant Hollow not culled");
        }
    }
}
void visitorSnapshots(const char *file) {
    Renderer view;
    view.anatomy.read(file);
    for(int k=0;k<visitorCount;++k) {
        Game g(1986u+k);
        check(g.command(0,{Action::Deploy}),"cannot enter raid");
        g.a[0].pos={0,70};
        g.time=101;
        // Reset itself advances the previous client's round by one.
        g.round=200+3*k;
        const int index=int(g.loot.size());
        g.loot.push_back({{0,70.35f},1,{},uint8_t(13+k)});
        Game client;
        Snapshot snap{};
        check(decodeSnapshot(encodeSnapshot(g,0),snap),"invalid visitor snapshot");
        applySnapshot(snap,client,0);
        view.updateEffects(client,tick,0);
        auto found=std::find_if(view.fallen.begin(),view.fallen.end(),
                                [&](auto &f){return f.index==index;});
        check(found!=view.fallen.end() && found->visitor && found->visitor->asleep() &&
              found->visitor->animal.visitor()==Visitor(k),"wrong remains on late join");
        view.data.clear();
        view.drawFallen(client.a[0].pos);
        check(found->detailed && !found->rest.empty(),"no settled cache");
        auto size=found->rest.size();
        auto *cache=found->rest.data();
        view.data.clear();
        view.drawFallen(client.a[0].pos);
        check(view.data.size()==size && found->rest.data()==cache,"unstable settled cache");
        view.data.clear();
        view.drawFallen({19,70});
        check(!found->detailed && !found->rest.empty(),"near mesh retained at distance");
        P p=found->visitor->pose()[0];
        Strike s{};
        s.from={p.x-2,p.z};s.to={p.x+2,p.z};s.y=s.h=p.y;
        s.frame=102;s.strength=30;
        view.touchFallen(s,client.bits);
        check(found->lastImpact==102 && found->rest.empty() && !found->visitor->asleep(),
              "projectile did not wake visitor");
        for(int j=0;j<280;j++)view.updateEffects(client,tick,0);
        view.data.clear();
        view.drawFallen(client.a[0].pos);
        check(found->rest.size()==size && found->visitor->asleep(),"cache lost on resettling");
        client.reset();
        view.updateEffects(client,tick,0);
        check(!view.hasBody(index),"stale remains after visitor reset");
    }
}
void hollowSnapshots() {
    for (int j=0; j<4; ++j) {
        Game g(1986u);
        check(g.command(0,{Action::Deploy}),"cannot enter raid");
        g.a[0].pos={0,1.5f};
        g.time=101;
        Strike fall{};
        fall.kind=Fx::Fall;
        fall.owner=clients;
        fall.frame=g.time;
        fall.round=g.round;
        fall.index=int(g.loot.size());
        fall.from={0,1};
        fall.body.faction=2;
        fall.body.look=uint8_t(j<<4);
        fall.body.speed=.87f;
        fall.seed=6123;
        const auto outfit=remains(fall.body);
        check(outfit==9+j,"lost Hollow type");
        Strike decoded;
        check(decodeStrike(encodeStrike(fall),decoded),"invalid Hollow fall packet");
        g.effects={decoded};
        Renderer local;
        local.updateEffects(g,tick,0);
        check(local.hasBody(fall.index),"missed early Hollow fall");
        g.effects.clear();
        g.loot.push_back({fall.to,1,{},outfit});
        ++g.time;
        local.updateEffects(g,tick,0);
        auto beast=[&](const Renderer &r) {
            for (const auto &f:r.fallen)
                if (f.index==fall.index) return f.beast.get();
            return static_cast<HollowRagdoll*>(nullptr);
        };
        check(beast(local) && !beast(local)->asleep() && beast(local)->variant()==j,"missing active Hollow");
        check(g.reachable(0,fall.index),"Hollow loot inaccessible");
        Game client;
        Snapshot snap{};
        check(decodeSnapshot(encodeSnapshot(g,0),snap),"invalid Hollow snapshot");
        applySnapshot(snap,client,0);
        Renderer remote;
        remote.updateEffects(client,tick,0);
        check(beast(remote) && beast(remote)->asleep() && beast(remote)->variant()==j,"late join lost Hollow");
        check(client.loot[fall.index].outfit==outfit,"late join changed outfit");
        client.reset();
        remote.updateEffects(client,tick,0);
        check(!remote.hasBody(fall.index),"stale Hollow after raid reset");
    }
}
} // namespace

int main(int argc, char **argv) {
    try {
        check(argc == 3, "expected motion and anatomy banks");
        budget();
        contacts();
        outfits(argv[1]);
        hollowPhysics(argv[2]);
        throughborn(argv[2]);
        for(int kind=0;kind<4;++kind) {
            Actor a;
            a.faction=2;
            a.pos={4,43};
            a.look=uint8_t(kind<<4);
            HollowRagdoll animal;
            animal.start(a,{0,-1},343,{1},0);
            for(int stride:{1,5,31}) sweepDoor(animal,stride);
        }
        hollowSnapshots();
        visitorSnapshots(argv[2]);
        std::puts("Contacts, fixed steps, sleep, eight outfits, four Hollow forms and nine visitors passed.");
        return 0;
    } catch (const std::exception &e) {
        std::fprintf(stderr, "Ragdoll failure: %s\n", e.what());
        return 1;
    }
}
