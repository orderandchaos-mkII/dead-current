// Exercise the client-side solver and both mesh paths without a graphics context.
#include "ragdoll.hpp"
#include "net.hpp"
#include "render.hpp"
#include <cstdio>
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
    for (int i = 0; i < 248 && !doll.asleep(); i++) {
        doll.advance(tick, bits);
        for (P p : doll.pose()) {
            float local = p.y - elevation({p.x, p.z}, bits);
            check(std::isfinite(length(p)) && local >= 0 && local < 4, "unbounded particle");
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
        std::puts("Contacts, fixed steps, sleep, eight outfits and four networked Hollow forms passed.");
        return 0;
    } catch (const std::exception &e) {
        std::fprintf(stderr, "Ragdoll failure: %s\n", e.what());
        return 1;
    }
}
