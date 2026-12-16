#include "ragdoll.hpp"
#include "render.hpp"

namespace dc {
namespace {
using P = Ragdoll::Point;
enum Node {
    HipL,
    HipR,
    ShoulderL,
    ShoulderR,
    Front,
    SpinePad,
    Skull,
    KneeL,
    KneeR,
    AnkleL,
    AnkleR,
    ToeL,
    ToeR,
    ElbowL,
    ElbowR,
    HandL,
    HandR,
    CountNodes
};
static_assert(CountNodes == Ragdoll::count);
using Pose = array<P, CountNodes>;
constexpr float h = 1.f / 60;
constexpr P X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
float dot(P a, P b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
float sq(P v) {
    return dot(v, v);
}
P cross(P a, P b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
P unit(P v, P fallback = Y) {
    float l = sq(v);
    return l > 1e-10f ? v * (1 / std::sqrt(l)) : fallback;
}
P mid(P a, P b) {
    return (a + b) * .5f;
}
V3 xyz(P p) {
    return {p.x, p.y, p.z};
}
Vec xz(P p) {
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
const auto links = [] {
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

void solve(Pose &p, Link c) {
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
void collide(P &p, P old, const Block &b, float r, P &normal, WorldState bits) {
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
    if (old.y >= top || (top - p.y <= std::min(x, z) && (!b.y || top - p.y < p.y - bottom))) {
        p.y = top;
        normal.y = 1;
    } else if (b.y > 0 && (old.y <= bottom || p.y - bottom <= std::min(x, z))) {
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

// The two skeletons have different constraints but use the same terrain,
// door broad phase, velocity cap, tangential friction and sleeping rules.
struct Contacts {
    WorldState bits;
    const Index &index;
    array<Block,16> nearby{};
    int n = 0;
    Contacts(WorldState state, Vec center, float extent) : bits(state), index(spatial(state)) {
        const auto &doors = world(bits).doors;
        for (size_t i=0; i<doors.size() && n<int(nearby.size()); ++i)
            if (!open(bits,i) && inside(center,doors[i].shape(),extent))
                nearby[n++] = doors[i].shape();
    }
    void project(P &p, P old, float r, P &normal) const {
        for (auto b : index.get(xz(p)).solid) collide(p, old, *b, r, normal, bits);
        for (int j=0; j<n; ++j) collide(p, old, nearby[j], r, normal, bits);
        p.x = clamp(p.x, -85.85f+r, 85.85f-r);
        p.z = clamp(p.z, -85.85f+r, 85.85f-r);
        const float ground = elevation(xz(p),bits)+r;
        if (p.y <= ground) {
            p.y = ground;
            normal.y = 1;
        }
    }
};
template<size_t N> void integrate(array<P,N> &points, array<P,N> &previous, float drag) {
    for (size_t i=0; i<N; ++i) {
        P p = points[i], d = (p - previous[i]) * drag;
        if (sq(d) > .12f * .12f) d = unit(d) * .12f;
        previous[i] = p;
        points[i] = p + d - Y * (9.81f * h * h);
    }
}
template<size_t N> bool atRest(const array<P,N> &points, array<P,N> &previous, const array<P,N> &contact,
                               float friction, int &still, int &age) {
    float peak = 0;
    for (size_t i=0; i<N; ++i) {
        P d = points[i] - previous[i];
        peak = std::max(peak, sq(d));
        if (sq(contact[i]) > 0) {
            // Apply friction only once after the final constraint pass.
            if (contact[i].x) d.x = 0;
            if (contact[i].y) d.y = 0;
            if (contact[i].z) d.z = 0;
            d = d * std::max(0.f, 1 - friction / std::sqrt(sq(d) + 1e-10f));
            previous[i] = points[i] - d;
        }
    }
    still = peak < .0012f * .0012f ? still + 1 : 0;
    ++age;
    return still >= 18 || age >= 240;
}
template<size_t N> bool doorClosedOn(const array<P,N> &points, WorldState before, WorldState after, float radius) {
    const auto &doors = world(after).doors;
    for (size_t i=0; i<doors.size(); ++i)
        if (open(before,i) && !open(after,i))
            for (P p : points)
                if (inside(xz(p),doors[i].shape(),radius)) return true;
    return false;
}
void floorSkin(vector<Vertex> &data, size_t first, WorldState terrain) {
    // Compress loose hems near the floor without flattening distinct faces
    // onto the same plane, which would make their ink outlines flicker.
    for (size_t i=first; i<data.size(); ++i) {
        V3 &p = data[i].p;
        float ground = elevation({p.x, p.z}, terrain);
        float y = p.y - ground;
        if (y < .027f) p.y = ground + .003f + .024f / (1.f + (.027f - y) / .024f);
    }
}

struct Basis {
    P x, y, z;
    P apply(P v) const { return x * v.x + y * v.y + z * v.z; }
};
Basis torso(const Pose &p) {
    P axis = unit(mid(p[ShoulderL], p[ShoulderR]) - mid(p[HipL], p[HipR]));
    P across = p[ShoulderL] - p[ShoulderR] + p[HipL] - p[HipR];
    P z = unit(cross(across, axis), Z);
    P x = unit(cross(axis, z), X);
    return {x, axis, z};
}
} // namespace

void Ragdoll::start(const Actor &a, Vec push, unsigned seed, WorldState bits) {
    cached.reset();
    if (!std::isfinite(a.pos.x + a.pos.z + a.yaw + a.jump + a.lean)) {
        sleeping = true;
        outfit = -1;
        return;
    }
    age = still = 0;
    remainder = 0;
    sleeping = false;
    origin = a.pos;
    terrain = bits;
    int variant = (a.look >> 4) & 3;
    outfit = a.faction == scavFaction ? variant : a.faction == 1 ? 5 + (variant < 3 ? variant : 0) : 4;
    pack = (a.look & 4) || a.faction == scavFaction;
    auto noise = [&] {
        seed = 1664525u * seed + 1013904223u;
        return float(seed >> 8) * (2.f / 16777216) - 1;
    };
    const Vec f = front(a.yaw), l = right(a.yaw) * -1;
    P forward{f.x, 0, f.z}, left{l.x, 0, l.z};
    if (!std::isfinite(push.len()) || push.len() < .03f)
        push = f * (noise() > .15f ? 1.1f : -1.15f);
    push = push * (clamp(push.len(), 1.f, 2.65f) / push.len());
    P impulse{push.x, 0, push.z};
    Pose rest = bindPose;
    const bool crawl = a.pose == 2, low = a.pose == 1;
    if (crawl || low) {
        float pitch = crawl ? 1.38f : .46f;
        P hip = crawl ? P{0, .248f, -.725f} : P{0, .455f, -.286f};
        for (int i = 0; i <= Skull; i++) {
            P delta = rest[i] - P{0, .9f, -.068f};
            rest[i] = hip + P{delta.x, delta.y * std::cos(pitch) - delta.z * std::sin(pitch),
                              delta.z * std::cos(pitch) + delta.y * std::sin(pitch)};
        }
        for (int i = 0; i < 2; i++) {
            float sign = i ? -1.f : 1.f;
            rest[KneeL + i] = crawl ? P{sign * .18f, .147f, -1.11f} : P{sign * .271f, .497f, .094f};
            if (crawl) {
                rest[AnkleL + i] = {sign * .18f, .115f, -1.52f};
                rest[ToeL + i] = {sign * .18f, .067f, -1.67f};
            }
        }
    }
    float kick = noise() * .49f;
    for (int i = 0; i < 2; i++) {
        float s = i ? -1.f : 1.f;
        if (!low && !crawl) {
            rest[KneeL + i].z += s * kick * .15f;
            rest[AnkleL + i].z += s * kick * .36f;
            rest[ToeL + i].z += s * kick * .36f;
        }
        P shoulder = rest[ShoulderL + i];
        rest[ElbowL + i] = shoulder + P{.119f * s, crawl ? -.211f : -.277f, crawl ? .195f : .104f};
        rest[HandL + i] = rest[ElbowL + i] + P{-.196f * s, crawl ? -.046f : .04f, .276f};
    }
    const float base = elevation(a.pos, bits) + a.jump;
    for (int i = 0; i < count; i++) {
        P t = rest[i];
        float upper = clamp((bindPose[i].y - .37f) * 1.02f, 0.f, 1.f);
        P p = P{a.pos.x, base, a.pos.z} + left * (t.x - a.lean * upper) + Y * t.y + forward * t.z;
        float side = t.x > 0 ? 1.f : -1.f;
        P v = impulse * (.1f + upper * 1.04f) + forward * (side * kick * upper) + left * (.085f * noise());
        if (i >= ElbowL)
            v = v + left * (side * (.58f + .32f * noise())) + Y * (noise() * .48f);
        if (i == Skull)
            v = v + impulse * .28f;
        points[i] = p;
        previous[i] = p - v * h;
    }
}

void Ragdoll::place(WorldState bits) {
    // The actor collider is centred on the player. A prone pose extends far
    // enough behind that circle for both boots to start across a thin wall.
    // Pick the closest clear direction before imparting any collision energy.
    const P pivot{origin.x, 0, origin.z};
    if (dist(origin, xz(mid(points[HipL], points[HipR]))) > .5f) {
        auto clear = [&](P p, float r) {
            Vec delta = xz(p) - origin;
            int steps = 1 + int(delta.len() / .19f);
            for (int i = 1; i <= steps; i++)
                if (blocked(origin + delta * (float(i) / steps), bits, r))
                    return false;
            return true;
        };
        for (int trial = 0; trial < 16; trial++) {
            float angle = ((trial + 1) / 2) * (trial % 2 ? 1.f : -1.f) * pi / 8;
            float c = std::cos(angle), s = std::sin(angle);
            Pose next;
            int i = 0;
            for (; i < count; i++) {
                P d = points[i] - pivot;
                next[i] = pivot + P{d.x * c + d.z * s, d.y, d.z * c - d.x * s};
                if (!clear(next[i], i == SpinePad && pack ? .212f : radius[i]))
                    break;
            }
            if (i == count) {
                for (int j = 0; j < count; j++)
                    previous[j] = next[j] + (previous[j] - points[j]);
                points = next;
                return;
            }
        }
    }
    // A leaning shoulder or an outstretched hand can also intersect a jamb.
    // Project its initial position without converting that offset to speed.
    const auto &doors = world(bits).doors;
    for (int i = 0; i < count; i++) {
        float r = i == SpinePad && pack ? .212f : radius[i];
        P old{origin.x, points[i].y, origin.z}, d = points[i] - old;
        int steps = 1 + int(std::sqrt(sq(d)) / .16f);
        for (int j = 1; j <= steps; j++) {
            P p = old + d * (1.f / steps), normal{};
            for (auto b : spatial(bits).get(xz(p)).solid)
                collide(p, old, *b, r, normal, bits);
            for (unsigned k = 0; k < doors.size(); k++)
                if (!open(bits, k))
                    collide(p, old, doors[k].shape(), r, normal, bits);
            old = p;
        }
        previous[i] = old + (previous[i] - points[i]);
        points[i] = old;
    }
}

void Ragdoll::advance(float dt, WorldState bits) {
    if (outfit < 0 || !std::isfinite(dt) || dt <= 0)
        return;
    if (sleeping) {
        if (terrain.doors == bits.doors)
            return;
        sleeping = !doorClosedOn(points,terrain,bits,.21f);
        terrain = bits;
        if (sleeping)
            return;
        cached.reset();
        still = 0;
        age = 90;
    }
    terrain = bits;
    // Never replay a long pause with an unbounded number of CPU steps.
    remainder += std::min(dt, 6 * h);
    for (int i = 0; i < 6 && !sleeping && remainder >= h - .000001f; i++) {
        remainder = std::max(0.f, remainder - h);
        if (!age) {
            place(bits);
            // The uphill hand or an outstretched boot can start inside a
            // slope. Lift both Verlet samples to avoid a spurious impulse.
            for (int j = 0; j < count; ++j) {
                float floor = elevation(xz(points[j]), bits);
                float rise = std::max(0.f, floor - points[j].y);
                points[j].y += rise;
                previous[j].y += rise;
            }
        }
        step(bits);
    }
}

void Ragdoll::step(WorldState bits) {
    Contacts contacts(bits, xz(mid(points[HipL],points[HipR])), 2.3f);
    Pose contact{};
    integrate(points,previous,age > 100 ? .912f : .988f);
    for (int pass = 0; pass < 5; pass++) {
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
        for (int i = 0; i < count; i++) {
            const float r = i == SpinePad && pack ? .212f : radius[i];
            contacts.project(points[i],previous[i],r,contact[i]);
        }
    }
    sleeping = atRest(points,previous,contact,age > 55 ? .0042f : .0023f,still,age);
}

namespace {
Basis align(Basis parent, P source, P target) {
    // Shortest swing keeps the limb's existing twist around its axis.
    P a = unit(parent.apply(source)), b = unit(target, a);
    P axis = cross(a, b);
    float cosine = dot(a, b);
    auto rotate = [&](P v) {
        if (cosine < -.9998f) {
            P n = unit(cross(a, std::abs(a.y) < .9f ? Y : X));
            return n * (2 * dot(n, v)) - v;
        }
        P delta = cross(axis, v);
        return v + delta + cross(axis, delta) * (1 / (1 + cosine));
    };
    return {rotate(parent.x), rotate(parent.y), rotate(parent.z)};
}

void palette(const Pose &p, V3 *matrices) {
    auto put = [&](int joint, Basis b, P source, P target) {
        V3 *m = matrices + 4 * joint;
        m[0] = xyz(b.x);
        m[1] = xyz(b.y);
        m[2] = xyz(b.z);
        m[3] = xyz(target - b.apply(source));
    };
    const auto &rest = bindPose;
    P hips = mid(p[HipL], p[HipR]), origin = mid(rest[HipL], rest[HipR]);
    P shoulders = mid(p[ShoulderL], p[ShoulderR]), collar = mid(rest[ShoulderL], rest[ShoulderR]);
    Basis core = align(torso(p), collar - origin, shoulders - hips);
    for (int i = 0; i <= 3; i++)
        put(i, core, origin, hips);
    Basis head = align(core, rest[Skull] - collar, p[Skull] - shoulders);
    put(4, head, collar, shoulders);
    put(5, head, rest[Skull], p[Skull]);
    for (int i = 0; i < 2; i++) {
        int joint = 6 + 10 * i;
        auto link = [&](int k, Basis parent, int a, int b) {
            a += i;
            b += i;
            Basis local = align(parent, rest[b] - rest[a], p[b] - p[a]);
            put(joint + k, local, rest[a], p[a]);
            return local;
        };
        Basis thigh = link(0, core, HipL, KneeL);
        Basis shin = link(1, thigh, KneeL, AnkleL);
        Basis boot = link(2, shin, AnkleL, ToeL);
        put(joint + 3, boot, rest[ToeL + i], p[ToeL + i]);
        put(joint + 4, core, collar, shoulders);
        Basis arm = link(5, core, ShoulderL, ElbowL);
        Basis sleeve = link(6, arm, ElbowL, HandL);
        for (int k = 7; k <= 9; k++)
            put(joint + k, sleeve, rest[HandL + i], p[HandL + i]);
    }
}

// A distant body keeps the costume colour, helmet, pack and articulated limbs.
// Six-sided sections also work when the optional motion bank is unavailable.
void silhouette(vector<Vertex> &out, const Pose &p, int outfit, bool pack) {
    constexpr Color coats[] = {{.806f, .324f, .448f}, {.94f, .567f, .089f}, {.34f, .318f, .734f},
                               {.417f, .671f, .527f}, {.108f, .48f, .46f},  {.215f, .239f, .43f},
                               {.172f, .18f, .305f},  {.285f, .375f, .28f}};
    Color coat = coats[outfit], dark{.112f, .108f, .155f}, leather{.36f, .225f, .14f};
    Basis frame = torso(p);
    auto tube = [&](P start, P end, float a, float b, Color c) {
        P axis = unit(end - start), across = unit(cross(axis, std::abs(axis.y) < .94f ? Y : X));
        P depth = cross(axis, across);
        constexpr float k = .8660254f;
        P radial[] = {across,      across * .5f + depth * k,  depth * k - across * .5f,
                      across * -1, across * -.5f - depth * k, across * .5f - depth * k};
        auto v = [&](P point, P normal) {
            return Vertex{xyz(point), c, xyz(normal), 0, xyz(point - start)};
        };
        for (int i = 0, j = 5; i < 6; j = i++) {
            P x = radial[j], y = radial[i];
            P l = start + x * a, r = start + y * a, m = end + y * b, n = end + x * b;
            out.insert(out.end(), {v(l, x), v(r, y), v(m, y), v(m, y), v(n, x), v(l, x)});
            if (i > 0 && i < 5) {
                P down = axis * -1;
                out.insert(out.end(), {v(start + across * a, down), v(r, down), v(l, down),
                                       v(end + across * b, axis), v(n, axis), v(m, axis)});
            }
        }
    };
    P hip = mid(p[HipL], p[HipR]), shoulder = mid(p[ShoulderL], p[ShoulderR]);
    tube(hip - frame.y * .111f, shoulder + frame.y * .078f, outfit == 1 ? .305f : .216f, .235f, coat);
    if (pack)
        tube(p[SpinePad] - frame.y * .241f - frame.z * .121f,
             p[SpinePad] + frame.y * .16f - frame.z * .121f, .18f, .177f, leather);
    P helmet = unit(p[Skull] - shoulder, frame.y);
    tube(p[Skull] - helmet * .165f, p[Skull] + helmet * .147f, .131f, .167f, outfit >= 5 ? dark : coat);
    tube(p[Skull] + frame.z * .098f, p[Skull] + frame.z * .182f, .12f, .083f, dark);
    for (int i = 0; i < 2; i++) {
        P leg = p[HipL + i], knee = p[KneeL + i], foot = p[AnkleL + i];
        P elbow = p[ElbowL + i], hand = p[HandL + i];
        tube(leg, knee, .132f, .112f, outfit >= 4 && outfit < 7 ? coat : dark);
        tube(knee, foot, .109f, .086f, dark);
        tube(foot - (p[ToeL + i] - foot) * .43f, p[ToeL + i], .095f, .066f, dark);
        tube(p[ShoulderL + i], elbow, .124f, .097f, coat);
        tube(elbow, hand, .095f, .068f, coat * .74f);
        tube(hand, hand + unit(hand - elbow) * .085f, .076f, .054f, dark);
    }
}
} // namespace

struct Ragdoll::RestMesh {
    vector<Vertex> data;
};

void Ragdoll::draw(Renderer &r, Vec camera) const {
    if (outfit < 0)
        return;
    float distance = dist(camera, xz(mid(points[HipL], points[HipR])));
    if (distance > 54.f)
        return;
    const bool near = distance < 10.f && r.motions.available();
    if (near && cached) {
        r.data.insert(r.data.end(), cached->data.begin(), cached->data.end());
        return;
    }
    const size_t first = r.data.size();
    if (near) {
        V3 matrices[26 * 4];
        palette(points, matrices);
        r.motions.skin(r.data, outfit, matrices, {0, 0, 0});
    }
    if (r.data.size() == first)
        silhouette(r.data, points, outfit, pack);
    floorSkin(r.data,first,terrain);
    if (near && sleeping) {
        auto mesh = std::make_shared<RestMesh>();
        mesh->data.assign(r.data.begin() + first, r.data.end());
        cached = std::move(mesh);
    }
}

// A Hollow's body is an open rim, not a human chest. Shape matching lets the
// twelve sockets flex on impact without inverting the mouth. Four independent
// hooked lashes and the six four-link legs exchange momentum with that rim.
HollowRagdoll::Point HollowRagdoll::Gait::socket(int j) const {
    return {.505f * std::cos(angle(j)), .544f * std::sin(angle(j)), 0};
}
array<HollowRagdoll::Point, HollowRagdoll::joints> HollowRagdoll::Gait::limb(int j) const {
    float sign = j % 2 ? 1.f : -1.f, tier = float(j / 2 - 1);
    float dx = sign * (1.f - .271f * std::abs(tier)), dz = tier * .81f;
    float walk = speed * std::max(0.f, std::sin(time * 9 + j * 2.3f));
    return {{{sign * .326f, -.333f + .063f * tier, dz * .144f},
             {dx * (.876f + .071f * tier), -.36f + .071f * std::sin(time * 3 + j) - .12f * tier, dz * .75f},
             {dx * 1.102f, -.811f + walk * .183f, dz * 1.026f},
             {dx * .92f, -height + .176f + .29f * walk, dz * 1.19f + .06f * walk},
             {dx * 1.071f, -height + .019f + .25f * walk, dz * 1.269f + .11f}}};
}
HollowRagdoll::Point HollowRagdoll::Gait::curl(int j, float u) const {
    const float sign = j < 2 ? -1.f : 1.f;
    const int tier = j % 2;
    const float twist = .06f * std::sin(2 * time + sign + 1.56f * tier);
    Point root{sign * (tier ? .51f : .247f), tier ? .036f : .424f, -.054f};
    if (u == 0) return root;
    Point center{sign * ((tier ? .904f : .463f) + twist), tier ? .369f : .955f + twist, -.11f};
    float theta = -1.62f + u * 6.68f + twist;
    float radius = (.33f + .02f * tier) * (1 - u * .81f);
    Point curl{sign * std::cos(theta) * radius, std::sin(theta) * radius, .113f * std::sin(theta + twist * 4)};
    float grow = std::min(1.f, 4.34f * u);
    return root * (1 - grow) + (center + curl) * grow;
}
HollowRagdoll::Frame HollowRagdoll::frame() const {
    P center{};
    for (int i = 0; i < rim; ++i) center = center + points[i];
    // Leave the breathing phase in local space. The socket that happened
    // to be on top when struck should stay there relative to the lashes.
    P width = points[0]-points[6], height = points[3]-points[9];
    P side = unit(width * rest[0].x - height * rest[0].y * (.505f/.544f), X);
    P facing = unit(cross(height, side), Z * -1);
    return {center * (1.f/rim), side, unit(cross(side, facing)), facing};
}
HollowRagdoll::Point HollowRagdoll::bend(int j, float u, const Frame &basis, Point local) const {
    const int k = std::min(knots-1, int(u*knots)), index = lash(j) + k;
    const float blend = u*knots - k;
    auto offset = [&](int i) { return points[i] - basis.place(rest[i]); };
    return basis.place(local) + offset(index) * blend + (k ? offset(index-1) * (1-blend) : P{});
}

namespace {
float hollowRadius(int i) {
    if (i < HollowRagdoll::rim) return .157f;
    if (i >= HollowRagdoll::lash(0)) return .044f;
    constexpr float joint[] = {.077f,.065f,.062f,.058f,.016f};
    return joint[(i-HollowRagdoll::rim)%HollowRagdoll::joints];
}
}

void HollowRagdoll::start(const Actor &a, Vec push, unsigned seed, WorldState bits, float seconds) {
    cached.reset();
    active = std::isfinite(a.pos.x + a.pos.z + a.yaw + a.lean + a.jump + a.speed + seconds);
    sleeping = !active;
    if (!active) return;
    animal = a;
    terrain = bits;
    phase = seconds;
    age = still = 0;
    remainder = 0;
    Gait gait(a, phase);
    Vec pos = a.view(), side = right(a.yaw), f = front(a.yaw);
    Frame base{{pos.x, elevation(a.pos,bits)+gait.height+a.jump, pos.z}, {side.x,0,side.z}, Y, {f.x,0,f.z}};
    for (int j = 0; j < rim; ++j) rest[j] = gait.socket(j);
    for (int j = 0; j < legs; ++j) {
        auto limb = gait.limb(j);
        for (int k = 0; k < joints; ++k) {
            rest[leg(j)+k] = limb[k];
            if (k) length[leg(j)+k] = std::sqrt(sq(limb[k]-limb[k-1]));
        }
    }
    for (int j = 0; j < lashes; ++j) {
        P root = roots[j] = gait.curl(j,0);
        for (int k = 0; k < knots; ++k) {
            int i = lash(j)+k;
            rest[i] = gait.curl(j,float(k+1)/knots);
            length[i] = std::sqrt(sq(rest[i]-root));
            root = rest[i];
        }
    }
    auto noise = [&] {
        seed = 1664525u*seed + 1013904223u;
        return float(seed >> 8)*(2.f/16777216) - 1;
    };
    if (!std::isfinite(push.len()) || push.len() < .03f) push = f * (noise() > 0 ? 1.f : -1.f);
    push = push * (clamp(push.len(),1.f,2.2f)/push.len());
    const P impulse{push.x,0,push.z};
    const float spin = noise()*.68f;
    const auto &doors = world(bits).doors;
    bool obstructed = false;
    for (int i = 0; i < count; ++i) {
        P target = base.place(rest[i]);
        // The actor collider fits through a narrower gap than the outstretched
        // animal. Sweep its initial spread from the centre to the first wall.
        P p{a.pos.x,target.y,a.pos.z}, delta = target-p;
        int n = 1 + int(std::sqrt(sq(delta))/.13f);
        const float r = hollowRadius(i);
        for (int j = 0; j < n; ++j) {
            P normal{}, next = p + delta*(1.f/n);
            for (auto b : spatial(bits).get(xz(next)).solid) collide(next,p,*b,r,normal,bits);
            for (int k = 0; k < int(doors.size()); ++k)
                if (!open(bits,k)) collide(next,p,doors[k].shape(),r,normal,bits);
            p = next;
        }
        p.y = std::max(p.y, elevation(xz(p),bits)+r);
        obstructed |= sq(p-target) > .0001f;
        const float weight = clamp(1+rest[i].y, .07f, 1.8f);
        P velocity = impulse*weight + base.facing*(rest[i].x*spin+.48f*rest[i].y)
                     + base.side*(noise()*.13f) + Y*(noise()*.17f);
        if (i >= rim) velocity = velocity + base.side*(rest[i].x*(.35f + .18f*noise()));
        points[i] = p;
        previous[i] = p - velocity*h;
    }
    // Unfold any legs clipped against the nearest wall before releasing
    // the body. Positional correction is not a launch impulse.
    if (obstructed) {
        Pose velocity{};
        for (int i=0; i<count; ++i) velocity[i] = points[i]-previous[i];
        for (int pass=0; pass<3; ++pass) {
            previous = points;
            step();
        }
        for (int i=0; i<count; ++i) previous[i] = points[i]-velocity[i];
        age = still = 0;
    }
}

void HollowRagdoll::advance(float dt, WorldState bits) {
    if (!active || !std::isfinite(dt) || dt <= 0) return;
    if (sleeping) {
        if (terrain.doors == bits.doors) return;
        sleeping = !doorClosedOn(points,terrain,bits,.17f);
        terrain = bits;
        if (sleeping) return;
        cached.reset();
        age = 90;
        still = 0;
    }
    terrain = bits;
    remainder += std::min(dt, 6*h);
    for (int i = 0; i < 6 && !sleeping && remainder >= h-.000001f; ++i) {
        remainder = std::max(0.f,remainder-h);
        step();
    }
}

void HollowRagdoll::step() {
    Contacts contacts(terrain,animal.pos,4.f);
    Pose contact{};
    integrate(points,previous,age > 90 ? .89f : .985f);
    auto stick = [&](int a, int b, float distance, float share, bool separate=false) {
        P delta = points[b] - points[a];
        float q = sq(delta);
        if (q < 1e-10f || (separate && q >= distance*distance)) return;
        P shift = delta * (1 - distance/std::sqrt(q));
        points[a] = points[a] + shift*share;
        points[b] = points[b] - shift*(1-share);
    };
    for (int pass = 0; pass < 5; ++pass) {
        Frame basis = frame();
        for (int i = 0; i < rim; ++i)
            points[i] = points[i]*.16f + basis.place(rest[i])*.84f;
        for (int j = 0; j < legs; ++j) {
            const int i = leg(j), socket = j%2 ? 10 : 8;
            P correction = basis.place(rest[i])-points[i];
            points[i] = points[i] + correction*.85f;
            points[socket] = points[socket] - correction*.12f;
            // Avoid folded-back knees and a single bundle of tangled feet.
            stick(i,i+2,.294f,.15f,true);
            stick(i+1,i+3,.273f,.5f,true);
            stick(i+2,i+4,.262f,.37f,true);
            if (j >= 2) {
                stick(i+1,i+1-2*joints,.154f,.5f,true);
                stick(i+3,i+3-2*joints,.144f,.5f,true);
            }
            for (int k = 1; k < joints; ++k)
                stick(i+k-1,i+k,length[i+k],k==1 ? .13f : k==4 ? .33f : .46f);
        }
        for (int j = 0; j < lashes; ++j) {
            int i = lash(j);
            P root = basis.place(roots[j]);
            // Spring toward the curl, while the tips lag independently.
            for (int k = 0; k < knots; ++k) {
                P &p = points[i+k];
                p = p*.955f + basis.place(rest[i+k])*.045f;
                if (k) stick(i+k-1,i+k,length[i+k],.35f);
                else p = root + unit(p-root)*length[i];
            }
        }
        for (int i = 0; i < count; ++i)
            contacts.project(points[i],previous[i],hollowRadius(i),contact[i]);
    }
    sleeping = atRest(points,previous,contact,age > 50 ? .0042f : .0021f,still,age);
}

struct HollowRagdoll::RestMesh {
    int detail;
    vector<Vertex> data;
};
void HollowRagdoll::draw(Renderer &r, Vec camera) const {
    const float range = dist(camera,animal.pos);
    if (!active || range>43.f) return;
    const int detail = lod(range);
    if (cached && cached->detail==detail) {
        r.data.insert(r.data.end(),cached->data.begin(),cached->data.end());
        return;
    }
    size_t first = r.data.size();
    r.hollow(animal,phase,camera,this);
    floorSkin(r.data,first,terrain);
    if (sleeping) {
        auto mesh = std::make_shared<RestMesh>();
        mesh->detail=detail;
        mesh->data.assign(r.data.begin()+first,r.data.end());
        cached=std::move(mesh);
    }
}
} // namespace dc
