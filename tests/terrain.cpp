#include "game.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;

#define CHECK(expr)                                                                                  \
    do {                                                                                             \
        if (!(expr))                                                                                 \
            throw std::runtime_error(string(__func__) + ":" + std::to_string(__LINE__) + " " + #expr); \
    } while (0)

static void surface(WorldState bits) {
    auto h = [bits](float x, float z) { return elevation({x, z}, bits); };
    int sampled = 0, steep = 0, rolling = 0, crests = 0;
    CHECK(terrain::levelPatch({0,0},bits,2.5f));
    int flats=0,slopes=0;
    for(int x=-100;x<=100;x+=4)for(int z=-100;z<=100;z+=4) {
        Vec p{float(x),float(z)};
        if(!terrain::levelPatch(p,bits,2.5f)){++slopes;continue;}
        ++flats;
        for(float dx:{-2.5f,-1.f,0.f,2.5f})for(float dz:{-2.5f,0.f,1.f,2.5f})
            CHECK(h(x+dx,z+dz)==h(x,z));
    }
    CHECK(flats>0 && slopes>0);
    float summit = 0, rim = 0, hollow = 0;
    for (int x = -100; x <= 100; x += 2) {
        for (int z = -100; z <= 100; z += 2) {
            const float a = h(x, z);
            CHECK(std::isfinite(a) && a * 256 == std::round(a * 256));
            CHECK(a == elevation({float(x), float(z)}, {0xffff, bits.district}));
            if (x >= 30 && z >= 0)
                CHECK(a == 0);
            int radius = std::max(std::abs(x), std::abs(z));
            if (radius >= 88)
                rim = std::max(rim, a);
            if (radius <= 82 && std::min(std::abs(x), std::abs(z)) <= 4)
                CHECK(a == 0);
            if (radius <= 76) {
                summit = std::max(summit, a);
                hollow = std::min(hollow, a);
                if (std::abs(a) > .25f)
                    rolling++;
            }
            if (x == 100 || z == 100)
                continue;
            // Probe both rendered triangles and their common diagonal with
            // exact dyadic weights. Bilinear interpolation fails this test.
            const float b = h(x + 2, z), c = h(x, z + 2), d = h(x + 2, z + 2);
            CHECK(h(x + 1.5f, z + .5f) == (a + 2 * b + d) * .25f);
            CHECK(h(x + .5f, z + 1.5f) == (a + 2 * c + d) * .25f);
            CHECK(h(x + 1, z + 1) == (a + d) * .5f);
            if (radius <= 84) {
                // Cross a raised diagonal between two clear endpoints.
                // Half the mid-cell rise leaves the first hit at t=1/4.
                const float lift = (a + d - b - c) * .25f;
                if (lift > .03125f) {
                    Vec p{x + 2.f, float(z)}, q{float(x), z + 2.f};
                    Ray forward{p, q, b + lift, c + lift}, back{q, p, c + lift, b + lift};
                    CHECK(forward.terrainHit(bits) == .25f && back.terrainHit(bits) == .25f);
                    forward.y += 2 * lift;
                    forward.h += 2 * lift;
                    CHECK(forward.terrainHit(bits) == 1.f);
                    crests++;
                }
                for (float middle : {b, c}) {
                    const float slope = std::hypot(middle - a, d - middle) * .5f;
                    CHECK(slope <= .75f);
                    steep += slope > .55f;
                    sampled++;
                }
            }
        }
    }
    CHECK(summit > 4 && rim > 8 && hollow < -.05f);
    CHECK(rolling > 1000 && steep * 10 < sampled && crests > 0);
    for (int t = -100; t <= 100; t++) {
        CHECK(h(-150, t) == h(-100, t) && h(150, t) == h(100, t));
        CHECK(h(t, -150) == h(t, -100) && h(t, 150) == h(t, 100));
    }
    for (const auto &r : world(bits).rooms)
        for (float x : {-r.w * .5f, 0.f, r.w * .5f})
            for (float z : {-r.d * .5f, 0.f, r.d * .5f})
                CHECK(h(r.x + x, r.z + z) == 0);
    for (const auto &door : world(bits).doors)
        CHECK(h(door.x, door.z + 1) == 0 && h(door.x, door.z - 1) == 0);
    for (const auto &exit : world(bits).exits)
        for (float x : {-3.f, 0.f, 3.f})
            for (float z : {-2.f, 0.f, 2.f})
                CHECK(h(exit.x + x, exit.z + z) == 0);
    // Local prop heights and the ground plane must shift together.
    const Vec point{-72, -38};
    const float ground = elevation(point, bits);
    const Ray drop{point, point, ground + 2, ground - 2};
    CHECK(drop.terrainHit(bits) == .5f);
    float lo, hi;
    CHECK(drop.intersectWorld({point, 1, 1, 1}, bits, lo, hi));
    // A solid foundation is buried to the lower ray endpoint.
    CHECK(lo == .25f && hi == 1.f);
    CHECK(drop.intersectWorld({point, 1, 1, 1, .5f},bits,lo,hi));
    CHECK(lo == .125f && hi == .375f);
    std::cout << world(bits).name << " summit " << summit << " m, rim " << rim << " m, "
              << steep << " / " << sampled << " grades above 0.55\n";
}

int main() {
    for (int i = 0; i < districtCount; ++i)
        surface({0, uint8_t(i)});
    CHECK(elevation({-72, -38}, {0, 0}) != elevation({-72, -38}, {0, 1}));
}
