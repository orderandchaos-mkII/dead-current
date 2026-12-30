// Standalone, fully decoupled Dead Current Map Previewer ("Play-In-Editor").
// Zero Game/App/AI/Audio/HUD/Menu dependencies — links ONLY SDL3 + OpenGL + zlib.
// Renders the exact Dead Current shader pipeline (`scene.vert`, `paint.glsl`, `scene.frag`, `tape.frag`)
// with live hot-reload from World Studio (`kestrel2.live.bin`, `kestrel2.layout.bin`, `kestrel2.rev`, `kestrel2.teleport`).

#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl3.h>
#else
#include <GL/gl.h>
#endif
#include <SDL3/SDL.h>
#include <zlib.h>
#include "../src/studio-bundle.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {

using std::array;
using std::clamp;
using std::string;
using std::vector;

constexpr float kPi = 3.14159265f;
constexpr int kHalf = 512;
constexpr int kUnits = 64;
constexpr int kLocalUnits = 512;
constexpr int kSurface = 2048;
constexpr int kHeightSide = 513;
constexpr int kMaxBatches = 4096;
constexpr int kFogHorizon = 82;
constexpr int kFogShoulder = 56;
constexpr int kFogDraw = 87;
constexpr int kTreeFade = kFogDraw + 64, kTreeEnd = kTreeFade + 36; // district-fog.hpp
constexpr int kShadowUnit = 11;

struct Vec2 {
    float x = 0, z = 0;
    Vec2 operator+(Vec2 o) const { return {x + o.x, z + o.z}; }
    Vec2 operator-(Vec2 o) const { return {x - o.x, z - o.z}; }
    Vec2 operator*(float s) const { return {x * s, z * s}; }
};
struct Vec3 {
    float x = 0, y = 0, z = 0;
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
};

static bool savePngRgb(const string &path, int w, int h, const uint8_t *rgbTopDown) {
    if (w <= 0 || h <= 0 || !rgbTopDown) return false;
    vector<uint8_t> raw(size_t(h) * (1 + size_t(w) * 3));
    for (int y = 0; y < h; ++y) {
        size_t dst = size_t(y) * (1 + size_t(w) * 3);
        raw[dst] = 0; // PNG filter: None
        std::memcpy(&raw[dst + 1], rgbTopDown + size_t(y) * size_t(w) * 3, size_t(w) * 3);
    }
    uLongf compBound = compressBound(uLong(raw.size()));
    vector<uint8_t> zdata(compBound);
    if (compress2(zdata.data(), &compBound, raw.data(), uLong(raw.size()), 6) != Z_OK) return false;
    zdata.resize(compBound);

    vector<uint8_t> out;
    out.reserve(zdata.size() + 128);
    const uint8_t sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    out.insert(out.end(), sig, sig + 8);

    auto pushBe32 = [&](uint32_t v) {
        out.push_back(uint8_t((v >> 24) & 0xFF));
        out.push_back(uint8_t((v >> 16) & 0xFF));
        out.push_back(uint8_t((v >> 8) & 0xFF));
        out.push_back(uint8_t(v & 0xFF));
    };
    auto pushChunk = [&](const char type[4], const uint8_t *data, size_t len) {
        pushBe32(uint32_t(len));
        size_t start = out.size();
        out.insert(out.end(), type, type + 4);
        if (len > 0) out.insert(out.end(), data, data + len);
        uLong c = crc32(0L, Z_NULL, 0);
        c = crc32(c, out.data() + start, uInt(4 + len));
        pushBe32(uint32_t(c));
    };

    uint8_t ihdr[13] = {
        uint8_t((w >> 24) & 0xFF), uint8_t((w >> 16) & 0xFF), uint8_t((w >> 8) & 0xFF), uint8_t(w & 0xFF),
        uint8_t((h >> 24) & 0xFF), uint8_t((h >> 16) & 0xFF), uint8_t((h >> 8) & 0xFF), uint8_t(h & 0xFF),
        8, 2, 0, 0, 0 // 8-bit RGB
    };
    pushChunk("IHDR", ihdr, 13);
    pushChunk("IDAT", zdata.data(), zdata.size());
    pushChunk("IEND", nullptr, 0);

    std::ofstream f(path, std::ios::binary);
    if (!f) return false;
    f.write(reinterpret_cast<const char *>(out.data()), std::streamsize(out.size()));
    return bool(f);
}

static string makeScreenshotPath(const string &dir, const string &mapName) {
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::create_directories(dir, ec);
    string slug;
    for (char c : mapName) {
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) slug.push_back(char(std::tolower(c)));
        else if (c == ' ' || c == '-' || c == '_') slug.push_back('-');
    }
    if (slug.empty()) slug = "preview";
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() % 1000;
    std::tm tmBuf{};
    localtime_r(&t, &tmBuf);
    char stamp[64];
    std::snprintf(stamp, sizeof(stamp), "%04d%02d%02d_%02d%02d%02d_%03lld",
                  tmBuf.tm_year + 1900, tmBuf.tm_mon + 1, tmBuf.tm_mday,
                  tmBuf.tm_hour, tmBuf.tm_min, tmBuf.tm_sec, static_cast<long long>(ms));
    return (fs::path(dir) / (slug + "_" + stamp + ".png")).string();
}

static void copyPngToClipboardAsync(const string &absPath) {
#ifdef __APPLE__
    std::thread([absPath]() {
        string escaped;
        for (char c : absPath) {
            if (c == '\\' || c == '"') escaped.push_back('\\');
            escaped.push_back(c);
        }
        string cmd = "osascript -e 'set the clipboard to (read (POSIX file \"" + escaped +
                     "\") as «class PNGf»)' >/dev/null 2>&1";
        (void)std::system(cmd.c_str());
    }).detach();
#else
    (void)absPath;
#endif
}
inline float dist2(Vec2 a, Vec2 b) { return std::hypot(a.x - b.x, a.z - b.z); }

struct StreamVert {
    Vec3 p, col, norm;
    float mat;
    Vec3 paint;
};
struct Batch {
    float start, count, x, z, r, level;
};
struct CollBlock {
    float x, z, w, d, h, y;
    int32_t sheet;
};
struct RoofBox {
    float x, z, w, d, s, c;
};
struct Lamp {
    float x, z, y;
    int32_t tint;
};

struct PreviewMap {
    vector<int16_t> heights;
    vector<CollBlock> solids;
    vector<RoofBox> roofs;
    vector<Lamp> lamps;
    vector<Vec2> spawns;
    Vec2 showroomPos{}, showroomFacing{};
    bool hasShowroom = false;

    // 8m spatial grid for instant collision checks
    static constexpr int kGridSide = kHalf / 4; // 128
    array<vector<const CollBlock *>, kGridSide * kGridSide> grid;

    static int cellOf(float v) { return clamp(int((v + kHalf) * 0.125f), 0, kGridSide - 1); }

    void rebuildGrid() {
        for (auto &c : grid) c.clear();
        for (const auto &b : solids) {
            // Mirror the game's ground-level walking clearance. A raised
            // freight bed blocks a walk. A header above eye level needn't.
            if (b.sheet != -2 && b.y != 0.f && (b.y >= 1.88f || b.y+b.h <= 0.f)) continue;
            int x0 = cellOf(b.x - b.w * 0.5f - 1.f), x1 = cellOf(b.x + b.w * 0.5f + 1.f);
            int z0 = cellOf(b.z - b.d * 0.5f - 1.f), z1 = cellOf(b.z + b.d * 0.5f + 1.f);
            for (int j = z0; j <= z1; ++j)
                for (int i = x0; i <= x1; ++i)
                    grid[i + kGridSide * j].push_back(&b);
        }
    }

