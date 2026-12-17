#pragma once
#include "render.hpp"
namespace dc {
// Camera-independent faceted sections. Used for the handful of close objects
// that need a readable profile in silhouette, including hand-painted folds.
struct Sculpt {
    Renderer &r;
    static V3 minus(V3 a, V3 b) { return a + b * (-1); }
    static V3 cross(V3 a, V3 b) {
        return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
    }
    static V3 unit(V3 d) {
        return d * (1 / std::sqrt(std::max(1.e-14f, d.x * d.x + d.y * d.y + d.z * d.z)));
    }
    void face(V3 a, V3 b, V3 c, V3 n, Color col, float mat = 0) {
        for (auto p : {a, b, c})
            r.data.push_back({p, col, n, mat});
    }
    void strip(V3 a, V3 b, V3 c, V3 d, V3 n, Color col, float mat = 0) {
        face(a, b, c, n, col, mat);
        face(c, d, a, n, col, mat);
    }
    // Frustum along an arbitrary axis. Width and depth are radii. Do not
    // emit internal caps at the joins between two sections of a garment.
    void section(V3 a, V3 b, float wa, float wb, float depth, Color color, int sides = 8, int caps = 0,
                 float mat = 0) {
        V3 axis = unit(minus(b, a));
        V3 side = unit(cross(std::abs(axis.y) > .89f ? V3{0, 0, 1} : V3{0, 1, 0}, axis));
        V3 front = cross(axis, side);
        V3 old = side;
        float step = 2 * pi / sides, cs = std::cos(step), sn = std::sin(step), x = 1, z = 0;
        for (int i = 0; i < sides; i++) {
            float nx = x * cs - z * sn;
            z = z * cs + x * sn;
            x = nx;
            V3 next = side * x + front * (z * depth);
            if (i == sides - 1)
                next = side;
            V3 p = a + old * wa, q = a + next * wa, s = b + old * wb, t = b + next * wb;
            V3 n = unit(cross(minus(q, p), minus(s, p)));
            Color plate = mat ? color : color * (.91f + .21f * n.y - .09f * n.x);
            strip(p, q, t, s, n, plate, mat);
            // These caps are planar and convex. Fan from the rim so there
            // is no centre point and no degenerate first or last wedge.
            if (i > 0 && i+1 < sides) {
                if (caps & 1)
                    face(q, p, a+side*wa, axis * (-1), color * .82f, mat);
                if (caps & 2)
                    face(s, t, b+side*wb, axis, color, mat);
            }
            old = next;
        }
    }
};
} // namespace dc
