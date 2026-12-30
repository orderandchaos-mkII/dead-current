#include "ragdoll.hpp"
#include "render.hpp"
#include "rig-physics.hpp"
#include "sculpt.hpp"
#include "coat-sleeve.hpp"

namespace dc {
namespace {
using namespace rig;
static_assert(CountNodes==Ragdoll::count);
// Verlet deltas are metres per 60 Hz step. Track the kinetic budget before
// projection so a compressed link cannot act as a spring when it is released.
// Treat a socket as more massive than a foot or the end of a feeler.
template<size_t N> float mass(int j) {
    if constexpr (N == Ragdoll::count) return 1.f/inverseMass[j];
    else if constexpr (N == VisitorFall::count) return j<VisitorFall::core?2.f:.64f;
    else return j < HollowRagdoll::rim ? 2.85f : j < HollowRagdoll::lash(0) ? .7f : .21f;
}
template<size_t N> float integrate(array<P,N> &points, array<P,N> &previous, float drag) {
    float kinetic=0;
    for (size_t i=0; i<N; ++i) {
        P p=points[i], d=(p-previous[i])*drag - Y*(9.81f*h*h);
        // Ground drag and the articulated load dissipate lateral travel
        // more quickly than the free fall of the torso.
        d.x*=.98f;
        d.z*=.98f;
        if (sq(d)>.12f*.12f) d=unit(d)*.12f;
        previous[i]=p;
        points[i]=p+d;
        kinetic+=mass<N>(i)*sq(d);
    }
    return kinetic;
}
template<size_t N> bool atRest(const array<P,N> &points, array<P,N> &previous, const array<P,N> &contact,
                               float kinetic, float friction, int &still, int &age) {
    float peak=0, energy=0;
    for (size_t i=0; i<N; ++i) {
        P d=points[i]-previous[i];
        peak=std::max(peak,sq(d));
        if (sq(contact[i])>0) {
            // Inelastic normal contact and once-per-tick sliding friction.
            if (contact[i].x) d.x=0;
            if (contact[i].y) d.y=0;
            if (contact[i].z) d.z=0;
            d=d*std::max(0.f,1-friction/std::sqrt(sq(d)+1e-10f));
        }
        if (sq(d)>.12f*.12f) d=unit(d)*.12f;
        energy+=mass<N>(i)*sq(d);
        previous[i]=d;
    }
    const float scale=energy>kinetic ? std::sqrt(kinetic/energy) : 1.f;
    for(size_t i=0;i<N;i++) previous[i]=points[i]-previous[i]*scale;
    still=peak<.0012f*.0012f ? still+1 : 0;
    ++age;
    return still>=18 || age>=240;
}
// Pick a side if a gate starts to close around a torso. Apply the sweep
// only where a moving leaf actually touches a joint. A remote snapshot can
// skip travel ticks or even arrive with the gate fully seated.
template<size_t N> int closingDoor(const array<P,N> &points,WorldState before,WorldState after,int current,
                                   const float *shell=nullptr) {
    if (current && open(after,std::abs(current)-1)) current=0;
    if (current || (before.doors==after.doors && before.rails==after.rails)) return current;
    const auto &doors=world(after).barriers();
    constexpr int core=N==Ragdoll::count ? 6 : N==VisitorFall::count ? VisitorFall::core : HollowRagdoll::rim;
    for (int i=0;i<int(doors.size());i++) {
        if (open(after,i) || (before.aperture(i)<=after.aperture(i) && !open(before,i))) continue;
        const auto slab=doors[i].shape();
        float side=0;
        bool caught=false;
        for(int j=0;j<core;j++) {
            side+=points[j].z-slab.z;
            // A swinging bell or a CRT housing may already touch a
            // moving leaf without any joint centre entering the gate.
            caught |= inside(xz(points[j]),slab,shell?shell[j]:0.f);
        }
        if(caught) return side>=0 ? i+1 : -(i+1);
    }
    return current;
}
template<size_t N> bool doorClosedOn(const array<P,N> &points, WorldState before, WorldState after, float radius) {
    const auto &doors = world(after).barriers();
    for (size_t i=0; i<doors.size(); ++i)
        if (after.aperture(i)<before.aperture(i) &&
            gateContact(after,i,doors[i],[&](const Block &leaf) {
                for (P p:points)
                    if (inside(xz(p),leaf,radius)) return true;
                return false;
            })) return true;
    return false;
}
void floorSkin(vector<Vertex> &data, size_t first, WorldState terrain) {
    // Compress loose hems near the floor without flattening distinct faces
    // onto the same plane, which would make their ink outlines flicker.
    for (size_t i=first; i<data.size(); ++i) {
        V3 &p = data[i].p;
        float ground = elevation({p.x, p.z}, terrain);
        float y = p.y - ground;
        if (y < .027f) p.y = ground + .003f + .024f / (1.f + (.027f - y) / .024f);
    }
}

// Retain the runner's own motion separately from the incoming impact.
P momentum(const Actor &a) {
    const Vec delta=a.carry();
    const float gain=std::min(a.jump>0 ? .57f : .293f,(a.jump>0?2.35f:1.61f)/std::max(.01f,a.speed));
    const float vertical=a.jump>0 ? clamp(a.ascent/16.f,-5.1f,3.1f) : 0;
    return {delta.x*gain,vertical,delta.z*gain};
}
bool inRegion(int i,Zone zone) {
    switch (zone) {
    case Zone::Head: return i==Skull;
    case Zone::Chest: return i==Front || i==SpinePad || i==ShoulderL || i==ShoulderR;
    case Zone::Abdomen: return i==HipL || i==HipR || i==SpinePad;
    case Zone::LeftArm:  case Zone::RightArm: {
        const int side=zone==Zone::RightArm;
        return i==ShoulderL+side || i==ElbowL+side || i==HandL+side;
    }
    case Zone::LeftLeg: case Zone::RightLeg: {
        const int side=zone==Zone::RightLeg;
        return i==HipL+side || i==KneeL+side || i==AnkleL+side || i==ToeL+side;
    }
    default: return false;
    }
}
// Add velocity once, after placement. Nearby joints yield before the rest
// of the body. The moment about the centre of mass turns an off-centre
// hit into a shoulder roll or a twist of the rim.
template<size_t N> void transfer(const Actor &a,const FallImpulse &hit,WorldState bits,
                                 const array<P,N> &points,array<P,N> &previous) {
    if(!hit.active() || !hit.valid()) return;
    constexpr bool beast=N!=Ragdoll::count;
    const Vec at=a.pos+hit.offset(),v=hit.velocity();
    const P point{at.x,a.floor(bits)+hit.height(),at.z};
    const P incoming{v.x,hit.vertical(),v.z};
    array<float,N> weight{};
    P center{};
    float massSum=0,peak=0;
    for(int i=0;i<int(N);++i) {
        const float m=mass<N>(i);
        center=center+points[i]*m;
        massSum+=m;
        const float proximity=1.f/(1.f+5.f*sq(points[i]-point));
        // A hand crossing the chest should not take a torso contact. For
        // a Hollow, use its current pose rather than the human zone names.
        weight[i]=beast ? proximity*proximity : proximity*(inRegion(i,hit.zone)?1.f:.12f);
        peak=std::max(peak,weight[i]);
    }
    center=center*(1.f/massSum);
    P spin=cross(point-center,incoming)*(beast?.34f:.47f);
    if(sq(spin)>1.44f) spin=unit(spin)*1.2f;
    for(int i=0;i<int(N);++i) {
        const float local=weight[i]/peak;
        const float carry=beast?.235f:.335f;
        P kick=incoming*(carry+local*(beast?.75f:1.08f))+cross(spin,points[i]-center);
        // A strike can fold a torso downward but cannot give a grounded
        // body an upward kick. Limbs can still rotate around their joints.
        kick.y=clamp(kick.y,-2.25f,a.jump>0 && a.ascent>0?.27f:0.f);
        P speed=(points[i]-previous[i])*(1.f/h)+kick;
        const float cap=beast?4.2f:4.9f;
        const float horizontal=std::hypot(speed.x,speed.z);
        if(horizontal>cap) { speed.x*=cap/horizontal;speed.z*=cap/horizontal; }
        speed.y=clamp(speed.y,-5.7f,3.37f);
        previous[i]=points[i]-speed*h;
    }
}

// Use the same search skeleton for live equipment and the first frame of
// a fall. The prerecorded mesh cannot change headgear when a rival loots.
bool searchJoints(const MotionBank &motion,float phase,Pose &joints) {
    V3 m[26*4];
    if(!motion.sample(Motion::Search,phase,0,m))return false;
    constexpr int bone[]{6,16,11,21,2,2,5,7,17,8,18,9,19,12,22,13,23};
    static_assert(std::size(bone)==CountNodes);
    for(int i=0;i<CountNodes;i++) {
        const V3 *b=m+bone[i]*4;
        const P p=bindPose[i];
        joints[i]=b[0]*p.x+b[1]*p.y+b[2]*p.z+b[3];
    }
    return true;
}
} // namespace

void Ragdoll::start(const Actor &a, Vec push, unsigned seed, WorldState bits,
                    int frame,int actor,const MotionBank *motion,FallImpulse hit) {
    cached.reset();
    if (!std::isfinite(a.pos.x+a.pos.z+a.yaw+a.jump+a.lean+a.speed+a.pitch) ||
        a.jump<0 || a.jump>3 || a.speed<0 || a.speed>=30 || std::abs(a.lean)>.31f) {
        sleeping = true;
        outfit = -1;
        return;
    }
    age = still = sweep = 0;
    remainder = 0;
    sleeping = false;
    origin = a.pos;
    terrain = bits;
    outfit = a.costume();
    clothes=FallenLook::capture(a);
    pack = (a.look & 4) || a.faction == scavFaction;
    auto noise = [&] {
        seed = 1664525u * seed + 1013904223u;
        return float(seed >> 8) * (2.f / 16777216) - 1;
    };
    const Vec f = front(a.travelYaw()), l = right(a.travelYaw()) * -1;
    P forward{f.x, 0, f.z}, left{l.x, 0, l.z};
    if (!std::isfinite(push.len()) || push.len() < .03f)
        push = f * (noise() > .15f ? 1.1f : -1.15f);
    push = push * (clamp(push.len(), 1.f, 1.85f) / push.len());
    const P impulse=hit.active() ? P{} : P{push.x, 0, push.z};
    // Match the running, searching, crouched or prone pose. Bind space has
    // positive X to the left, opposite the procedural figure's coordinates.
    const HumanPose pose(a,frame*tick,true);
    Pose rest=jointsOf(a,pose);
    if(a.faction==scavFaction && (a.look&scavSearch) && motion)
        searchJoints(*motion,HumanPose::searchTime(frame,actor),rest);
    const P drift=momentum(a);
    float kick=noise()*.37f;
    const float base = a.floor(bits) + a.jump;
    for (int i = 0; i < count; i++) {
        P t = rest[i];
        float upper = clamp((bindPose[i].y - .37f) * 1.02f, 0.f, 1.f);
        P p = a.fall.active()?P{a.pos.x,base-a.jump,a.pos.z}+a.fall.point(i):
                             P{a.pos.x,base,a.pos.z}+left*t.x+Y*t.y+forward*t.z;
        float side = t.x > 0 ? 1.f : -1.f;
        P v = drift * (a.jump>0 ? 1.f : .27f+.73f*upper) + impulse * (.1f + upper * .93f) + forward * (side * kick * upper) + left * (.085f * noise());
        if (i >= ElbowL)
            v = v + left * (side * (.58f + .32f * noise())) + Y * (noise() * .48f);
        if (i == Skull)
            v = v + impulse * .28f;
        points[i] = p;
        previous[i] = p - v * h;
    }
    place(bits);
    // Resolve the ground under each boot before the first integration.
    // On a steep grade the back foot can be higher than a prone hip.
    Pose velocity{};
    bool obstructed=false;
    for(int j=0;j<count;j++) {
        velocity[j]=points[j]-previous[j];
        const float floor=elevation(xz(points[j]),bits)+radius[j];
        obstructed |= points[j].y+.02f<floor;
        points[j].y=std::max(floor,points[j].y);
    }
    const int settle=obstructed?4:0;
    for(int i=0;i<settle;i++) {
        previous=points;
        step(bits);
    }
    age=still=0;
    for(int j=0;j<count;j++) previous[j]=points[j]-velocity[j];
    transfer(a,hit,bits,points,previous);
}

void Ragdoll::place(WorldState bits) {
    // The actor collider is centred on the player. A prone pose extends far
    // enough behind that circle for both boots to start across a thin wall.
    // Pick the closest clear direction before imparting any collision energy.
    const P pivot{origin.x, 0, origin.z};
    if (dist(origin, xz(mid(points[HipL], points[HipR]))) > .5f) {
        auto clear = [&](P p, float r) {
            Vec delta = xz(p) - origin;
            int steps = 1 + int(delta.len() / .19f);
            for (int i = 1; i <= steps; i++)
                if (blocked(origin + delta * (float(i) / steps), bits, r))
                    return false;
            return true;
        };
        for (int trial = 0; trial < 16; trial++) {
            float angle = ((trial + 1) / 2) * (trial % 2 ? 1.f : -1.f) * pi / 8;
            float c = std::cos(angle), s = std::sin(angle);
            Pose next;
            int i = 0;
            for (; i < count; i++) {
                P d = points[i] - pivot;
                next[i] = pivot + P{d.x * c + d.z * s, d.y, d.z * c - d.x * s};
                if (!clear(next[i], i == SpinePad && pack ? .212f : radius[i]))
                    break;
            }
            if (i == count) {
                for (int j = 0; j < count; j++)
                    previous[j] = next[j] + (previous[j] - points[j]);
                points = next;
                return;
            }
        }
    }
    // A leaning shoulder or an outstretched hand can also intersect a jamb.
    // Project its initial position without converting that offset to speed.
    const auto &doors = world(bits).barriers();
    for (int i = 0; i < count; i++) {
        float r = i == SpinePad && pack ? .212f : radius[i];
        P old{origin.x, points[i].y, origin.z}, d = points[i] - old;
        int steps = 1 + int(std::sqrt(sq(d)) / .16f);
        for (int j = 1; j <= steps; j++) {
            P p = old + d * (1.f / steps), normal{};
            for (auto b : spatial(bits).get(xz(p)).solid)
                collide(p, old, *b, r, normal, bits);
            for (unsigned k = 0; k < doors.size(); k++)
                gateSolids(bits,k,doors[k],[&](Block leaf){collide(p,old,leaf,r,normal,bits);});
            old = p;
        }
        previous[i] = old + (previous[i] - points[i]);
        points[i] = old;
    }
}

void Ragdoll::advance(float dt, WorldState bits) {
    if (outfit < 0 || !std::isfinite(dt) || dt <= 0)
        return;
    const auto before=terrain;
    if (sleeping) {
        if (terrain.doors == bits.doors && terrain.rails == bits.rails)
            return;
        sleeping = !doorClosedOn(points,terrain,bits,.21f);
        terrain = bits;
        if (sleeping)
            return;
        cached.reset();
        still = 0;
        age = 90;
    }
    sweep=closingDoor(points,before,bits,sweep);
    terrain = bits;
    // Never replay a long pause with an unbounded number of CPU steps.
    remainder += std::min(dt, 6 * h);
    for (int i = 0; i < 6 && !sleeping && remainder >= h - .000001f; i++) {
        remainder = std::max(0.f, remainder - h);
        step(bits);
    }
}

void Ragdoll::step(WorldState bits) {
    Contacts contacts(bits, xz(mid(points[HipL],points[HipR])), 2.3f,sweep);
    Pose contact{};
    const float kinetic=integrate(points,previous,age > 100 ? .912f : .988f);
    for (int pass = 0; pass < 5; pass++) {
        constrain(points,age);
        for (int i = 0; i < count; i++) {
            const float r = i == SpinePad && pack ? .212f : radius[i];
            contacts.project(points[i],previous[i],r,contact[i]);
        }
    }
    sleeping = atRest(points,previous,contact,kinetic,age > 55 ? .0042f : .0023f,still,age);
}

namespace {
Basis align(Basis parent, P source, P target) {
    // Shortest swing keeps the limb's existing twist around its axis.
    P a = unit(parent.apply(source)), b = unit(target, a);
    P axis = cross(a, b);
    float cosine = dot(a, b);
    auto rotate = [&](P v) {
        if (cosine < -.9998f) {
            P n = unit(cross(a, std::abs(a.y) < .9f ? Y : X));
            return n * (2 * dot(n, v)) - v;
        }
        P delta = cross(axis, v);
        return v + delta + cross(axis, delta) * (1 / (1 + cosine));
    };
    return {rotate(parent.x), rotate(parent.y), rotate(parent.z)};
}

void palette(const Pose &p,V3 *matrices,const Pose &rest=bindPose) {
    auto put = [&](int joint, Basis b, P source, P target) {
        V3 *m = matrices + 4 * joint;
        m[0] = xyz(b.x);
        m[1] = xyz(b.y);
        m[2] = xyz(b.z);
        m[3] = xyz(target - b.apply(source));
    };
    P hips = mid(p[HipL], p[HipR]), origin = mid(rest[HipL], rest[HipR]);
    P shoulders = mid(p[ShoulderL], p[ShoulderR]), collar = mid(rest[ShoulderL], rest[ShoulderR]);
    Basis core = align(torso(p), collar - origin, shoulders - hips);
    for (int i = 0; i <= 3; i++)
        put(i, core, origin, hips);
    Basis head = align(core, rest[Skull] - collar, p[Skull] - shoulders);
    put(4, head, collar, shoulders);
    put(5, head, rest[Skull], p[Skull]);
    for (int i = 0; i < 2; i++) {
        int joint = 6 + 10 * i;
        auto link = [&](int k, Basis parent, int a, int b) {
            a += i;
            b += i;
            Basis local = align(parent, rest[b] - rest[a], p[b] - p[a]);
            put(joint + k, local, rest[a], p[a]);
            return local;
        };
        Basis thigh = link(0, core, HipL, KneeL);
        Basis shin = link(1, thigh, KneeL, AnkleL);
        Basis boot = link(2, shin, AnkleL, ToeL);
        put(joint + 3, boot, rest[ToeL + i], p[ToeL + i]);
        put(joint + 4, core, collar, shoulders);
        Basis arm = link(5, core, ShoulderL, ElbowL);
        Basis sleeve = link(6, arm, ElbowL, HandL);
        for (int k = 7; k <= 9; k++)
            put(joint + k, sleeve, rest[HandL + i], p[HandL + i]);
    }
}

// The motion bank is baked for eight original costumes. A fitted raider
// instead uses the live mesh in a neutral, unarmed pose. Derive the rest
// joints from that very pose, then attach the panels to the fallen limbs.
void fittedSkin(Renderer &r,const Pose &p,const FallenLook &clothes,int costume) {
    Actor a{};
    clothes.restore(a,costume);
    a.hp=maxHealth;
    a.swing.grip=Grip::Fists;
    HumanPose pose(a,0,true);
    pose.fitting=true;
    V3 matrices[26*4];
    palette(p,matrices,jointsOf(a,pose));
    vector<GarmentRange> seams;
    seams.reserve(64);
    r.human(a,0,{},0,{},1,-1,nullptr,nullptr,false,true,&seams);
    for(size_t i=0;i<seams.size();++i) {
        const auto &s=seams[i];
        const size_t end=i+1<seams.size()?seams[i+1].begin:r.data.size();
        const int leg=s.side>0?16:6;
        int bone=0,second=0;
        float mix=0;
        switch(s.part) {
        case GarmentRange::Head:case GarmentRange::HeadCover:case GarmentRange::Eyewear:
        case GarmentRange::Respirator:case GarmentRange::Guard:case GarmentRange::Headlamp:
            bone=5;break;
        case GarmentRange::Hose:bone=5;mix=s.side;break;
        case GarmentRange::Pauldron:case GarmentRange::Upper:bone=leg+5;break;
        case GarmentRange::Sleeve:bone=leg+6;break;
        case GarmentRange::Boot:bone=leg+2;break;
        case GarmentRange::Calf:case GarmentRange::Shin:bone=leg+1;break;
        case GarmentRange::Knee:bone=leg;second=leg+1;mix=.5f;break;
        case GarmentRange::Thigh:bone=leg;break;
        default:break; // Back, chest, belt and lowered hood follow the trunk.
        }
        const auto rotate=[&](int index,V3 v) {
            const auto *m=matrices+index*4;
            return m[1]*v.y+m[2]*v.z-m[0]*v.x;
        };
        for(size_t j=s.begin;j<end;++j) {
            auto &v=r.data[j];
            v.paint=v.p;
            if(s.part==GarmentRange::Hem) {
                second=s.side?leg:v.p.x>0?16:6;
                mix=clamp((pose.hip.y+.025f-v.p.y)*2.45f,0.f,1.f);
            }
            V3 at=rotate(bone,v.p)+matrices[bone*4+3],normal=rotate(bone,v.n);
            if(mix>0) {
                at=at*(1-mix)+(rotate(second,v.p)+matrices[second*4+3])*mix;
                normal=unit(normal*(1-mix)+rotate(second,v.n)*mix,normal);
            }
            v.p=at;
            v.n=normal;
        }
    }
}

// A distant body keeps the costume colour, helmet, pack and articulated limbs.
// Six-sided sections also work when the optional motion bank is unavailable.
void silhouette(vector<Vertex> &out,const Pose &p,int outfit,bool pack,const FallenLook &clothes) {
    constexpr Color coats[] = {wear::issueCloth[1],wear::issueCloth[2],wear::issueCloth[3],
                               wear::issueCloth[4],wear::issueCloth[0],{.215f,.239f,.43f},
                               {.172f,.18f,.305f},{.285f,.375f,.28f}};
    Color coat = coats[outfit], dark{.112f, .108f, .155f}, leather{.36f, .225f, .14f};
    auto dye=[&](int slot,Color fallback) {
        return clothes.style.line(slot)?wear::dyed(clothes.style,slot):fallback;
    };
    const bool player=clothes.gear&FallenLook::PlayerKit;
    if(player)coat=wear::Sleeves(clothes.style).cloth;
    const auto crown=clothes.gear&1?Color{.9f,.84f,.68f}:
                     dye(wear::Hat,outfit>=5?dark:coat);
    Basis frame = torso(p);
    auto tube = [&](P start, P end, float a, float b, Color c,bool caps=true) {
        P axis = unit(end - start), across = unit(cross(axis, std::abs(axis.y) < .94f ? Y : X));
        P depth = cross(axis, across);
        constexpr float k = .8660254f;
        P radial[] = {across,      across * .5f + depth * k,  depth * k - across * .5f,
                      across * -1, across * -.5f - depth * k, across * .5f - depth * k};
        auto v = [&](P point, P normal) {
            return Vertex{xyz(point), c, xyz(normal), 0, xyz(point - start)};
        };
        for (int i = 0, j = 5; i < 6; j = i++) {
            P x = radial[j], y = radial[i];
            P l = start + x * a, r = start + y * a, m = end + y * b, n = end + x * b;
            out.insert(out.end(), {v(l, x), v(r, y), v(m, y), v(m, y), v(n, x), v(l, x)});
            if (caps && i > 0 && i < 5) {
                P down = axis * -1;
                out.insert(out.end(), {v(start + across * a, down), v(r, down), v(l, down),
                                       v(end + across * b, axis), v(n, axis), v(m, axis)});
            }
        }
    };
    P hip = mid(p[HipL], p[HipR]), shoulder = mid(p[ShoulderL], p[ShoulderR]);
    const auto armour=clothes.fit.body(clothes.gear);
    const Color chestCloth=player && armour!=None?
          (armour==Carapace?Color{.238f,.293f,.388f}:Color{.264f,.417f,.344f}):coat;
    const bool cape=player?clothes.style.torso()==2:outfit==1;
    tube(hip-frame.y*.111f,shoulder+frame.y*.078f,cape?.305f:.216f,.235f,chestCloth);
    if(player) {
        const auto gear=clothes.gear;
        const auto chest=mid(hip,shoulder);
        if(clothes.fit.rig()) {
            const auto pouch=chest+frame.z*.227f-frame.y*((gear&2)?.018f:.113f);
            tube(pouch-frame.x*.129f,pouch+frame.x*.129f,.086f,.086f,leather);
        }
        if(pack && (gear&4)) {
            const auto shape=wear::bags[clothes.fit.pack(gear)-Satchel];
            const auto at=chest-frame.z*(.195f+shape.depth)+frame.y*((shape.level-.5f)*.47f);
            tube(at-frame.y*shape.half,at+frame.y*shape.half,shape.width,shape.width,shape.cloth);
        }
    } else if (pack)
        tube(p[SpinePad] - frame.y * .241f - frame.z * .121f,
             p[SpinePad] + frame.y * .16f - frame.z * .121f, .18f, .177f, leather);
    P helmet = unit(p[Skull] - shoulder, frame.y);
    tube(p[Skull] - helmet * .165f, p[Skull] + helmet * .147f, .131f, .167f, crown);
    tube(p[Skull] + frame.z * .098f, p[Skull] + frame.z * .182f, .12f, .083f, dark);
    for (int i = 0; i < 2; i++) {
        P leg = p[HipL + i], knee = p[KneeL + i], foot = p[AnkleL + i];
        P elbow = p[ElbowL + i], hand = p[HandL + i];
        tube(leg, knee, .132f, .112f, dye(wear::Trousers,outfit >= 4 && outfit < 7 ? coat : dark));
        tube(knee, foot, .109f, .086f, dark);
        tube(foot - (p[ToeL + i] - foot) * .43f, p[ToeL + i], .095f, .066f, dye(wear::Boots,dark));
        tube(p[ShoulderL + i], elbow, .124f, .097f, coat,false); // both ends inside the adjoining limbs
        tube(elbow, hand, .095f, .068f, coat * .74f);
        tube(hand, hand + unit(hand - elbow) * .085f, .076f, .054f, dark);
    }
}
} // namespace

bool Renderer::searchActor(const Actor &a,float phase,float base) {
    const V3 at{a.pos.x,base,a.pos.z};
    if(!(a.look&1))return motions.append(data,a.costume(),Motion::Search,phase,pi-a.yaw,at);
    Pose joints;
    if(!searchJoints(motions,phase,joints))return false;
    const Vec f=front(a.yaw),l=right(a.yaw)*-1.f;
    for(auto &p:joints)p=at+P{l.x,0,l.z}*p.x+Y*p.y+P{f.x,0,f.z}*p.z;
    fittedSkin(*this,joints,FallenLook::capture(a),a.costume());
    return true;
}

// The living rig uses the exact joints seen by the shot solver. The
// player gets the limbs below their eyes, without a camera inside a hood.
void Renderer::thrownActor(const Actor &a,WorldState bits,Vec camera,bool firstPerson) {
    float distance=dist(camera,a.pos);
    const auto first=data.size();
    Pose p{};
    for(int i=0;i<CountNodes;i++)
        p[i]=V3{a.pos.x,a.floor(bits),a.pos.z}+a.fall.point(i);
    if(!firstPerson) {
        const auto gear=FallenLook::capture(a);
        if(distance<18 && (!a.faction || (a.faction==scavFaction && (a.look&1))))
            fittedSkin(*this,p,gear,a.costume());
        else if(distance<18 && motions.available()) {
            V3 matrices[26*4];
            palette(p,matrices);
            motions.skin(data,a.costume(),matrices,{});
        }
        if(data.size()==first)silhouette(data,p,a.costume(),(a.look&4)||a.faction==scavFaction,gear);
    } else {
        Sculpt s{*this};
        const V3 leather{.238f,.151f,.14f};
        const auto &style=a.outfit;
        const wear::Sleeves sleeves{style};
        const auto trouser=style.line(wear::Trousers)?wear::dyed(style,wear::Trousers):
                           wear::trouserCloth[style.original(wear::Trousers)];
        const auto boot=style.line(wear::Boots)?wear::dyed(style,wear::Boots):
                        wear::bootCloth[style.original(wear::Boots)];
        for(int i=0;i<2;i++) {
            float sign=i?1.f:-1.f;
            const V3 elbow=p[ElbowL+i],hand=p[HandL+i];
            V3 axis=unit(hand-elbow);
            V3 x=unit(cross(axis,Y),X);
            auto brace=Haunting::curve((a.fall.age()-Tumble::flight-Tumble::ground)/12.f);
            auto f=front(a.yaw);
            V3 reach=unit(axis*(1-brace)+V3{f.x,.03f,f.z}*brace);
            V3 across=unit(cross(reach,Y),x);
            V3 wrist=hand-axis*.086f;
            V3 shoulder=p[ShoulderL+i];
            s.section(shoulder,elbow,.108f,.093f,1,sleeves.cloth*.77f,10,3);
            organ(elbow,{.096f,.096f,.099f},ink,3,7);
            wear::garmentSleeve(*this,sleeves,wrist,elbow,.067f,.088f,sign);
            s.section(wrist,hand+reach*.021f,.057f,.071f,1,leather,9,3);
            for(int finger=-1;finger<3;++finger) {
                V3 root=hand+across*(.029f*(finger-.5f));
                V3 knuckle=root+reach*(.074f-.008f*std::abs(finger))+across*(finger-.5f)*.009f;
                V3 tip=knuckle+reach*.038f-Y*(.032f+.029f*(1-brace));
                s.section(root,knuckle,.019f,.016f,1,leather,6,3);
                s.section(knuckle,tip,.016f,.012f,1,ink,6,3);
                auto ridge=root+(knuckle-root)*.47f+Y*.012f;
                s.section(ridge,ridge+reach*.023f,.014f,.012f,.69f,leather*.47f,6,3);
            }
            s.section(hand-reach*.035f,hand-across*(sign*.088f)+reach*.014f,.026f,.017f,1,leather,6,3);
            V3 knee=p[KneeL+i],ankle=p[AnkleL+i],toe=p[ToeL+i];
            s.section(p[HipL+i],knee,.125f,.097f,1,trouser,8,3);
            organ(knee,{.101f,.114f,.122f},steel*.51f,0,7);
            s.section(knee+(ankle-knee)*.18f,knee+(ankle-knee)*.31f,.116f,.109f,1,ink,8);
            s.section(knee,ankle,.106f,.071f,1,trouser*.73f,8,3);
            s.section(ankle,toe,.092f,.068f,.86f,boot,8,3);
        }
    }
    floorSkin(data,first,bits);
}

struct Ragdoll::RestMesh {
    vector<Vertex> data;
};

void Ragdoll::draw(Renderer &r, Vec camera) const {
    if (outfit < 0)
        return;
    float distance = dist(camera, xz(mid(points[HipL], points[HipR])));
    if (distance > 54.f)
        return;
    const bool fitted=(clothes.gear&1) || !clothes.style.empty() || clothes.fit.bits ||
                      ((clothes.gear&FallenLook::PlayerKit) && r.motions.available());
    const bool near=distance<10.f && (fitted || r.motions.available());
    if (near && cached) {
        r.data.insert(r.data.end(), cached->data.begin(), cached->data.end());
        return;
    }
    const size_t first = r.data.size();
    if(near && fitted)fittedSkin(r,points,clothes,outfit);
    else if (near) {
        V3 matrices[26 * 4];
        palette(points, matrices);
        r.motions.skin(r.data, outfit, matrices, {0, 0, 0});
    }
    if (r.data.size() == first)
        silhouette(r.data,points,outfit,pack,clothes);
    floorSkin(r.data,first,terrain);
    if (near && sleeping) {
        auto mesh = std::make_shared<RestMesh>();
        mesh->data.assign(r.data.begin() + first, r.data.end());
        cached = std::move(mesh);
    }
}

// A Hollow's body is an open rim, not a human chest. Shape matching lets the
// twelve sockets flex on impact without inverting the mouth. Four independent
// hooked lashes and the six four-link legs exchange momentum with that rim.
HollowRagdoll::Frame HollowRagdoll::frame() const {
    P center{};
    for (int i = 0; i < rim; ++i) center = center + points[i];
    // Leave the breathing phase in local space. The socket that happened
    // to be on top when struck should stay there relative to the lashes.
    P width = points[0]-points[6], height = points[3]-points[9];
    P side = unit(width * rest[0].x - height * rest[0].y * (.505f/.544f), X);
    P facing = unit(cross(height, side), Z * -1);
    return {center * (1.f/rim), side, unit(cross(side, facing)), facing};
}
HollowRagdoll::Point HollowRagdoll::bend(int j, float u, const Frame &basis, Point local) const {
    const int k = std::min(knots-1, int(u*knots)), index = lash(j) + k;
    const float blend = u*knots - k;
    auto offset = [&](int i) { return points[i] - basis.place(rest[i]); };
    return basis.place(local) + offset(index) * blend + (k ? offset(index-1) * (1-blend) : P{});
}

namespace {
float hollowRadius(int i) {
    if (i < HollowRagdoll::rim) return .157f;
    if (i >= HollowRagdoll::lash(0)) return .044f;
    constexpr float joint[] = {.077f,.065f,.062f,.058f,.016f};
    return joint[(i-HollowRagdoll::rim)%HollowRagdoll::joints];
}
// Trace against the current local joints, even on a sleeping body. Project
// onto the chord, then correct for the curve at the closest point. Never
// continue past the visible endpoint of the authority's trail.
template<size_t N> int touchedJoint(const Strike &s,float &nearest,const array<P,N> &points,const float *shape=nullptr) {
    const Vec d=s.to-s.from;
    const P chord{d.x,s.h-s.y,d.z}, origin{s.from.x,s.y,s.from.z};
    const float length=sq(chord);
    if (length<1.e-6f) return -1;
    int joint=-1;
    for(int i=0;i<int(N);++i) {
        const auto p=points[i]-origin;
        float t=clamp(dot(p,chord)/length,0.f,1.f);
        if(s.lift>0) {
            const P slope=chord+Y*(4*s.lift*(1-2*t));
            const P gap=p-chord*t-Y*(4*s.lift*t*(1-t));
            t=clamp(t+dot(gap,slope)/std::max(1.e-6f,sq(slope)),0.f,1.f);
        }
        if(t>=nearest) continue;
        const P delta=p-chord*t-Y*(4*s.lift*t*(1-t));
        const float width=(shape?shape[i]:N==Ragdoll::count?radius[i]:hollowRadius(i))+.041f;
        if(sq(delta)<=width*width) { joint=i;nearest=t; }
    }
    return joint;
}
// Re-awakening a body must not replay old energy or the original fall.
// Spread only a small displacement around the point that was struck.
template<size_t N> void secondary(array<P,N> &points,array<P,N> &previous,int joint,P velocity,
                                   bool &sleeping,int &still,int &age) {
    if(sleeping) previous=points;
    for(int i=0;i<int(N);++i) {
        const float d=sq(points[i]-points[joint]);
        if(d>=.21f) continue;
        P v=(points[i]-previous[i])*(1.f/h)+velocity*(1.f/(1+18*d));
        if(sq(v)>25.f) v=unit(v)*5.f;
        previous[i]=points[i]-v*h;
    }
    if (sleeping) age=108;
    still=0;
    sleeping=false;
}
}
#include "visitor-fall.inc"
Ragdoll::Point Ragdoll::center() const {
    return mid(mid(points[HipL],points[HipR]),mid(points[ShoulderL],points[ShoulderR]));
}
int Ragdoll::touched(const Strike &s,float &nearest) const {
    return outfit<0?-1:touchedJoint(s,nearest,points);
}
void Ragdoll::jolt(int joint,Point velocity) {
    if(joint<0 || joint>=count || outfit<0) return;
    cached.reset();
    secondary(points,previous,joint,velocity,sleeping,still,age);
}
int HollowRagdoll::touched(const Strike &s,float &nearest) const {
    return active?touchedJoint(s,nearest,points):-1;
}
void HollowRagdoll::jolt(int joint,Point velocity) {
    if(joint<0 || joint>=count || !active) return;
    cached.reset();
    secondary(points,previous,joint,velocity*.78f,sleeping,still,age);
}

void HollowRagdoll::start(const Actor &a, Vec push, unsigned seed, WorldState bits, float seconds,FallImpulse hit) {
    cached.reset();
    active = std::isfinite(a.pos.x+a.pos.z+a.yaw+a.lean+a.jump+a.speed+seconds)
        && a.jump>=0 && a.jump<=3 && a.speed>=0 && a.speed<30 && std::abs(a.lean)<=.31f;
    sleeping = !active;
    if (!active) return;
    animal = a;
    terrain = bits;
    phase = seconds;
    age = still = sweep = 0;
    remainder = 0;
    Gait gait(a, phase);
    Vec f = front(a.yaw);
    Frame base=gait.frame;
    base.center.y+=a.floor(bits);
    for (int j = 0; j < rim; ++j) rest[j] = gait.socket(j);
    for (int j = 0; j < legs; ++j) {
        auto limb = gait.plant(j,&bits);
        for (int k = 0; k < joints; ++k) {
            rest[leg(j)+k] = limb[k];
            if (k) length[leg(j)+k] = std::sqrt(sq(limb[k]-limb[k-1]));
        }
    }
    for (int j = 0; j < lashes; ++j) {
        P root = roots[j] = gait.curl(j,0);
        for (int k = 0; k < knots; ++k) {
            int i = lash(j)+k;
            rest[i] = gait.curl(j,float(k+1)/knots);
            length[i] = std::sqrt(sq(rest[i]-root));
            root = rest[i];
        }
    }
    auto noise = [&] {
        seed = 1664525u*seed + 1013904223u;
        return float(seed >> 8)*(2.f/16777216) - 1;
    };
    if (!std::isfinite(push.len()) || push.len() < .03f) push = f * (noise() > 0 ? 1.f : -1.f);
    push = push * (clamp(push.len(),1.f,1.62f)/push.len());
    const P impulse=hit.active() ? P{} : P{push.x,0,push.z};
    const float spin = noise()*.68f;
    const P drift=momentum(a);
    bool obstructed = false;
    for (int i = 0; i < count; ++i) {
        P target = base.place(rest[i]);
        P p=spread(a.pos,target,hollowRadius(i),bits);
        obstructed |= sq(p-target) > .0001f;
        const float weight = clamp(1+rest[i].y, .07f, 1.8f);
        P velocity = drift*(a.jump>0 ? 1.f : clamp(weight,.16f,1.f)) + impulse*weight + base.facing*(rest[i].x*spin+.48f*rest[i].y)
                     + base.side*(noise()*.13f) + Y*(noise()*.17f);
        if (i >= rim) velocity = velocity + base.side*(rest[i].x*(.35f + .18f*noise()));
        points[i] = p;
        previous[i] = p - velocity*h;
    }
    // Unfold any legs clipped against the nearest wall before releasing
    // the body. Positional correction is not a launch impulse.
    if (obstructed) {
        Pose velocity{};
        for (int i=0; i<count; ++i) velocity[i] = points[i]-previous[i];
        for (int pass=0; pass<3; ++pass) {
            previous = points;
            step();
        }
        for (int i=0; i<count; ++i) previous[i] = points[i]-velocity[i];
        age = still = 0;
    }
    transfer(a,hit,bits,points,previous);
}

void HollowRagdoll::advance(float dt, WorldState bits) {
    if (!active || !std::isfinite(dt) || dt <= 0) return;
    const auto before=terrain;
    if (sleeping) {
        if (terrain.doors == bits.doors && terrain.rails == bits.rails) return;
        sleeping = !doorClosedOn(points,terrain,bits,.17f);
        terrain = bits;
        if (sleeping) return;
        cached.reset();
        age = 90;
        still = 0;
    }
    sweep=closingDoor(points,before,bits,sweep);
    terrain = bits;
    remainder += std::min(dt, 6*h);
    for (int i = 0; i < 6 && !sleeping && remainder >= h-.000001f; ++i) {
        remainder = std::max(0.f,remainder-h);
        step();
    }
}

void HollowRagdoll::step() {
    Contacts contacts(terrain,animal.pos,4.f,sweep);
    Pose contact{};
    const float kinetic=integrate(points,previous,age > 90 ? .89f : .985f);
    auto stick = [&](int a, int b, float distance, float share, bool separate=false) {
        P delta = points[b] - points[a];
        float q = sq(delta);
        if (q < 1e-10f || (separate && q >= distance*distance)) return;
        P shift = delta * (1 - distance/std::sqrt(q));
        points[a] = points[a] + shift*share;
        points[b] = points[b] - shift*(1-share);
    };
    for (int pass = 0; pass < 5; ++pass) {
        Frame basis = frame();
        for (int i = 0; i < rim; ++i)
            points[i] = points[i]*.16f + basis.place(rest[i])*.84f;
        for (int j = 0; j < legs; ++j) {
            const int i = leg(j), socket = j%2 ? 10 : 8;
            P correction = basis.place(rest[i])-points[i];
            points[i] = points[i] + correction*.85f;
            points[socket] = points[socket] - correction*.12f;
            // Avoid folded-back knees and a single bundle of tangled feet.
            stick(i,i+2,.294f,.15f,true);
            stick(i+1,i+3,.273f,.5f,true);
            stick(i+2,i+4,.262f,.37f,true);
            if (j >= 2) {
                stick(i+1,i+1-2*joints,.154f,.5f,true);
                stick(i+3,i+3-2*joints,.144f,.5f,true);
            }
            for (int k = 1; k < joints; ++k)
                stick(i+k-1,i+k,length[i+k],k==1 ? .13f : k==4 ? .33f : .46f);
        }
        for (int j = 0; j < lashes; ++j) {
            int i = lash(j);
            P root = basis.place(roots[j]);
            // Spring toward the curl, while the tips lag independently.
            for (int k = 0; k < knots; ++k) {
                P &p = points[i+k];
                p = p*.955f + basis.place(rest[i+k])*.045f;
                if (k) stick(i+k-1,i+k,length[i+k],.35f);
                else p = root + unit(p-root)*length[i];
            }
        }
        for (int i = 0; i < count; ++i)
            contacts.project(points[i],previous[i],hollowRadius(i),contact[i]);
    }
    sleeping = atRest(points,previous,contact,kinetic,age > 50 ? .0042f : .0021f,still,age);
}

struct HollowRagdoll::RestMesh {
    int detail;
    vector<Vertex> data;
};
void HollowRagdoll::draw(Renderer &r, Vec camera) const {
    const float range = dist(camera,animal.pos);
    if (!active || range>43.f) return;
    const int detail = lod(range);
    if (cached && cached->detail==detail) {
        r.data.insert(r.data.end(),cached->data.begin(),cached->data.end());
        return;
    }
    size_t first = r.data.size();
    r.hollow(animal,phase,camera,this);
    floorSkin(r.data,first,terrain);
    if (sleeping) {
        auto mesh = std::make_shared<RestMesh>();
        mesh->detail=detail;
        mesh->data.assign(r.data.begin()+first,r.data.end());
        cached=std::move(mesh);
    }
}
} // namespace dc