    float elevation(Vec2 p) const {
        if (heights.size() != size_t(kHeightSide * kHeightSide)) return 0.f;
        constexpr int last = kHeightSide - 1;
        float u = clamp((p.x + last) * 0.5f, 0.f, float(last));
        float v = clamp((p.z + last) * 0.5f, 0.f, float(last));
        int i = std::min(int(u), last - 1), j = std::min(int(v), last - 1);
        float dx = u - i, dz = v - j;
        const int16_t *cell = &heights[j * kHeightSide + i];
        int a = cell[0], d = cell[kHeightSide + 1];
        if (dx >= dz) {
            int b = cell[1];
            return (a + (b - a) * dx + (d - b) * dz) * (1.f / 256.f);
        }
        int c = cell[kHeightSide];
        return (a + (d - c) * dx + (c - a) * dz) * (1.f / 256.f);
    }

    bool blocked(Vec2 p, float r = 0.36f) const {
        if (std::abs(p.x) > 208.f || std::abs(p.z) > 379.f) return true;
        const auto &cell = grid[cellOf(p.x) + kGridSide * cellOf(p.z)];
        for (const auto *b : cell) {
            if (std::abs(p.x - b->x) < b->w * 0.5f + r && std::abs(p.z - b->z) < b->d * 0.5f + r)
                return true;
        }
        return false;
    }

    void move(Vec2 &p, Vec2 delta) const {
        if (!blocked({p.x + delta.x, p.z})) p.x += delta.x;
        if (!blocked({p.x, p.z + delta.z})) p.z += delta.z;
    }

    Vec2 nearestClear(Vec2 target, float maxRad = 16.f) const {
        if (!blocked(target, 0.42f)) return target;
        constexpr float step = 0.45f;
        int rings = int(maxRad / step);
        for (int r = 1; r <= rings; ++r) {
            float rad = r * step;
            int steps = std::max(12, r * 12);
            for (int k = 0; k < steps; ++k) {
                float ang = k * (2.f * kPi / steps);
                Vec2 cand{target.x + std::cos(ang) * rad, target.z + std::sin(ang) * rad};
                if (!blocked(cand, 0.42f)) return cand;
            }
        }
        return spawns.empty() ? target : spawns.front();
    }

    bool sheltered(Vec2 p) const {
        for (const auto &b : roofs) {
            float dx = p.x - b.x, dz = p.z - b.z;
            if (std::abs(dx * b.s - dz * b.c) < b.w * 0.5f &&
                std::abs(dx * b.c + dz * b.s) < b.d * 0.5f)
                return true;
        }
        return false;
    }
};

struct BinReader {
    const uint8_t *data = nullptr;
    size_t size = 0, pos = 0;
    bool ok = true;
    bool need(size_t n) {
        if (!ok || pos + n > size) { ok = false; return false; }
        return true;
    }
    template <class T> T read() {
        T v{};
        if (need(sizeof(T))) { std::memcpy(&v, data + pos, sizeof(T)); pos += sizeof(T); }
        return v;
    }
    uint32_t u32() { return read<uint32_t>(); }
    int32_t i32() { return read<int32_t>(); }
    float f32() { return read<float>(); }
    void skip(size_t n) { if (need(n)) pos += n; }
};

bool loadDclyLayout(const vector<uint8_t> &buf, PreviewMap &out) {
    if (buf.size()<16)return false;
    BinReader rd{buf.data(), buf.size(), 0, true};
    char magic[4]{};
    for (char &ch : magic) ch = char(rd.read<uint8_t>());
    uint32_t ver = rd.u32();
    if (!rd.ok || std::memcmp(magic, "DCLY", 4) != 0 || ver < 1 || ver > 5) return false;

    PreviewMap tmp;
    constexpr size_t hcount = size_t(kHeightSide) * size_t(kHeightSide);
    tmp.heights.resize(hcount);
    if (!rd.need(hcount * sizeof(int16_t))) return false;
    std::memcpy(tmp.heights.data(), rd.data + rd.pos, hcount * sizeof(int16_t));
    rd.pos += hcount * sizeof(int16_t);

    // String table (skip)
    uint32_t strCount = rd.u32();
    if (!rd.ok || strCount > 200000) return false;
    for (uint32_t i = 0; i < strCount && rd.ok; ++i) {
        uint32_t sl = rd.u32();
        rd.skip(sl);
    }

    auto readBlocks = [&](bool keepSolid) {
        uint32_t n = rd.u32();
        // Angled walls are sliced into short axis-aligned solids in the
        // shared pack. Apply the same size and byte limits as live reload.
        if (!rd.ok || n > 512000 || !rd.need(size_t(n)*28)) { rd.ok = false; return; }
        for (uint32_t i = 0; i < n && rd.ok; ++i) {
            CollBlock b{rd.f32(), rd.f32(), rd.f32(), rd.f32(), rd.f32(), rd.f32(), rd.i32()};
            if (keepSolid) tmp.solids.push_back(b);
        }
    };
    readBlocks(true);  // blocks
    readBlocks(true);  // trunks
    readBlocks(false); // bushes

    // cover (roofs)
    {
        uint32_t n = rd.u32();
        if (!rd.ok || n > 50000) return false;
        tmp.roofs.resize(n);
        for (uint32_t i = 0; i < n && rd.ok; ++i)
            tmp.roofs[i] = {rd.f32(), rd.f32(), rd.f32(), rd.f32(), rd.f32(), rd.f32()};
    }
    auto skipVec2s = [&]() {
        uint32_t n = rd.u32();
        if (!rd.ok || n > 200000) { rd.ok = false; return; }
        rd.skip(size_t(n) * 8);
    };
    auto skipEdges = [&]() {
        uint32_t n = rd.u32();
        if (!rd.ok || n > 200000) { rd.ok = false; return; }
        rd.skip(size_t(n) * 16);
    };
    skipVec2s(); // aisles
    { uint32_t n = rd.u32(); rd.skip(size_t(n) * 24); } // rooms
    { uint32_t n = rd.u32(); rd.skip(size_t(n) * 20); } // doors
    // spawns
    {
        uint32_t n = rd.u32();
        if (!rd.ok || n > 256) return false;
        tmp.spawns.resize(n);
        for (uint32_t i = 0; i < n && rd.ok; ++i) tmp.spawns[i] = {rd.f32(), rd.f32()};
    }
    skipVec2s(); // approaches
    skipVec2s(); // homes
    skipVec2s(); // nests
    skipVec2s(); // rivals
    skipVec2s(); // visits
    skipEdges(); // watches
    { uint32_t n = rd.u32(); rd.skip(size_t(n) * 24); } // exits
    // lamps
    {
        uint32_t n = rd.u32();
        if (!rd.ok || n > 50000) return false;
        tmp.lamps.resize(n);
        for (uint32_t i = 0; i < n && rd.ok; ++i)
            tmp.lamps[i] = {rd.f32(), rd.f32(), rd.f32(), rd.i32()};
    }
    { uint32_t n = rd.u32(); rd.skip(size_t(n) * 40); } // sites
    { uint32_t n = rd.u32(); rd.skip(size_t(n) * 24); } // pathSegments
    rd.skip(6 * 8 + 6 * 4 + 12 * 8);                    // crossings + widths + posts
    { uint32_t n = rd.u32(); rd.skip(size_t(n) * 32); } // cameras
    { uint32_t n = rd.u32(); rd.skip(size_t(n) * 24); } // views
    skipEdges();                                         // perimeter
    skipEdges();                                         // routes
    { uint32_t n = rd.u32(); rd.skip(size_t(n) * 24); } // thresholds
    const uint32_t interiors = rd.u32();
    if (!rd.ok || interiors > 200000) return false;
    for (uint32_t i=0; i<interiors && rd.ok; ++i) {
        rd.skip(44);
        if (ver >= 3) {
            const uint32_t slabs = rd.u32();
            if (slabs > 8192) return false;
            rd.skip(size_t(slabs)*16);
        }
    }
    skipVec2s();                                         // workplaces
    for (int f = 0; f < 5; ++f) {                        // phones, mounts, pilots, breakers, lifts
        uint32_t n = rd.u32();
        rd.skip(size_t(n) * 20);
    }
    // receivers (Venn CRT showroom)
    {
        uint32_t n = rd.u32();
        if (n > 20000) return false;
        if (rd.ok && n > 0) {
            tmp.showroomPos = {rd.f32(), rd.f32()};
            tmp.showroomFacing = {rd.f32(), rd.f32()};
            rd.f32();
            tmp.hasShowroom = true;
            if (n > 1) rd.skip(size_t(n - 1) * 20);
        }
    }
    if (ver >= 2) {
        uint32_t count = rd.u32();
        if (count > 50000) return false;
        rd.skip(size_t(count)*14);
    }
    // Hot reload only swaps a complete bundle. Walking and flying need
    // the solids above, but also check the variable-length floor records
    // so a truncated export never replaces the previous collision grid.
    auto tag = [&](const char *name) {
        if (!rd.ok || rd.size-rd.pos < 4 || std::memcmp(rd.data+rd.pos,name,4)) return false;
        rd.skip(4);
        return true;
    };
    if (ver >= 4) {
        const uint32_t stairs=rd.u32();
        if (stairs > 8192) return false;
        rd.skip(size_t(stairs)*28);
        // Preview movement follows the solid treads. Skip the simulation's
        // per-flight routes but validate all lengths before swapping maps.
        if (tag("STEP")) {
            const uint32_t plans=rd.u32();
            if (!rd.ok || plans>stairs) return false;
            vector<bool> seen(stairs,false);
            for (uint32_t i=0;i<plans;++i) {
                const uint32_t index=rd.u32();
                const float landing=rd.f32();
                const uint32_t runs=rd.u32();
                if (!rd.ok || index>=stairs || seen[index] || !(landing>=1 && landing<=6)
                    || runs<1 || runs>16) return false;
                seen[index]=true;
                rd.skip(size_t(runs)*28);
                const uint32_t edges=rd.u32();
                if (!rd.ok || edges<2 || edges>64) return false;
                rd.skip(size_t(edges)*17);
            }
        }
        if (tag("SLMP")) {
            const uint32_t count=rd.u32();
            if (count > tmp.lamps.size()) return false;
            rd.skip(size_t(count)*4);
        }
        if (tag("BEAM")) {
            const uint32_t count=rd.u32();
            if (count > tmp.lamps.size()) return false;
            rd.skip(size_t(count)*9);
        }
        if (tag("FLRS")) {
            if (rd.u32()!=stairs) return false;
            rd.skip(stairs);
            if (rd.u32()!=interiors) return false;
            for (uint32_t i=0; i<interiors && rd.ok; ++i) {
                const uint32_t columns=rd.u32(), cells=rd.u32();
                if (!columns || !cells || cells>65536 || cells%columns) return false;
                rd.skip(cells);
                if (ver >= 5) {
                    rd.skip(4); // storey height
                    const uint32_t upper=rd.u32();
                    if (upper>30*cells || upper%cells) return false;
                    rd.skip(upper);
                }
            }
        }
        if (ver >= 5) {
            if (!tag("PANE")) return false;
            const uint32_t panes=rd.u32();
            rd.skip(size_t(panes)*28);
            if (rd.pos!=rd.size) return false;
        }
    }
    if (!rd.ok) return false;
    tmp.rebuildGrid();
    out = std::move(tmp);
    return true;
}

