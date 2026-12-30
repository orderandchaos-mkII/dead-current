#pragma once
#include "human-pose.hpp"

namespace dc::rig {
// Common rigid links, moving door contacts and hinge stops for a throw
// and for a fatal fall. No mesh or renderer is needed by the server.
using P=V3;
constexpr float h = 1.f / 60;
constexpr P X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
inline float dot(P a, P b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
inline float sq(P v) {
    return dot(v, v);
}
inline P cross(P a, P b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline P unit(P v, P fallback = Y) {
    float l = sq(v);
    return l > 1e-10f ? v * (1 / std::sqrt(l)) : fallback;
}
inline P mid(P a, P b) {
    return (a + b) * .5f;
}
inline V3 xyz(P p) {
    return {p.x, p.y, p.z};
}
inline Vec xz(P p) {
    return {p.x, p.z};
}

// Joint centres in the native rig's +Y up, +Z forward bind pose. Feet and
// hands extend to contact points so a boot or glove can come to rest flat.
constexpr Pose bindPose{{{.09858f, .9f, -.068f},
                         {-.09858f, .9f, -.068f},
                         {.186f, 1.36511f, -.03735f},
                         {-.186f, 1.36511f, -.03735f},
                         {0, 1.216f, .071f},
                         {0, 1.25f, -.175f},
                         {0, 1.626f, -.009f},
                         {.13331f, .51301f, .08613f},
                         {-.13331f, .51301f, .08613f},
                         {.13764f, .104f, 0},
                         {-.13764f, .104f, 0},
                         {.13764f, .053f, .151f},
                         {-.13764f, .053f, .151f},
                         {.36897f, 1.1038f, -.03735f},
                         {-.36897f, 1.1038f, -.03735f},
                         {.535f, .797f, .0277f},
                         {-.535f, .797f, .0277f}}};
constexpr float radius[]{.14f,  .14f,  .14f,  .14f,  .138f, .115f, .176f, .114f, .114f,
                         .095f, .095f, .055f, .055f, .097f, .097f, .083f, .083f};
constexpr float inverseMass[]{.36f, .36f, .46f, .46f, .32f, .34f, .79f,  .75f, .75f,
                              1,    1,    1.4f, 1.4f, 1,    1,    1.35f, 1.35f};
struct Link {
    int a, b;
    float lo, hi, stiff;
};
inline const auto links = [] {
    array<Link, 64> list{};
    int n = 0;
    auto length = [&](int a, int b, float stiffness = 1.f, float slack = 0.f) {
        float d = std::sqrt(sq(bindPose[a] - bindPose[b]));
        list[n++] = {a, b, d - slack, d + slack, stiffness};
    };
    auto limit = [&](int a, int b, float low, float high = 4.f) { list[n++] = {a, b, low, high, .8f}; };
    // The six non-coplanar thorax points form a braced frame. The neck
    // follows it loosely, while the limbs have free elbows and knees.
    for (int i = HipL; i <= SpinePad; i++)
        for (int j = 0; j < i; j++)
            length(i, j);
    length(Skull, Front, .5f, .031f);
    length(Skull, SpinePad, .5f, .043f);
    for (int i = 0; i < 2; i++) {
        int hip = HipL + i, shoulder = ShoulderL + i, knee = KneeL + i, ankle = AnkleL + i, toe = ToeL + i;
        int elbow = ElbowL + i, hand = HandL + i;
        length(Skull, shoulder, .9f, .014f);
        length(hip, knee);
        length(knee, ankle);
        length(ankle, toe);
        length(knee, toe, .64f, .025f);
        length(shoulder, elbow);
        length(elbow, hand);
        limit(hip, ankle, .325f, .835f);
        limit(shoulder, hand, .205f, .665f);
        limit(hip, elbow, .225f);
        limit(hip, hand, .211f);
        limit(Front, elbow, .257f);
        limit(SpinePad, elbow, .239f);
        limit(Front, hand, .267f);
        limit(SpinePad, hand, .238f);
        limit(Skull, hand, .246f);
        limit(knee, hand, .185f);
        limit(knee, HipR - i, .31f);
    }
    limit(KneeL, KneeR, .225f);
    limit(AnkleL, AnkleR, .17f);
    limit(ToeL, ToeR, .133f);
    limit(HandL, HandR, .139f);
    return list;
}();

inline void solve(Pose &p, Link c) {
    P d = p[c.b] - p[c.a];
    const float q = sq(d);
    if ((q >= c.lo * c.lo && q <= c.hi * c.hi) || q < 1e-12f)
        return;
    float target = q < c.lo * c.lo ? c.lo : c.hi;
    float a = inverseMass[c.a], b = inverseMass[c.b];
    P shift = d * ((1 - target / std::sqrt(q)) * c.stiff / (a + b));
    p[c.a] = p[c.a] + shift * a;
    p[c.b] = p[c.b] - shift * b;
}

// Resolve a sphere against the expanded faces. Prefer the face the particle
// came from to prevent a falling leg popping through a door or a thin wall.
inline void collide(P &p, P old, const Block &b, float r, P &normal, WorldState bits) {
    float dx = p.x - b.x, dz = p.z - b.z;
    float w = b.w * .5f + r, d = b.d * .5f + r;
    float x = w - std::abs(dx), z = d - std::abs(dz);
    if (x <= 0 || z <= 0)
        return;
    const float base = b.y + elevation(b, bits);
    float bottom = base - r, top = base + b.h + r;
    // A ground-connected wall has no accessible underside. A spreading
    // toe near the floor must slide along it, never pop below the slab.
    if ((b.y > 0 && p.y <= bottom) || p.y >= top)
        return;
    // A joint entering a vertical face cannot also climb up the top
    // just because the second constraint pass found a shorter exit.
    const bool lateral=std::abs(old.x-b.x)>=w || std::abs(old.z-b.z)>=d;
    if (old.y >= top || (!lateral && top-p.y<=std::min(x,z) && (!b.y || top-p.y<p.y-bottom))) {
        p.y = top;
        normal.y = 1;
    } else if (b.y > 0 && (old.y <= bottom || (!lateral && p.y-bottom<=std::min(x,z)))) {
        p.y = bottom;
        normal.y = -1;
    } else if (std::abs(old.x - b.x) >= w || (std::abs(old.z - b.z) < d && x < z)) {
        float sign = old.x >= b.x ? 1.f : -1.f;
        p.x = b.x + sign * w;
        normal.x = sign;
    } else {
        float sign = old.z >= b.z ? 1.f : -1.f;
        p.z = b.z + sign * d;
        normal.z = sign;
    }
}

// Each leaf meets a solid lintel. A solver that resolves them as separate
// ends can snap a thin feeler alternately above the door and below its
// lintel. Overlap the lintel and the jambs inside their solid volumes.
// Keep the exact clearance between the moving edges.
template<class F> void gateSolids(WorldState bits,int i,const Door &door,F apply) {
    gateContact(bits,i,door,[&](Block leaf) {
        if(door.room<0) {apply(leaf);return false;}
        leaf.h=world(bits).rooms[door.room].h;
        constexpr float overlap=.46f;
        if(leaf.x==door.x) leaf.w+=2*overlap;
        else {
            leaf.w+=overlap;
            leaf.x+=std::copysign(overlap*.5f,leaf.x-door.x);
        }
        apply(leaf);
        return false;
    });
}

// A mobile creature can tuck a limb against a wall. Do not start a
// body with that limb already on the far side. Sweep each joint
// from the actor's centre to its authored position in short increments.
inline P spread(Vec where,P target,float pad,WorldState bits) {
    P point{where.x,target.y,where.z},delta=target-point;
    int count=1+int(std::sqrt(sq(delta))/.13f);
    const auto &doors=world(bits).barriers();
    for(int j=0;j<count;++j) {
        P normal{},next=point+delta*(1.f/count);
        for(auto b:spatial(bits).get(xz(next)).solid)collide(next,point,*b,pad,normal,bits);
        for(int k=0;k<int(doors.size());++k)
            gateSolids(bits,k,doors[k],[&](Block leaf){collide(next,point,leaf,pad,normal,bits);});
        point=next;
    }
    point.y=std::max(point.y,elevation(xz(point),bits)+pad);
    return point;
}
// All skeletons have different constraints but use the same terrain,
// door broad phase, velocity cap, tangential friction and sleeping rules.
struct Contacts {
    WorldState bits;
    const Index &index;
    array<Block,2*(WorldState::gates+2*WorldState::locks)> nearby{};
    int n=0, sliding=-1, lastLeaf=-1;
    float side=0;
    Contacts(WorldState state, Vec center, float extent,int sweep) : bits(state), index(spatial(state)) {
        const auto &doors = world(bits).barriers();
        for (size_t i=0; i<doors.size() && n<int(nearby.size()); ++i)
            if (inside(center,doors[i].shape(),extent)) {
                const int first=n;
                gateSolids(bits,i,doors[i],[&](Block leaf){nearby[n++]=leaf;});
                if (int(i)+1==std::abs(sweep)) {
                    sliding=first;
                    lastLeaf=n;
                    side=sweep>0?1.f:-1.f;
                }
            }
    }
    void project(P &p, P old, float r, P &normal) const {
        // Bound the amount a length correction can move a joint in one
        // step. Contact projection comes last, so solid surfaces still win.
        const P delta=p-old;
        if (sq(delta)>.12f*.12f) p=old+unit(delta)*.12f;
        for (auto b : index.get(xz(p)).solid) collide(p, old, *b, r, normal, bits);
        for (int j=0; j<n; ++j) {
            const auto &door=nearby[j];
            if (j<sliding || j>=lastLeaf) {
                collide(p, old, door, r, normal, bits);
                continue;
            }
            float depth=side*(p.z-door.z);
            if (std::abs(p.x-door.x)<door.w*.5f+r && depth<door.d*.5f+r) {
                // Only the door normal does work. Use the pre-step point
                // for the bound, independent of the number of solver passes.
                const float previous=side*(old.z-door.z);
                // Distal limbs can already be out on the opposite side of
                // the slab. Never pull a clear limb back towards the door.
                if (previous<-door.d*.5f) {
                    if (depth>-door.d*.5f-r) {
                        p.z=door.z-side*std::min(door.d*.5f+r,.04f-previous);
                        normal.z=-side;
                    }
                    continue;
                }
                p.z=door.z+side*std::min(door.d*.5f+r,previous+.04f);
                if (std::abs(p.z-door.z)<door.d*.5f) {
                    p.z=door.z+side*(door.d*.5f+.001f);
                }
                normal.z=side;
            }
        }
        const float across=mapSize::remoteFloor(bits.district,p.x) ? 466.f:mapSize::widthLimit(bits.district)+.2f;
        const float limitZ=mapSize::depthLimit(bits.district)+.2f;
        p.x = clamp(p.x, -across+r, across-r);
        p.z = clamp(p.z, -limitZ+r, limitZ-r);
        const float ground = elevation(xz(p),bits)+r;
        if (p.y <= ground) {
            p.y = ground;
            normal.y = 1;
        }
    }
};
struct Basis {
    P x, y, z;
    P apply(P v) const { return x * v.x + y * v.y + z * v.z; }
};
inline Basis torso(const Pose &p) {
    P axis = unit(mid(p[ShoulderL], p[ShoulderR]) - mid(p[HipL], p[HipR]));
    P across = p[ShoulderL] - p[ShoulderR] + p[HipL] - p[HipR];
    P z = unit(cross(across, axis), Z);
    P x = unit(cross(axis, z), X);
    return {x, axis, z};
}
inline Pose jointsOf(const Actor &a,const HumanPose &pose) {
    Pose rest{};
    auto put=[&](int joint,V3 p) { rest[joint]={-p.x-a.lean*pose.bend(p),p.y,p.z}; };
    put(Skull,pose.head);
    put(Front,pose.hip+pose.up*.316f+pose.front*.139f);
    put(SpinePad,pose.hip+pose.up*.35f-pose.front*.107f);
    for (int i=0;i<2;i++) {
        float side=i?1.f:-1.f;
        auto leg=pose.leg(side);
        auto arm=pose.arm(side);
        put(HipL+i,leg.socket);
        put(KneeL+i,leg.knee);
        put(AnkleL+i,leg.foot);
        put(ToeL+i,leg.foot+V3{0,-.051f,pose.crawl?-.151f:.151f});
        put(ShoulderL+i,arm.shoulder);
        put(ElbowL+i,arm.elbow);
        put(HandL+i,arm.glove);
    }
    return rest;
}
inline void constrain(Pose &points,int age) {
    for (Link c : links) {
        if (!c.stiff)
            break;
        solve(points, c);
    }
    // Resolve the hip cone and knee hinge in the moving trunk frame.
    // Ease the limits in after a fall from a deep crouch.
    const Basis frame = torso(points);
    for (int i = 0; i < 2; i++) {
        P &hip = points[HipL + i], &ankle = points[AnkleL + i], &k = points[KneeL + i];
        const P side = frame.x * (i ? -1.f : 1.f);
        P thigh = k - hip;
        float lateral = dot(thigh, side), ahead = dot(thigh, frame.z), up = dot(thigh, frame.y);
        P correction = side * (clamp(lateral, -.075f, .255f) - lateral) +
                       frame.z * std::max(0.f, -.165f - ahead) -
                       frame.y * std::max(0.f, up + .245f - .98f * std::max(0.f, ahead));
        correction = correction * std::min(.25f, (age + 1) * .018f);
        k = k + correction * .676f;
        hip = hip - correction * .324f;
        P leg = unit(ankle - hip), normal = frame.z - leg * dot(leg, frame.z);
        float forward = dot(normal, k - mid(hip, ankle));
        float twist = dot(side, k - mid(hip, ankle));
        P hinge = side * ((clamp(twist, -.079f, .079f) - twist) * .25f) -
                  normal * (std::min(0.f, forward) * .42f);
        // Share the three-point correction by inverse mass. Moving only
        // the knee can propel a collapsed body sideways along a wall.
        k = k + hinge * .688f;
        ankle = ankle - hinge * .459f;
        hip = hip - hinge * .165f;
        P &elbow = points[ElbowL + i];
        float inward = dot(side, elbow - points[ShoulderL + i]);
        if (inward < -.055f) {
            P lift = side * ((-.055f - inward) * .24f);
            elbow = elbow + lift * .685f;
            points[ShoulderL + i] = points[ShoulderL + i] - lift * .315f;
        }
    }
}
} // namespace dc::rig
