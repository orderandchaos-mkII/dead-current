#include "receiver.hpp"

namespace dc {
namespace {
// Prop colours are shared with the ink plates. Use drawing-space coordinates
// here and normalise once at the end so the same mesh fits the workbench.
constexpr Color oil{.026f, .024f, .049f}, lead{.115f, .108f, .153f}, slate{.237f, .233f, .29f},
    nickel{.53f, .51f, .508f}, brass{.76f, .449f, .176f}, edge{.974f, .775f, .484f},
    bone{.819f, .717f, .543f}, coral{.77f, .194f, .097f}, lagoon{.069f, .512f, .487f},
    ice{.093f, 1.f, .818f}, flame{1.f, .379f, .058f}, neon{1.f, .052f, .405f};
constexpr V3 back{0, 0, -1}, top{0, 1, 0};

// Contoured ceramic shells, flat enamel lettering and luminous instrument glass.
// Hidden joins share an edge rather than closing each section with a solid disc.
struct Prop : Sculpt {
    const Kit &kit;
    const bool small = kit.frame == Kite, ember = kit.frame == Vesper;
    const Color enamel = small ? lagoon : ember ? coral : bone;
    const Color glow = ember || small ? flame : ice;

    void panel(float x, float y, float z, float w, float h, Color c, float lit = 0) {
        strip({x, y, z}, {x + w, y, z}, {x + w, y + h, z}, {x, y + h, z}, back, c, lit);
    }
    void side(float x, float y, float z, float w, float h, Color c, float lit = 0, float slant = 0) {
        strip({x, y, z}, {x, y, z + w}, {x, y + h, z + w + slant}, {x, y + h, z + slant},
              {x < 0 ? -1.f : 1.f, 0, 0}, c, lit);
    }
    void crown(float x, float y, float z, float w, float d, Color c, float shear = 0) {
        strip({x, y, z}, {x + w, y, z + shear}, {x + w, y, z + d + shear}, {x, y, z + d}, top, c);
    }
    void band(float x, float y, float z, float end, float a, float b, Color c, int sides = 10, int caps = 0,
              float lit = 0) {
        section({x, y, z}, {x, y, end}, a, b, 1, c, sides, caps, lit);
    }
    // A seated end keeps the exposed bevel. A buried end runs straight
    // into the next permanent housing. Never depend on an optional part.
    enum End { Closed, Seated, Buried };
    void shell(float x, float y, float z, float end, float w, float h, float cut, Color c,
               float bevel = 0, End join = Closed) {
        auto ring = [&](float at, float inset) {
            float a = w - inset, b = h - inset, d = std::min({a - .05f, b - .05f, cut - inset * .44f});
            return array<V3, 8>{{{x + a - d, y + b, at},
                                 {x - a + d, y + b, at},
                                 {x - a, y + b - d, at},
                                 {x - a, y - b + d, at},
                                 {x - a + d, y - b, at},
                                 {x + a - d, y - b, at},
                                 {x + a, y - b + d, at},
                                 {x + a, y + b - d, at}}};
        };
        auto span = [&](const auto &a, const auto &b, Color colour) {
            for (int i = 0; i < 8; i++) {
                int j = (i + 1) % 8;
                V3 n = unit(cross(minus(a[j], a[i]), minus(b[i], a[i])));
                strip(a[i], a[j], b[j], b[i], n, colour * (.905f + .117f * n.y - .041f * n.x));
            }
        };
        auto first = ring(z, bevel), last = ring(end, bevel);
        if (bevel) {
            auto start = ring(z + bevel, 0), stop = ring(join == Buried ? end : end - bevel, 0);
            span(first, start, c * .79f + edge * .16f);
            span(start, stop, c);
            if (join != Buried)
                span(stop, last, c * .72f);
        } else
            span(first, last, c);
        for (int i = 1; i < 7; i++) {
            face(first[0], first[i + 1], first[i], back, c * .88f);
            if (join == Closed)
                face(last[0], last[i], last[i + 1], {0, 0, 1}, c);
        }
    }
    // Printed patches are actual facets on the ceramic, with a few broken
    // brush edges. The shader supplies the finer scratches in object space.
    void wear(float width, float y, float z, float span) {
        for (int i = 0; i < 16; i++) {
            float x = width * (i % 2 ? -1 : 1), a = z + span * ((i * 37) % 17) / 17.f;
            float d = float(2 + i * 7 % 9), b = y + float((i * 13) % 27);
            V3 n{x > 0 ? 1.f : -1.f, 0, 0};
            face({x, b, a}, {x, b + d * .67f, a + d}, {x, b + d * .12f, a + d * .73f}, n,
                 i % 4 ? oil : nickel);
        }
    }
    void digits(float z, int value) {
        constexpr int segments[] = {63, 6, 91, 79, 102, 109, 125, 7, 127, 111};
        constexpr float lines[][4] = {{3, 20, 10, 4}, {12, 12, 4, 9}, {12, 2, 4, 9}, {3, 0, 10, 4},
                                      {0, 2, 4, 9},   {0, 12, 4, 9},  {3, 10, 10, 4}};
        for (int i = 0; i < 2; i++) {
            int n = i ? value % 10 : value / 10;
            for (int j = 0; j < 7; j++) {
                auto a = lines[j];
                bool on = segments[n] & (1 << j);
                panel(-18 + 20 * i + a[0], 3 + a[1], z, a[2], a[3], on ? glow : lead, on ? 1 : 0);
            }
        }
    }
    void meter(int energy) {
        // This painted dial sits on the rear of the model, so the readout
        // follows the hand animation and is visible even with the HUD off.
        float z = small ? -58.f : -79.f;
        Color trim = small ? brass : ember ? nickel : brass;
        if (ember) {
            band(0, 0, -67, -54, 64, 65, oil, 14, 1);
            band(0, 0, -74, -67, 59, 64, brass, 14, 1);
            band(0, 0, -77, -74, 53, 56, coral, 14, 1);
            band(0, 0, z, -77, 47, 49, oil, 14, 1);
        } else {
            shell(0, 0, z + 5, z + 16, small ? 49 : 63, small ? 41 : 46, small ? 26 : 12, enamel, 4, Seated);
            shell(0, 2, z + 2, z + 6, small ? 40 : 50, small ? 35 : 38, 11, trim, 0, small ? Closed : Seated);
            shell(0, 2, z, z + 3, small ? 37 : 47, small ? 32 : 35, 10, oil, 0, Seated);
        }
        int count = clamp(energy, 0, kit.capacity());
        digits(z - .7f, count);
        for (int i = 0; i < 8; i++) {
            bool on = count * 8 > i * kit.capacity();
            panel(-30 + i * 7.75f, -10, z - .7f, 5.8f, 8, on ? glow : slate, on ? 1 : 0);
        }
        panel(-23, -18, z - .6f, 46, 2, nickel);
        panel(-23, -18, z - .9f, 8, 2, neon, 1);
        for (float d : {-1.f, 1.f}) {
            float x = small ? 25 : 31;
            for (int i = 0; i < 3; i++)
                panel(d * x - 2, 9 + i * 6, z - .9f, 4, 2, i == 1 ? pink : nickel, i == 1 ? 1 : 0);
            if (!small) {
                for (float y : {-28.f, 28.f})
                    band(d * (ember ? 42 : 54), y, z - 1, z + 9, 3, 4, nickel, 6, 1);
            }
        }
    }
    void handle() {
        float angle = small ? -.37f : -.32f;
        auto at = [&](float t) { return V3{0, -24 - t * (small ? .84f : 1.f), 35 + angle * t}; };
        section(at(0), at(154), 33, 38, 1.26f, lead, 8);
        section(at(143), at(156), 39, 41, 1.27f, enamel, 8);
        section(at(156), at(163), 41, 37, 1.27f, nickel, 8, 2);
        for (int i = 0; i < 5; i++) {
            float a = 56 + 14 * i;
            section(at(a), at(a + 5), 36, 37, 1.26f, i == 1 && small ? brass : oil, 8);
        }
        for (float side : {-1.f, 1.f}) {
            V3 v = at(131);
            section(v + V3{side * 35, 0, 0}, v + V3{side * 39, 0, 0}, 7, 6, 1, brass, 6, 2);
        }
        if (!small) {
            constexpr V3 conduit[] = {
                {0, -45, 114}, {0, -92, 127}, {0, -100, 185}, {0, -99, 254}, {0, -70, 287}};
            for (int i = 1; i < 5; i++)
                section(conduit[i - 1], conduit[i], 11, 11, 1, slate, 6);
            for (int i = 0; i < 4; i++)
                band(0, -99, 192 + 13 * i, 197 + 13 * i, 13, 13, brass, 6);
        }
    }
    void lumen() {
        // Ivory shoulders, split lacquer spine, exposed blue-green resonator.
        shell(0, -1, -65, 171, 66, 56, 17, lead, 6, Buried);
        shell(0, 1, -63, 49, 71, 56, 16, bone, 7, Seated);
        shell(0, -4, 53, 190, 78, 67, 17, bone, 9);
        crown(-50, 58, -42, 99, 8, lagoon, 21);
        crown(-50, 58, -30, 99, 4, pink, 21);
        wear(71.6f, -23, -49, 80);
        for (int j = 0; j < 3; j++)
            crown(-43 + j * 10, 58, 18, 6, 14, lead, -3);
        crown(-50, 64, 117, 99, 8, coral, -14);
        for (float d : {-1.f, 1.f}) {
            side(d * 71.5f, -17, -46, 82, 4, brass);
            side(d * 71.5f, -6, -46, 51, 3, lead);
            for (int j = 0; j < 3; j++)
                side(d * 71.5f, 7, -39 + 10 * j, 5, 18, j == 2 ? pink : lead, 0, 4);
            for (int j = 0; j < 4; j++) {
                side(d * 78.5f, -31, 99 + 19 * j, 11, 58, oil, 0, -5);
                side(d * 79, -28, 100 + 19 * j, 3, 53, slate, 0, -5);
            }
            for (float z : {74.f, 175.f})
                section({d * 75, 37, z}, {d * 81, 37, z}, 5, 4, 1, brass, 6, 2);
        }
        wear(78.75f, -22, 65, 103);
        band(0, 0, 184, 210, 72, 65, slate, 12, 1);
        band(0, 0, 197, 215, 72, 69, brass, 12);
        // Window ribs leave broad islands of light between bands of shadow.
        band(0, 0, 207, 404, 48, 48, lagoon, 8);
        for (int i = 0; i < 5; i++) {
            float p = 217 + i * 37;
            band(0, 0, p, p + 6, 49, 56, lagoon, 8);
            band(0, 0, p + 6, p + 24, 56, 56, ice, 8, 0, 1);
            band(0, 0, p + 24, p + 30, 56, 49, blue, 8);
        }
        for (float d : {-1.f, 1.f}) {
            shell(0, 60 * d, 180, 411, 50, 9, 6, lead);
            r.box(-45, 60 * d - 4, 296, 12, 9, 231, brass);
            r.box(45, 60 * d - 4, 296, 12, 9, 231, brass);
        }
        band(0, 0, 390, 410, 64, 77, oil, 12);
        band(0, 0, 408, 444, 78, 79, bone, 12, 1);
        band(0, 0, 444, 453, 79, 69, brass, 12, 2);
        band(0, 0, 451, 477, 61, 53, lead, 12, 2);
        band(0, 0, 476, 494, 44, 26, nickel, 10, 2);
        band(0, 0, 493, 502, 25, 19, ice, 10, 2, 1);
    }
    void vesper() {
        // A continuous copper arch around a shorter amber display, with
        // dark parallel seams and the round instrument on its crown.
        shell(0, -2, -56, 136, 69, 57, 25, coral, 7, Buried);
        shell(0, -2, 125, 166, 73, 64, 22, brass, 6);
        band(0, 0, 152, 409, 47, 47, oil, 8);
        for (int i = 0; i < 5; i++) {
            float p = 173 + i * 42;
            band(0, 0, p, p + 7, 47, 52, brass, 8);
            band(0, 0, p + 7, p + 25, 52, 52, flame, 8, 0, 1);
            band(0, 0, p + 25, p + 33, 52, 47, coral, 8);
        }
        for (float d : {-1.f, 1.f}) {
            shell(0, 60 * d, 135, 413, 62, 14, 9, coral, 5);
            side(d * 69.4f, -22, -38, 86, 43, oil);
            for (int j = 0; j < 5; j++)
                side(d * 70, -19, -31 + j * 15, 6, 36, nickel);
            side(d * 70, -29, -33, 58, 3, bone);
            for (int i = 0; i < 3; i++)
                side(d * 69.5f, 10, 75 + i * 11, 5, 23, bone, 0, 8);
            side(d * 62.4f, 54, 161, 223, 4, brass);
        }
        wear(69.7f, -14, 52, 64);
        crown(-41, 75, 197, 83, 7, lead, 14);
        crown(-41, 75, 209, 83, 3, bone, 14);
        shell(0, 0, 381, 416, 71, 73, 23, coral, 8);
        band(0, 0, 411, 461, 68, 50, coral, 12);
        band(0, 0, 452, 469, 57, 57, oil, 12, 2);
        band(0, 0, 466, 478, 50, 44, brass, 10, 2);
        band(0, 0, 476, 490, 32, 28, flame, 10, 2, 1);
    }
    void kite() {
        // A smaller sea-green pod with a rounded back, amber pips and
        // exposed brass medallions. The art uses its own, shorter profile.
        shell(0, -1, -46, 199, 55, 52, 24, lagoon, 9, Seated);
        shell(0, 4, 99, 222, 57, 55, 22, lagoon, 7);
        for (float d : {-1.f, 1.f}) {
            auto disc = [&](float from, float to, float radius, Color colour) {
                section({d * from, 0, 14}, {d * to, 0, 14}, radius, radius * .93f, 1, colour, 8, 2);
            };
            disc(51, 60, 25, brass);
            disc(60, 63, 18, lead);
            disc(63, 66, 10, nickel);
            side(d * 57.5f, -14, 119, 80, 34, oil);
            for (int i = 0; i < 5; i++)
                side(d * 58, -10, 124 + i * 15, 9, 25, flame, 1);
            side(d * 56, 16, 52, 30, 4, bone);
        }
        wear(55.6f, -24, 29, 65);
        crown(-27, 52, 12, 54, 12, bone, 21);
        crown(-27, 52, 31, 54, 6, coral, 21);
        band(0, 0, 218, 251, 61, 59, lead, 12, 3);
        band(0, 0, 226, 242, 65, 63, lagoon, 12, 3);
        band(0, 0, 250, 267, 49, 42, nickel, 10, 2);
        band(0, 0, 264, 279, 35, 31, flame, 8, 2, 1);
        band(0, 0, 275, 309, 25, 3, brass, 8, 2);
    }
    // The viewing window stays hollow. Different exterior contours and glass
    // colours can surround the same clear centre without moving the camera.
    void window(bool oracle) {
        float start = oracle ? 2 : 21, end = oracle ? 192 : 105;
        int n = 16;
        auto point = [&](int i, float radius, float z, bool outer = false) {
            float angle = 2 * pi * (i + .5f) / n, cs = std::cos(angle), sn = std::sin(angle);
            if (outer) {
                float square = .968f / std::max(std::abs(cs), std::abs(sn));
                if (oracle) {
                    cs *= square;
                    sn *= square * .93f;
                } else {
                    cs *= square * (1.02f - .23f * sn);
                    sn *= square * .94f;
                }
            }
            return V3{radius * cs, 128 + sn * radius, z};
        };
        constexpr Color gems[] = {
            {.89f, .36f, .617f}, {.266f, .784f, .84f}, {.731f, .633f, 1.f}, {.94f, .801f, .58f}};
        for (int i = 0; i < n; i++) {
            auto a = [&](float rad, float z, bool outer = false) { return point(i, rad, z, outer); };
            auto b = [&](float rad, float z, bool outer = false) { return point(i + 1, rad, z, outer); };
            auto outside = a(80, start + 5, true), next = b(80, start + 5, true);
            V3 normal = unit(cross(minus(next, outside), {0, 0, 1}));
            auto faceBand = [&](float lo, float hi, float z, Color c, bool squared, bool both = false,
                                float lit = 0) {
                strip(a(lo, z, both), b(lo, z, both), b(hi, z, squared), a(hi, z, squared), back, c, lit);
            };
            const Color casing = oracle ? lead : bone;
            V3 farA = a(80, end, true), farB = b(80, end, true);
            if (oracle || normal.y < -.6f)
                strip(outside, next, farB, farA, normal, casing);
            else {
                // The face itself is iridescent. No detached decals floating
                // above the corners when seen head-on or from the workbench.
                face(outside, next, farB, normal, gems[(i / 2 + 3) % 4]);
                face(outside, farB, farA, normal, gems[(i / 2) % 4]);
            }
            strip(a(76, start, true), b(76, start, true), next, outside, unit(normal + back),
                  oracle ? nickel : brass);
            faceBand(69, 76, start, casing, true);
            faceBand(65, 69, start, oil, false);
            faceBand(61, 65, start, oracle ? Color{.79f, .087f, .765f} : gems[i % 4], false, false, 1);
            strip(a(61, end), b(61, end), b(61, start), a(61, start), normal * (-1), oil);
            strip(a(61, end), b(61, end), b(80, end, true), a(80, end, true), {0, 0, 1}, lead);
            if (kit.has(Glass)) {
                faceBand(60, 71, start - 12, brass, false);
                faceBand(57, 60, start - 12, gems[(i + 2) % 4], false, false, 1);
                strip(a(71, start - 12), b(71, start - 12), b(71, start), a(71, start), normal, nickel);
                strip(a(57, start), b(57, start), b(57, start - 12), a(57, start - 12), normal * (-1),
                      lead);
            }
        }
        shell(0, 50, 12, 119, 53, 15, 8, lead);
        if (oracle) {
            for (float d : {-1.f, 1.f}) {
                side(d * 78, 103, 43, 121, 48, oil);
                for (int j = 0; j < 12; j++) {
                    float h = 7 + (13 * j) % 31;
                    side(d * 78.5f, 108, 51 + j * 7, 4, h, ice, 1);
                }
                side(d * 78.5f, 108, 140, 16, 15, blue, 1);
                side(d * 78.5f, 128, 140, 16, 15, ice, 1);
                for (float v : {78.f, 178.f})
                    band(d * 63, v, -2, 4, 5, 5, brass, 6, 1);
                r.box(0, 200, 73 + d * 59, 61, 7, 16, brass);
            }
        } else {
            for (float d : {-1.f, 1.f}) {
                band(d * 74, 74, 17, 26, 5, 6, brass, 6, 1);
            }
        }
        if (kit.has(Glass)) {
            for (float d : {-1.f, 1.f})
                band(d * 72, 111, start - 17, start + 16, 10, 12, brass, 8, 1);
        }
    }
    void markings() {
        float tip = small ? 221 : 418;
        for (float d : {-1.f, 1.f}) {
            shell(d * 27, 68, 39, 72, 8, 19, 4, lead);
            panel(d * 27 - 4, 80, 38, 8, 7, ice, 1);
        }
        r.box(0, 52, tip, 13, 40, 16, lead);
        panel(-4, 92, tip - 9, 8, 8, flame, 1);
        if (ember) {
            section({0, 50, 12}, {0, 69, 12}, 30, 25, 1, slate, 10, 2);
            section({0, 69, 12}, {0, 78, 12}, 22, 17, 1, brass, 10, 2);
        } else {
            for (float d : {-1.f, 1.f}) {
                float z = small ? 130 : 112;
                V3 a{d * 27, 54, -34}, b{d * 27, 79, -12}, c{d * 27, 79, z - 26}, e{d * 27, 56, z};
                section(a, b, 10, 9, 1, lead, 6);
                section(b, c, 9, 9, 1, small ? lagoon : lead, 6);
                section(c, e, 9, 10, 1, lead, 6);
            }
        }
    }
    void reservoir() {
        for (float d : {-1.f, 1.f}) {
            float x = d * 73;
            band(x, -44, -34, 107, 28, 28, brass, 8);
            band(x, -44, -42, -34, 20, 28, brass, 8, 1);
            band(x, -44, -49, -42, 13, 15, lead, 8, 1);
            band(x, -44, -53, -49, 8, 9, ice, 8, 1, 1);
            band(x, -44, 26, 49, 29, 29, ice, 8, 0, 1);
            // The retaining bands start flush with the vessel and flare
            // out to their rim without a stack of overlapping end discs.
            for (float z : {-29.f, 22.f, 49.f, 103.f})
                band(x, -44, z, z + 6, 28, 30, lead, 8);
            band(x, -44, 109, 120, 30, 18, nickel, 8, 2);
        }
    }
    void flux() {
        // Each brass clip and the two luminous facets next to it share
        // edges. Separate short cylinders would split on the outside bend.
        auto ring = [](int i) {
            float a = (i / 3) * pi / 2 + (i % 3 == 1 ? pi / 8 : i % 3 == 2 ? 5 * pi / 16 : 0);
            float y = std::cos(a), z = std::sin(a);
            auto at = [&](float x, float radius) { return V3{x, 4 + radius * y, 61 + radius * z}; };
            float lip = i % 3 == 2 ? 12 : 15;
            return array<V3, 5>{{at(-83 - lip, 39), at(-90, 39 + lip), at(-70, 49),
                                 at(-69, 27), at(-90, 39 - lip)}};
        };
        auto a = ring(0);
        for (int i = 0; i < 12; i++) {
            auto b = ring((i + 1) % 12);
            bool clip = i % 3 == 0;
            for (int j = 0; j < 5; j++) {
                int k = (j + 1) % 5;
                V3 n = unit(cross(b[j] - a[j], a[k] - a[j]));
                Color c = clip ? brass * (.91f + .21f * n.y - .09f * n.x) : ice;
                strip(a[j], b[j], b[k], a[k], n, c, clip ? 0 : 1);
            }
            a = b;
        }
        section({-67, 4, 61}, {-80, 4, 61}, 27, 21, 1, lead, 8, 2);
        section({-80, 4, 61}, {-82, 4, 61}, 11, 9, 1, lagoon, 8, 2);
    }
    void echo() {
        // A tiny luminous grid canted toward the player and visible in profile.
        size_t first = r.data.size();
        shell(0, 0, 0, 15, 27, 26, 6, lead, 3);
        panel(-20, -20, -.5f, 40, 40, oil);
        for (int i = 0; i < 7; i++) {
            float x = -22 + i * 6.6f;
            panel(x, 22, -1, 4, 7, brass);
            panel(x, -29, -1, 4, 7, brass);
        }
        panel(-14, -14, -1, 28, 28, neon, 1);
        for (int i = 1; i < 4; i++) {
            panel(-14 + i * 7, -14, -1.4f, 1, 28, oil);
            panel(-14, -14 + i * 7, -1.4f, 28, 1, oil);
        }
        auto rotate = [](V3 v) { return V3{.56f * v.x + .8285f * v.z, v.y, -.8285f * v.x + .56f * v.z}; };
        for (size_t i = first; i < r.data.size(); i++) {
            auto &v = r.data[i];
            v.p = rotate(v.p) + V3{-84, 12, -34};
            v.n = rotate(v.n);
        }
    }
    void wave(bool surge) {
        float start = ember ? 471 : 474;
        float end = start + (surge ? 91 : 118);
        band(0, 0, start, end, 53, 53, lead, 12);
        for (int i = 0; i < 10; i++) {
            V3 offset{54 * std::cos(i * pi / 5), 54 * std::sin(i * pi / 5), 0};
            if (surge) {
                V3 lip = offset * 1.24f, edge{-offset.y * .062f, offset.x * .062f, 0};
                auto pt = [](V3 p, float z) { return p + V3{0, 0, z}; };
                for (float sign : {-1.f, 1.f}) {
                    V3 a = offset + edge * sign, b = lip + edge * sign;
                    strip(pt(a, start), pt(b, start), pt(b, end), pt(a, end), unit(edge) * sign, coral);
                }
                strip(pt(lip + edge, start), pt(lip + edge * (-1), start), pt(lip + edge * (-1), end),
                      pt(lip + edge, end), unit(lip), brass);
            } else
                band(offset.x, offset.y, start, end, 12, 12, lead, 5);
        }
        Color banding = surge ? coral : nickel;
        band(0, 0, start - 6, start + 13, 65, 67, banding, 12, 3);
        band(0, 0, end - 9, end + 10, 67, 65, banding, 12, 3);
        band(0, 0, end + 10, end + 15, 56, 53, oil, 12, 2);
        if (surge)
            for (float d : {-1.f, 1.f})
                band(0, d * 19, end + 14, end + 25, 10, 9, bone, 8, 2);
    }
    void lantern(bool on) {
        float x = small ? -65 : -89, y = small ? -6 : 9, z = small ? 74 : 141;
        band(x, y, z, z + 121, 23, 24, lead, 8);
        for (float start : {z + 18, z + 81})
            band(x, y, start, start + 13, 25, 25, gold, 8);
        band(x, y, z - 5, z + 8, 23, 26, nickel, 8, 1);
        band(x, y, z - 8, z - 4, 15, 15, oil, 8, 1);
        band(x, y, z - 9, z - 8, 8, 9, on ? ice : brass, 8, 1, on ? 1 : 0);
        band(x, y, z + 100, z + 121, 24, 33, nickel, 8);
        band(x, y, z + 121, z + 140, 33, 33, lead, 8, 2);
        band(x, y, z + 140, z + 141, 25, 23, on ? Color{1, .9f, .6f} : brass, 8, 2, on ? 1 : 0);
    }
};
} // namespace

void deviceModel(Renderer &r, const Kit &kit, int energy, bool optic, bool light) {
    if (!isFrame(kit.frame))
        return;
    size_t first = r.data.size();
    Prop model{{r}, kit};
    model.handle();
    if (model.small)
        model.kite();
    else if (model.ember)
        model.vesper();
    else
        model.lumen();
    model.meter(energy);
    if (optic && kit.zoom())
        model.window(kit.has(Oracle));
    else
        model.markings();
    if (kit.has(Reservoir))
        model.reservoir();
    if (kit.has(Flux))
        model.flux();
    if (kit.has(Echo))
        model.echo();
    if (kit.has(Hush) || kit.has(Surge))
        model.wave(kit.has(Surge));
    if (kit.has(Torch))
        model.lantern(light);
    for (size_t i = first; i < r.data.size(); i++) {
        auto &v = r.data[i];
        v.paint = v.p = v.p * .001f;
    }
}

namespace {
// Cuffs and knuckles are convex and already in camera coordinates.
// Each cap lies in a plane perpendicular to the axis. Only a cap facing
// the eye can be seen, even when a swing takes the wrist past the elbow.
void closedSection(Sculpt &s,V3 a,V3 b,float wa,float wb,float depth,Color c,int sides) {
    V3 axis=b-a;
    auto along=[&](V3 p){return p.x*axis.x+p.y*axis.y+p.z*axis.z;};
    int cap=along(a)>0?1:along(b)<0?2:0;
    s.section(a,b,wa,wb,depth,c,sides,cap);
}
// Keep the elbow below the edge of the view while the wrist travels with
// the prop. Faceted cuffs overlap the wrist so a fast turn never opens a seam.
void sleeve(Sculpt &s,V3 elbow,V3 wrist,float size) {
    auto at=[&](float t){return wrist+(elbow-wrist)*t;};
    constexpr Color cloth{.084f,.317f,.317f};
    s.section(wrist,elbow,.055f*size,.104f*size,1,cloth,9,1);
    for(int i=0;i<4;i++) {
        float t=.019f+i*.078f,rad=size*(.069f+i*.004f);
        closedSection(s,at(t),at(t+.064f),rad-.003f,rad,1.04f,i==2?brass:lead,9);
    }
    closedSection(s,at(.326f),at(.348f),size*.085f,size*.086f,1,neon,9);
    closedSection(s,at(.48f),at(.565f),size*.084f,size*.092f,1,cloth*.77f,9);
}
void fists(Renderer &r,const Swing::Pose &p,const View &v) {
    Sculpt s{r};
    constexpr Color leather{.258f,.152f,.152f};
    for(float d:{-1.f,1.f}) {
        const float wind=p.prepare,go=p.drive,over=p.follow;
        const float bob=.009f*std::sin(v.bob+d)+.005f*std::sin(v.time*2.94f+d);
        V3 palm=d>0 ? V3{.253f+.094f*wind-.208f*go-.14f*over,
                        -.197f+bob+.042f*wind+.153f*go-.046f*over,
                         .382f-.088f*wind+.354f*go+.052f*over}
                    : V3{-.278f-.048f*go+.064f*wind,
                        -.194f-bob+.067f*wind-.037f*go,
                         .461f+.022f*wind-.069f*go};
        const V3 axis=Sculpt::unit({-d*(.37f+.13f*go),.74f-.5f*(d>0?go:0),.85f});
        const V3 u=Sculpt::unit(Sculpt::cross({0,1,0},axis));
        const V3 up=Sculpt::cross(axis,u);
        const float angle=d*(.65f-.51f*go+.21f*wind);
        V3 x=(u*std::cos(angle)+up*std::sin(angle))*d;
        V3 y=up*std::cos(angle)-u*std::sin(angle);
        auto at=[&](float a,float b,float z){return palm+x*a+y*b+axis*z;};
        V3 wrist=at(0,-.012f,-.062f);
        sleeve(s,{d*(.38f+.065f*wind),-.439f,.091f},wrist,.85f);
        closedSection(s,wrist,at(0,0,.043f),.055f,.063f,.94f,leather,9);
        closedSection(s,at(0,.002f,-.04f),at(0,.002f,.034f),.062f,.071f,.93f,lead,9);
        for(int n=0;n<4;++n) {
            float f=(n-1.5f)*.0315f;
            float far=.06f-(n==3?.017f:n==0?.007f:0);
            V3 top=at(f,.034f,far);
            V3 pad=at(f,-.012f,far+.012f);
            closedSection(s,at(f,.034f,-.011f),top,.022f,.021f,1.14f,n==0?brass:slate,7);
            closedSection(s,top,pad,.021f,.019f,1.11f,lead,7);
            closedSection(s,pad,at(f,-.034f,.025f),.019f,.02f,1,leather,7);
            closedSection(s,at(f,.04f,.016f),at(f,.04f,.024f),.022f,.023f,1,n==0?edge:lead,7);
        }
        closedSection(s,at(-.043f,-.016f,-.014f),at(-.066f,-.029f,.035f),.028f,.023f,1,slate,7);
        closedSection(s,at(-.066f,-.029f,.035f),at(-.007f,-.039f,.053f),.022f,.016f,1,leather,7);
    }
}
} // namespace
void Renderer::receiveCall(const View &v,float lift,const Receiver &cradle,V3 eye,float focal) {
    Sculpt s{*this};
    const float u=Haunting::curve((lift-.15f)/.85f);
    const float tilt=std::sin(u*pi),bob=.004f*std::sin(v.time*3.42f);
    const float aspect=float(width)/std::max(1,height);
    // Match the world projection at the instant the receiver comes off
    // the hook. A look away during hang-up takes the arm below the lens.
    const float sy=std::sin(v.yaw),cy=std::cos(v.yaw),sp=std::sin(v.pitch),cp=std::cos(v.pitch);
    auto project=[&](V3 d) {
        float f=d.x*sy-d.z*cy;
        return V3{(d.x*cy+d.z*sy)*focal/1.28f,(d.y*cp-f*sp)*focal/1.28f,f*cp+d.y*sp};
    };
    V3 start=project(cradle.centre-eye),jack=project(cradle.jack-eye);
    bool visible=start.z>.17f && std::abs(start.x)<start.z*aspect && std::abs(start.y)<start.z;
    V3 initial=visible?project(cradle.axis)*(cradle.span*.5f):V3{0,.14f,0};
    V3 normal=visible?project(cradle.face):V3{0,0,1};
    if(!visible)start={.32f,-.63f,.55f};
    float reach=std::min(1.f,.74f/start.z);
    start=start*reach;
    initial=initial*reach;
    // Roll the cups inwards and tuck the speaker just out of view.
    const V3 grip=start*(1-u)+V3{.225f*aspect,-.086f+bob,.257f}*u+V3{-.06f,.091f,-.089f}*tilt;
    V3 stem=Sculpt::unit(initial*(1-u)+V3{.061f,.126f,-.097f}*u);
    float radius=std::sqrt(initial.x*initial.x+initial.y*initial.y+initial.z*initial.z);
    radius+=(.154f-radius)*u;
    V3 facing=Sculpt::unit(normal*(1-u)+V3{-.97f,0,-.06f}*u-V3{.26f,0,.73f}*tilt);
    V3 a=grip-stem*radius,b=grip+stem*radius;
    handsetGrip(s,a,b,facing,cradle.tint,true);
    V3 anchor=visible && jack.z>.14f ? jack*reach:V3{.099f,-.674f,.56f};
    phoneCord(s,a,anchor,.066f+.331f*u,ink,21,v.time*4);
    constexpr Color glove{.242f,.156f,.147f};
    const V3 palm=grip+V3{.11f,-.58f,-.15f}*(1-Haunting::curve(lift/.19f));
    const V3 wrist=palm+V3{.112f,-.111f,-.046f};
    sleeve(s,{.452f,-.472f,.041f},wrist,.86f);
    closedSection(s,wrist,palm+V3{.057f,.019f,-.001f},.059f,.078f,1.02f,glove,9);
    for(int i=0;i<4;i++) {
        V3 base=palm+stem*((i-1.5f)*.029f);
        V3 root=base+V3{.071f,.009f,-.026f},joint=base+V3{.017f,.014f,-.045f};
        closedSection(s,root,joint,.021f,.017f,.9f,i==3?brass:slate,7);
        closedSection(s,joint,base+V3{-.019f,.016f,-.014f},.017f,.014f,1,lead,7);
    }
    closedSection(s,palm+V3{.072f,.053f,.034f},palm+V3{-.014f,.055f,.025f},.026f,.02f,1,glove,7);
}
void Renderer::device(const Player &p, const View &v,const Swing &motion) {
    const auto strike=motion.pose();
    if(p.grip()==Grip::Fists) { fists(*this,strike,v);return; }
    const auto &kit = p.kit();
    if (!isFrame(kit.frame))
        return;
    const bool compact = kit.frame == Kite;
    const bool scope = v.optic && kit.zoom();
    const float scale = compact ? .77f : 1.f, height = scope ? .128f : .096f;
    const float loose = 1 - v.ads, swing = std::sin(p.reload / (kit.has(Reservoir) ? 2.f : 1.35f) * pi);
    const float set=strike.prepare,drive=strike.drive,over=strike.follow;
    const float roll=compact ? -.36f*set+1.06f*drive+.61f*over :
                               .23f*set-.44f*drive-.43f*over;
    const float yaw=compact ? .35f*set-.49f*drive-.57f*over :
                              -.67f*set-1.96f*drive-.53f*over;
    const float pitch=compact ? -.45f*set-1.32f*drive-.41f*over :
                                .16f*set-.24f*drive+.19f*over;
    const float rv = -.108f * loose - .37f * swing + roll, cr = std::cos(rv), sr = std::sin(rv);
    const float cy=std::cos(yaw),sy=std::sin(yaw),cp=std::cos(pitch),sp=std::sin(pitch);
    auto rotate=[&](V3 q){
        const float u=q.x*cr-q.y*sr, w=q.x*sr+q.y*cr;
        const float z=w*sp+q.z*cp;
        return V3{u*cy+z*sy,w*cp-q.z*sp,z*cy-u*sy};
    };
    const float x = loose * ((compact ? .207f : .287f) + .009f * std::sin(v.bob)) + .045f * swing;
    const float y =
        loose * (-.259f + .005f * std::sin(2 * v.bob)) - .127f * swing - height * v.ads + .012f * v.flare;
    const float z = .452f - v.flare * .036f;
    const V3 anchor=V3{x,y,z}+(compact ?
        V3{.116f*set-.265f*drive-.205f*over,.151f*set+.186f*drive-.09f*over,
            -.067f*set+.142f*drive+.06f*over} :
        V3{-.04f*set-.505f*drive-.19f*over,.102f*set+.17f*drive-.079f*over,
            .099f*set+.274f*drive+.061f*over});
    auto project=[&](V3 q) {
        float run=q.z*scale;
        return anchor+rotate({q.x*scale,q.y+run*.071f*loose,run})-V3{run*.084f*loose,0,0};
    };
    size_t start = data.size();
    deviceModel(*this, kit, p.energy(), v.optic, p.torch);
    Prop s{{*this}, kit};
    if (scope && v.ads > .14f) {
        // The illuminated marks sit on one plane inside the glass.
        float glass = kit.has(Oracle) ? .191f : .104f;
        s.panel(-.0026f, height - .0026f, glass, .0052f, .0052f, pink * .69f, 1);
        for (float d : {-1.f, 1.f})
            s.panel(.022f * d - .006f, height - .0007f, glass, .012f, .0014f, mint * (.78f * .69f), 1);
    }
    // A continuous glove and cuff anchor the prop to the player even when
    // the camera is centred and the full rear instrument panel is visible.
    constexpr Color leather{.232f, .131f, .121f};
    constexpr V3 wrist{.039f, -.153f, -.055f},left{-.128f, -.126f, .243f};
    V3 palm{.027f, -.104f, -.046f};
    s.section(wrist, palm, .058f, .06f, 1.13f, leather, 8, 1);
    s.section(palm, {.015f, -.055f, -.037f}, .06f, .045f, 1.13f, lead, 8, 2);
    s.section({.062f, -.129f, -.077f}, {.001f, -.091f, -.085f}, .024f, .019f, .78f, lead, 7, 3);
    s.section({.013f, -.098f, -.084f}, {.003f, -.092f, -.085f}, .021f, .02f, .78f, leather, 7);
    for (int i = 0; i < 3; i++) {
        float y = -.083f - i * .026f;
        V3 knuckle{-.037f, y, -.017f};
        s.section({.001f, y - .007f, -.064f}, knuckle, .016f, .018f, .82f, leather, 6);
        s.section(knuckle, {-.035f, y - .008f, .069f}, .019f, .02f, .8f, lead, 6, 2);
    }
    if (!compact) {
        s.section(left, {-.037f, -.096f, .309f}, .072f, .062f, 1.18f, leather, 8, 2);
        s.section({-.125f, -.087f, .26f}, {-.094f, -.023f, .272f}, .038f, .031f, 1, lead, 7, 1);
        s.section({-.094f, -.023f, .272f}, {-.07f, .002f, .287f}, .031f, .019f, 1.2f, leather, 7, 2);
        s.section({-.103f, -.038f, .269f}, {-.099f, -.03f, .271f}, .035f, .034f, 1, slate, 7);
        for (int j = 0; j < 4; j++) {
            float u = .244f + j * .035f;
            s.section({-.089f, -.078f, u}, {-.008f, -.074f, u}, .023f, .022f, .83f, j % 2 ? lead : leather,
                      6, 2);
        }
    }
    for (size_t i = start; i < data.size(); i++) {
        auto &a = data[i];
        V3 q = a.p;
        a.paint = q;
        a.p=project(q);
        a.n=rotate(a.n);
    }
    // Never swap the entire forearm for a single frame. Ease the elbow
    // away from its rest position as the wrist crosses the camera.
    const float reach=clamp(set+drive+over,0.f,1.f);
    auto elbow=[&](V3 rest,V3 extended) {
        return project(rest)*(1-reach)+extended*reach;
    };
    sleeve(s,elbow({.174f,-.267f,-.257f},{.415f,-.507f,.10f}),project(wrist),1);
    if(!compact)
        sleeve(s,elbow({-.4f,-.268f,-.099f},{-.319f,-.481f,.15f}),project(left),1.16f);
}
} // namespace dc