bool readRev(const string &path, uint64_t &revOut, string &mapOut) {
    std::ifstream in(path);
    if (!in) return false;
    string line;
    if (!std::getline(in, line)) return false;
    unsigned long long rev = 0;
    if (std::sscanf(line.c_str(), "rev=%llu", &rev) != 1 || rev == 0) return false;
    revOut = uint64_t(rev);
    auto mp = line.find("map=");
    mapOut = mp != string::npos ? line.substr(mp + 4) : "Kestrel II";
    while (!mapOut.empty() && (mapOut.back() == '\r' || mapOut.back() == '\n' || mapOut.back() == ' '))
        mapOut.pop_back();
    return true;
}

bool readTeleport(const string &path, uint64_t &revOut, Vec2 &posOut, float &yawOut, float &pitchOut) {
    std::ifstream in(path);
    if (!in) return false;
    string line;
    if (!std::getline(in, line)) return false;
    unsigned long long rev = 0;
    float x = 0, z = 0, yaw = 0, pitch = 0;
    if (std::sscanf(line.c_str(), "rev=%llu x=%f z=%f yaw=%f pitch=%f", &rev, &x, &z, &yaw, &pitch) != 5 || rev == 0)
        return false;
    revOut = uint64_t(rev);
    posOut = {x, z};
    yawOut = yaw;
    pitchOut = pitch;
    return true;
}

string readTextFile(const string &path) {
    std::ifstream f(path);
    if (!f) throw std::runtime_error("Missing " + path);
    return string(std::istreambuf_iterator<char>(f), {});
}

GLuint compileProgram(const string &vert, const string &frag) {
    constexpr const char *prefix = "#version 330 core\n";
    GLuint prog = glCreateProgram();
    char log[4096];
    GLint ok = 0;
    for (int i = 0; i < 2; ++i) {
        GLuint sh = glCreateShader(i ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER);
        string src = string(prefix) + (i ? frag : vert);
        const char *cstr = src.c_str();
        glShaderSource(sh, 1, &cstr, nullptr);
        glCompileShader(sh);
        glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            glGetShaderInfoLog(sh, sizeof(log), nullptr, log);
            throw std::runtime_error(string(i ? "Frag shader: " : "Vert shader: ") + log);
        }
        glAttachShader(prog, sh);
        glDeleteShader(sh);
    }
    glLinkProgram(prog);
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        glGetProgramInfoLog(prog, sizeof(log), nullptr, log);
        throw std::runtime_error(string("Link shader: ") + log);
    }
    return prog;
}

struct MapRenderer {
    string assetDir;
    GLuint program = 0, film = 0, vao = 0, mesh = 0, stream = 0;
    GLuint fbo = 0, frame = 0, depth = 0, dummyShadow = 0;
    GLuint noiseTex = 0, shadeTex = 0, brushTex = 0, printTex = 0, wallTex = 0, basinTex = 0, dummyArray = 0, dummy2D = 0;
    int width = 0, height = 0;
    vector<Batch> batches;
    vector<StreamVert> streamData;
    array<Vec3, 850> rainDrops{};

    struct {
        GLint eye, rot, cant, res, lens, time, mode, flash, torch, flare, lights;
        GLint coordScale, coordOrigin, night, vision, portable, cones, interior;
        GLint aperture, fall, shaftHue, lodgeLive, showroom;
        GLint rainfall, floorScar, ruptureRoots, riftRoots, tubeLevels, cableArc;
        GLint fogClock, fogCount, fogVolumes, blackoutField;
        GLint filmSettings, filmNight, filmWound, printStyle;
    } u{};

