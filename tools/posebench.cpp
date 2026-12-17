// Compare CPU pose construction with identical inputs across builds. No
// window, graphics driver, upload, scene traversal or rasterisation is timed.
#include "archive.hpp"
#include "render.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <stdexcept>

using namespace dc;

namespace {
template<class Emit>
void measure(Renderer &renderer, const char *name, const char *mode, Emit draw) {
    using Clock = std::chrono::steady_clock;
    constexpr int steps = 512;
    std::array<double, steps> us;
    size_t total = 0, peak = 0;
    for (int i = -64; i < steps; ++i) {
        renderer.data.clear();
        int frame = (i + 64) % 64;
        float t = 1.25f + frame * tick;
        auto start = Clock::now();
        draw(frame, t);
        auto end = Clock::now();
        if (renderer.data.empty() || renderer.data.size() % 3)
            throw std::runtime_error(std::string("Invalid geometry for ") + name);
        if (i < 0) continue;
        us[i] = std::chrono::duration<double, std::micro>(end - start).count();
        size_t count = renderer.data.size() / 3;
        total += count;
        peak = std::max(peak, count);
    }
    std::sort(us.begin(), us.end());
    std::printf("%s,%s,%.1f,%zu,%.2f,%.2f\n", name, mode, double(total) / steps, peak,
                us[steps/2], us[steps*95/100]);
}
}

int main(int argc, char **argv) {
    if (argc > 2) {
        std::fprintf(stderr, "Usage: posebench [asset-directory]\n");
        return 2;
    }
    const std::filesystem::path root(argc > 1 ? argv[1] : "assets");
    Renderer r;
    r.anatomy.read((root / "horrors.bin.gz").string());
    r.finds.read((root / "finds.bin.gz").string());
    if (!r.motions.load((root / "motions.bin.gz").string())) {
        std::fprintf(stderr,"Could not load the animation bank\n");
        return 1;
    }
    std::puts("model,pose,mean_triangles,peak_triangles,median_us,p95_us");
    const char *levels[] = {"near", "mid", "far"};
    Vec camera[] = {{0, 4}, {0, 20}, {0, 36}};
    Actor a{};
    a.faction = 2;
    a.hp = 255;
    a.yaw = pi;
    for (int i = 0; i < folio::forms; ++i) {
        a.look = uint8_t(i << 4);
        a.speed = gaitTable[i].chase;
        for (int lod = 0; lod < 3; ++lod)
            measure(r, i ? folio::formName[i] : "rasp", levels[lod], [&](int frame, float t) {
                a.stride = uint8_t(frame);
                r.hollow(a, t, camera[lod], nullptr);
            });
    }
    for (int id : {9, 10})
        measure(r, folio::stems[id], "near", [&](int, float t) { r.manifestation(id, 3, t); });
    for (int i = 0; i < visitorCount; ++i) {
        const auto &species = profile(Visitor(i));
        a.look = uint8_t(8 | (i << 4));
        for (int lod : {0, 2}) {
            a.speed = species.pace;
            a.animate(Gesture::Rest, 0);
            measure(r, folio::stems[species.folio], levels[lod], [&](int frame, float t) {
                a.stride = uint8_t(frame);
                r.visitor(a, t, camera[lod]);
            });
            a.speed = 0;
            measure(r, folio::stems[species.folio], lod ? "strike-far" : "strike", [&](int frame, float t) {
                a.animate(Gesture::Strike, frame / 63.f);
                r.visitor(a, t, camera[lod]);
            });
        }
    }
    constexpr int files[] = {3, 4, 21, 25, 5, 6, 7, 8};
    constexpr uint8_t looks[] = {7, 0, 16, 32, 5, 22, 36, 55};
    static_assert(std::size(files) == MotionBank::outfits && std::size(files) == std::size(looks));
    for (int i = 0; i < MotionBank::outfits; ++i) {
        a = {};
        a.hp = 100;
        a.yaw = pi;
        a.faction = !i ? 0 : i < 4 ? 1 : scavFaction;
        a.look = looks[i];
        a.speed = 3.8f;
        auto name = folio::stems[files[i]];
        for (int lod = 0; lod < 3; ++lod)
            measure(r, name, levels[lod], [&](int frame, float t) {
                a.stride = uint8_t(frame);
                r.human(a, t, camera[lod]);
            });
        measure(r, name, "skinned", [&](int, float t) {
            r.motions.append(r.data, a.costume(), Motion::Walk, t, 0, {});
        });
    }
}
