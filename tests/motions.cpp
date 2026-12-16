// Exercise the same CPU triangle streams as the character viewer and raid.
// No graphics context, window or hardware-dependent performance threshold.
#include "render.hpp"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <zlib.h>

using namespace dc;
namespace {
namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;
using Stream = vector<Vertex>;
using Bytes = vector<uint8_t>;
struct Outfit {
    const char *name;
    int file;
    uint8_t faction, look;
};
constexpr Outfit cast[] = {{"Lamplighter", 5, scavFaction, 5},
                           {"Mire-runner", 6, scavFaction, 22},
                           {"Switchback", 7, scavFaction, 36},
                           {"Linekeeper", 8, scavFaction, 55},
                           {"Courier", 3, 0, 7},
                           {"Warden", 4, 1, 0},
                           {"Constable", 18, 1, 16},
                           {"Marsh patrol", 22, 1, 32}};
constexpr const char *actions[] = {"Idle", "Walk", "Crouch", "Search"};
static_assert(std::size(cast) == MotionBank::outfits);
string context;
int frame = 0;

void check(bool condition, const char *what) {
    if (!condition)
        throw std::runtime_error(context + " sample " + std::to_string(frame) + " " + what);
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
float squared(V3 v) {
    return dot(v, v);
}
struct Range {
    float low = 100, high = -100;
    void add(float x) {
        low = std::min(low, x);
        high = std::max(high, x);
    }
    float width() const { return high - low; }
};
struct Shape {
    Range height;
    Range boots[2];
    float inverted = 0;
};

// Inspect two transverse cuts through both lower legs. Edge intersections
// measure thickness even if a distant model only has knee and ankle rings.
Shape inspect(const Stream &mesh, const Stream *reference, bool prone = false, bool walking = false) {
    check(!mesh.empty() && mesh.size() % 3 == 0, "incomplete triangle list");
    Shape shape;
    struct Cut {
        Range across, depth;
    } cuts[2][2];
    float area = 0, inverted = 0;
    for (size_t i = 0; i < mesh.size(); i += 3) {
        const auto *v = &mesh[i];
        V3 face = cross(sub(v[1].p, v[0].p), sub(v[2].p, v[0].p));
        float size = std::sqrt(squared(face));
        check(size > 1.e-8f, "collapsed triangle");
        if (reference) {
            // Signed area only applies to the consistently wound asset.
            // Tiny interior folds can turn through the smoothed normal.
            area += size;
            if (dot(face, v[0].n + v[1].n + v[2].n) < -.9f * size)
                inverted += size;
        }
        for (int j = 0; j < 3; ++j) {
            const auto &a = v[j], &b = v[(j + 1) % 3];
            check(squared(a.p) < 9 && squared(a.paint) < 9 && std::isfinite(squared(a.c)) &&
                      std::isfinite(a.material),
                  "invalid vertex");
            check(std::abs(squared(a.n) - 1) < .001f, "invalid normal");
            float edge = squared(sub(b.p, a.p));
            check(edge < 1.5f, "triangle spans a body length");
            if (reference) {
                check(edge < 16 * squared(sub(b.paint, a.paint)) + .000004f, "stretched skin edge");
                check(squared(sub(a.paint, (*reference)[i + j].paint)) == 0, "paint moved with skin");
            }

            shape.height.add(a.p.y);
            // Paint coordinates hold the unposed mesh in the motion bank.
            // For native crawling, exclude hands and loose cloth near the hips.
            if (reference ? a.paint.y < .03f : (!prone || a.p.z > 1.23f)) {
                int side = (reference ? a.paint.x : a.p.x) > 0;
                if (reference) {
                    check(side ? a.p.x > 0 : a.p.x < 0, "boot crossed the centre line");
                    if (!walking)
                        check(squared(sub(a.p, (*reference)[i + j].p)) < .005f * .005f,
                              "stationary boot slid");
                }
                shape.boots[side].add(a.p.y);
            }

            float start = prone ? a.p.z : a.p.y, end = prone ? b.p.z : b.p.y;
            for (int k = 0; k < 2; ++k) {
                float plane = prone ? 1.22f + k * .12f : .25f + k * .10f;
                if ((start < plane) == (end < plane))
                    continue;
                V3 p = a.p + sub(b.p, a.p) * ((plane - start) / (end - start));
                auto &cut = cuts[k][p.x > 0];
                cut.across.add(std::abs(p.x));
                cut.depth.add(prone ? p.y : p.z);
            }
        }
    }
    for (const auto &plane : cuts)
        for (const Cut &cut : plane)
            check(cut.across.width() > .09f && cut.across.high > .15f && cut.depth.width() > .09f,
                  "missing or pinched leg");
    if (reference) {
        shape.inverted = inverted / area;
        check(shape.inverted < .05f, "widespread face inversion");
    }
    float ground = reference ? .005f : .025f;
    check(shape.height.low > -ground && std::abs(std::min(shape.boots[0].low, shape.boots[1].low)) < ground,
          "lost ground contact");
    check(std::max(shape.boots[0].low, shape.boots[1].low) < .24f, "missing or floating boot");
    return shape;
}

void compare(const Stream &a, const Stream &b) {
    check(a.size() == b.size(), "animation changed topology");
    for (size_t i = 0; i < a.size(); ++i)
        check(squared(sub(a[i].p, b[i].p)) < 1.e-9f && squared(sub(a[i].n, b[i].n)) < 1.e-9f &&
                  squared(sub(a[i].paint, b[i].paint)) == 0,
              "motion wrap or paint drift");
}

void animate(MotionBank &bank, int id, Motion motion) {
    context = string(cast[id].name) + " " + actions[unsigned(motion)];
    frame = 0;
    float duration = MotionBank::duration(motion);
    int steps = MotionBank::frameCount[unsigned(motion)] * 2;
    check(std::abs(duration * 60 - steps) < .001f, "incorrect duration");
    Stream first, mesh;
    check(bank.append(first, id, motion, 0, 0, {}), "cannot sample first frame");
    mesh.reserve(first.size());
    Range height, lift[2];
    float flip = 0;
    Clock::duration cpu{};
    for (frame = 0; frame < steps; ++frame) {
        mesh.clear();
        auto start = Clock::now();
        bool ok = bank.append(mesh, id, motion, frame / 60.f, 0, {});
        cpu += Clock::now() - start;
        check(ok && mesh.size() == first.size(), "missing sample");
        Shape s = inspect(mesh, &first, false, motion == Motion::Walk);
        height.add(s.height.high);
        flip = std::max(flip, s.inverted);
        for (int side = 0; side < 2; ++side) {
            lift[side].add(s.boots[side].low);
            if (motion != Motion::Walk)
                check(std::abs(s.boots[side].low) < .005f, "stationary foot moved");
        }
    }
    if (motion == Motion::Walk)
        for (const Range &boot : lift)
            check(boot.width() > .05f && boot.width() < .2f, "boot does not swing");
    check(height.high > 1.6f && height.high < 2.5f, "unexpected standing height");
    if (motion == Motion::Idle)
        check(height.width() > .001f && height.width() < .1f, "idle clip frozen or unstable");
    if (motion == Motion::Crouch || motion == Motion::Search)
        check(height.width() > (motion == Motion::Crouch ? .35f : .15f) && height.low > .95f,
              "missing downward motion");

    // The last half-frame interpolates back into the first key.
    Stream last;
    check(bank.append(last, id, motion, (steps - 2) / 60.f, 0, {}) && last.size() == first.size(),
          "missing final key");
    for (size_t i = 0; i < mesh.size(); ++i)
        check(squared(sub(mesh[i].p, (first[i].p + last[i].p) * .5f)) < 1.e-9f, "loop seam");
    for (float t : {-1.f, duration}) {
        mesh.clear();
        check(bank.append(mesh, id, motion, t, 0, {}), "wrap failed");
        compare(first, mesh);
    }
    last.clear();
    mesh.clear();
    check(bank.append(last, id, motion, .25f, 0, {}) &&
              bank.append(mesh, id, motion, duration + .25f, 0, {}),
          "fractional wrap failed");
    compare(last, mesh);
    // Append a second actor into a nonempty scene. Rotate position and normal,
    // translate only position and keep the first actor intact.
    const V3 base{14, .2f, -3};
    check(bank.append(mesh, id, motion, 0, pi * .5f, base) && mesh.size() == 2 * first.size(),
          "batch append failed");
    auto turn = [](V3 v) -> V3 { return {v.z, v.y, -v.x}; };
    for (size_t i = 0; i < first.size(); ++i) {
        const auto &v = mesh[first.size() + i];
        check(squared(sub(mesh[i].p, last[i].p)) < 1.e-9f &&
                  squared(sub(v.p, turn(first[i].p) + base)) < 1.e-9f &&
                  squared(sub(v.n, turn(first[i].n))) < 1.e-9f,
              "actor transform mismatch");
    }
    std::cout << std::left << std::setw(24) << context << first.size() / 3 << " tris, " << std::fixed
              << std::setprecision(2) << duration << " s, "
              << std::chrono::duration<double, std::micro>(cpu).count() / steps << " us/pose, "
              << 100 * flip << "% peak inverted area\n";
}

void native() {
    Renderer r;
    for (const auto &outfit : cast)
        for (int lod : {2, 14, 36})
            for (int pose : {0, 1, 2}) {
                Actor a{};
                a.faction = outfit.faction;
                a.look = outfit.look;
                a.pose = pose;
                context = string(outfit.name) + " native " + std::to_string(lod) + "m stance " +
                          std::to_string(pose);
                for (frame = 0; frame <= 24; ++frame) {
                    a.speed = !frame ? 0.f : pose == 2 ? 1.1f : pose == 1 ? 2.f : frame < 12 ? 2.5f : 6.f;
                    r.data.clear();
                    r.human(a, frame / 16.f, {0, float(lod)});
                    auto s = inspect(r.data, nullptr, pose == 2);
                    check(s.height.high > a.eye() && s.height.high < a.eye() + .7f,
                          "invalid stance height");
                }
            }
}

// Corrupt individual DCM1 fields, recompressing each case with a valid CRC
// so that the loader has to reject the payload itself.
void loading(MotionBank &bank, const string &path) {
    context = "motion loader";
    struct Temp {
        string path = (fs::temp_directory_path() /
                       ("dead-current-motion-" + std::to_string(std::random_device{}()) + ".gz"))
                          .string();
        ~Temp() { std::remove(path.c_str()); }
    } tmp;
    Stream out;
    auto unavailable = [&] {
        check(!bank.available() && !bank.append(out, 0, Motion::Idle, 0, 0, {}) && out.empty(),
              "partial bank remained usable");
    };
    check(!bank.load(tmp.path), "accepted missing file");
    unavailable();
    check(bank.load(path) && bank.available(), "cannot load motion bank");
    constexpr float bad = std::numeric_limits<float>::quiet_NaN();
    check(MotionBank::outfit(-1) < 0 && MotionBank::duration(Motion(4)) == 0 &&
              !bank.append(out, -1, Motion::Idle, 0, 0, {}) &&
              !bank.append(out, MotionBank::outfits, Motion::Idle, 0, 0, {}) &&
              !bank.append(out, 0, Motion(4), 0, 0, {}) && !bank.append(out, 0, Motion::Idle, bad, 0, {}) &&
              !bank.append(out, 0, Motion::Idle, 0, bad, {}) && out.empty(),
          "invalid sample accepted");

    gzFile in = gzopen(path.c_str(), "rb");
    check(in != nullptr, "cannot read source");
    Bytes bytes(3 * 1024 * 1024);
    int n = gzread(in, bytes.data(), unsigned(bytes.size()));
    check(gzclose(in) == Z_OK && n > 0 && size_t(n) < bytes.size(), "invalid motion stream");
    bytes.resize(n);
    size_t counts = 4;
    for (int keys : MotionBank::frameCount)
        counts += 2 + keys * 26 * 12 * sizeof(int16_t);
    size_t vertex = counts + 4;
    size_t index = vertex + MotionBank::stride * (bytes.at(counts) + 256 * bytes.at(counts + 1));
    auto reject = [&](const char *name, size_t pos, Bytes replacement, bool truncate = false) {
        context = string("corrupt ") + name;
        auto test = bytes;
        check(pos <= test.size(), "bad test offset");
        test.resize(std::max(test.size(), pos + replacement.size()));
        std::copy(replacement.begin(), replacement.end(), test.begin() + pos);
        gzFile file = gzopen(tmp.path.c_str(), "wb1");
        check(file != nullptr, "cannot write fixture");
        int written = gzwrite(file, test.data(), unsigned(test.size()));
        check(gzclose(file) == Z_OK && written == int(test.size()), "short write");
        if (truncate)
            fs::resize_file(tmp.path, fs::file_size(tmp.path) - 12);
        check(!bank.load(tmp.path), "fixture accepted");
        unavailable();
    };
    reject("header", 0, {'X'});
    reject("key count", 4, {0, 0});
    reject("vertex count", counts, {255, 255});
    reject("index count", counts + 2, {2, 0});
    reject("normal", vertex + 6, {0, 0, 0});
    reject("material", vertex + 12, {2});
    reject("joint", vertex + 13, {26});
    reject("weights", vertex + 17, {0, 0, 0, 0});
    reject("index", index, {255, 255});
    reject("extra payload", bytes.size(), {0});
    reject("truncated gzip", 0, {}, true);
    context = "motion reload";
    check(bank.load(path), "cannot reload after malformed input");
}
} // namespace

int main(int argc, char **argv) {
    try {
        if (argc != 2)
            throw std::runtime_error("Expected path to motions.bin.gz");
        MotionBank bank;
        loading(bank, argv[1]);
        for (int i = 0; i < MotionBank::outfits; ++i) {
            check(MotionBank::outfit(cast[i].file) == i, "archive outfit mismatch");
            for (Motion m : {Motion::Idle, Motion::Walk, Motion::Crouch, Motion::Search})
                animate(bank, i, m);
        }
        native();
        std::cout << "Eight skins, four clips, three native stances and three detail levels passed\n";
    } catch (const std::exception &e) {
        std::cerr << "Motion test failed: " << e.what() << '\n';
        return 1;
    }
}
