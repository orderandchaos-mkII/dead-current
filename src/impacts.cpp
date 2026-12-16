#include "impacts.hpp"
#include "render.hpp"

namespace dc {
namespace {
constexpr V3 up{0, 1, 0};
constexpr Color bruise{.116f, .021f, .052f}, crimson{.716f, .027f, .083f}, wine{.449f, .025f, .064f},
    ochre{.19f, .048f, .036f};
constexpr float scuffLife = 24, stainLife = 42, poolLife = 110;
struct Dice {
    unsigned state;
    float operator()() {
        state = 1664525u * state + 1013904223u;
        return (state >> 8) * (1.f / 16777216.f);
    }
    float signedUnit() { return 2 * (*this)() - 1; }
};
float smooth(float t) {
    t = clamp(t, 0.f, 1.f);
    return t * t * (3 - 2 * t);
}
V3 sub(V3 a, V3 b) {
    return a + b * -1;
}
V3 cross(V3 a, V3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
float dot(V3 a, V3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
V3 unit(V3 a, V3 fallback = up) {
    float d = dot(a, a);
    return d > 1e-10f ? a * (1 / std::sqrt(d)) : fallback;
}
V3 perpendicular(V3 n) {
    return unit(cross(std::abs(n.y) < .91f ? up : V3{0, 0, 1}, n));
}
V3 point(Vec p, float y) {
    return {p.x, y, p.z};
}
Vec flat(V3 v) {
    return {v.x, v.z};
}
V3 unpack(const array<float, 3> &a) {
    return {a[0], a[1], a[2]};
}
bool usable(V3 p) {
    return dot(p, p) < 1024 * 1024;
}
float floorY(Vec p, WorldState bits) {
    // Interior floors are raised 28 mm above grade. Leave a thin gap for ink.
    return elevation(p, bits) + (room(p, bits) < 0 ? .008f : .036f);
}
float segmentDistance(Vec camera, V3 from, V3 to) {
    Vec d = flat(to) - flat(from), p = camera - flat(from);
    float t = clamp((d.x * p.x + d.z * p.z) / std::max(.00001f, d.x * d.x + d.z * d.z), 0.f, 1.f);
    return (p - d * t).len();
}

struct Brush {
    vector<Vertex> &mesh;
    size_t end;
    int detail;
    WorldState bits;
    bool full(int needed = 1) const { return mesh.size() + 3 * needed > end; }
    void tri(V3 a, V3 b, V3 c, V3 n, Color color, float lit = 0) {
        V3 face = cross(sub(b, a), sub(c, a));
        if (full() || dot(face, face) < 1.e-16f)
            return;
        for (V3 p : {a, b, c})
            mesh.push_back({p, color, n, lit});
    }
    // A wide print laid straight over a crest would disappear halfway across
    // it. Split on a 2 m terrain edge (including the cell diagonal) only when
    // that edge actually bends the print. Always retain the original fan if
    // there is no remaining detail budget.
    bool splitGrade(size_t first) {
        if (full(2)) return false;
        V3 p[] = {mesh[first].p, mesh[first + 1].p, mesh[first + 2].p};
        for (int axis = 0; axis < 3; ++axis) {
            auto coord = [axis](V3 v) { return axis == 0 ? v.x : axis == 1 ? v.z : v.x - v.z; };
            float lo = std::min({coord(p[0]), coord(p[1]), coord(p[2])});
            float hi = std::max({coord(p[0]), coord(p[1]), coord(p[2])});
            float line = 2 * std::floor((lo + .0001f) * .5f) + 2;
            if (hi <= line + .0001f) continue;
            // Rotate the triangle so A is the only vertex on its side.
            auto below = [&](V3 v) { return coord(v) < line - .0001f; };
            int a = below(p[0]) == below(p[1]) ? 2 : below(p[0]) == below(p[2]) ? 1 : 0;
            int b = (a + 1) % 3, c = (a + 2) % 3;
            auto cut = [&](V3 v) {
                float k = (line - coord(p[a])) / (coord(v) - coord(p[a]));
                return p[a] + sub(v, p[a]) * std::min(1.f, k);
            };
            V3 x = cut(p[b]), y = cut(p[c]);
            auto error = [&](V3 v) { return std::abs(floorY(flat(v), bits) - v.y); };
            if (error(x) < .002f && error(y) < .002f) continue;
            mesh[first + b].p = x;
            mesh[first + c].p = y;
            const Color dye = mesh[first].c;
            tri(x, p[b], p[c], up, dye);
            tri(x, p[c], y, up, dye);
            return true;
        }
        return false;
    }
    // Revisit the new triangles in the same pass. The painter's vertex
    // budget also bounds the extra work on irregular ground.
    void drape(size_t first) {
        for (size_t i = first; i < mesh.size(); i += 3) {
            do {
                for (size_t j = i; j < i + 3; ++j)
                    mesh[j].p.y = floorY(flat(mesh[j].p), bits);
            } while (splitGrade(i));
            V3 p = mesh[i].p;
            if (p.y == mesh[i + 1].p.y && p.y == mesh[i + 2].p.y) continue;
            V3 n = unit(cross(sub(mesh[i + 1].p, p), sub(mesh[i + 2].p, p)));
            if (n.y < 0) n = n * -1;
            mesh[i].n = mesh[i + 1].n = mesh[i + 2].n = n;
        }
    }
    // Broad shoulder, tapered tip. A second plane keeps a streak visible
    // when the first is edge-on, including steeply pitched camera angles.
    void streak(V3 a, V3 b, float width, Color color, bool lit, bool crossed) {
        V3 dir = unit(sub(b, a)), side = perpendicular(dir), face = cross(dir, side);
        tri(a + side * width, a + side * -width, b, face, color, lit);
        if (crossed)
            tri(a + face * width, a + face * -width, b, side, color, lit);
    }
    // A jagged fan with a stable, seeded silhouette and two pigment tones.
    void blot(V3 centre, V3 horizontal, V3 vertical, V3 normal, Color color, int count, unsigned seed) {
        Dice rng{seed};
        V3 first{}, last{};
        for (int i = 0; i <= count; ++i) {
            float a = 2 * pi * i / count;
            float r = .74f + .26f * rng();
            V3 edge =
                i == count ? first : centre + horizontal * (r * std::cos(a)) + vertical * (r * std::sin(a));
            if (i)
                tri(centre, last, edge, normal, color * (.87f + .17f * rng()));
            else
                first = edge;
            last = edge;
        }
    }
    void ribbon(V3 from, V3 to, float t, unsigned seed, bool hit) {
        V3 d = sub(to, from), n = unit(d);
        V3 across = perpendicular(n), lift = cross(n, across);
        float head = std::min(1.f, .32f + t * 1.81f);
        float tail = std::max(0.f, t * 1.21f - .21f);
        float fade = 1 - t * t;
        float w = (.012f + .00032f * std::min(48.f, std::sqrt(dot(d, d)))) * fade;
        Color hue = hit ? Color{1, .12f, .33f} : seed & 1 ? Color{1, .39f, .077f} : Color{.086f, .86f, 1};
        V3 tip = from + d * head, base = from + d * tail;
        V3 mid = base + sub(tip, base) * .68f;
        // Slightly split the tails, like dry bristles dragged through light.
        V3 split = (across * (seed & 2 ? 1.f : -1.f) + lift * .72f) * w;
        streak(mid, base, w, hue * fade, true, true);
        streak(mid, tip, w, hue * fade, true, true);
        streak(mid, tip, w * .38f, Color{1, .97f, .73f} * fade, true, true);
        if (detail) {
            streak(mid + split * .62f, base + split * 2.7f, w * .27f, hue * (fade * .61f), true, false);
            streak(mid, base + sub(tip, base) * .24f, w * .33f, white * fade, true, true);
        }
    }
    void burst(V3 centre, V3 direction, float age, unsigned seed, bool red) {
        Dice rng{seed};
        float life = red ? .43f : .32f;
        float t = age / life;
        V3 side = perpendicular(direction), along = cross(side, direction);
        int count = (red ? 7 : 5) + detail * 3;
        for (int i = 0; i < count; ++i) {
            float a = i * 2.4f + rng() * 1.43f;
            V3 out = side * std::cos(a) + along * std::sin(a);
            float carry = .6f + 1.8f * rng();
            if (red && (i % 3) == 0) carry *= -1.46f;
            V3 speed = direction * carry + out * (.82f + (red ? 4.63f : 3.12f) * rng()) +
                       up * (red ? .64f : 1.09f);
            float scale = (1 - t) * (.64f + .52f * rng());
            float now = age + (red ? .049f : .021f);
            auto position = [&](float s) { return centre + speed * s + up * (-5.1f * s * s); };
            V3 tip = position(now), tail = position(std::max(.001f, now - .078f * scale));
            if (tip.y < floorY(flat(tip), bits) + .032f || tail.y < floorY(flat(tail), bits) + .032f)
                continue;
            Color dye = red ? (i % 3 ? crimson * 1.26f : wine) : (i % 3 ? gold : Color{1, .94f, .74f});
            streak(tip, tail, (red ? .047f : .016f) * scale, dye * (red ? 1 - .43f * t : 1 - t * t), !red,
                   detail > 0);
            if (red && detail == 2 && i % 2 == 0)
                streak(tip + side * .026f, tail + side * .046f, .009f * scale, wine, false, false);
        }
    }
};
} // namespace

void Impacts::reset() {
    *this = {};
}

void Impacts::trace(V3 from, V3 to, V3 normal, bool struckSurface, bool hitActor, unsigned seed) {
    if (!usable(from) || !usable(to) || !usable(normal))
        return;
    V3 direction = sub(from, to);
    if (dot(direction, direction) < 1.e-8f)
        return;
    normal = unit(normal, unit(direction));
    trails.next() = {{from.x, from.y, from.z},
                     {to.x, to.y, to.z},
                     {normal.x, normal.y, normal.z},
                     0,
                     seed,
                     struckSurface && !hitActor,
                     hitActor};
}

void Impacts::blood(V3 at, Vec push, bool lethal, WorldState bits, unsigned seed) {
    if (!usable(at) || !std::isfinite(push.len()))
        return;
    Splash &s = lethal ? pools.next() : strikes.next();
    s = {};
    s.age = 0;
    s.seed = seed;
    s.origin = flat(at);
    s.height = elevation(s.origin, bits) + std::max(.08f, at.y);
    s.push = push.len() > .0001f ? push * (1 / push.len()) : front((seed % 6283) * .001f);
    s.door = -1;
    s.low = {-1.6f, -1.6f};
    s.high = {1.6f, 1.6f};
    // Resolve nearby surfaces once when the ink is released. Keep marks inside
    // the selected wall face, including low crates and open door surrounds.
    Ray spray{s.origin, s.origin + s.push * 2.65f, s.height, s.height};
    float nearest = 1;
    auto surface = [&](Block b, int door) {
        Vec d = s.origin - Vec{b.x, b.z};
        float dx = std::abs(d.x) - b.w * .5f, dz = std::abs(d.z) - b.d * .5f;
        if (dx > 2.7f || dz > 2.7f)
            return;
        if (b.y < .05f && dx <= 1.6f && dz <= 1.6f) {
            if (dx > dz) {
                if (d.x > 0)
                    s.low.x = std::max(s.low.x, -dx);
                else
                    s.high.x = std::min(s.high.x, dx);
            } else {
                if (d.z > 0)
                    s.low.z = std::max(s.low.z, -dz);
                else
                    s.high.z = std::min(s.high.z, dz);
            }
        }
        b.y += elevation(b, bits);
        float lo, hi;
        if (!spray.intersect(b, lo, hi) || lo < .0001f || lo >= nearest)
            return;
        nearest = lo;
        s.wall = spray.a + (spray.b - spray.a) * lo;
        Vec local = s.wall - Vec{b.x, b.z};
        float marginX = b.w * .5f - std::abs(local.x), marginZ = b.d * .5f - std::abs(local.z);
        s.normal =
            marginX < marginZ ? Vec{std::copysign(1.f, local.x), 0} : Vec{0, std::copysign(1.f, local.z)};
        s.drip = s.height - std::max(floorY(s.wall, bits) + .01f, b.y);
        s.radius = std::min({.755f, std::max(marginX, marginZ), s.drip, b.y + b.h - s.height});
        s.door = door;
    };
    const auto &district = world(bits);
    for (const auto &b : district.blocks)
        surface(b, -1);
    for (int i = 0; i < int(district.doors.size()); ++i)
        if (!open(bits, i))
            surface(district.doors[i].shape(), i);
}

void Impacts::advance(float dt) {
    if (!std::isfinite(dt) || dt <= 0)
        return;
    trails.age(dt, scuffLife);
    strikes.age(dt, stainLife);
    pools.age(dt, poolLife);
}

void Impacts::draw(Renderer &r, Vec camera, WorldState bits, int quality) const {
    int q = clamp(quality, 0, 2);
    Brush brush{r.data, r.data.size() + 3 * triangleLimit(q), q, bits};
    const int detailLimit = 4 + q * 3;
    const float view = 23.f + q * 9;
    // Short-lived events go first, so old scenery marks cannot exhaust the
    // budget during a busy frame. No GPU state changes or intermediate buffers.
    size_t first = r.data.size();
    trails.newest(5 + 3 * q, [&](const Trail &e) {
        if (e.age >= (e.surface ? .32f : .145f) || brush.full())
            return false;
        V3 from = unpack(e.from), to = unpack(e.to), n = unpack(e.normal);
        if (segmentDistance(camera, from, to) > view + 16)
            return false;
        if (e.age < .145f)
            brush.ribbon(from, to, e.age / .145f, e.seed, e.actor);
        if (e.surface && dist(camera, flat(to)) < view)
            brush.burst(to + n * .012f, n, e.age, e.seed, false);
        return true;
    });
    auto mist = [&](const Splash &s) {
        if (s.age >= .43f || dist(camera, s.origin) > view || brush.full())
            return false;
        brush.burst(point(s.origin, s.height), point(s.push, 0), s.age, s.seed, true);
        return true;
    };
    pools.newest(2 + q, mist);
    strikes.newest(detailLimit, mist);
    size_t afterAir = r.data.size();

    auto wound = [&](const Splash &s, bool lethal) {
        // Reserve a whole print. A half-drawn fan would leave a sharp wedge.
        int floorCost = 2 * (5 + 2 * q) + (lethal ? 12 + 4 * q + 3 + q : 0);
        int wallCost = s.radius > .018f ? 6 + 2 * q + 3 * (4 + 2 * q) + 2 * (2 + q) : 0;
        if (dist(camera, s.origin) > view || brush.full(floorCost + wallCost))
            return false;
        float age = s.age;
        float dry = smooth(age / 14);
        float fade = 1 - smooth((age - (lethal ? poolLife : stainLife) + 4) * .25f);
        Color dye = wine * (1 - dry) + ochre * dry;
        // A splintered wall print, then gravity-fed runs with separate speeds.
        if (s.radius > .018f && (s.door < 0 || !open(bits, s.door))) {
            Dice rng{s.seed};
            float spread = fade * (.48f + .52f * smooth(age / .108f)) * s.radius;
            V3 n = point(s.normal, 0), along = cross(up, n);
            V3 p = point(s.wall, s.height) + n * .009f;
            brush.blot(p, along * (spread * .508f), up * (spread * .369f), n, dye, 6 + 2 * q, s.seed);
            // Bound the longest off-axis brush tip to this face, even for
            // grazing contact on a narrow post.
            float skew = dot(along, point(s.push, 0)) * .23f;
            for (int i = 0; i < 4 + 2 * q; ++i) {
                float a = i * 2.4f + rng() * 1.23f;
                V3 radial = along * (.58f * std::cos(a) + skew) + up * (.52f * std::sin(a) + .06f);
                V3 side = cross(n, radial);
                V3 start = p + radial * (spread * (.10f + .26f * rng()));
                V3 end = p + radial * (spread * (.69f + .53f * rng()));
                float width = spread * (.057f + .17f * rng());
                Color tint = i % 3 ? dye * 1.22f : crimson * (.87f - .46f * dry);
                brush.tri(start + side * width, start + side * -width, end, n, tint);
                V3 bead = p + (radial * (.78f + .21f * rng()) + side * (.28f * rng.signedUnit())) * spread;
                float size = spread * (.012f + .065f * rng());
                brush.tri(bead + side * size, bead + side * -size, bead + radial * (2 * size), n, tint);
                brush.tri(bead + side * size, bead + side * -size, bead + radial * -size, n, tint);
            }
            for (int i = 0; i < 2 + q; ++i) {
                float x = (i % 2 ? .14f : -.14f) + rng.signedUnit() * .142f;
                float w = spread * (.022f + rng() * .031f);
                float reach = std::min(s.drip, .32f + .81f * rng());
                float length = reach * smooth(age / (.84f + 1.8f * rng())) * fade;
                V3 a = p + along * (x * spread);
                V3 b = sub(a, up * length) + along * (.029f * spread * rng.signedUnit());
                if (length < .006f)
                    continue;
                brush.tri(a + along * w, a + along * -w, b, n, dye);
                if (q)
                    brush.tri(b, b + up * (3 * w) + along * w, b + up * (3 * w) + along * -w, n, bruise);
            }
        }
        if (s.low.x > 0 || s.low.z > 0 || s.high.x < 0 || s.high.z < 0)
            return true;
        Dice rng{s.seed ^ 0x9e3779b9u};
        const size_t floorStart = r.data.size();
        const V3 centre = point(s.origin, 0);
        V3 forward = point(s.push, 0), across = cross(up, forward);
        auto clip = [&](V3 p) {
            return centre + V3{clamp(p.x, s.low.x, s.high.x), 0, clamp(p.z, s.low.z, s.high.z)};
        };
        if (lethal) {
            // Low-frequency lobes keep the outline irregular but continuous. Clip the
            // perimeter against nearby walls so colour stays in this room.
            float radius = (.205f + .991f * smooth(age / 3.14f)) * fade;
            int count = 12 + 4 * q;
            float phase = rng() * 2 * pi;
            V3 first{}, last{};
            for (int i = 0; i <= count; ++i) {
                float a = 2 * pi * i / count;
                float reach = radius * (.85f + .14f * std::sin(a * 3 + phase) + .09f * std::cos(a * 5) +
                                        .062f * rng());
                V3 point =
                    i == count
                        ? first
                        : clip((forward * (.94f * std::cos(a)) + across * (.71f * std::sin(a))) * reach);
                if (i)
                    brush.tri(centre, last, point, up, dye * (.76f + .09f * rng()));
                else
                    first = point;
                last = point;
            }
            for (int i = 0; i < 3 + q; ++i) {
                float sign = i % 2 ? 1.f : -1.f;
                V3 base = (forward * rng.signedUnit() * .36f + across * sign * .24f) * radius;
                V3 end = base + across * (radius * sign * (.07f + .16f * rng()));
                brush.tri(clip(base), clip(base + forward * (radius * .02f)), clip(end), up,
                          i % 2 ? dye * (2.17f - 1.36f * dry) : bruise);
            }
        }
        float reach = (.25f + .75f * smooth(age / .31f)) * fade;
        for (int i = 0; i < 5 + 2 * q; ++i) {
            float side = rng.signedUnit();
            V3 d = forward * (rng() * 1.32f - .22f) + across * (side * (lethal ? .94f : .6f));
            V3 start = d * reach, sweep = forward + across * (side * .6f);
            float w = reach * (.016f + .056f * rng());
            V3 edge = cross(up, sweep) * w;
            Color tint = i % 3 ? dye : crimson * (1 - .53f * dry);
            brush.tri(clip(start + edge), clip(start + edge * -1),
                      clip(start + sweep * (w * (1.8f + 3 * rng()))), up, tint);
            brush.tri(clip(start + edge), clip(start + edge * -1), clip(start + sweep * -w), up, tint);
        }
        brush.drape(floorStart);
        return true;
    };
    pools.newest(detailLimit, [&](const Splash &s) { return wound(s, true); });
    strikes.newest(detailLimit, [&](const Splash &s) { return wound(s, false); });

    trails.newest(8 + q * 6, [&](const Trail &e) {
        if (!e.surface || brush.full(11 + 3 * q))
            return false;
        V3 p = unpack(e.to), n = unpack(e.normal);
        if (dist(camera, flat(p)) > view)
            return false;
        const size_t markStart = r.data.size();
        float base = elevation(flat(p), bits);
        bool ground = n.y > .7f && std::abs(p.y - base) < .06f;
        if (ground) n = up;
        if (std::abs(n.y) < .2f) {
            const auto &doors = world(bits).doors;
            for (int i = 0; i < int(doors.size()); ++i)
                if (open(bits, i) && p.y < base + 2.91f && inside(flat(p), doors[i].shape(), .012f))
                    return false;
        }
        p = p + n * .008f;
        V3 side = perpendicular(n), vertical = cross(n, side);
        Dice rng{e.seed};
        float radius = (.046f + .034f * rng()) * (1 - smooth((e.age - scuffLife + 2) * .5f));
        brush.blot(p, side * radius, vertical * radius, n, {.44f, .31f, .249f}, 5 + q, e.seed);
        brush.blot(p, side * (radius * .74f), vertical * (radius * .69f), n, ink, 5 + q, e.seed + 17);
        for (int i = 0; i < 1 + q; ++i) {
            float a = 2 * pi * rng();
            V3 v = (side * std::cos(a) + vertical * std::sin(a)) * radius;
            brush.tri(p + v * .36f, p + v * .58f + cross(n, v) * .17f, p + v * (1.19f + .81f * rng()), n,
                      ink);
        }
        if (ground) brush.drape(markStart);
        return true;
    });
    // Airborne strokes take priority for capacity and paint over their
    // contact marks. Preserve everything submitted before this pass.
    if (afterAir > first && afterAir < r.data.size())
        std::rotate(r.data.begin() + first, r.data.begin() + afterAir, r.data.end());
}
} // namespace dc
