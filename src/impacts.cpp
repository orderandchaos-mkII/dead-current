#include "impacts.hpp"
#include "render.hpp"
#include "spatter.hpp"

namespace dc {
namespace {
constexpr V3 up{0, 1, 0};
constexpr Color crimson{.716f, .027f, .083f}, wine{.449f, .025f, .064f},
    ochre{.19f, .048f, .036f};
constexpr Color luminous[]={{1,.039f,.192f},{.613f,1,.063f},{.918f,.106f,1},{1,.817f,.32f}};
constexpr float scuffLife = 24, stainLife = 42, poolLife = 110;
struct Dice {
    unsigned state;
    float operator()() {
        state = 1664525u * state + 1013904223u;
        return (state >> 8) * (1.f / 16777216.f);
    }
    float signedUnit() { return 2 * (*this)() - 1; }
};
float smooth(float t) {
    t = clamp(t, 0.f, 1.f);
    return t * t * (3 - 2 * t);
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
V3 unit(V3 a, V3 fallback = up) {
    float d = dot(a, a);
    return d > 1e-10f ? a * (1 / std::sqrt(d)) : fallback;
}
V3 perpendicular(V3 n) {
    return unit(cross(std::abs(n.y) < .91f ? up : V3{0, 0, 1}, n));
}
V3 point(Vec p, float y) {
    return {p.x, y, p.z};
}
Vec flat(V3 v) {
    return {v.x, v.z};
}
V3 unpack(const array<float, 3> &a) {
    return {a[0], a[1], a[2]};
}
bool usable(V3 p) {
    return dot(p, p) < 1024 * 1024;
}
float floorY(Vec p, WorldState bits) {
    // Interior floors are raised 28 mm above grade. Leave a thin gap for ink.
    return elevation(p, bits) + (room(p, bits) < 0 ? .008f : .036f);
}
float segmentDistance(Vec camera, V3 from, V3 to) {
    Vec d = flat(to) - flat(from), p = camera - flat(from);
    float t = clamp((d.x * p.x + d.z * p.z) / std::max(.00001f, d.x * d.x + d.z * d.z), 0.f, 1.f);
    return (p - d * t).len();
}

struct Brush {
    vector<Vertex> &mesh;
    size_t end;
    int detail;
    WorldState bits;
    bool spray=false;
    Vec minimum{},maximum{};
    bool full(int needed = 1) const { return mesh.size() + 3 * needed > end; }
    void tri(V3 a, V3 b, V3 c, V3 n, Color color, float lit = 0) {
        if(spray) {
            auto clip=[&](V3 &p) {
                p.x=clamp(p.x,minimum.x,maximum.x);
                p.z=clamp(p.z,minimum.z,maximum.z);
            };
            clip(a);clip(b);clip(c);
        }
        V3 face = cross(sub(b, a), sub(c, a));
        if (full() || dot(face, face) < 1.e-16f)
            return;
        for (V3 p : {a, b, c})
            mesh.push_back({p, color, n, lit});
    }
    // A wide print laid straight over a crest would disappear halfway across
    // it. Split on a 2 m terrain edge (including the cell diagonal) only when
    // that edge actually bends the print. Always retain the original fan if
    // there is no remaining detail budget.
    bool splitGrade(size_t first) {
        if (full(2)) return false;
        V3 p[] = {mesh[first].p, mesh[first + 1].p, mesh[first + 2].p};
        for (int axis = 0; axis < 3; ++axis) {
            auto coord = [axis](V3 v) { return axis == 0 ? v.x : axis == 1 ? v.z : v.x - v.z; };
            float lo = std::min({coord(p[0]), coord(p[1]), coord(p[2])});
            float hi = std::max({coord(p[0]), coord(p[1]), coord(p[2])});
            float line = 2 * std::floor((lo + .0001f) * .5f) + 2;
            if (hi <= line + .0001f) continue;
            // Rotate the triangle so A is the only vertex on its side.
            auto below = [&](V3 v) { return coord(v) < line - .0001f; };
            int a = below(p[0]) == below(p[1]) ? 2 : below(p[0]) == below(p[2]) ? 1 : 0;
            int b = (a + 1) % 3, c = (a + 2) % 3;
            auto cut = [&](V3 v) {
                float k = (line - coord(p[a])) / (coord(v) - coord(p[a]));
                return p[a] + sub(v, p[a]) * std::min(1.f, k);
            };
            V3 x = cut(p[b]), y = cut(p[c]);
            auto error = [&](V3 v) { return std::abs(floorY(flat(v), bits) - v.y); };
            if (error(x) < .002f && error(y) < .002f) continue;
            mesh[first + b].p = x;
            mesh[first + c].p = y;
            const Color dye = mesh[first].c;
            tri(x, p[b], p[c], up, dye);
            tri(x, p[c], y, up, dye);
            return true;
        }
        return false;
    }
    // Revisit the new triangles in the same pass. The painter's vertex
    // budget also bounds the extra work on irregular ground.
    void drape(size_t first) {
        for (size_t i = first; i < mesh.size(); i += 3) {
            do {
                for (size_t j = i; j < i + 3; ++j)
                    mesh[j].p.y = floorY(flat(mesh[j].p), bits);
            } while (splitGrade(i));
            V3 p = mesh[i].p;
            if (p.y == mesh[i + 1].p.y && p.y == mesh[i + 2].p.y) continue;
            V3 n = unit(cross(sub(mesh[i + 1].p, p), sub(mesh[i + 2].p, p)));
            if (n.y < 0) n = n * -1;
            mesh[i].n = mesh[i + 1].n = mesh[i + 2].n = n;
        }
    }
    // Broad shoulder, tapered tip. A second plane keeps a streak visible
    // when the first is edge-on, including steeply pitched camera angles.
    void streak(V3 a, V3 b, float width, Color color, bool lit, bool crossed) {
        V3 dir = unit(sub(b, a)), side = perpendicular(dir), face = cross(dir, side);
        tri(a + side * width, a + side * -width, b, face, color, lit);
        if (crossed)
            tri(a + face * width, a + face * -width, b, side, color, lit);
    }
    // A jagged fan with a stable, seeded silhouette and two pigment tones.
    void blot(V3 centre, V3 horizontal, V3 vertical, V3 normal, Color color, int count, unsigned seed) {
        Dice rng{seed};
        V3 first{}, last{};
        for (int i = 0; i <= count; ++i) {
            float a = 2 * pi * i / count;
            float r = .74f + .26f * rng();
            V3 edge =
                i == count ? first : centre + horizontal * (r * std::cos(a)) + vertical * (r * std::sin(a));
            if (i)
                tri(centre, last, edge, normal, color * (.87f + .17f * rng()));
            else
                first = edge;
            last = edge;
        }
    }
    void ribbon(V3 from, V3 to, float t, unsigned seed, bool hit, float bend) {
        V3 d = sub(to, from), n = unit(d);
        V3 across = perpendicular(n), lift = cross(n, across);
        float head = std::min(1.f, .32f + t * 1.81f);
        float tail = std::max(0.f, t * 1.21f - .21f);
        float fade = 1 - t * t;
        float w = (.012f + .00032f * std::min(48.f, std::sqrt(dot(d, d)))) * fade;
        Color hue = hit ? Color{1, .12f, .33f} : seed & 1 ? Color{1, .39f, .077f} : Color{.086f, .86f, 1};
        auto at=[&](float f) {return from+d*f+up*(4*bend*f*(1-f));};
        const float centre=tail+(head-tail)*.68f;
        // Taper a continuous pair of strips to the ends. Short traces use the
        // original triangle. Subdivide longer, more strongly bent trails only.
        auto stroke=[&](float stop,float width,Color colour,V3 split=V3{},bool crossed=true) {
            const int count=clamp(1+int(std::abs(stop-centre)*std::sqrt(bend*60)),1,6);
            if (count==1) {
                streak(at(centre)+split*.62f,at(stop)+split*2.7f,width,colour,true,crossed);
                return;
            }
            V3 a=at(centre)+split*.62f;
            float wa=width;
            for (int j=1;j<=count && !full();++j) {
                const float f=float(j)/count;
                V3 b=at(centre+(stop-centre)*f)+split*(.62f+2.08f*f);
                const float wb=width*(1-f);
                auto strip=[&](V3 edge,V3 normal) {
                    tri(a+edge*wa,a+edge*-wa,b+edge*wb,normal,colour,1);
                    if (j<count) tri(b+edge*wb,a+edge*-wa,b+edge*-wb,normal,colour,1);
                };
                strip(across,lift);
                if (crossed) strip(lift,across);
                a=b;
                wa=wb;
            }
        };
        stroke(tail,w,hue*fade);
        stroke(head,w,hue*fade);
        stroke(head,w*.38f,Color{1,.97f,.73f}*fade);
        if (detail) {
            V3 split=(across*(seed&2?1.f:-1.f)+lift*.72f)*w;
            stroke(tail,w*.27f,hue*(fade*.61f),split,false);
            stroke(tail+(head-tail)*.24f,w*.33f,white*fade);
        }
    }
    // Compute texture coordinates after grade subdivision, including the
    // fresh vertices at a crease. The grain stays fixed in world space.
    void stamp(size_t start,V3 centre,V3 across,V3 along,int layer) {
        across=across*(.5f/std::max(dot(across,across),1.e-10f));
        along=along*(.5f/std::max(dot(along,along),1.e-10f));
        for(size_t i=start;i<mesh.size();i++) {
            auto &v=mesh[i];
            auto delta=v.p-centre;
            v.paint={.5f+dot(delta,across),.5f+dot(delta,along),float(layer)};
            v.material=19;
        }
    }
    void fling(V3 tail,V3 head,V3 side,float w,Color dye,int layer) {
        V3 axis=(head-tail)*.5f,mid=tail+axis,n=unit(cross(side,axis));
        V3 offset=side*w;
        size_t start=mesh.size();
        tri(tail+offset,tail-offset,head+offset,n,dye);
        tri(head+offset,tail-offset,head-offset,n,dye);
        stamp(start,mid,offset,axis,layer);
    }
    // Keep a dark edge on the painted print. The brighter channels use the
    // same emissive material as the eyes so the dye remains legible in fog.
    void colour(size_t first,int pigment,float energy) {
        if (!pigment) {
            for(size_t j=first;j<mesh.size();++j)
                if(mesh[j].material==0) mesh[j].material=51;
            return;
        }
        const auto hue=luminous[clamp(pigment,1,4)-1];
        for(size_t j=first;j<mesh.size();++j) {
            auto &v=mesh[j];
            float level=clamp((v.c.x-.053f)*1.98f,.043f,1.17f)*energy;
            v.c=hue*level+Color{.018f,.007f,.029f};
            v.material=v.material==19?50:18;
        }
    }
    // Pressure falls in two pulses. Sample consecutive parcels of fluid
    // along a gravity arc, then break the tip into free, tapered streaks.
    void jet(V3 origin,V3 dir,float age,unsigned seed,bool lethal) {
        Dice rng{seed^0xe6d9ab41u};
        V3 side=perpendicular(dir);
        const int count=3+detail+(lethal?1:0);
        for(int j=0;j<count;j++) {
            const float t=age+.023f-(j>1?.139f:.0f)-.021f*rng();
            const float width=(j==0?.172f:.095f)*(.87f+.39f*rng())*(lethal?1.28f:.96f);
            const float length=.154f+.070f*rng();
            const float speed=4.76f+3.05f*rng();
            const float scatter=rng.signedUnit()*3.24f;
            const float rise=.87f+2.09f*rng();
            if(t<=0 || t>=.433f) continue;
            const V3 facing=j==1 ? dir*-.692f : dir;
            auto parcel=[&](float dt) {
                float born=t-dt;
                float force=1-.46f*born/length;
                float sway=.36f*std::sin(born*34+j*3.2f);
                return origin+(facing*(force*speed)+side*(sway+scatter)+up*(force*rise))*dt-up*(5.1f*dt*dt);
            };
            const float tail=std::max(0.f,t-length);
            int pieces=3+detail*2;
            V3 last=parcel(tail);
            float left=.31f*width;
            for(int k=1;k<=pieces;k++) {
                float u=float(k)/pieces;
                V3 p=parcel(tail+u*(t-tail));
                if(p.y<floorY(flat(p),bits)) break;
                float w=width*(.45f+.61f*std::sin(pi*u))*(1-smooth(t/.433f));
                V3 n=unit(cross(side,p-last),up);
                const Color dye=k%3?crimson*1.14f:wine;
                tri(last-side*left,last+side*left,p+side*w,n,dye);
                tri(p+side*w,p-side*w,last-side*left,n,dye*.91f);
                if(detail || j==0) {
                    tri(last-n*left,last+n*left,p+n*w,side,wine);
                    tri(p+n*w,p-n*w,last-n*left,side,dye);
                    if(detail==2 && j==0)
                        streak(p+n*w,last+n*left,.23f*w,{1,.218f,.294f},false,false);
                }
                left=w; last=p;
            }
            if(t>.021f && !full(4)) {
                V3 tip=parcel(t);
                V3 base=parcel(t*.35f);
                float size=width*(2.64f+1.08f*std::sin(pi*t*2.32f))*(1-smooth(t/.433f));
                if(tip.y<floorY(flat(tip),bits)) continue;
                V3 dir=unit(tip-base);
                V3 right=perpendicular(dir);
                fling(base,tip+dir*size,right,size,crimson,Spatter::Spray);
                fling(base,tip+dir*size,unit(cross(dir,right)),size,crimson*1.19f,Spatter::Spray);
            }
        }
    }
    void burst(V3 centre, V3 direction, float age, unsigned seed, bool red) {
        Dice rng{seed};
        float life = red ? .43f : .32f;
        float t = age / life;
        V3 side = perpendicular(direction), along = cross(side, direction);
        int count = red ? 15 + detail * 7 : 5 + detail * 3;
        for (int i = 0; i < count; ++i) {
            float a = i * 2.4f + rng() * 1.43f;
            V3 out = side * std::cos(a) + along * std::sin(a);
            float carry = .6f + (red?3.6f:1.8f) * rng();
            if (red && (i % 3) == 0) carry *= -1.46f;
            V3 speed = direction * carry + out * (.82f + (red ? 4.63f : 3.12f) * rng()) +
                       up * (red ? .64f : 1.09f);
            float scale = (1 - t) * (.64f + .52f * rng());
            float now = age + (red ? .049f : .021f);
            auto position = [&](float s) { return centre + speed * s + up * (-5.1f * s * s); };
            V3 tip = position(now), tail = position(std::max(.001f, now - .078f * scale));
            float width=red ? scale*(.071f+.062f*rng()) : 0;
            if (tip.y < floorY(flat(tip), bits) + .032f || tail.y < floorY(flat(tail), bits) + .032f)
                continue;
            Color dye = red ? (i % 3 ? crimson * 1.26f : wine) : (i % 3 ? gold : Color{1, .94f, .74f});
            if (!red) {
                streak(tip, tail,.016f*scale,dye*(1-t*t),true,detail>0);
                continue;
            }
            V3 axis=unit(tip-tail),right=perpendicular(axis);
            int shape=i%4==0?Spatter::Spray:Spatter::Tear;
            if(shape==Spatter::Spray)width*=2.15f;
            fling(tail,tip,right,width,dye,shape);
            if(detail || i%3==0)fling(tail,tip,unit(cross(axis,right)),width,dye,shape);
        }
    }
};
} // namespace

void Impacts::reset() {
    *this = {};
}

void Impacts::trace(V3 from, V3 to, V3 normal, bool struckSurface, bool hitActor, unsigned seed, float lift, WorldState bits) {
    if (!usable(from) || !usable(to) || !usable(normal) || !(lift>=0 && lift<=8))
        return;
    V3 direction = sub(from, to);
    if (dot(direction, direction) < 1.e-8f)
        return;
    normal = unit(normal, unit(direction));
    auto &mark=trails.next();
    mark = {{from.x, from.y, from.z},
                     {to.x, to.y, to.z},
                     {normal.x, normal.y, normal.z},
                     0,
                     seed,
                     struckSurface && !hitActor,
                     hitActor,lift};
    if (!mark.surface || std::abs(normal.y)>.2f) return;
    const auto &doors=world(bits).doors;
    for (int i=0;i<int(doors.size());++i) {
        if (!inside(flat(to),doors[i].shape(),.012f) || to.y>elevation(flat(to),bits)+2.91f) continue;
        if (gateContact(bits,i,doors[i],[&](const Block &leaf){return inside(flat(to),leaf,.012f);})) {
            mark.door=i;
            mark.travel=bits.aperture(i);
            break;
        }
    }
}

void Impacts::blood(V3 at, Vec push, bool lethal, WorldState bits, unsigned seed,int pigment) {
    if (!usable(at) || !std::isfinite(push.len()))
        return;
    Splash &s = lethal ? pools.next() : strikes.next();
    s = {};
    s.age = 0;
    s.seed = seed;
    s.pigment=clamp(pigment,0,4);
    s.origin = flat(at);
    s.height = elevation(s.origin, bits) + std::max(.08f, at.y);
    s.push = push.len() > .0001f ? push * (1 / push.len()) : front((seed % 6283) * .001f);
    constexpr float extent=2.82f, carry=5.4f;
    s.low = {-extent, -extent};
    s.high = {extent, extent};
    Vec side{s.push.z,-s.push.x};
    auto ray=[&](Vec v){return Ray{s.origin,s.origin+v*carry,s.height,s.height};};
    const Ray spray[]={ray(s.push),ray(s.push*.78f+side*.61f),ray(s.push*.72f-side*.67f)};
    // Project the centre and two sides of the fan onto the first solid
    // surface they actually meet. Never paint a face behind a nearer wall.
    auto surface = [&](Block b, int door) {
        Vec d = s.origin - Vec{b.x, b.z};
        float dx = std::abs(d.x) - b.w * .5f, dz = std::abs(d.z) - b.d * .5f;
        if (dx > carry || dz > carry)
            return;
        if (b.y < .05f && dx <= extent && dz <= extent) {
            if (dx > dz) {
                if (d.x > 0)
                    s.low.x = std::max(s.low.x, -dx);
                else
                    s.high.x = std::min(s.high.x, dx);
            } else {
                if (d.z > 0)
                    s.low.z = std::max(s.low.z, -dz);
                else
                    s.high.z = std::min(s.high.z, dz);
            }
        }
        b.y += elevation(b, bits);
        for(int i=0;i<3;i++) {
            auto &face=s.faces[i];
            float lo,hi;
            if(!spray[i].intersect(b,lo,hi) || lo<.0001f || (face.reach && lo>=face.reach))
                continue;
            face.reach=lo;
            face.at=s.origin+(spray[i].b-s.origin)*lo;
            Vec local = face.at - Vec{b.x, b.z};
            float marginX = b.w * .5f - std::abs(local.x), marginZ = b.d * .5f - std::abs(local.z);
            face.normal = marginX < marginZ ? Vec{std::copysign(1.f, local.x), 0} :
                                               Vec{0, std::copysign(1.f, local.z)};
            float x=local.x*face.normal.z-local.z*face.normal.x;
            float span=(marginX<marginZ ? b.d : b.w)*.5f;
            face.left=span+x;face.right=span-x;
            face.down=s.height-std::max(floorY(face.at,bits)+.011f,b.y);
            face.up=b.y+b.h-s.height;
            face.door=door;
            face.travel=door<0 ? 0 : bits.aperture(door);
        }
    };
    const auto &district = world(bits);
    for (const auto &b : district.blocks)
        surface(b, -1);
    for (int i = 0; i < int(district.doors.size()); ++i)
        gateContact(bits,i,district.doors[i],[&](const Block &b){ surface(b,i); return false; });
}

// Sample movement in simulation metres, not render frames. No route is
// drawn through a respawn, packet gap or a closed door. Each print has a
// stable seed and a short irregular tail pointing in the direction of travel.
void Impacts::follow(const Game &g) {
    for(int i=0;i<actors;i++) {
        const auto &a=g.a[i];
        Path &path=wounds[i];
        if (a.hp<=0 || a.wound==Bleed::None || !std::isfinite(a.pos.x+a.pos.z)) {
            path={};
            continue;
        }
        if(path.tick==g.time) continue;
        const bool fresh=path.tick<0 || path.tick>g.time || g.time-path.tick>24;
        const bool heavy=a.wound==Bleed::Heavy;
        if(fresh) path={a.pos,g.time,g.time,0,unsigned(i+g.round*actors)*0x6c9f66b5u};
        Vec delta=a.pos-path.last;
        const float d=delta.len();
        if(d>3.1f || (d>.3f && !clear(path.last,a.pos,g.bits))) {
            path={a.pos,g.time,g.time+1,0,path.key};
            continue;
        }
        Vec forward=d>.0001f?delta*(1/d):front(a.yaw);
        const int pigment=a.faction==2 ? int(hollow(a))+1 : 0;
        auto leave=[&](Vec centre) {
            Dice rng{path.key+=0x9e3779b9u};
            Vec at=centre+Vec{forward.z,-forward.x}*(rng.signedUnit()*(pigment?.265f:.154f));
            const float size=(heavy?.106f:.069f)*(.65f+.62f*rng())*(pigment?1.14f:1.f);
            if(blocked(at,g.bits,.17f)) at=centre;
            if(!blocked(at,g.bits,.128f)) drops.next()={at,forward,0,size,rng.state,pigment};
            path.next=g.time+(heavy?29:67)+int(rng()*19);
            path.distance=(heavy?.39f:.73f)*(.79f+.44f*rng());
        };
        if(d<.0001f && g.time>=path.next) leave(a.pos);
        for(float remaining=d;remaining>.0001f;) {
            if(path.distance>remaining) {path.distance-=remaining;break;}
            remaining-=path.distance;
            leave(a.pos-forward*remaining);
        }
        path.tick=g.time;
        path.last=a.pos;
    }
}
void Impacts::advance(float dt) {
    if (!std::isfinite(dt) || dt <= 0)
        return;
    trails.age(dt, scuffLife);
    strikes.age(dt, stainLife);
    pools.age(dt, poolLife);
    drops.age(dt,56);
}

void Impacts::halos(Renderer &r,Vec camera,float yaw,WorldState bits,int quality) const {
    V3 across{std::cos(yaw),0,std::sin(yaw)};
    auto light=[&](Vec at,float y,float radius,int pigment,float strength) {
        if(!pigment || dist(camera,at)>21 || strength<=.002f) return false;
        V3 origin=point(at,y);
        Color tint=luminous[pigment-1]*strength;
        for(V3 uv:{V3{-1,-1,0},{1,-1,0},{1,1,0},{-1,-1,0},{1,1,0},{-1,1,0}})
            r.data.push_back({origin+(across*uv.x+up*uv.y)*radius,tint,uv,7});
        return true;
    };
    auto flash=[&](const Splash &s) {
        if(s.age>=.47f) return false;
        return light(s.origin,s.height,.86f,s.pigment,.33f*(1-smooth(s.age/.47f)));
    };
    strikes.newest(3,flash);
    pools.newest(3,flash);
    pools.newest(3+quality,[&](const Splash &s) {
        return light(s.origin,floorY(s.origin,bits)+.083f,.79f,s.pigment,.147f*(1-smooth(s.age/57)));
    });
    drops.newest(6+4*quality,[&](const Drip &m) {
        return light(m.pos,floorY(m.pos,bits)+.034f,.28f,m.pigment,.133f*(1-smooth(m.age/35)));
    });
}

void Impacts::draw(Renderer &r, Vec camera, WorldState bits, int quality) const {
    int q = clamp(quality, 0, 2);
    Brush brush{r.data, r.data.size() + 3 * triangleLimit(q), q, bits};
    const int detailLimit = 4 + q * 3;
    const float view = 23.f + q * 9;
    // Short-lived events go first, so old scenery marks cannot exhaust the
    // budget during a busy frame. No GPU state changes or intermediate buffers.
    size_t first = r.data.size();
    trails.newest(5 + 3 * q, [&](const Trail &e) {
        if (e.age >= (e.surface ? .32f : .145f) || brush.full())
            return false;
        V3 from = unpack(e.from), to = unpack(e.to), n = unpack(e.normal);
        if (segmentDistance(camera, from, to) > view + 16)
            return false;
        if (e.age < .145f)
            brush.ribbon(from, to, e.age / .145f, e.seed, e.actor,e.lift);
        if (e.surface && dist(camera, flat(to)) < view)
            brush.burst(to + n * .012f, n, e.age, e.seed, false);
        return true;
    });
    auto mist = [&](const Splash &s,bool lethal) {
        if (s.age >= .43f || dist(camera, s.origin) > view || brush.full())
            return false;
        const auto start=r.data.size();
        V3 at=point(s.origin,s.height), direction=point(s.push,0);
        brush.spray=s.low.x<=s.high.x && s.low.z<=s.high.z;
        brush.minimum=s.origin+s.low;
        brush.maximum=s.origin+s.high;
        brush.jet(at,direction,s.age,s.seed,lethal);
        brush.burst(at,direction,s.age,s.seed,true);
        brush.spray=false;
        brush.colour(start,s.pigment,1.07f);
        return true;
    };
    pools.newest(2 + q, [&](const Splash &s){return mist(s,true);});
    strikes.newest(detailLimit,[&](const Splash &s){return mist(s,false);});
    size_t afterAir = r.data.size();

    auto wound = [&](const Splash &s, bool lethal) {
        if (dist(camera,s.origin)>view || brush.full(10)) return false;
        const float age=s.age, dry=smooth(age/19);
        const float fade=1-smooth((age-(lethal?poolLife:stainLife)+4)*.25f);
        Color dye=crimson*(1.08f-.94f*dry)+ochre*(.69f*dry);
        // The broad centre lands before the two edge fans. Independent
        // gravity runs keep extending after the impact itself has stopped.
        auto paint=[&](const Print &wall,int f) {
            if(brush.full(4)) return;
            float t=age-wall.reach*.348f;
            if(t<=0 || wall.down<0 || wall.up<0)return;
            Dice rng{s.seed+unsigned(f)*0xc5aaf2c5u};
            V3 n=point(wall.normal,0), across=cross(up,n);
            V3 p=point(wall.at,s.height)+n*(.009f-.001f*f);
            float size=fade*(.49f+.51f*smooth(t/.119f))*(lethal?1.47f:1.23f);
            float w=size*(f?.86f:1.56f)*(.94f+.34f*rng());
            float h=size*(f?.74f:.99f)*(.92f+.22f*rng());
            float skew=dot(across,point(s.push,0))*.32f;
            auto pos=[&](float x,float y) {
                return p+across*clamp(x,-wall.left,wall.right)+up*clamp(y,-wall.down,wall.up);
            };
            const size_t start=r.data.size();
            V3 a=pos(-w,-h),b=pos(w,-h),c=pos(w,h),d=pos(-w,h);
            Color wet=dye*(f?.88f:1.f);
            brush.tri(a,b,c,n,wet);
            brush.tri(c,d,a,n,wet);
            brush.stamp(start,p+across*(w*skew*.39f),across*((s.seed&8?-1:1)*w),up*h,
                        (s.seed/17+f)%4);
            int runs=f?1+q:4+q*2;
            for(int j=0;j<runs;++j) {
                float x=(.31f*rng.signedUnit()+skew*.39f)*w;
                float width=w*(.004f+.018f*rng());
                float len=std::min(wall.down,.32f+1.49f*rng())*smooth(t/(.59f+1.93f*rng()))*fade;
                float end=x+w*.018f*rng.signedUnit();
                if(len<.023f || x-width<-wall.left || x+width>wall.right || brush.full(4))continue;
                auto run=[&](float u,float v){return pos(u,v)+n*.0014f;};
                float neck=width*.38f;
                V3 a=run(x-width,.06f*h),b=run(x+width,.06f*h);
                V3 c=run(end+neck,-len),d=run(end-neck,-len);
                brush.tri(a,b,c,n,wet*.89f);
                brush.tri(a,c,d,n,wet*.78f);
                if(q && len>3*width) {
                    V3 e=run(end-width,-len+width),g=run(end+width,-len+width);
                    brush.tri(e,g,run(end,-len+3*width),n,dye*.88f);
                    brush.tri(e,g,run(end,-len),n,wet);
                }
            }
        };
        for(int f=0;f<3;++f) {
            const auto &wall=s.faces[f];
            if(!wall.reach) continue;
            if(wall.door<0) {paint(wall,f);continue;}
            const float gap=bits.aperture(wall.door);
            if(gap>=1) continue;
            const auto frame=world(bits).doors[wall.door].shape();
            const float half=frame.w*.5f;
            // A stamp on a shut door can span the seam. Reuse the same
            // brush coordinates on each half and clip behind both jambs.
            for(float sign:{-1.f,1.f}) {
                if((wall.travel>0 || wall.normal.x) && (wall.at.x-frame.x)*sign<0) continue;
                Print leaf=wall;
                leaf.at.x+=sign*half*(gap-wall.travel);
                if (wall.normal.z) {
                    float a=(frame.x+sign*half*gap-leaf.at.x)*wall.normal.z;
                    float b=(frame.x+sign*half-leaf.at.x)*wall.normal.z;
                    leaf.left=std::min(leaf.left,-std::min(a,b));
                    leaf.right=std::min(leaf.right,std::max(a,b));
                    if(leaf.left+leaf.right<=.001f) continue;
                }
                paint(leaf,f);
            }
        }
        if(s.low.x>0 || s.low.z>0 || s.high.x<0 || s.high.z<0)return true;
        V3 forward=point(s.push,0),across=cross(up,forward);
        auto print=[&](V3 offset,float w,float h,Color color,int layer) {
            if(brush.full(2) || h<.014f || w<.014f)return;
            size_t start=r.data.size();
            auto pos=[&](float u,float v) {
                V3 p=offset+across*u+forward*v;
                return point(s.origin+Vec{clamp(p.x,s.low.x,s.high.x),clamp(p.z,s.low.z,s.high.z)},0);
            };
            V3 a=pos(-w,-h),b=pos(w,-h),c=pos(w,h),d=pos(-w,h);
            brush.tri(a,b,c,up,color);
            brush.tri(a,c,d,up,color);
            brush.drape(start);
            brush.stamp(start,point(s.origin,0)+offset,across*(s.seed&1?w:-w),forward*h,layer);
        };
        float bloom=fade*(.108f+.892f*smooth(age/.384f));
        float fan=(lethal?1.81f:1.55f)*bloom;
        print(forward*(.54f*bloom),fan,fan*1.28f,dye,(s.seed>>8)&3);
        if(q || lethal) {
            float whip=fade*smooth((age-.095f)/.337f);
            V3 offset=forward*(1.58f*whip)+across*((s.seed&2?.53f:-.53f)*whip);
            print(offset,.793f*whip,.979f*whip,dye*.886f,(s.seed>>13)&3);
        }
        if(lethal) {
            float radius=(.21f+2.44f*smooth(age/2.52f))*fade;
            print({},radius*.891f,radius,dye*.59f,Spatter::Pool);
        }
        return true;
    };
    auto stain=[&](const Splash &s,bool pool) {
        size_t start=r.data.size();
        if(!wound(s,pool)) return false;
        brush.colour(start,s.pigment,.91f-.51f*smooth(s.age/32));
        return true;
    };
    pools.newest(detailLimit,[&](const Splash &s){return stain(s,true);});
    strikes.newest(detailLimit,[&](const Splash &s){return stain(s,false);});
    drops.newest(20+q*16,[&](const Drip &m) {
        if(brush.full(12) || dist(camera,m.pos)>view) return false;
        const size_t start=r.data.size();
        V3 p=point(m.pos,0);
        float size=m.size*(.35f+.65f*smooth((56-m.age)/6))*1.52f;
        V3 d=point(m.direction,0)*size, side=cross(up,d);
        Color ink=crimson*(1.066f-.79f*smooth(m.age/38));
        V3 a=p-d-side,b=p-d+side,c=p+d+side,e=p+d-side;
        brush.tri(a,b,c,up,ink);
        brush.tri(c,e,a,up,ink);
        brush.drape(start);
        brush.stamp(start,p,side*(m.seed&1?-1.f:1.f),d,Spatter::Trail);
        brush.colour(start,m.pigment,.984f-.57f*smooth(m.age/43));
        return true;
    });

    trails.newest(8 + q * 6, [&](const Trail &e) {
        if (!e.surface || brush.full(11 + 3 * q))
            return false;
        V3 p = unpack(e.to), n = unpack(e.normal);
        if (dist(camera, flat(p)) > view)
            return false;
        const size_t markStart = r.data.size();
        float base = elevation(flat(p), bits);
        bool ground = n.y > .7f && std::abs(p.y - base) < .06f;
        if (ground) n = up;
        float edge=0,jamb=0;
        if (e.door>=0) {
            const float gap=bits.aperture(e.door);
            if (gap>=1) return false;
            const auto frame=world(bits).doors[e.door].shape();
            const float shift=std::copysign(frame.w*.5f,p.x-frame.x);
            p.x+=shift*(gap-e.travel);
            edge=frame.x+shift*gap;
            jamb=frame.x+shift;
            if ((p.x-jamb)*shift>0) return false;
            if (std::abs(n.z)>.5f) {
                brush.spray=true;
                brush.minimum={std::min(edge,jamb),p.z-.2f};
                brush.maximum={std::max(edge,jamb),p.z+.2f};
            }
        }
        p = p + n * .008f;
        V3 side = perpendicular(n), vertical = cross(n, side);
        Dice rng{e.seed};
        float radius = (.046f + .034f * rng()) * (1 - smooth((e.age - scuffLife + 2) * .5f));
        brush.blot(p, side * radius, vertical * radius, n, {.44f, .31f, .249f}, 5 + q, e.seed);
        brush.blot(p, side * (radius * .74f), vertical * (radius * .69f), n, ink, 5 + q, e.seed + 17);
        for (int i = 0; i < 1 + q; ++i) {
            float a = 2 * pi * rng();
            V3 v = (side * std::cos(a) + vertical * std::sin(a)) * radius;
            brush.tri(p + v * .36f, p + v * .58f + cross(n, v) * .17f, p + v * (1.19f + .81f * rng()), n,
                      ink);
        }
        if (ground) brush.drape(markStart);
        brush.spray=false;
        return true;
    });
    // Airborne strokes take priority for capacity and paint over their
    // contact marks. Preserve everything submitted before this pass.
    if (afterAir > first && afterAir < r.data.size())
        std::rotate(r.data.begin() + first, r.data.begin() + afterAir, r.data.end());
}
} // namespace dc
