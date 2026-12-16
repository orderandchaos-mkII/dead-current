#include "sculpt.hpp"
namespace dc {
namespace {
constexpr Color voidInk{.023f, .011f, .034f}, oil{.091f, .061f, .124f}, coat{.24f, .241f, .46f},
    jaw{1.f, .855f, .745f}, brass{.71f, .466f, .31f}, green{.131f, .365f, .293f};
void singer(Renderer &r, const Room &room, int ticks, bool near) {
    Sculpt s{r};
    const Vec origin = Haunting::choir(room);
    float t = ticks / 60.f;
    float rise = std::min({1.f, t * .92f, (10 - t) * .61f});
    float sink = (rise * rise * (3 - 2 * rise) - 1) * 4.76f;
    float sway = .061f * std::sin(t * 1.8f);
    auto at = [&](float x, float y, float z) {
        return V3{origin.x + x + sway * y * .27f, y + sink, origin.z + z};
    };
    // Tattered, double-breasted storm coat. The rocking belt is shared by
    // the hanging hem, the heavy upper garment and the tape recorder.
    V3 belt = at(0, 1.98f, 0), collar = at(0, 3.09f, 0);
    s.section(belt, at(0, 2.83f, 0), .452f, .672f, .72f, coat, 10, 3);
    s.section(at(0, 2.75f, 0), collar, .661f, .408f, .73f, coat * .73f, 10, 2);
    s.section(at(0, 2.92f, 0), at(0, 3.27f, 0), .385f, .53f, .68f, oil, 9, 2);
    s.section(at(0, 3.19f, 0), at(0, 3.25f, 0), .546f, .556f, .7f, coat, 9);
    s.section(at(0, 1.83f, 0), at(0, 2.02f, 0), .509f, .49f, .78f, brass * .52f, 10, 3);
    for (int i = 0; i < 16; ++i) {
        float a = 2 * pi * i / 16, b = a + 2 * pi / 16;
        auto hem = [&](float u) {
            float wave = .064f * std::sin(t * 3 + u * 7);
            return at((.59f + wave) * std::cos(u), .57f + .17f * std::sin(5 * u + t * .48f),
                      (.43f + wave) * std::sin(u));
        };
        auto waist = [&](float u) { return at(.48f * std::cos(u), 1.95f, .34f * std::sin(u)); };
        V3 l = hem(a), q = hem(b), w = waist(a);
        V3 normal{std::cos(a), .1f, std::sin(a)};
        Color tone = coat * (i % 2 ? .93f : .56f);
        s.strip(l, w, waist(b), q, normal, tone);
        s.face(l, (l + q) * .5f + V3{0, -.09f - .14f * (i % 3), 0}, q, normal, tone);
        if (near)
            r.beam(l + normal * .011f, w + normal * .011f, .011f, i == 3 ? pink : oil);
    }
    for (float side : {-1.f, 1.f}) {
        auto p = [&](float x, float y, float z) { return at(x * side, y, z); };
        s.section(p(.253f, .14f, 0), p(.22f, 1.15f, 0), .073f, .105f, 1, voidInk, 6);
        s.section(p(.253f, .041f, .094f), p(.253f, .18f, .094f), .123f, .08f, 1.89f, oil, 7, 3);
        s.section(p(.253f, .16f, 0), p(.253f, .283f, 0), .119f, .098f, 1, brass * .44f, 6);
        V3 u = p(.526f, 2.8f, 0), e = p(.748f, 2.235f, .043f + side * sway),
           w = p(.88f + sway, 1.725f, .081f);
        s.section(e, u, .222f, .218f, 1, coat, 7, 3);
        s.section(w, e, .184f, .19f, 1, coat * .78f, 7, 3);
        for (int k = 0; k < 4; k++) {
            float h = k * .19f;
            s.section(w * (1 - h) + e * h, w * (.86f - h) + e * (h + .14f), .231f, .169f, 1, k ? coat : oil,
                      7);
        }
        s.face(u + V3{.12f * side, .105f, .21f}, p(.09f, 2.24f, .4f), p(.32f, 3.234f, .246f),
               {0, .2f, .98f}, coat * .71f);
        r.beam(p(.45f, 3.22f, .197f), p(.05f, 2.22f, .405f), .036f, oil);
        V3 hand = p(.915f + .061f * std::sin(t * 1.79f + side), 1.015f, .258f);
        s.section(hand, w, .042f, .079f, .92f, oil, 6, 3);
        r.organ(hand, {.107f, .125f, .067f}, oil, 0, 6);
        for (int j = 0; j < 4; ++j) {
            const V3 knuckle = hand + V3{.058f * (j - 1.5f), -.076f, .02f * j};
            V3 tip = knuckle + V3{-.058f * side, -.26f - .11f * (j % 3), .08f * std::sin(t * 3 + j)};
            r.tendon(knuckle, knuckle + V3{side * .111f, -.243f, .02f}, tip, .036f, oil, near ? 6 : 3);
        }
        auto pouch = p(.281f, 1.935f, .341f);
        r.box(pouch.x, pouch.y - .192f, pouch.z, .353f, .351f, .184f, brass * .64f);
        r.box(pouch.x, pouch.y + .037f, pouch.z + .021f, .366f, .108f, .197f, brass);
        if (side > 0) {
            r.box(pouch.x, pouch.y - .11f, pouch.z + .106f, .261f, .131f, .039f, voidInk);
            for (float sign : {-1.f, 1.f})
                r.organ(pouch + V3{sign * .066f, -.049f, .135f}, {.023f, .023f, .01f}, pink, 1, 5);
        }
    }
    // A cued intake of breath travels from mask to mask. Use precisely the
    // same 38-tick score as the server so the loudest face mouths that note.
    for (int k = -3; k <= 3; ++k) {
        float n = std::abs(k);
        float pulse = ticks < 420 && Haunting::voice(ticks) == k ? std::exp(-.08f * (ticks % 38)) : 0;
        float y = 4.24f - .201f * n + .057f * std::sin(t * 2.8f + k) + pulse * .086f;
        float x = .43f * k + .034f * std::cos(t * 2.1f + k);
        float radius = k ? .141f : .205f;
        V3 head = at(x, y, .215f - .017f * n), stem = at(x * .45f, 3.32f - .085f * n, .026f);
        s.section(collar, stem, .1f, .081f, 1, voidInk, 6);
        V3 bend = at(x * 1.02f, y - .445f, .066f);
        s.section(stem, bend, .077f, .064f, 1, oil, 6);
        s.section(bend, head, .066f, .079f, 1, voidInk, 6);
        r.organ(head, {radius * 1.08f, radius * 1.95f, radius * .91f}, voidInk, 0, 8);
        V3 mask = head + V3{0, .04f, radius * .22f};
        r.organ(mask, {radius, radius * 1.824f, radius * .84f}, jaw, 0, near ? 10 : 7);
        V3 mouth = mask + V3{0, -radius * .51f, .74f * radius};
        float breath = .37f + .1f * std::sin(t * 4 + k) + .58f * pulse;
        r.organ(mouth, {radius * .307f, radius * breath, radius * .247f}, voidInk, 0, 7);
        r.organ(mouth + V3{0, -.063f * radius, .214f * radius},
                {radius * .16f, radius * breath * .625f, radius * .047f}, pink * (.445f + pulse), 1, 6);
        for (float side : {-1.f, 1.f}) {
            V3 eye = mask + V3{side * radius * .42f, radius * .446f, radius * .674f};
            r.organ(eye, {radius * .196f, radius * .211f, radius * .18f}, voidInk, 0, 5);
            r.organ(eye + V3{0, 0, .149f * radius}, {.011f, .014f, .008f}, mint, 1, 5);
        }
    }
}

void undertide(Renderer &r, Vec centre, float t, float age, bool near) {
    // Three rings precede the breach. This precise footprint matches the
    // shared disturbance in Game::horrors, including the three-second warning.
    Sculpt s{r};
    for (int j = 0; j < 3; ++j) {
        float radius = 4.75f - std::fmod(age * 1.6f + j * 1.52f, 4.6f);
        auto point = [&](int i) {
            float a = i * 2 * pi / 40;
            return V3{centre.x + radius * std::cos(a), .053f + .013f * std::sin(t * 13 + i),
                      centre.z + radius * std::sin(a)};
        };
        V3 prev = point(0);
        for (int i = 1; i <= 40; ++i) {
            V3 curr = point(i);
            r.beam(prev, curr, .031f, (age < 3 ? blue : pink) * .64f, 1);
            prev = curr;
        }
    }
    float rise = std::min({1.f, (age - 2.42f) * 1.8f, (8 - age) * .51f});
    if (rise <= 0)
        return;
    float sink = 4.8f * (rise - 1);
    auto at = [&](float x, float y, float z) {
        return V3{centre.x + x, y + sink + .084f * std::sin(t * 2.f), centre.z + z};
    };
    // A drowned diving dress on four spindly legs, with the porthole of a
    // bathysphere where the face should have been.
    const V3 core = at(0, 2.85f, 0);
    r.organ(core, {1.63f, 1.43f, 1.47f}, coat * .86f, 0, 14);
    for (float side : {-1.f, 1.f}) {
        float step = .18f * std::sin(t * 2.35f + side);
        for (int j : {-1, 1}) {
            V3 base = at(side * .94f, 3.16f, j * .445f);
            V3 elbow = at(side * (j > 0 ? 1.81f : 2.1f), j > 0 ? 1.85f : 1.54f, j * 1.12f);
            V3 wrist = at(side * (1.84f + step), .58f, j * 1.53f + .18f);
            V3 palm = at(side * (1.61f + step), .23f, j * 1.79f + .13f);
            s.section(base, elbow, .554f, .378f, .97f, coat * .78f, 8, 3);
            for (int k = 0; k < 4; k++) {
                float a = .08f + .26f * k;
                V3 seam = base * (1 - a) + elbow * a;
                s.section(seam, seam + V3{0, -.126f, .016f * j}, .51f - .03f * k, .52f - .036f * k, 1,
                          k == 3 ? brass : coat * .46f, 7);
            }
            s.section(elbow, wrist, .163f, .092f, 1, oil, 7, 3);
            s.section(wrist, palm, .136f, .085f, 1, brass * .58f, 6, 3);
            r.organ(wrist, {.198f, .142f, .191f}, brass, 0, 7);
            for (int k = -1; k < 3; ++k) {
                V3 joint = palm + V3{.124f * (k - .51f), .11f, .2f * j};
                V3 finger = palm + V3{.21f * (k - .51f), -.29f + .046f * std::sin(k + t), .4f * j};
                s.section(palm, joint, .072f, .058f, 1, oil, 5);
                s.section(joint, finger, .065f, .015f, 1, brass, 5, 1);
            }
        }
        for (int i = 0; i < 3; i++) {
            float x = side * (.76f + .145f * i);
            r.tendon(at(side * .23f, 3.82f, 1.07f), at(x, 5.4f, -.31f), at(side * 1.38f, 2.57f, -.27f),
                     .084f, oil, 10);
        }
        V3 buoy = at(1.87f * side, 2.91f + step, -.3f);
        r.tendon(at(side * .56f, 4.11f, .01f), at(side * 1.85f, 4.42f, -.26f), buoy, .147f, voidInk, 9);
        r.organ(buoy, {.351f, .42f, .379f}, brass, 0, 8);
        s.section(buoy + V3{0, -.039f, 0}, buoy + V3{0, .072f, 0}, .366f, .366f, 1, pink, 9, 0, 1);
    }
    s.section(at(0, 3, .67f), at(0, 3, 1.45f), 1.13f, .987f, 1, brass * .76f, 14, 2);
    s.section(at(0, 3, 1.45f), at(0, 3, 1.534f), .876f, .857f, 1, voidInk, 14, 2);
    for (int i = 0; i < 12; i++) {
        float a = i * (pi / 6);
        r.organ(at(std::cos(a) * .926f, 3 + std::sin(a) * .926f, 1.46f), {.048f, .048f, .049f}, jaw, 0, 5);
    }
    for (int i = -1; i < 7; i++) {
        float a = i * (2 * pi / 7), h = i < 0 ? 0 : .55f;
        auto eye = at(std::cos(a) * h, 3 + std::sin(a) * h, 1.59f);
        float radius = i < 0 ? .31f : .135f;
        float open = .2f + .8f * std::abs(std::sin(t * 1.74f + i * .33f));
        r.organ(eye, {radius, radius * .64f * open, .075f}, mint * .85f, 1, 7);
        r.organ(eye + V3{radius * .31f * std::cos(t * 1.3f), 0, .064f},
                {radius * .25f, radius * .57f * open, .04f}, voidInk, 0, 6);
    }
    for (int i = -7; i <= 7; ++i) {
        float x = i * .108f;
        V3 root = at(x, 2.13f + x * x * .28f, 1.29f);
        V3 mid = at(x + .17f * std::sin(4 * t + i), 1.57f, 1.96f);
        V3 tip = at(x + .124f * std::cos(i + t * 3), .92f + .25f * std::cos(t * 4 + i * 8), 1.66f);
        r.tendon(root, mid, tip, .066f, i % 3 == 0 ? pink : Color{.68f, .064f, .28f}, near ? 8 : 4);
    }
}
} // namespace

void Renderer::horrors(const Game &g, Vec q) {
    const auto &room = world(g.bits).rooms[0];
    int ticks = g.time - g.haunt.choirAt;
    if (ticks >= 0 && ticks < 600 && dist(q, room) < 32)
        singer(*this, room, ticks, dist(q, room) < 16);
    float age = (g.time - g.haunt.breachAt) / 60.f;
    Vec b = g.haunt.breach;
    if (age >= 0 && age < 8 && dist(q, b) < 55)
        undertide(*this, b, g.time / 60.f, age, dist(q, b) < 23);
}
void Renderer::actor(const Actor &a, float t, Vec camera) {
    if (a.faction == 2) hollow(a, t, camera, nullptr);
    else human(a, t, camera);
}
void Renderer::hollow(const Actor &a, float t, Vec camera, const HollowRagdoll *body) {
    using Joint = HollowRagdoll::Point;
    auto vec = [](Joint p) { return V3{p.x,p.y,p.z}; };
    Vec pos = a.view(), f = front(a.yaw), side = right(a.yaw);
    const HollowRagdoll::Gait gait(a,t);
    const HollowRagdoll::Frame frame = body ? body->frame() : HollowRagdoll::Frame{
        {pos.x,gait.height,pos.z}, {side.x,0,side.z}, {0,1,0}, {f.x,0,f.z}};
    const V3 facing = vec(frame.facing), lateral = vec(frame.side), up = vec(frame.up);
    auto local = [&](float x,float y,float z) { return vec(frame.place({x,y,z})); };
    const float far = dist(camera,pos);
    const int detail = body ? body->lod(dist(camera,a.pos)) : far < 17 ? 2 : far < 28 ? 1 : 0;
    const bool close = detail == 2, middle = detail >= 1;
    const int kind = (a.look >> 4) & 3;
    constexpr Color hides[] = {{.212f,.115f,.168f}, {.127f,.254f,.114f}, {.246f,.116f,.369f}, {.502f,.457f,.427f}};
    constexpr Color signals[] = {pink, {.747f,1.f,.124f}, {1.f,.284f,.863f}, {.986f,.93f,.624f}};
    const Color skin = hides[kind], lichen{.355f,.436f,.272f};
    const Color signal = signals[kind]*(body ? .34f : 1.f);
    const float glow = body ? 0.f : 1.f;
    const size_t begin = data.size();
    Sculpt s{*this};
    constexpr int count = HollowRagdoll::rim;
    // Variable-width, hooked lashes. Each one shares its section vertices
    // at the joints so the interior of the curl stays continuous.
    for (int j = 0; j < HollowRagdoll::lashes; ++j) {
        const int steps = close ? 22 : middle ? 12 : 7;
        V3 old = vec(frame.place(gait.curl(j,0))), last{}, ridge = facing * .046f;
        for (int i = 1; i <= steps; i++) {
            float u = float(i) / steps;
            const Joint curl = gait.curl(j,u);
            V3 next = vec(body ? body->bend(j,u,frame,curl) : frame.place(curl));
            float width = .052f * (1 - u * .949f);
            V3 offset = Sculpt::unit(Sculpt::cross(facing, Sculpt::minus(next, old))) * width;
            if (i == 1)
                last = offset * 1.33f;
            V3 crown = facing * width;
            s.strip(old + last, old + ridge, next + crown, next + offset, facing, skin * .71f);
            s.strip(old + ridge, old + last * (-1), next + offset * (-1), next + crown, facing,
                    oil * .56f);
            if (middle)
                s.strip(old + last, old + last * (-1), next + offset * (-1), next + offset,
                        facing * (-1), ink);
            if (close && i % 3 == 1 && u < .76f) {
                V3 thorn = old + offset * 3.f + up * (-.027f);
                s.face(old + ridge, next + offset, thorn, facing, i % 2 ? green : oil);
            }
            old = next;
            last = offset;
            ridge = crown;
        }
    }
    for (int j = 0; j < count; j++) {
        float angle = gait.angle(j);
        float dx = std::cos(angle), dy = std::sin(angle);
        V3 node = body ? vec(body->pose()[j]) : local(dx * .505f, dy * .544f, 0);
        V3 radial = lateral * dx + up * dy, across = up * dx + lateral * (-dy);
        float open = body ? .18f : std::min(1.f, .17f + 3.4f * std::abs(std::sin(t * 1.32f + .16f * j)));
        if (!middle) {
            float next = angle + 2 * pi / count;
            beam(node, body ? vec(body->pose()[(j+1)%count]) : local(.505f * std::cos(next), .544f * std::sin(next), 0), .124f, skin);
            s.face(node + facing * .144f + lateral * .093f, node + facing * .144f + lateral * (-.093f),
                   node + facing * .144f + up * .08f, facing, signal, glow);
            continue;
        }
        organ(node, {.18f, .161f, .148f}, skin, 0, 6);
        V3 edge = node + radial * .182f;
        for (float sign : {-1.f, 1.f}) {
            V3 tip = edge + across * (sign * .044f) + facing * .141f;
            s.face(node + across * (.159f * sign), node + facing * .148f, tip, facing, skin * .65f);
            // Two worn ivory keys from each socket.
            V3 anchor = node + across * (.05f * sign) + radial * (-.09f) + facing * .061f;
            float length = .138f + .037f * std::sin(2.5f * j + t + sign);
            V3 end = anchor + radial * (-length) + facing * .036f;
            s.section(anchor, end, .047f, .026f, .93f, j % 3 ? jaw : jaw * .7f, 4, 2);
        }
        V3 eye = node + facing * .161f;
        V3 reach = lateral * (.109f - .013f * std::abs(dx)) + up * (dx * dy * .047f);
        V3 height = up * (open * .05f), glint = eye + facing * .009f;
        for (float sign : {-1.f, 1.f}) {
            V3 lid = eye + height * sign;
            s.face(eye + reach, eye + reach * (-1), lid, facing, signal, glow);
            for (float end : {-1.f, 1.f}) {
                V3 rim = eye + reach * end;
                s.face(rim, lid, lid + up * (sign * .039f) + facing * (-.028f), facing, oil);
                s.face(rim + reach * (end * .29f), rim + facing * .005f, lid, facing, voidInk);
            }
            s.face(glint + lateral * .018f, glint + lateral * (-.018f), glint + height * sign, facing,
                   voidInk);
        }
        if (close) {
            s.face(glint + lateral * .029f, glint + lateral * .044f,
                   glint + lateral * .038f + up * (.019f * open), facing, jaw, glow);
            for (int k = 0; k < 2; k++) {
                float fall = .14f + .18f * std::abs(std::sin(j * 8.f + k));
                V3 base = node + radial * .10f + across * (k ? .084f : -.053f);
                V3 point = base + up * (-fall) + radial * .064f;
                s.face(base + facing * .066f, base + across * .063f, point, facing,
                       k ? oil : green * .65f);
            }
        }
    }
    // All four forms retain the hollow centre. Their identifying organs
    // follow the rim when it tips over. The phosphor dies with the animal.
    if (kind == 1) {
        // A pair of distended bladders enclosed by dark cartilage.
        for (float hand : {-1.f,1.f}) {
            const float pulse = body ? .77f : 1.f + .058f*std::sin(4*t + hand);
            V3 sac = local(hand*.616f,-.327f,-.046f);
            organ(sac,{.274f*pulse,.361f*pulse,.249f*pulse},lichen*.77f,0,middle?8:4);
            V3 eye = sac + facing*.172f;
            organ(eye,{.208f*pulse,.272f*pulse,.141f*pulse},signal,glow,middle?6:4);
            if (middle) {
                for (int k=-1;k<=1;++k) {
                    V3 top = sac + up*(.295f*pulse) + lateral*(k*.087f);
                    V3 mid = sac + lateral*(k*.182f*pulse) + facing*((k?.243f:.33f)*pulse);
                    V3 end = sac + up*(-.296f*pulse) + lateral*(k*.074f);
                    s.section(top,mid,.041f,.022f,1,skin,4);
                    s.section(mid,end,.022f,.047f,1,skin,4);
                }
                s.section(sac+up*(-.245f),local(hand*.314f,-.584f,.194f),.092f,.047f,1,green,5,2);
            }
        }
    } else if (kind == 2) {
        // Two broken semicircles surrounding the upper lashes. The charge
        // bridges small discontinuities, never closes the gap above the head.
        for (float hand : {-1.f,1.f}) {
            auto vane = [&](float u) {
                float theta = .18f + u*1.267f;
                return local(hand*.966f*std::cos(theta),.33f+1.106f*std::sin(theta),
                             .039f+.048f*std::sin(4*u));
            };
            V3 last = local(hand*.501f,.127f,-.044f);
            for (int i=0;i<=8;++i) {
                V3 p = vane(i*.125f);
                if (middle) {
                    s.section(last,p,.047f,.034f,1,oil,5);
                    if (i) s.section(last+facing*.04f,p+facing*.04f,.018f,.014f,1,signal,4,0,glow);
                    if (i>1 && !(i%2)) {
                        V3 spike = p + lateral*(hand*.091f) + up*(i*.024f);
                        s.section(p,spike,.057f,.003f,1,skin,5);
                    }
                } else beam(last,p,.026f,signal,glow);
                last = p;
            }
            if (!body && middle) {
                V3 node = vane(.375f);
                V3 tooth = local(.581f*hand,.625f,.089f);
                V3 arc = (tooth+node)*.5f + lateral*(.048f*std::sin(17*t+hand));
                beam(node,arc,.011f,signal,1);
                beam(arc,tooth,.009f,signal,1);
            }
        }
    } else if (kind == 3) {
        // Extended drooping mandible, dotted with pale nodules.
        V3 chin = local(0,body ? -.84f : -.999f+.048f*std::sin(t*2),.165f);
        organ(chin,{.221f,.171f,.165f},skin,0,middle?7:4);
        for (float hand : {-1.f,1.f}) {
            V3 hinge = local(hand*.415f,-.324f,.012f);
            V3 bend = local(hand*.34f,-.837f,.077f);
            s.section(hinge,bend,.123f,.098f,1,skin,middle?7:4);
            s.section(bend,chin,.101f,.128f,1,skin,middle?7:4);
            if (middle) {
                for (int k=0;k<3;++k) {
                    float u = .19f+k*.296f;
                    V3 base = chin*(1-u)+bend*u+facing*.094f;
                    s.section(base,base+up*(.164f+.091f*u),.056f,.005f,1,jaw,5);
                }
                for (int k=0;k<5;++k) {
                    float a = k*.305f-.521f, r = k%2 ? .081f : .116f;
                    V3 cyst = local(hand*.659f*std::cos(a),.686f*std::sin(a),.043f);
                    organ(cyst,{r,r,r},jaw*.717f,0,5);
                    organ(cyst+facing*r,{r*.54f,r*.54f,r*.29f},signal,glow,4);
                }
            }
        }
    }
    for (int j = 0; j < HollowRagdoll::legs; j++) {
        const auto limb = gait.limb(j);
        auto at = [&](int k) { return vec(body ? body->pose()[HollowRagdoll::leg(j)+k] : frame.place(limb[k])); };
        V3 shoulder = at(0), knee = at(1), ankle = at(2), heel = at(3), toe = at(4);
        if (middle) {
            s.section(shoulder, knee, .062f, .039f, 1, oil, 5, 3);
            s.section(knee, ankle, .042f, .028f, 1, brass * .87f, 5);
            s.section(ankle, heel, .041f, .025f, 1, brass * .73f, 5);
            s.section(heel, toe, .046f, .005f, 1, jaw * .79f, 5);
            for (V3 joint : {knee, ankle, heel}) {
                s.section(joint + facing * (-.051f), joint + facing * .051f, .062f, .052f, 1,
                          brass * .63f, 6, 3);
                if (close)
                    s.section(joint + facing * .051f, joint + facing * .065f, .034f, .016f, 1, oil, 5,
                              2);
            }
            // Silt-stained strips of a long-vanished diving suit.
            if (close) {
                auto half = shoulder * .47f + knee * .53f;
                s.section(shoulder, half, .086f, .073f, 1, green * .76f, 6, 1);
                s.section(half, half * .89f + knee * .11f, .081f, .079f, 1, brass, 6, 2);
                for (int i = 0; i < 3; i++) {
                    float u = i * .21f + .15f;
                    V3 top = shoulder * (1 - u) + knee * u;
                    V3 rag = top + up * (-.16f - .38f * std::abs(std::sin(j + i * 3.5f))) +
                             lateral * (.07f * std::sin(t * 2 + i));
                    s.face(top + lateral * .1f + facing * .041f,
                           top + lateral * (-.1f) + facing * .041f, rag, facing,
                           (i == 1 && j == 4) ? lichen : green * .49f);
                }
            }
        } else {
            beam(shoulder, knee, .052f, ink);
            beam(knee, ankle, .035f, ink);
            beam(ankle, heel, .03f, ink);
            beam(heel, toe, .025f, ink);
        }
    }
    // Pigment follows the tumbling rim, never the world axes.
    const V3 center = vec(frame.center);
    for (size_t i = begin; i < data.size(); i++) {
        V3 d = Sculpt::minus(data[i].p,center);
        auto project = [&](V3 axis) { return d.x*axis.x + d.y*axis.y + d.z*axis.z; };
        data[i].paint = {project(lateral),project(up),project(facing)};
    }
}
} // namespace dc
