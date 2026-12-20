// Native procedural QA fixtures. A snapshot runs the same pose and LOD paths
// as a raid without opening a window. Throughborn use the Blender anatomy kit.
#include "archive.hpp"
#include "render.hpp"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <locale>
#include <map>
#include <sstream>
#include <stdexcept>

namespace {
namespace fs = std::filesystem;
using dc::V3;
using dc::Vertex;
using Bytes = std::vector<uint8_t>;
using RGB = std::array<float, 3>;
using Key = std::array<float, 9>;
struct Outfit {
    const char *name;
    uint8_t faction, look;
    int manifestation = 0;
};
constexpr Outfit outfits[] = {{"courier", 0, 7},
                              {"warden", 1, 0},
                              {"constable", 1, 16},
                              {"marsh-patrol", 1, 32},
                              {"lamplighter", dc::scavFaction, 5},
                              {"mire-runner", dc::scavFaction, 22},
                              {"switchback", dc::scavFaction, 36},
                              {"linekeeper", dc::scavFaction, 55}};
constexpr float distances[] = {2, 14, 36};

void put16(Bytes &out, uint16_t value) {
    out.push_back(uint8_t(value));
    out.push_back(uint8_t(value >> 8));
}
void put32(Bytes &out, uint32_t value) {
    put16(out, uint16_t(value));
    put16(out, uint16_t(value >> 16));
}
void putFloat(Bytes &out, float value) {
    uint32_t bits;
    static_assert(sizeof(bits) == sizeof(value));
    std::memcpy(&bits, &value, sizeof(value));
    put32(out, bits);
}
void pad(Bytes &out) {
    while (out.size() % 4)
        out.push_back(0);
}
float linear(float v) {
    v = std::clamp(v, 0.f, 1.f);
    return v <= .04045f ? v / 12.92f : std::pow((v + .055f) / 1.055f, 2.4f);
}
RGB colour(V3 c) {
    return {linear(c.x), linear(c.y), linear(c.z)};
}
std::ostream &operator<<(std::ostream &s, const RGB &v) {
    return s << '[' << v[0] << ',' << v[1] << ',' << v[2] << ']';
}

struct Surface {
    std::vector<uint16_t> indices;
    size_t offset = 0;
};
struct Mesh {
    Bytes binary;
    std::map<Key, uint16_t> vertices;
    std::map<RGB, Surface> surfaces;
    RGB lo{100, 100, 100}, hi{-100, -100, -100};

    void bounds(int axis, float value) {
        lo[axis] = std::min(lo[axis], value);
        hi[axis] = std::max(hi[axis], value);
    }

    uint16_t index(const Vertex &v) {
        // Turn yaw-zero (-Z) into the glTF front (+Z), keeping Y up and metres.
        const RGB c = colour(v.c);
        const Key key{-v.p.x, v.p.y, -v.p.z, -v.n.x, v.n.y, -v.n.z, c[0], c[1], c[2]};
        for (auto f : key)
            if (!std::isfinite(f))
                throw std::runtime_error("Non-finite vertex");
        if (vertices.size() >= 65535)
            throw std::runtime_error("Native figure exceeds the 16-bit index budget");
        const auto [it, added] = vertices.emplace(key, uint16_t(vertices.size()));
        if (added) {
            for (int axis = 0; axis < 3; ++axis)
                bounds(axis, key[axis]);
            for (float value : key)
                putFloat(binary, value);
        }
        return it->second;
    }

    void triangle(const Vertex &a, const Vertex &b, const Vertex &c, const char *name, size_t face) {
        if (a.material != b.material || a.material != c.material || (a.material != 0 && a.material != 1 && a.material != 14 && a.material != 60 && a.material != 64 && a.material != 65))
            throw std::runtime_error("Unexpected native material");
        // The game renders both sides of cloth. Align each face winding with
        // its authored normal for editors that show back faces differently.
        V3 u = b.p + a.p * -1, v = c.p + a.p * -1;
        const V3 normal{u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x};
        // Reject collapsed geometry at its source. A valid double-sided
        // cloth face can have zero dot product with its lighting normal.
        if (normal.x * normal.x + normal.y * normal.y + normal.z * normal.z < 1e-20f)
            throw std::runtime_error("Collapsed triangle " + std::to_string(face) + " in " + name);
        const float turn = normal.x * a.n.x + normal.y * a.n.y + normal.z * a.n.z;
        auto &dst = surfaces[a.material == 1 ? colour(a.c) : RGB{}].indices;
        dst.push_back(index(a));
        dst.push_back(index(turn < 0 ? c : b));
        dst.push_back(index(turn < 0 ? b : c));
    }

