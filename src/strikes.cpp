#include "game.hpp"

namespace dc {
namespace {
float dot(Vec a, Vec b) { return a.x * b.x + a.z * b.z; }
unsigned strokeSeed(int frame, int actor, int salt) {
    return (unsigned(frame) * 2654435761u) ^ (unsigned(actor+1) * 19349663u) ^ (1237u * unsigned(salt+1));
}
bool bounded(Vec v) { return std::abs(v.x) < 180 && std::abs(v.z) < 180; }
} // namespace

Zone region(const Actor &actor, Vec at, float y) {
    Vec p = at - actor.view();
    float across = dot(p, right(actor.yaw));
    bool left = across < 0;
    float h = actor.pose == 2 ? .58f + .78f * dot(p, front(actor.yaw))
                              : (y - actor.jump) / (actor.eye() - actor.jump + .23f);
    if (h > .82f && std::abs(across) < .205f) return Zone::Head;
    if (h < (actor.pose == 1 ? .32f : .46f)) return left ? Zone::LeftLeg : Zone::RightLeg;
    if (std::abs(across) > .225f) return left ? Zone::LeftArm : Zone::RightArm;
    return h > .6f ? Zone::Chest : Zone::Abdomen;
}
bool Strike::valid() const {
    if (kind > Fx::Fall || owner < 0 || owner >= actors || index < -1 || index >= lootLimit ||
        frame < 0 || frame > limit || round < 0 || !bounded(from) || !bounded(to) ||
        !(std::abs(y) < 80 && std::abs(h) < 80 && std::abs(ny) <= 1 && normal.len() <= 1.001f))
        return false;
    if (kind == Fx::Surface && std::abs(dot(normal,normal) + ny*ny - 1) > .02f) return false;
    if (kind != Fx::Fall) return index == -1;
    return body.pose <= 2 && body.stride < 64 && body.faction <= scavFaction && dist(body.pos,to) < .9f &&
           std::abs(body.yaw) < 4096 && std::abs(body.lean) <= .31f && std::abs(body.pitch) < 2 &&
           body.jump >= 0 && body.jump <= 3 && body.speed >= 0 && body.speed < 30;
}

void Game::trace(int id, Ray r, bool contact, WorldState state) {
    Strike s{};
    s.owner = int8_t(id);
    s.seed = strokeSeed(time, id, int(effects.size()));
    s.round = round;
    s.frame = time;
    s.kind = contact ? Fx::Contact : Fx::Flight;
    s.from = r.a;
    s.y = r.y;
    s.to = r.b;
    s.h = r.h;
    // Find the first visible surface independently of the gameplay loss
    // integral. A thin sheet may have both an entry mark and a hit behind it.
    float nearest = 1;
    auto surface = [&](float t, Vec n, float ny) {
        if (t < .0001f || t > nearest) return;
        nearest = t;
        s.normal = n;
        s.ny = ny;
        s.kind = Fx::Surface;
        s.to = r.a + (r.b-r.a)*t;
        s.h = r.y + (r.h-r.y)*t;
    };
    auto hit = [&](Block block) {
        block.y += elevation(block,state);
        float a,b;
        if (!r.intersect(block,a,b) || a > nearest || a < .0001f) return;
        Vec d = r.a + (r.b-r.a)*a - Vec{block.x,block.z};
        float h = r.y + (r.h-r.y)*a - block.y - block.h*.5f;
        float xz = std::abs(std::abs(d.x)-block.w*.5f), zz = std::abs(std::abs(d.z)-block.d*.5f);
        if (std::abs(std::abs(h)-block.h*.5f) < std::min(xz,zz)) surface(a,{},h>0 ? 1.f : -1.f);
        else if (xz < zz) surface(a,{d.x>0 ? 1.f : -1.f,0},0);
        else surface(a,{0,d.z>0 ? 1.f : -1.f},0);
    };
    const auto &d = world(state);
    for (auto &b : d.blocks) hit(b);
    for (auto &b : d.trunks) hit(b);
    for (int k=0; k<int(d.doors.size()); ++k)
        if (!open(state,k)) hit(d.doors[k].shape());
    const float terrain = r.terrainHit(state);
    if (terrain < 1) surface(terrain, {}, 1);
    if (r.h < r.y && r.h <= .028f) {
        const float t=(r.y-.028f)/(r.y-r.h);
        if (room(r.a+(r.b-r.a)*t, state)>=0) surface(t,{},1);
    }
    effect(s);
}

void Game::spill(int who, int source, const Actor &before, Zone zone, int firstDrop, bool lethal) {
    Strike s{};
    s.owner = int8_t(who);
    s.round = round;
    s.frame = time;
    s.seed = strokeSeed(time, who, source);
    s.kind = lethal ? Fx::Fall : Fx::Blood;
    s.from = who == source ? before.pos - front(before.yaw) : a[source].pos;
    auto at=bodyPoint(before,zone);
    s.to=lethal ? before.pos : at.pos;
    s.h=at.y;
    if (lethal) {
        s.body = before;
        if (firstDrop < int(loot.size()) && firstDrop < lootLimit) {
            s.index = int16_t(firstDrop);
            loot[firstDrop].outfit = remains(before);
        }
    }
    effect(s);
}

void Game::npcAttack(int source, int victim, int amount, bool distant) {
    const Actor &one = a[source], &two = a[victim];
    const unsigned roll = strokeSeed(time / 10, source, victim);
    constexpr Zone zones[] = {Zone::LeftLeg,Zone::Chest,Zone::RightArm,Zone::Abdomen,
                              Zone::Head,Zone::RightLeg,Zone::LeftArm,Zone::Chest};
    Zone zone = zones[(roll >> 11) & 7];
    if (distant) {
        auto point=bodyPoint(two,zone);
        trace(source,{one.view(),point.pos,one.eye(bits)-.12f,elevation(two.pos,bits)+point.y},true,bits);
    }
    damage(victim,float(amount),source,zone,one.faction==1 && distant ? Impact::Militia : Impact::Standard);
}
} // namespace dc
