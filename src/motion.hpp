#pragma once
#include <array>
#include <vector>
#include <string>
#include <cstdint>
namespace dc {
struct Vertex;
struct V3;
enum class Motion : unsigned { Idle, Walk, Crouch, Search, Run, Prone, Crawl, TurnL, TurnR };
class MotionBank {
    struct Joint {
        int16_t m[12];
    };
    struct Frame {
        Joint joints[26];
    };
    struct Mesh {
        // Packed 21-byte records stay compact until needed for rendering.
        std::vector<uint8_t> vertices;
        std::vector<uint16_t> indices;
    };
    std::array<std::vector<Frame>, 9> clips;
    std::array<Mesh, 8> meshes;
    std::vector<Vertex> scratch;
    bool ready = false;

  public:
    static constexpr int stride = 21;
    static constexpr int outfits = 8;
    static constexpr int clipCount = 9;
    static constexpr int frameCount[clipCount] = {96, 30, 60, 84, 24, 60, 36, 24, 24};
    static int outfit(int file) {
        constexpr int files[] = {5, 6, 7, 8, 3, 4, 21, 25};
        for (int i = 0; i < outfits; i++)
            if (files[i] == file)
                return i;
        return -1;
    }
    static float duration(Motion m) { return unsigned(m) < clipCount ? frameCount[unsigned(m)] / 30.f : 0; }
    bool load(const std::string &path);
    bool available() const { return ready; }
    bool sample(Motion clip, float seconds, float yaw, V3 *matrices) const;
    // Dual-clip cross-fade with orthonormalized skinning basis.
    bool blend(Motion a, float tA, Motion b, float tB, float alpha, float yaw, V3 *matrices) const;
    // Quake III / Arma 3-tier bone-masked layering (legs / torso / head).
    bool layer(Motion lower, float tLower, float legsYaw, Motion upper, float tUpper,
               float torsoYaw, float headYaw, V3 *matrices) const;
    // Arma OFP2_ManSkeleton pelvis-stabilized eye anchor (strips skull roll).
    static V3 cameraAnchor(const V3 *matrices);
    bool skin(std::vector<Vertex> &out, int outfit, const V3 *matrices, V3 base);
    bool append(std::vector<Vertex> &out, int outfit, Motion clip, float seconds, float yaw, V3 base);
};
} // namespace dc