    // Debug and release builds can differ by a few ULPs when the compiler
    // fuses multiply-adds. Check each vertex within 0.01 mm, then serialise
    // with the stored floats for an exact comparison of all remaining bytes.
    void checkVertices(const Bytes &file) {
        auto word = [](const uint8_t *p) {
            return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
        };
        auto scalar = [&](const uint8_t *p) {
            const auto bits = word(p);
            float value;
            std::memcpy(&value, &bits, sizeof(value));
            return value;
        };
        if (file.size() < 28)
            throw std::runtime_error("Missing or truncated model");
        const size_t start = size_t(word(file.data() + 12)) + 28;
        if (start > file.size() || binary.size() > file.size() - start)
            throw std::runtime_error("Truncated vertex buffer");
        lo.fill(100);
        hi.fill(-100);
        for (size_t i = 0; i < binary.size(); i += 4) {
            const auto value = scalar(file.data() + start + i);
            if (!std::isfinite(value) || std::abs(value - scalar(binary.data() + i)) > 1e-5f)
                throw std::runtime_error("Native vertex differs from stored pose");
            const int component = int(i / 4 % 9);
            if (component < 3)
                bounds(component, value);
        }
        std::copy_n(file.begin() + start, binary.size(), binary.begin());
    }

    Bytes write(const Outfit &style, int lod, const char *method, float range) {
        const size_t vertexBytes = binary.size();
        for (auto &[emission, surface] : surfaces) {
            surface.offset = binary.size();
            for (uint16_t i : surface.indices)
                put16(binary, i);
            pad(binary);
        }
        std::ostringstream json;
        json.imbue(std::locale::classic());
        json << std::setprecision(std::numeric_limits<float>::max_digits10);
        json << R"({"asset":{"version":"2.0","generator":"Dead Current native Renderer::)"
             << method << R"("},)"
             << R"("scene":0,"scenes":[{"nodes":[0]}],"nodes":[{"mesh":0,"name":")" << style.name << " LOD "
             << lod << R"(","extras":{"source":"native-procedural","pose":")"
             << (style.manifestation ? "archive" : "standing") << R"(","faction":)"
             << int(style.faction) << R"(,"look":)" << int(style.look) << R"(,"lod":)" << lod
             << R"(,"cameraMetres":)" << range << R"(}}],"meshes":[{"primitives":[)";
        size_t n = 0;
        for (; n < surfaces.size(); ++n) {
            if (n)
                json << ',';
            json << R"({"attributes":{"POSITION":0,"NORMAL":1,"COLOR_0":2},"indices":)" << 3 + n
                 << R"(,"material":)" << n << '}';
        }
        json << R"(]}],"materials":[)";
        n = 0;
        for (const auto &[emission, surface] : surfaces) {
            if (n)
                json << ',';
            json
                << R"({"name":")" << (n ? "Signal" : "Cloth and enamel") << R"(","doubleSided":true,)"
                << R"("pbrMetallicRoughness":{"metallicFactor":0,"roughnessFactor":0.88},"emissiveFactor":)"
                << emission << '}';
            ++n;
        }
        json << R"(],"buffers":[{"byteLength":)" << binary.size() << R"(}],"bufferViews":[)"
             << R"({"buffer":0,"byteLength":)" << vertexBytes << R"(,"byteStride":36,"target":34962})";
        for (const auto &[emission, surface] : surfaces)
            json << R"(,{"buffer":0,"byteOffset":)" << surface.offset << R"(,"byteLength":)"
                 << surface.indices.size() * 2 << R"(,"target":34963})";
        json << R"(],"accessors":[)";
        for (int k = 0; k < 3; k++) {
            if (k)
                json << ',';
            json << R"({"bufferView":0,"byteOffset":)" << 12 * k
                 << R"(,"componentType":5126,"type":"VEC3","count":)" << vertices.size();
            if (k == 0)
                json << R"(,"min":)" << lo << R"(,"max":)" << hi;
            json << '}';
        }
        n = 1;
        for (const auto &[emission, surface] : surfaces)
            json << R"(,{"bufferView":)" << n++ << R"(,"componentType":5123,"type":"SCALAR","count":)"
                 << surface.indices.size() << '}';
        json << "]}";
        auto text = json.str();
        while (text.size() % 4)
            text += ' ';
        Bytes glb;
        put32(glb, 0x46546c67);
        put32(glb, 2);
        put32(glb, uint32_t(28 + text.size() + binary.size()));
        put32(glb, uint32_t(text.size()));
        put32(glb, 0x4e4f534a);
        glb.insert(glb.end(), text.begin(), text.end());
        put32(glb, uint32_t(binary.size()));
        put32(glb, 0x004e4942);
        glb.insert(glb.end(), binary.begin(), binary.end());
        return glb;
    }
};
} // namespace

