// Private capture executable compiled by bind-outfits.py. The game build never
// defines DC_BIND_OUTFITS. Compiling the native generator here keeps its offline
// annotations and the shared mesh helpers in a single translation unit.
#include "render.hpp"
#include <iomanip>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string_view>
namespace dc::author {
struct Bone {
    V3 point, direction;
};
struct Mark {
    std::string_view part;
    float argument;
    size_t start;
};
std::map<std::string, Bone> rest;
std::vector<Mark> marks;
void mark(std::string_view part, float argument, size_t start) {
    marks.push_back({part, argument, start});
}
const Bone &bone(const char *name, float side) {
    return rest.at(std::string(name) + (side > 0 ? ".R" : ".L"));
}
V3 joint(const char *name, float side) {
    return bone(name, side).point;
}
int rings(float length) {
    const auto part = marks.back().part;
    if (part == "Torso" || part == "Cape" || part == "Thigh" || part == "Shin" || part == "Upper" ||
        part == "Sleeve")
        return std::max(1, int(std::ceil(length / .071f)));
    return 1;
}
template <class Geometry> void hand(Geometry &g, float side);
} // namespace dc::author
#define DC_BIND_OUTFITS
#define DC_ZONE(label, arg) author::mark(#label, arg, data.size())
#include "../src/figures.cpp"

namespace dc::author {
template <class Geometry> void hand(Geometry &g, float side) {
    const V3 wrist = joint("Hand", side), fingers = joint("Fingers", side);
    const V3 down = unit(sub(fingers, wrist)), forward = unit(cross(down, X));
    const V3 across = unit(cross(forward, down)) * side;
    const V3 elbow = joint("Forearm", side);
    mark("Sleeve", side, g.out.data.size());
    g.wrap(between(elbow, wrist, .76f), wrist + down * .016f, .078f, .057f, 1, rubber, true, 2);
    mark("Hand", side, g.out.data.size());
    g.wrap(wrist, fingers + down * .006f, .035f, .031f, 1.42f, rubber, true, 3);
    g.block(between(wrist, fingers, .54f) + across * .032f, across * .006f, down * .026f, forward * .028f,
            steel);
    mark("Fingers", side, g.out.data.size());
    constexpr float reach[] = {.064f, .080f, .087f, .077f};
    V3 dir = bone("Fingers", side).direction;
    for (int i = 0; i < 4; ++i) {
        const V3 root = fingers + forward * ((i - 1.5f) * .021f);
        const V3 knuckle = root + dir * (reach[i] * .56f);
        g.wrap(root + down * -.011f, knuckle, .014f, .0125f, .81f, rubber, true);
        g.wrap(knuckle, root + dir * reach[i] + across * -.009f, .0125f, .009f, .82f, tar, true, 2);
    }
    mark("Thumb", side, g.out.data.size());
    const V3 thumb = joint("Thumb", side);
    const V3 axis = bone("Thumb", side).direction;
    g.wrap(thumb + axis * -.012f, thumb + axis * .031f, .019f, .017f, 1, rubber, true, 1);
    g.wrap(thumb + axis * .031f, thumb + axis * .074f, .017f, .012f, 1, tar, true, 2);
}
} // namespace dc::author

int main(int argc, char **argv) {
    if (argc != 3)
        return 1;
    using namespace dc;
    std::string name;
    author::Bone b{};
    // Actor right points along local +X. glTF +X is anatomical left. Convert
    // the bind frame once here, then mirror the captured stream on export.
    while (std::cin >> name >> b.point.x >> b.point.y >> b.point.z >> b.direction.x >> b.direction.y >>
           b.direction.z) {
        b.point.x *= -1;
        b.direction.x *= -1;
        author::rest.emplace(name, b);
    }
    if (author::rest.size() != 26)
        throw std::runtime_error("Expected the 26-joint human rig");
    Renderer r;
    Actor a{};
    a.faction = std::stoi(argv[1]);
    a.look = std::stoi(argv[2]);
    r.human(a, 0, {0, 2});
    std::cout << std::setprecision(9);
    auto &marks = author::marks;
    if (marks.empty() || marks[0].start != 0)
        throw std::runtime_error("Missing section");
    author::mark("end", 0, r.data.size());
    for (size_t j = 1; j < marks.size(); ++j) {
        const auto &tag = marks[j - 1];
        if (tag.start == marks[j].start)
            continue;
        std::cout << "# " << tag.part << " " << tag.argument << "\n";
        for (size_t i = tag.start; i < marks[j].start; ++i) {
            const Vertex &v = r.data[i];
            std::cout << -v.p.x << ' ' << v.p.y << ' ' << -v.p.z << ' ' << -v.n.x << ' ' << v.n.y << ' '
                      << -v.n.z << ' ' << v.c.x << ' ' << v.c.y << ' ' << v.c.z << ' ' << v.material
                      << '\n';
        }
    }
}