    void init(const string &dir) {
        assetDir = dir;
        film = compileProgram(R"(
            out vec2 coord;
            void main(){
                coord=vec2(gl_VertexID==1?2.:0.,gl_VertexID==2?2.:0.);
                gl_Position=vec4(coord*2.-1.,0.,1.);
            })", readTextFile(dir + "tape.frag"));
        glUseProgram(film);
        u.filmSettings = glGetUniformLocation(film, "settings");
        u.filmNight = glGetUniformLocation(film, "blackout");
        u.filmWound = glGetUniformLocation(film, "wound");
        u.printStyle = glGetUniformLocation(film, "printStyle");
        glUniform1i(glGetUniformLocation(film, "scene"), 0);
        glUniform1i(glGetUniformLocation(film, "dust"), 1);
        // This preview keeps depth in a renderbuffer. Leave the sampled
        // depth, local mist and visor paths off and bind neutral 2D inputs.
        glUniform1f(glGetUniformLocation(film, "focalLength"), 0.f);
        glUniform1i(glGetUniformLocation(film, "detailTier"), 0);
        glUniform1i(glGetUniformLocation(film, "sceneDepth"), 9);
        glUniform1i(glGetUniformLocation(film, "bank"), 9);
        glUniform1i(glGetUniformLocation(film, "wetFilm"), 9);
        glUniform1i(glGetUniformLocation(film, "shaftDepth"), kShadowUnit);

        string defs = "#define GROUND_SPAN " + std::to_string(2 * kHalf) + ".0\n"
                      "#define DISTRICT_TRIAL\n"
                      "#define FOG_REACH " + std::to_string(kFogHorizon) + ".0\n"
                      "#define FOG_SHOULDER " + std::to_string(kFogShoulder) + ".0\n"
                      "#define TREE_FADE " + std::to_string(kTreeFade) + ".0\n"
                      "#define TREE_END " + std::to_string(kTreeEnd) + ".0\n";
        program = compileProgram(readTextFile(dir + "scene.vert"),
                                 defs + readTextFile(dir + "paint.glsl") + "\n" + readTextFile(dir + "scene.frag"));
        glUseProgram(program);
        auto loc = [&](const char *k) { return glGetUniformLocation(program, k); };
        glUniform1i(loc("detailTier"), 0);
        glUniform4f(loc("castLamp"), 0, 0, 0, -1);
        glUniform4f(loc("windFront"), 0, 0, 0, 1); // nonzero width for the stationary sky
        u.eye = loc("eye"); u.rot = loc("rot"); u.cant = loc("cant"); u.res = loc("res");
        u.lens = loc("lens"); u.time = loc("time"); u.mode = loc("mode"); u.flash = loc("flash");
        u.torch = loc("torch"); u.flare = loc("flare"); u.lights = loc("lights");
        u.coordScale = loc("coordScale"); u.coordOrigin = loc("coordOrigin"); u.night = loc("night");
        u.vision = loc("vision"); u.portable = loc("portable"); u.cones = loc("cones");
        u.interior = loc("interior"); u.aperture = loc("aperture"); u.fall = loc("fall");
        u.shaftHue = loc("shaftHue"); u.lodgeLive = loc("lodgeLive"); u.showroom = loc("showroom");
        u.rainfall = loc("rainfall"); u.floorScar = loc("floorScar");
        u.ruptureRoots = loc("ruptureRoots"); u.riftRoots = loc("riftRoots");
        u.tubeLevels = loc("tubeLevels[0]"); u.cableArc = loc("cableArc");
        u.fogClock = loc("fogClock"); u.fogCount = loc("fogCount");
        u.fogVolumes = loc("fogVolumes"); u.blackoutField = loc("blackoutField");

        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        glGenBuffers(1, &mesh);
        glGenBuffers(1, &stream);

        // 128x128 fog/grain noise texture (exact same seed 1986 as Dead Current!)
        std::mt19937 rng(1986);
        array<uint8_t, 128 * 128> noise{};
        for (auto &k : noise) k = uint8_t(rng());
        for (auto &d : rainDrops)
            d = {float(rng() % 2600) / 100.f, float(rng() % 1100) / 100.f, float(rng() % 2600) / 100.f};

        glGenTextures(1, &noiseTex);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, noiseTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 128, 128, 0, GL_RED, GL_UNSIGNED_BYTE, noise.data());
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);

        glGenTextures(1, &shadeTex);
        glUniform1i(loc("shade"), 1);

        // Brush pigment texture (unit 2)
        glGenTextures(1, &brushTex);
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, brushTex);
        glUniform1i(loc("bristles"), 2);
        {
            vector<uint8_t> masks(512 * 512 * 4, 128);
            if (auto f = gzopen((dir + "brush.bin.gz").c_str(), "rb")) {
                gzread(f, masks.data(), int(masks.size()));
                gzclose(f);
            }
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 512, 512, 0, GL_RGBA, GL_UNSIGNED_BYTE, masks.data());
            glGenerateMipmap(GL_TEXTURE_2D);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        }

        // Prints atlas (unit 3)
        glGenTextures(1, &printTex);
        glActiveTexture(GL_TEXTURE3);
        glBindTexture(GL_TEXTURE_2D_ARRAY, printTex);
        glUniform1i(loc("prints"), 3);
        {
            vector<uint8_t> px(256 * 256 * 24 * 3, 128);
            if (auto f = gzopen((dir + "prints.bin.gz").c_str(), "rb")) {
                gzread(f, px.data(), int(px.size()));
                gzclose(f);
            }
            glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGB8, 256, 256, 24, 0, GL_RGB, GL_UNSIGNED_BYTE, px.data());
            glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
            glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        }

        // Valid tiny placeholders for unused scene and film inputs.
        glGenTextures(1, &dummy2D);
        glActiveTexture(GL_TEXTURE4);
        glBindTexture(GL_TEXTURE_2D, dummy2D);
        uint8_t zero4[4]{0, 0, 0, 0};
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, zero4);
        glUniform1i(loc("lodgeSignal"), 4);

        glGenTextures(1, &dummyArray);
        glActiveTexture(GL_TEXTURE5);
        glBindTexture(GL_TEXTURE_2D_ARRAY, dummyArray);
        glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, 1, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, zero4);
        glUniform1i(loc("lootPaint"), 5);
        glUniform1i(loc("scraps"), 5);
        glActiveTexture(GL_TEXTURE6);
        glBindTexture(GL_TEXTURE_2D_ARRAY, dummyArray);
        glUniform1i(loc("spatter"), 6);

        // Wall ink texture array (unit 7) — exact Dead Current brick/concrete/metal relief!
        glGenTextures(1, &wallTex);
        glActiveTexture(GL_TEXTURE7);
        glBindTexture(GL_TEXTURE_2D_ARRAY, wallTex);
        glUniform1i(loc("wallInk"), 7);
        glUniform1i(loc("floorFinish"), 7); // The map preview uses the base finishes.
        {
            constexpr int edge = 384, layers = 20;
            vector<uint8_t> px(edge * edge * layers * 3, 180);
            if (auto f = gzopen((dir + "walls.bin.gz").c_str(), "rb")) {
                gzread(f, px.data(), edge * edge * 3 * 8);
                gzclose(f);
            }
            if (auto f = gzopen((dir + "interiors.bin.gz").c_str(), "rb")) {
                gzread(f, px.data() + edge * edge * 3 * 8, edge * edge * 3 * 12);
                gzclose(f);
            }
            glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGB8, edge, edge, layers, 0, GL_RGB, GL_UNSIGNED_BYTE, px.data());
            glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
            glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        }

        // Puddle basin map (unit 8): subtle damp road sheen mask
        glGenTextures(1, &basinTex);
        glActiveTexture(GL_TEXTURE8);
        glBindTexture(GL_TEXTURE_2D, basinTex);
        glUniform1i(loc("basins"), 8);
        {
            vector<uint8_t> puddles(256 * 256);
            std::mt19937 prng(4242);
            for (auto &v : puddles) v = uint8_t(prng() % 110);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 256, 256, 0, GL_RED, GL_UNSIGNED_BYTE, puddles.data());
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        }

        glActiveTexture(GL_TEXTURE9);
        glBindTexture(GL_TEXTURE_2D, dummy2D);
        // A shadow sampler cannot alias a regular sampler even if no
        // shadows are drawn. Both programs share this fully lit texel.
        glGenTextures(1, &dummyShadow);
        glActiveTexture(GL_TEXTURE0 + kShadowUnit);
        glBindTexture(GL_TEXTURE_2D, dummyShadow);
        const uint16_t farDepth = 65535;
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT16, 1, 1, 0,
                     GL_DEPTH_COMPONENT, GL_UNSIGNED_SHORT, &farDepth);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
        glUniform1i(loc("casterDepth"), kShadowUnit);

        // Set healthy tube levels (1.0) once
        array<float, 128> healthy{};
        healthy.fill(1.f);
        if (u.tubeLevels >= 0) glUniform4fv(u.tubeLevels, 32, healthy.data());
        if (u.cableArc >= 0) glUniform4f(u.cableArc, 0, 0, 0, 0);
        if (u.blackoutField >= 0) glUniform4f(u.blackoutField, 0, 0, 0, 0);
        if (u.fogCount >= 0) glUniform1i(u.fogCount, 0);
        if (u.lodgeLive >= 0) glUniform4f(u.lodgeLive, 0, 0, 0, 0);
        if (u.aperture >= 0) glUniform4f(u.aperture, 0, 0, 0, 0);
        if (u.floorScar >= 0) glUniform4f(u.floorScar, 0, 0, 0, 0);
        if (u.ruptureRoots >= 0) glUniform4f(u.ruptureRoots, 0, 0, 0, 0);
        if (u.riftRoots >= 0) glUniform4f(u.riftRoots, 0, 0, 0, 0);

        glActiveTexture(GL_TEXTURE0);
        glGenFramebuffers(1, &fbo);
        glGenTextures(1, &frame);
        glGenRenderbuffers(1, &depth);
        streamData.reserve(16384);
    }

    bool loadMesh(const string &dir, FILE *live) {
        if(live)std::rewind(live);
        auto f=live ? nullptr : gzopen((dir+"kestrel2.bin.gz").c_str(),"rb");
        if(!live && !f)return false;
        auto read=[&](void *dst,int n){
            return live ? int(std::fread(dst,1,n,live)) : gzread(f,dst,n);
        };
        auto finish=[&](){if(f)gzclose(f);};

        float header[2]{};
        if (read(header, 8) != 8 || !(header[0] > 0 && header[0] <= kMaxBatches && header[1] > 0 && header[1] < 20000000)) {
            finish();
            return false;
        }
        vector<Batch> newBatches(static_cast<size_t>(header[0]));
        int bbytes = int(newBatches.size() * sizeof(Batch));
        if (read(newBatches.data(), bbytes) != bbytes) { finish(); return false; }

        size_t count = size_t(header[1]);
        glBindBuffer(GL_ARRAY_BUFFER, mesh);
        glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(count * 16), nullptr, GL_STATIC_DRAW);
        constexpr size_t chunk = 65536 * 3;
        vector<uint8_t> tmp;
        for (size_t first = 0; first < count; first += chunk) {
            size_t n = std::min(chunk, count - first);
            tmp.resize(n * 16);
            if (read(tmp.data(), int(tmp.size())) != int(tmp.size())) { finish(); return false; }
            glBufferSubData(GL_ARRAY_BUFFER, GLintptr(first * 16), GLsizeiptr(tmp.size()), tmp.data());
        }

        vector<uint8_t> shade(kSurface * kSurface * 4);
        if (read(shade.data(), int(shade.size())) != int(shade.size())) { finish(); return false; }
        finish();

        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, shadeTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, kSurface, kSurface, 0, GL_RGBA, GL_UNSIGNED_BYTE, shade.data());
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glActiveTexture(GL_TEXTURE0);
        batches = std::move(newBatches);
        return true;
    }

    void resize(int w, int h) {
        if (width == w && height == h) return;
        width = w;
        height = h;
        glBindTexture(GL_TEXTURE_2D, frame);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 5);
        glBindRenderbuffer(GL_RENDERBUFFER, depth);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, w, h);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, frame, 0);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);
    }

    void bindBuf(GLuint id) {
        glBindBuffer(GL_ARRAY_BUFFER, id);
        glUniform1f(u.coordScale, id == mesh ? 1.f / kUnits : 1.f);
        glUniform3f(u.coordOrigin, 0.f, 0.f, 0.f);
        for (int i = 0; i < 5; ++i) glEnableVertexAttribArray(i);
        if (id == mesh) {
            glVertexAttribPointer(0, 3, GL_SHORT, GL_FALSE, 16, nullptr);
            glVertexAttribPointer(1, 3, GL_UNSIGNED_BYTE, GL_TRUE, 16, reinterpret_cast<void *>(6));
            glVertexAttribPointer(2, 3, GL_BYTE, GL_TRUE, 16, reinterpret_cast<void *>(9));
            glVertexAttribPointer(3, 1, GL_UNSIGNED_BYTE, GL_FALSE, 16, reinterpret_cast<void *>(12));
            glVertexAttribPointer(4, 3, GL_UNSIGNED_BYTE, GL_FALSE, 16, reinterpret_cast<void *>(13));
        } else {
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(StreamVert), reinterpret_cast<void *>(offsetof(StreamVert, p)));
            glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(StreamVert), reinterpret_cast<void *>(offsetof(StreamVert, col)));
            glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(StreamVert), reinterpret_cast<void *>(offsetof(StreamVert, norm)));
            glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(StreamVert), reinterpret_cast<void *>(offsetof(StreamVert, mat)));
            glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, sizeof(StreamVert), reinterpret_cast<void *>(offsetof(StreamVert, paint)));
        }
    }

    void render(const PreviewMap &map, Vec3 eye, float yaw, float pitch, float timeSec,
                int winW, int winH, bool night, bool torchOn, bool rainOn, float flash = 0.f) {
        int rw = std::min(winW, 1600);
        int rh = std::max(1, rw * winH / std::max(1, winW));
        resize(rw, rh);

        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glViewport(0, 0, width, height);
        glUseProgram(program);
        glBindVertexArray(vao);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, shadeTex);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, noiseTex);

        const float sy = std::sin(yaw), cy = std::cos(yaw);
        const float sp = std::sin(pitch), cp = std::cos(pitch);
        const float focal = 1.47f;
        const Vec2 q{eye.x, eye.z};
        const bool indoors = map.sheltered(q);

        glUniform1f(u.time, timeSec);
        if (u.fogClock >= 0) glUniform1f(u.fogClock, timeSec);
        glUniform1f(u.interior, indoors ? 1.f : 0.f);
        if (u.rainfall >= 0) glUniform2f(u.rainfall, rainOn ? 0.52f : 0.99f, rainOn ? 0.72f : 0.f);
        if (u.showroom >= 0) {
            if (map.hasShowroom)
                glUniform4f(u.showroom, map.showroomPos.x, map.showroomPos.z, map.showroomFacing.x, map.showroomFacing.z);
            else
                glUniform4f(u.showroom, 0, 0, 0, 0);
        }

        // Pick 4 nearest streetlights / interior lamps in view priority order
        constexpr float kThrow = 53.f;
        array<float, 4> nearDist{kThrow, kThrow, kThrow, kThrow};
        array<float, 4> order = nearDist;
        array<const Lamp *, 4> selected{};
        for (const auto &l : map.lamps) {
            float d = dist2(q, {l.x, l.z});
            float along = sy * (l.x - q.x) - cy * (l.z - q.z);
            float prio = d + (d > 5.f ? std::min(1.f, (d - 5.f) * 0.18f) * std::min(27.f, (d - along) * 0.92f) : 0.f);
            if (prio >= order[3]) continue;
            int n = 3;
            while (n > 0 && prio < order[n - 1]) {
                order[n] = order[n - 1];
                nearDist[n] = nearDist[n - 1];
                selected[n] = selected[n - 1];
                --n;
            }
            order[n] = prio;
            nearDist[n] = d;
            selected[n] = &l;
        }
        float ls[16]{};
        for (int i = 0; i < 4; ++i) {
            if (const auto *l = selected[i]) {
                ls[i * 4 + 0] = l->x;
                ls[i * 4 + 1] = l->y;
                ls[i * 4 + 2] = l->z;
                float fade = std::min(1.f, (kThrow - nearDist[i]) / 13.f);
                ls[i * 4 + 3] = l->tint == 0 ? -fade : 2.f * (l->tint - 1) + fade;
            }
        }
        glUniform4fv(u.lights, 4, ls);
        float zero8[8]{};
        glUniform4fv(u.portable, 2, zero8);
        glUniform4fv(u.cones, 2, zero8);

        glUniform3f(u.eye, eye.x, eye.y, eye.z);
        glUniform4f(u.rot, sy, cy, sp, cp);
        glUniform2f(u.cant, 0.f, 0.f);
        glUniform2f(u.res, float(width), float(height));
        glUniform2f(u.lens, focal * height / width, focal);
        glUniform1f(u.flash, flash);
        glUniform1f(u.torch, torchOn ? 1.15f : 0.f);
        glUniform1f(u.night, night ? 1.f : 0.f);
        glUniform1f(u.vision, 0.f);
        glUniform1f(u.flare, 0.f);

        bindBuf(mesh);
        glDisable(GL_BLEND);
        glDisable(GL_DEPTH_TEST);
        glClear(GL_DEPTH_BUFFER_BIT);
        glUniform1i(u.mode, 1);
        glDrawArrays(GL_TRIANGLES, 0, 3); // Sky pass

        glEnable(GL_DEPTH_TEST);
        glUniform1i(u.mode, 0);

        array<std::pair<float, const Batch *>, kMaxBatches> visible{};
        int vcount = 0;
        const float slope = width / (height * focal);
        for (const auto &b : batches) {
            if (b.level == 4 || b.count <= 0) continue;
            float dx = b.x - q.x, dz = b.z - q.z, d = std::hypot(dx, dz), f = sy * dx - cy * dz;
            if ((b.level != 3 && d > b.r + kFogDraw) ||
                (std::abs(sp) < 0.65f &&
                 (f < -b.r - 6.f || std::abs(cy * dx + sy * dz) >
                                        std::max(0.f, f) * slope + b.r * std::sqrt(1.f + slope * slope) + std::abs(sp) * 25.f)))
                continue;
            if (vcount < kMaxBatches) visible[vcount++] = {b.r > 100.f ? 1000.f : d, &b};
        }
        std::sort(visible.begin(), visible.begin() + vcount);
        glUniform1f(u.coordScale, 1.f / kLocalUnits);
        for (int i = 0; i < vcount; ++i) {
            const auto *b = visible[i].second;
            glUniform3f(u.coordOrigin, b->x, 0.f, b->z);
            glDrawArrays(GL_TRIANGLES, int(b->start), int(b->count));
        }

        // Soft volumetric streetlight & interior lamp haze + rain streaks
        bindBuf(stream);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
        glDepthMask(GL_FALSE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        streamData.clear();
        const Vec3 gels[]{{0.24f, 0.47f, 1.f}, {1.f, 0.19f, 0.53f}, {0.46f, 0.95f, 0.695f}, {0.95f, 0.72f, 0.25f}};
        auto addHaze = [&](float x, float y, float z, float rad, Vec3 col) {
            auto pt = [&](float a, float b) {
                streamData.push_back({{x + cy * a * rad, y + b * rad, z + sy * a * rad}, col, {a, b, 0}, 7.f, {}});
            };
            pt(-1, -1); pt(1, -1); pt(1, 1); pt(1, 1); pt(-1, 1); pt(-1, -1);
        };
        for (const auto &l : map.lamps) {
            if (dist2(q, {l.x, l.z}) < 62.f) {
                int ti = clamp(int(l.tint), 0, 3);
                addHaze(l.x, l.y, l.z, 2.85f, gels[ti] * (indoors ? 0.10f : 0.19f));
            }
        }
        if (!streamData.empty()) {
            glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(streamData.size() * sizeof(StreamVert)), streamData.data(), GL_STREAM_DRAW);
            glDrawArrays(GL_TRIANGLES, 0, int(streamData.size()));
            streamData.clear();
        }
        if (rainOn) {
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            float gust = 0.69f + 0.22f * std::sin(timeSec * 0.54f);
            auto wrap = [](float x, float n) { return x - n * std::floor(x / n); };
            Vec3 rcol{0.32f, 0.445f, 0.48f}, ink{0.05f, 0.06f, 0.08f};
            for (const auto &d : rainDrops) {
                float x = wrap(d.x + timeSec * 3.f + 0.61f * std::sin(timeSec * 0.54f) - q.x, 26.f) + q.x - 13.f;
                float z = wrap(d.z - q.z, 26.f) + q.z - 13.f;
                float y = wrap(d.y - timeSec * 16.f, 11.f) + map.elevation({x, z});
                if (map.sheltered({x, z})) continue;
                streamData.push_back({{x, y, z}, rcol, ink, 8.f, {}});
                streamData.push_back({{x - 0.062f * gust, y + 0.31f, z}, rcol, ink, 8.f, {}});
            }
            if (!streamData.empty()) {
                glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(streamData.size() * sizeof(StreamVert)), streamData.data(), GL_STREAM_DRAW);
                glDrawArrays(GL_LINES, 0, int(streamData.size()));
                streamData.clear();
            }
        }
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        glDisable(GL_DEPTH_TEST);

        // Final `tape.frag` ink + bloom + film post pass (identical to Dead Current!)
        glViewport(0, 0, winW, winH);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glUseProgram(film);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, noiseTex);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, frame);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glGenerateMipmap(GL_TEXTURE_2D);
        glUniform4f(u.filmSettings, float(width), float(height), timeSec, 2.f);
        glUniform1f(u.filmNight, night ? 1.f : 0.f);
        glUniform3f(u.filmWound, 0.f, 0.f, 0.f);
        // The scene fills its texture even when the window exceeds the 1600 px cap.
        glUniform4f(u.printStyle, 1.f, 0.f, 1.f, 1.f);
        glDrawArrays(GL_TRIANGLES, 0, 3);
    }
};

} // namespace