int main(int argc, char **argv) {
    try {
        constexpr auto usage = "Usage: export-figures [--check] [--throughborn|--horrors] [directory]";
        if (argc == 2 && std::string(argv[1]) == "--help") {
            std::cout << usage << '\n';
            return 0;
        }
        const bool check = argc > 1 && std::string(argv[1]) == "--check";
        int pathArg = check ? 2 : 1;
        const bool beasts = argc > pathArg && std::string(argv[pathArg]) == "--throughborn";
        const bool horrors = argc > pathArg && std::string(argv[pathArg]) == "--horrors";
        if (beasts || horrors) ++pathArg;
        if (argc > pathArg + 1 || (argc > pathArg && argv[pathArg][0] == '-'))
            throw std::runtime_error(usage);
        const fs::path directory = argc > pathArg ? argv[pathArg] :
                                   horrors ? "captures/local/blender/horrors" :
                                   beasts ? "art/models/throughborn" : "art/models/native";
        if (!check)
            fs::create_directories(directory);
        dc::Renderer renderer;
        std::vector<Outfit> subjects;
        if (beasts || horrors)
            renderer.anatomy.read("assets/horrors.bin.gz");
        if (horrors) {
            for (int i = 0; i < dc::folio::forms; ++i)
                subjects.push_back({i ? dc::folio::formName[i] : "rasp", 2, uint8_t(i << 4)});
            for (int id : {9, 10})
                subjects.push_back({dc::folio::stems[id], 2, 0, id});
        } else if (beasts) {
            renderer.finds.read("assets/finds.bin.gz");
            for (int i=0; i<dc::visitorCount; ++i) {
                const auto &profile=dc::species[i];
                subjects.push_back({dc::folio::stems[profile.folio],2,uint8_t(8 | (i<<4))});
            }
        } else subjects.assign(std::begin(outfits),std::end(outfits));
        for (const auto &style : subjects) {
            size_t lastCount = std::numeric_limits<size_t>::max();
            const int levels = style.manifestation ? 1 : int(std::size(distances));
            for (int lod = 0; lod < levels; lod += beasts ? 2 : 1) {
                dc::Actor actor;
                actor.faction = style.faction;
                actor.look = style.look;
                auto &points = renderer.data;
                points.clear();
                // Hollow detail changes at 17 and 28 m. The two archive
                // manifestations have a single close study, independent of LOD.
                const float range = horrors && lod == 1 ? 20.f : distances[lod];
                if (horrors) {
                    actor.hp = 255;
                    if (style.manifestation)
                        renderer.manifestation(style.manifestation, 3, 1.73f);
                    else
                        renderer.hollow(actor, 1.73f, {0, range}, nullptr);
                    for (auto &v : points)
                        if (v.material == 13)
                            v.material = 0;
                } else if (beasts) {
                    actor.hp=255;
                    renderer.visitor(actor,1.73f,{0,distances[lod]},nullptr,{});
                    // Turntables use vertex colour only. Sample the paint at
                    // the mesh UVs without shipping another atlas to the site.
                    for(auto &v:points) {
                        if(v.material==13 || v.material==67)v.material=0;
                        if(v.material==68)v.material=14;
                        if(v.material==70) {
                            // Quantise the incandescent clinker to keep the
                            // static turntable down to a handful of surfaces.
                            v.material=1;
                            bool bright=v.c.x>.47f;
                            v.c=(v.c.z>.12f?dc::pink:v.c.y>.137f?dc::gold:dc::Color{1,.143f,.042f})*
                                (bright?.787f:.347f);
                        }
                        if(v.material<45 || v.material>=50)continue;
                        int x=std::clamp(int(v.paint.x*512),0,511);
                        int y=std::clamp(int(v.paint.y*512),0,511);
                        size_t i=3*((int(v.material)-45)*512*512+y*512+x);
                        const auto &bank=renderer.finds.pixels;
                        v.c={v.c.x*bank.at(i)/255.f,v.c.y*bank.at(i+1)/255.f,v.c.z*bank.at(i+2)/255.f};
                        if(v.material==49)v.c={.645f*v.c.x,.686f*v.c.y,.846f*v.c.z};
                        v.material=0;
                    }
                } else renderer.human(actor, 0, {0, distances[lod]});
                if (points.empty() || points.size() % 3 || points.size() >= lastCount)
                    throw std::runtime_error("Invalid LOD geometry for " + std::string(style.name));
                lastCount = points.size();
                Mesh mesh;
                for (size_t i = 0; i < points.size(); i += 3)
                    mesh.triangle(points[i], points[i + 1], points[i + 2], style.name, i / 3);
                auto path = directory / (std::string(style.name) + "-lod" + std::to_string(lod) + ".glb");
                Bytes stored;
                if (check) {
                    std::ifstream file(path, std::ios::binary);
                    if (!file)
                        throw std::runtime_error("Missing model " + path.string());
                    stored.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
                    mesh.checkVertices(stored);
                }
                const char *method = style.manifestation ? "manifestation" :
                                     horrors ? "hollow" : beasts ? "visitor" : "human";
                const auto bytes = mesh.write(style, lod, method, range);
                if (check) {
                    if (stored != bytes)
                        throw std::runtime_error("Stale model " + path.string());
                } else {
                    std::ofstream file(path, std::ios::binary);
                    file.write(reinterpret_cast<const char *>(bytes.data()), std::streamsize(bytes.size()));
                    file.close();
                    if (!file)
                        throw std::runtime_error("Could not write " + path.string());
                }
                std::cout << path.string() << "  " << points.size() / 3 << " tris, " << bytes.size()
                          << " bytes\n";
            }
        }
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
