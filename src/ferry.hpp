#pragma once
#include "render.hpp"
#include "drips.hpp"

namespace dc {
inline void ferryDrips(Renderer &r, Vec camera, float seconds, int quality) {
    if(!ferryHasDrips) return;
    const Vec delta = camera - ferryDrops[1];
    if (delta.x * delta.x + delta.z * delta.z > 256.f || !std::isfinite(seconds)) return;
    constexpr float floor = .035f, gravity = 9.81f;
#ifndef DC_FULL_DISTRICTS
    constexpr float hem = 1.1065f;
    constexpr float air = .462f; // One metre of free fall after leaving the hem.
    constexpr float launch = floor + gravity * .5f * air * air;
#endif
    constexpr V3 up{0, 1, 0};
    constexpr Color reflected{.538f, .775f, .836f};
    const int n = quality >= 2 ? 14 : quality == 1 ? 10 : 7;
    // Preserve exact impacts when the renderer passes the simulation
    // tick as floating point seconds, including late in a raid.
    const float raw = seconds / tick, nearest = std::round(raw);
    const float ticks = std::abs(raw - nearest) < .003f ? nearest : raw;
    // A two-tone lozenge facing the observer, attached at the top when
    // growing and stretched into a short bright thread during the fall.
    for (int i=0; i<int(std::size(ferryDrops)); ++i) {
        const Vec at = ferryDrops[i];
#ifdef DC_FULL_DISTRICTS
        const float hem=trial::layout(1).drips[i].height;
        const float launch=hem-.022f;
        const float air=std::sqrt(2*(launch-floor)/gravity);
#endif
        const Vec eye = camera - at;
        const float length = std::max(.001f, eye.len());
        const V3 normal = length <= .001f ? V3{1,0,0} : V3{eye.x / length, 0, eye.z / length};
        const V3 side{normal.z, 0, -normal.x};
        float time = std::fmod(ticks - ferryImpact[i], float(ferryPeriod[i]));
        if (time < 0) time += ferryPeriod[i];
        const float since = time * tick;
        const float until = (ferryPeriod[i] - time) * tick;
        auto face = [&](V3 a, V3 b, V3 c, V3 direction, Color pigment) {
            for (auto v : {a,b,c}) r.data.push_back({v,pigment,direction,0});
        };
        if (until < air + 1.18f) {
            const float wet = clamp((air + 1.18f - until) / 1.18f, 0.f, 1.f);
            const float elapsed = std::max(0.f, air - until);
            const V3 p{at.x, hem - (hem - launch) * wet - gravity * .5f * elapsed * elapsed, at.z};
            const V3 top = p + up * std::min(hem - p.y, (hem - launch) * wet + .109f * elapsed);
            const V3 tip = p + up * -std::min(p.y - floor, .015f * wet);
            const V3 radius = side * (.014f * wet);
            face(top,tip,p+radius,normal,reflected);
            face(top,p+radius*(-1.f),tip,normal,reflected*.62f);
        }
        if (since > .69f) continue;
        // On impact a fast crest spreads out, followed by one smaller ring.
        // A low-profile floor has no heightfield and needs no particle cache.
        auto ripple = [&](float age, float life, float strength) {
            if (age < 0 || age >= life) return;
            const float t = age / life;
            const float radius = .021f + .168f * (life / .69f) * t * (2.f - t);
            const float width = .012f * (1.f - t);
            const V3 centre{at.x,floor,at.z};
            V3 last{1,0,0};
            for (int j=1; j<=n; ++j) {
                const float a = (2.f * pi / n) * j;
                V3 next{std::cos(a),0,std::sin(a)};
                const V3 a0 = centre + last * radius;
                const V3 a1 = centre + last * (radius - width);
                const V3 b0 = centre + next * radius;
                const V3 b1 = centre + next * (radius - width);
                const Color c = reflected * (strength * (.76f + .22f * last.z) * (1.f - .62f * t));
                face(a0,a1,b1,up,c);
                face(a0,b1,b0,up,c);
                last = next;
            }
        };
        ripple(since,.69f,.724f);
        if (quality > 0) ripple(since-.123f,.44f,.418f);
    }
}
} // namespace dc