int main(int argc, char **argv) {
    try {
        if (argc>2 && string(argv[1])=="--check-layout") {
            for (int i=2; i<argc; ++i) {
                auto data=dc::studio::readLayout(argv[i]);
                PreviewMap map;
                if (!loadDclyLayout(data,map) || map.solids.empty() || map.spawns.empty() || map.lamps.empty())
                    throw std::runtime_error(string("Incomplete preview layout ")+argv[i]);
                std::printf("%s / %zu obstacles / %zu lights / %zu starts\n",
                            argv[i],map.solids.size(),map.lamps.size(),map.spawns.size());
            }
            return 0;
        }
        bool playHere = false, night = false, startFly = false, smokeTest = false;
        string cliShotPath, cliShotsManifest, cliMapDir;
        for (int i = 1; i < argc; ++i) {
            string arg = argv[i];
            if (arg == "--play-here") playHere = true;
            else if (arg == "--night") night = true;
            else if (arg == "--fly") startFly = true;
            else if (arg == "--smoke") smokeTest = true;
            else if (arg == "--shot" && i + 1 < argc) cliShotPath = argv[++i];
            else if (arg == "--shots" && i + 1 < argc) cliShotsManifest = argv[++i];
            else if (arg == "--map-dir" && i + 1 < argc) {
                cliMapDir = argv[++i];
                if (!cliMapDir.empty() && cliMapDir.back() != '/') cliMapDir.push_back('/');
            }
        }
        if (!SDL_Init(SDL_INIT_VIDEO)) throw std::runtime_error(SDL_GetError());

        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

        const bool batchMode = !cliShotsManifest.empty();
        auto *window = SDL_CreateWindow("Dead Current  ·  Map Preview", 1280, 720,
                                        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | (batchMode ? SDL_WINDOW_HIDDEN : 0));
        if (!window) throw std::runtime_error(SDL_GetError());
        auto ctx = SDL_GL_CreateContext(window);
        if (!ctx) throw std::runtime_error(SDL_GetError());
        SDL_GL_SetSwapInterval((smokeTest || batchMode) ? 0 : 1);

        const string assetsDir = string(SDL_GetBasePath()) + "assets/";
        const string mapDir = cliMapDir.empty() ? assetsDir : cliMapDir;
        const string shotsDir = [&]() {
            namespace fs = std::filesystem;
            fs::path base = fs::path(SDL_GetBasePath()).parent_path(); // repo root if binary is in build/
            if (fs::exists(base / "CMakeLists.txt")) return (base / "screenshots").string();
            return (fs::current_path() / "screenshots").string();
        }();
        PreviewMap map;
        MapRenderer renderer;
        renderer.init(assetsDir);

        const string layoutPath = mapDir + "kestrel2.layout.bin";
        const string revPath = mapDir + "kestrel2.rev";
        const string tpPath = mapDir + "kestrel2.teleport";

        uint64_t liveRev=0;
        string mapName="Kestrel II";
        auto reload=[&](bool fallback) {
            uint64_t revision=0;
            string name;
            readRev(revPath,revision,name);
            dc::studio::Bundle next;
            PreviewMap pending;
            if(next.load(mapDir,revision)){
                if(!loadDclyLayout(next.layout,pending) || !renderer.loadMesh(mapDir,next.mesh.get()))return false;
                liveRev=revision;
                if(!name.empty())mapName=name;
            } else if(fallback){
                if(!renderer.loadMesh(mapDir,nullptr))return false;
                // Standalone baked exports have no live revision or footer.
                if(!revision)loadDclyLayout(dc::studio::readLayout(layoutPath),pending);
            } else return false;
            map=std::move(pending);
            return true;
        };
        if(!reload(true))throw std::runtime_error("No matching world geometry and layout in "+mapDir);

        if (batchMode) {
            std::ifstream mf(cliShotsManifest);
            if (!mf) throw std::runtime_error("Could not open shots manifest: " + cliShotsManifest);
            int w = 1280, h = 720;
            SDL_GetWindowSizeInPixels(window, &w, &h);
            if (w <= 0 || h <= 0) { w = 1280; h = 720; }
            vector<uint8_t> bottomUp(size_t(w) * size_t(h) * 3);
            vector<uint8_t> topDown(bottomUp.size());
            const size_t stride = size_t(w) * 3;
            string line;
            int count = 0;
            while (std::getline(mf, line)) {
                if (line.empty() || line[0] == '#') continue;
                std::istringstream iss(line);
                string outPng;
                float cx = 0, cy = 2, cz = 0, cyaw = 0, cpitch = 0;
                int cnight = 0, ctorch = 0, crel = 0;
                if (!(iss >> outPng >> cx >> cy >> cz >> cyaw >> cpitch >> cnight >> ctorch >> crel)) continue;
                float worldY = crel ? (map.elevation({cx, cz}) + cy) : cy;
                // Render twice so mipmaps & FBO state settle cleanly
                for (int pass = 0; pass < 2; ++pass) {
                    renderer.render(map, {cx, worldY, cz}, cyaw, cpitch, 1.5f, w, h, cnight != 0, ctorch != 0, false, 0.f);
                }
                glFinish();
                glPixelStorei(GL_PACK_ALIGNMENT, 1);
                glReadBuffer(GL_BACK);
                glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, bottomUp.data());
                for (int y = 0; y < h; ++y) {
                    std::memcpy(&topDown[size_t(y) * stride], &bottomUp[size_t(h - 1 - y) * stride], stride);
                }
                if (!savePngRgb(outPng, w, h, topDown.data())) {
                    std::cerr << "Failed to write shot: " << outPng << "\n";
                } else {
                    ++count;
                }
            }
            std::printf("Batch rendered %d shots from %s (%dx%d)\n", count, mapDir.c_str(), w, h);
            SDL_GL_DestroyContext(ctx);
            SDL_DestroyWindow(window);
            SDL_Quit();
            return 0;
        }

        uint64_t tpRev=0;

        Vec3 camPos{0.f, 2.f, 0.f};
        float yaw = 0.f, pitch = -0.05f;
        if (!map.spawns.empty()) {
            camPos.x = map.spawns[0].x;
            camPos.z = map.spawns[0].z;
            yaw = std::atan2(-camPos.x, camPos.z);
        }
        camPos.y = map.elevation({camPos.x, camPos.z}) + 1.62f;

        Vec2 initTp{};
        float initYaw = 0, initPitch = 0;
        if (readTeleport(tpPath, tpRev, initTp, initYaw, initPitch) && playHere) {
            Vec2 clearSpot = map.nearestClear(initTp);
            camPos.x = clearSpot.x;
            camPos.z = clearSpot.z;
            camPos.y = map.elevation(clearSpot) + 1.62f;
            yaw = initYaw;
            pitch = clamp(initPitch, -1.42f, 1.42f);
        }

        bool flyMode = startFly, collide = true, torchOn = false, rainOn = true;
        bool mouseCaptured = !smokeTest && cliShotPath.empty();
        if (mouseCaptured) SDL_SetWindowRelativeMouseMode(window, true);

        bool running = true;
        uint64_t lastNs = SDL_GetTicksNS();
        float simTime = 0.f, pollAccum = 0.f, titleAccum = 0.f, smoothFps = 60.f;
        float shutterFlash = 0.f, flashTitleHold = 0.f;
        string pinnedNotice;
        bool takeShot = false;
        int smokeFrames = 0;

        auto refreshTitle = [&](const string &flashMsg = "") {
            const string &note = !flashMsg.empty() ? flashMsg : (flashTitleHold > 0.f ? pinnedNotice : string{});
            char buf[320];
            std::snprintf(buf, sizeof(buf),
                          "Map Preview · %s · %s · %.0f FPS · [P/F12] Shot [O] Folder [F] Fly [N] %s [T] Torch [R] Rain [Tab] Mouse%s%s",
                          mapName.c_str(),
                          flyMode ? "FLY" : (collide ? "5'9\" WALK" : "GHOST WALK"),
                          smoothFps,
                          night ? "Night" : "Dusk",
                          note.empty() ? "" : " · ",
                          note.c_str());
            SDL_SetWindowTitle(window, buf);
        };
        refreshTitle();

        while (running) {
            SDL_Event e;
            while (SDL_PollEvent(&e)) {
                if (e.type == SDL_EVENT_QUIT) running = false;
                else if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && !mouseCaptured) {
                    mouseCaptured = true;
                    SDL_SetWindowRelativeMouseMode(window, true);
                } else if (e.type == SDL_EVENT_MOUSE_MOTION && mouseCaptured) {
                    yaw += e.motion.xrel * 0.0022f;
                    pitch = clamp(pitch - e.motion.yrel * 0.0022f, -1.48f, 1.48f);
                } else if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
                    switch (e.key.scancode) {
                    case SDL_SCANCODE_ESCAPE:
                        if (mouseCaptured) {
                            mouseCaptured = false;
                            SDL_SetWindowRelativeMouseMode(window, false);
                        } else {
                            running = false;
                        }
                        break;
                    case SDL_SCANCODE_TAB:
                        mouseCaptured = !mouseCaptured;
                        SDL_SetWindowRelativeMouseMode(window, mouseCaptured);
                        break;
                    case SDL_SCANCODE_F:
                        flyMode = !flyMode;
                        if (!flyMode && collide) {
                            Vec2 c = map.nearestClear({camPos.x, camPos.z});
                            camPos.x = c.x;
                            camPos.z = c.z;
                        }
                        refreshTitle();
                        break;
                    case SDL_SCANCODE_G:
                        collide = !collide;
                        refreshTitle();
                        break;
                    case SDL_SCANCODE_N:
                        night = !night;
                        refreshTitle();
                        break;
                    case SDL_SCANCODE_T:
                        torchOn = !torchOn;
                        refreshTitle();
                        break;
                    case SDL_SCANCODE_R:
                        rainOn = !rainOn;
                        refreshTitle();
                        break;
                    case SDL_SCANCODE_P:
                    case SDL_SCANCODE_F12:
                    case SDL_SCANCODE_F2:
                        takeShot = true;
                        break;
                    case SDL_SCANCODE_O: {
                        namespace fs = std::filesystem;
                        std::error_code ec;
                        fs::create_directories(shotsDir, ec);
#ifdef __APPLE__
                        string cmd = "open \"" + shotsDir + "\" >/dev/null 2>&1 &";
                        (void)std::system(cmd.c_str());
#endif
                        pinnedNotice = "OPENED screenshots/";
                        flashTitleHold = 2.5f;
                        refreshTitle();
                        break;
                    }
                    case SDL_SCANCODE_F10: {
                        auto t0 = std::chrono::steady_clock::now();
                        if(!reload(false)){
                            refreshTitle("Waiting for a complete Studio export");
                            break;
                        }
                        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
                        refreshTitle("RELOADED (" + std::to_string(ms) + " ms)");
                        break;
                    }
                    default:
                        break;
                    }
                }
            }

            uint64_t nowNs = SDL_GetTicksNS();
            float dt = clamp(float(nowNs - lastNs) * 1e-9f, 0.0005f, 0.05f);
            lastNs = nowNs;
            simTime += dt;
            smoothFps = smoothFps * 0.92f + (1.f / dt) * 0.08f;

            // Movement (5'9" human walk/sprint/crouch OR smooth 3D Free Fly)
            const bool *keys = SDL_GetKeyboardState(nullptr);
            float fwdIn = float(keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) -
                          float(keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]);
            float rightIn = float(keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) -
                            float(keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]);
            bool sprint = keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT];
            bool crouch = keys[SDL_SCANCODE_C] || keys[SDL_SCANCODE_LCTRL];
            bool upKey = keys[SDL_SCANCODE_SPACE] || keys[SDL_SCANCODE_E];
            bool downKey = crouch || keys[SDL_SCANCODE_Q];

            float sy = std::sin(yaw), cy = std::cos(yaw);
            if (flyMode) {
                float speed = (sprint ? 36.f : 14.f) * dt;
                float cp = std::cos(pitch), sp = std::sin(pitch);
                Vec3 fwd{sy * cp, sp, -cy * cp};
                Vec3 rgt{cy, 0.f, sy};
                camPos.x += (fwd.x * fwdIn + rgt.x * rightIn) * speed;
                camPos.y += (fwd.y * fwdIn + (float(upKey) - float(downKey))) * speed;
                camPos.z += (fwd.z * fwdIn + rgt.z * rightIn) * speed;
                camPos.y = clamp(camPos.y, -4.f, 160.f);
            } else {
                float speed = (crouch ? 2.4f : sprint ? 7.6f : 4.6f) * dt;
                Vec2 moveVec{sy * fwdIn + cy * rightIn, -cy * fwdIn + sy * rightIn};
                float len = std::hypot(moveVec.x, moveVec.z);
                if (len > 1e-4f) {
                    moveVec = moveVec * (speed / len);
                    Vec2 p{camPos.x, camPos.z};
                    if (collide) map.move(p, moveVec);
                    else p = p + moveVec;
                    camPos.x = p.x;
                    camPos.z = p.z;
                }
                float targetEye = map.elevation({camPos.x, camPos.z}) + (crouch ? 1.05f : 1.62f);
                camPos.y += (targetEye - camPos.y) * std::min(1.f, dt * 18.f);
            }

            // Live hot-reload & Studio camera teleport polling (~180 ms)
            pollAccum += dt;
            if (pollAccum >= 0.18f) {
                pollAccum = 0.f;
                uint64_t newRev = 0;
                string newMap;
                if (readRev(revPath, newRev, newMap) && newRev != liveRev) {
                    auto t0 = std::chrono::steady_clock::now();
                    if (reload(false)) {
                        if (!flyMode && collide && map.blocked({camPos.x, camPos.z}, 0.40f)) {
                            Vec2 c = map.nearestClear({camPos.x, camPos.z});
                            camPos.x = c.x;
                            camPos.z = c.z;
                        }
                        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                      std::chrono::steady_clock::now() - t0)
                                      .count();
                        refreshTitle("LIVE RELOAD (" + std::to_string(ms) + " ms)");
                    }
                }
                uint64_t newTpRev = 0;
                Vec2 tpPos{};
                float tpYaw = 0, tpPitch = 0;
                if (readTeleport(tpPath, newTpRev, tpPos, tpYaw, tpPitch) && newTpRev != tpRev) {
                    tpRev = newTpRev;
                    Vec2 spot = (!flyMode && collide) ? map.nearestClear(tpPos) : tpPos;
                    camPos.x = spot.x;
                    camPos.z = spot.z;
                    camPos.y = map.elevation(spot) + 1.62f;
                    yaw = tpYaw;
                    pitch = clamp(tpPitch, -1.42f, 1.42f);
                    refreshTitle("JUMPED FROM STUDIO");
                }
            }

            if (flashTitleHold > 0.f) flashTitleHold = std::max(0.f, flashTitleHold - dt);
            if (shutterFlash > 0.f) shutterFlash = std::max(0.f, shutterFlash - dt * 5.0f);

            titleAccum += dt;
            if (titleAccum >= 0.6f) {
                titleAccum = 0.f;
                refreshTitle();
            }

            int w = 1280, h = 720;
            SDL_GetWindowSizeInPixels(window, &w, &h);
            bool captureNow = takeShot || (!cliShotPath.empty() && smokeFrames == 3);
            renderer.render(map, camPos, yaw, pitch, simTime, w, h, night, torchOn, rainOn,
                            captureNow ? 0.f : shutterFlash);

            if (captureNow) {
                takeShot = false;
                vector<uint8_t> bottomUp(size_t(w) * size_t(h) * 3);
                glPixelStorei(GL_PACK_ALIGNMENT, 1);
                glReadBuffer(GL_BACK);
                glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, bottomUp.data());
                vector<uint8_t> topDown(bottomUp.size());
                const size_t stride = size_t(w) * 3;
                for (int y = 0; y < h; ++y) {
                    std::memcpy(&topDown[size_t(y) * stride],
                                &bottomUp[size_t(h - 1 - y) * stride], stride);
                }
                string outPath = cliShotPath.empty() ? makeScreenshotPath(shotsDir, mapName) : cliShotPath;
                if (savePngRgb(outPath, w, h, topDown.data())) {
                    std::printf("Screenshot saved: %s (%dx%d)\n", outPath.c_str(), w, h);
                    std::fflush(stdout);
                    if (cliShotPath.empty()) {
                        copyPngToClipboardAsync(std::filesystem::absolute(outPath).string());
                        shutterFlash = 0.85f;
                        pinnedNotice = "📷 SAVED & COPIED " + std::filesystem::path(outPath).filename().string();
                        flashTitleHold = 4.0f;
                        refreshTitle();
                    }
                } else {
                    pinnedNotice = "SCREENSHOT FAILED";
                    flashTitleHold = 3.0f;
                    refreshTitle();
                }
                if (!cliShotPath.empty()) {
                    running = false;
                }
            }
            SDL_GL_SwapWindow(window);

            if (!cliShotPath.empty()) {
                ++smokeFrames;
            } else if (smokeTest && ++smokeFrames >= 60) {
                std::printf("Map Preview smoke OK: %zu batches, %zu solids, %zu lamps, %.1f FPS\n",
                            renderer.batches.size(), map.solids.size(), map.lamps.size(), smoothFps);
                running = false;
            }
        }

        SDL_GL_DestroyContext(ctx);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 0;
    } catch (const std::exception &ex) {
        std::cerr << "Map Preview error: " << ex.what() << "\n";
        return 1;
    }
}
