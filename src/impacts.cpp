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

// Shared by the solid fragments and the bloom on incandescent tips.
// Draw-time culling of one fragment cannot change any of its neighbours.
struct Ejecta {
    V3 radial,speed;
    float angle,scale,brightness,spin;
    bool spark;
    V3 travel(float t) const {return speed*t-up*(5.1f*t*t);}
};
Ejecta fragment(int i,unsigned seed,V3 n,V3 side,V3 vertical,V3 incoming,const StrikePaint &paint) {
    using K=impacts::Kind;
    const auto k=paint.kind;
    const bool water=k==K::Water,soil=k==K::Soil;
    const bool steel=k==K::Sheet || k==K::Plate || k==K::Break;
    const bool spark=steel && (k!=K::Break ? i%6!=0 : i%2!=0);
    Dice rnd{seed^(0x9e3779b9u*unsigned(i+1))};
    const float a=i*2.4f+rnd()*.78f;
    const V3 radial=side*std::cos(a)+vertical*std::sin(a);
    const float spin=rnd.signedUnit()*28;
    const float scale=(.46f+.74f*rnd())*paint.force;
    const float push=water?4.89f:soil?1.75f:spark?5.13f:2.82f;
    const float spread=water?2.08f:soil?1.87f:spark?11.46f:3.17f;
    const float eject=push*(.38f+.78f*rnd());
    const V3 along=incoming-n*dot(incoming,n);
    V3 speed=(n*eject+radial*(spread*(.36f+.77f*rnd()))+
              along*(spark?9.4f:2.6f)+up*(water?.34f:1.04f))*scale;
    return {radial,speed,a,scale,.62f+.59f*rnd(),spin,spark};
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
    void ribbon(V3 from,V3 to,float t,unsigned seed,float bend,const StrikePaint &paint) {
        V3 d = sub(to, from), n = unit(d);
        V3 across = perpendicular(n), lift = cross(n, across);
        // The solver has already delivered this strike. Show the whole
        // exposure at ignition, then leave a short fading wake at the tip.
        const float head=1,tail=smooth(t)*.925f;
        const float fade=1-smooth(t);
        const float bore=paint.pellet?.48f:paint.pulse.frame==Keel?.68f:1.f;
        const float w=(.0081f+.00024f*std::min(50.f,std::sqrt(dot(d,d))))*
                      (.42f+.58f*paint.force)*bore*fade;
        const auto hue=paint.pulse.print().dye*(.48f+.64f*paint.pulse.energy());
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
        stroke(head,w*.46f,Color{1,.987f,.91f}*fade);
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
    // Ejecta leave along a mixture of the normal and the incoming tangent.
    // Each piece follows its own ballistic arc. No bouncing damage rays.
    void scatter(V3 p,V3 n,V3 incoming,float age,unsigned seed,const StrikePaint &paint) {
        using K=impacts::Kind;
        const auto k=paint.kind;
        const bool plate=k==K::Plate || k==K::Break;
        const bool steel=k==K::Sheet || plate, water=k==K::Water;
        const bool wood=k==K::Wood, soil=k==K::Soil;
        if(k==K::Contact)return;
        const float life=steel?.32f:water?.38f:soil?.295f:.43f;
        if(age>=life)return;
        const float fade=1-smooth(age/life);
        const V3 side=perpendicular(n),vertical=cross(n,side);
        const int count=(paint.pellet?4:steel?10:7)+detail*(paint.pellet?1:4);
        const Color dye=paint.pulse.print().dye;
        for(int i=0;i<count && !full(4);++i) {
            const auto chip=fragment(i,seed,n,side,vertical,incoming,paint);
            const V3 radial=chip.radial;
            const float scale=chip.scale;
            const float now=age+(steel?.009f:.017f);
            auto at=[&](float s){return p+chip.travel(s);};
            const V3 tip=at(now);
            const float width=scale*fade;
            if(tip.y<floorY(flat(tip),bits) || dot(tip-p,n)<-.001f)continue;
            if(chip.spark || water) {
                const V3 tail=at(std::max(.001f,now-(water?.024f:.039f)*fade));
                const Color hot=water?Color{.68f,.927f,1}:plate?Color{.684f,.872f,1}:gold;
                streak(tip,tail,width*(water?.015f:.011f),hot*fade,true,detail);
                if(detail)streak(tip,tip+(tail-tip)*.32f,.013f*width,white*1.28f,true,false);
                if(water && age<.131f) {
                    // A hollow, serrated crown opens around the entry.
                    const V3 foot=p+radial*((.047f+age*1.22f)*scale);
                    const V3 edge=cross(n,radial)*(.041f*scale);
                    tri(foot-edge,foot+edge,tip+up*(.083f*width),radial,
                        Color{.33f,.68f,.81f}*(1-smooth(age/.131f)),1);
                }
                continue;
            }
            // Tumble a splinter, a lump of aggregate or pale plate fragments.
            const float angle=chip.angle+chip.spin*now;
            const V3 axis=radial*std::cos(angle)+n*std::sin(angle);
            const V3 edge=cross(n,radial);
            const V3 normal=unit(cross(axis,edge));
            float w=(wood?.009f:soil?.026f:.031f)*width;
            float len=(wood?.127f:steel?.052f:.043f)*width;
            Color face=wood?Color{.874f,.492f,.193f}:soil?Color{.272f,.195f,.156f}:
                       steel?Color{.689f,.789f,.87f}:Color{.701f,.662f,.583f};
            face=face*chip.brightness+dye*(.23f*(1-smooth(age/.112f)));
            V3 left=tip-edge*w, right=tip+edge*w, top=tip+axis*len, root=tip-axis*(len*.83f);
            tri(left,right,top,normal,face);
            tri(left,root,right,normal,face*.54f);
            if(detail) {
                const V3 back=tip-normal*w;
                tri(back,top,right,edge,face*.37f);
                tri(back,left,top,edge*-1,face*.74f);
            }
        }
    }

    // The first chips shed smaller, cold flakes as they tumble. Sample the
    // parent arc at separation, then let the lighter piece fall behind.
    // Keep every face on the visible side of the struck surface.
    void flakes(V3 p,V3 n,V3 incoming,float age,unsigned seed,const StrikePaint &paint,int tier,Vec camera) {
        using K=impacts::Kind;
        const auto kind=paint.kind;
        const bool wet=kind==K::Water, wood=kind==K::Wood, soil=kind==K::Soil;
        const bool metal=kind==K::Sheet || kind==K::Plate || kind==K::Break;
        const Color tint=wet?Color{.49f,.778f,.862f}:wood?Color{.811f,.462f,.208f}:
                         soil?Color{.326f,.224f,.171f}:metal?Color{.657f,.787f,.879f}:
                         Color{.689f,.646f,.559f};
        const V3 side=perpendicular(n),vertical=cross(n,side);
        const int count=paint.pellet?1+tier:2+3*tier;
        for(int i=0;i<count && !full(4);++i) {
            auto chip=fragment(i,seed,n,side,vertical,incoming,paint);
            const float split=.011f+.006f*(i%5), t=age-split;
            if(t<0)continue;
            V3 edge=cross(n,chip.radial);
            V3 speed=chip.speed*(chip.spark?.28f:.59f)-up*(10.2f*split)+edge*(chip.spin*.083f);
            V3 at=p+n*.014f+chip.travel(split+(metal?.009f:.017f))+speed*t-up*(5.1f*t*t);
            const float size=(1-smooth(t/.281f))*chip.scale;
            const float w=size*(wood?.008f:wet?.012f:.018f);
            const float len=size*(wood?.078f:metal?.037f:wet?.032f:.024f);
            if(w<.002f || dot(at-p,n)<len || dist(flat(at),camera)<.9f ||
               at.y<floorY(flat(at),bits)+len)continue;
            float a=chip.angle+chip.spin*age*1.43f;
            V3 axis=wet?unit(speed-up*(10.2f*t)):n*std::cos(a)+chip.radial*std::sin(a);
            if(wet)edge=perpendicular(axis);
            const V3 face=unit(cross(edge,axis));
            V3 l=at-edge*w, r=at+edge*(.62f*w), top=at+axis*len;
            V3 heel=at-axis*(.56f*len)+face*((metal?.28f:.81f)*w);
            Color dye=tint*chip.brightness;
            auto facet=[&](V3 x,V3 y,V3 z,float shade){
                tri(x,y,z,unit(cross(y-x,z-x)),dye*shade);
            };
            facet(l,r,top,.87f);
            facet(heel,top,r,1.04f);
            facet(l,top,heel,wet?.71f:.45f);
            facet(heel,r,l,wet?.87f:.32f);
        }
    }

    // Irregular chips of bare metal follow a glancing hit. Timber splits
    // along its grain, while brittle stone cracks into branching slivers.
    void fissures(V3 p,V3 n,V3 side,V3 vertical,V3 incoming,float radius,
                  impacts::Kind kind,Color rim,unsigned seed,int tier) {
        using K=impacts::Kind;
        const bool wood=kind==K::Wood, metal=kind==K::Sheet, soil=kind==K::Soil;
        const V3 scrape=unit(incoming-n*dot(n,incoming),side);
        Dice rng{seed^0x413d59cbu};
        for(int i=0;i<2+2*tier && !full(5);++i) {
            const float angle=i*2.4f+rng()*.68f;
            V3 along=side*std::cos(angle)+vertical*std::sin(angle);
            if(wood)along=unit(vertical*(i%2?1.f:-1.f)+side*(rng.signedUnit()*.21f));
            if(metal)along=unit(along+scrape*1.26f);
            V3 ray=along*radius, edge=cross(n,ray);
            const float offset=rng.signedUnit()*(wood?.62f:.29f);
            const float width=(soil?.23f:metal?.16f:.071f)*(.68f+.71f*rng());
            V3 base=p+ray*(wood?1.21f:soil?1.07f:.67f)+edge*offset;
            V3 mid=base+ray*(.32f+.53f*rng())+edge*(wood?.035f:.24f);
            V3 tip=mid+ray*((soil?.29f:wood?1.76f:.83f)*(.51f+.88f*rng()));
            tri(base-edge*width,base+edge*width,mid,n,soil?rim*.66f:ink);
            tri(base-edge*width,mid,tip,n,metal?rim*.43f:ink);
            tri(base+edge*width,mid,tip,n,metal?Color{.696f,.782f,.837f}:rim*1.12f);
            if(tier>1 && !soil && !(i%2)) {
                V3 end=mid+ray*.48f+edge*(wood?.16f:.57f);
                tri(mid-ray*.29f,mid,end,n,ink);
                tri(mid,end,mid+ray*.13f,n,rim);
            }
        }
    }

    void spurt(V3 centre,V3 direction,float age,unsigned seed) {
        Dice rng{seed};
        constexpr float life=.43f;
        float t = age / life;
        V3 side = perpendicular(direction), along = cross(side, direction);
        int count=15+detail*7;
        for (int i = 0; i < count; ++i) {
            float a = i * 2.4f + rng() * 1.43f;
            V3 out = side * std::cos(a) + along * std::sin(a);
            float carry=.6f+3.6f*rng();
            if ((i % 3) == 0) carry *= -1.46f;
            V3 speed=direction*carry+out*(.82f+4.63f*rng())+up*.64f;
            float scale = (1 - t) * (.64f + .52f * rng());
            float now=age+.049f;
            auto position = [&](float s) { return centre + speed * s + up * (-5.1f * s * s); };
            V3 tip = position(now), tail = position(std::max(.001f, now - .078f * scale));
            float width=scale*(.071f+.062f*rng());
            if (tip.y < floorY(flat(tip), bits) + .032f || tail.y < floorY(flat(tail), bits) + .032f)
                continue;
            Color dye=i%3?crimson*1.26f:wine;
            V3 axis=unit(tip-tail),right=perpendicular(axis);
            int shape=i%4==0?Spatter::Spray:Spatter::Tear;
            if(shape==Spatter::Spray)width*=2.15f;
            fling(tail,tip,right,width,dye,shape);
            if(detail || i%3==0)fling(tail,tip,unit(cross(axis,right)),width,dye,shape);
        }
    }
};
} // namespace

#include "pulse-fx.inc"

void Impacts::reset() {
    *this = {};
}

void Impacts::trace(V3 from, V3 to, V3 normal, bool struckSurface, bool hitActor, unsigned seed, float lift, WorldState bits, StrikePaint paint) {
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
    mark.paint=paint;
    // A pending muzzle cannot yet be drawn safely. It may be at the eye
    // or on the wrong side of a closing gate. Keep the contact regardless.
    mark.visible=paint.owner<0;
    if (!mark.surface || std::abs(normal.y)>.2f) return;
    const auto &doors=world(bits).barriers();
    for (int i=0;i<int(doors.size());++i) {
        if (!inside(flat(to),doors[i].shape(),.012f) || to.y>elevation(flat(to),bits)+2.91f) continue;
        if (gateContact(bits,i,doors[i],[&](const Block &leaf){return inside(flat(to),leaf,.012f);})) {
            mark.door=i;
            mark.travel=bits.aperture(i);
            break;
        }
    }
}

// A viewmodel has a different focal length from the world. Attach the
// outgoing stroke once, when the presentation camera is known. The
// sampled path stays in the world when the player turns after firing.
void Impacts::anchor(int owner,V3 muzzle) {
    if(owner<0 || !usable(muzzle))return;
    for(auto &e:trails.marks) {
        if(e.age<0 || e.age>.052f || e.paint.owner!=owner)continue;
        e.paint.owner=-1;
        V3 a=unpack(e.from),b=unpack(e.to),axis=b-a;
        float t=dot(muzzle-a,axis)/std::max(1.e-7f,dot(axis,axis));
        if(t<0 || t>=1 || dot(muzzle-a,muzzle-a)>4) {
            e.visible=false;
            continue;
        }
        e.visible=true;
        e.from={muzzle.x,muzzle.y,muzzle.z};
        e.lift*=(1-t)*(1-t);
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
    for (int i = 0; i < int(district.barriers().size()); ++i)
        gateContact(bits,i,district.barriers()[i],[&](const Block &b){ surface(b,i); return false; });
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
    exhaust.age(dt,MuzzleFlash::trailLife);
    strikes.age(dt, stainLife);
    pools.age(dt, poolLife);
    drops.age(dt,56);
    glass.age(dt,1.4f);
}

void Impacts::phosphor(Renderer &r,V3 eye,V3 right,V3 vertical,int quality,bool flashes) const {
    const int q=clamp(quality,0,2);
    Sparks pen{r.data,right,vertical};
    const auto camera=flat(eye);
    using K=impacts::Kind;
    trails.newest(6+4*q,[&](const Trail &e) {
        if(e.age>.32f)return false;
        const auto &paint=e.paint;
        const auto print=paint.pulse.print();
        const V3 from=unpack(e.from),p=unpack(e.to);
        if(segmentDistance(camera,from,p)>38+q*9)return false;
        const V3 delta=p-from;
        const float age=e.age/print.persistence;
        const float energy=paint.pulse.energy()*(paint.pellet?.54f:1.f);
        if(e.visible && age<1 && dot(from-eye,from-eye)>.06f) {
            const float tail=.92f*smooth(age);
            const float level=(1-smooth(age))*energy*(flashes?1.f:.61f);
            const int steps=clamp(1+int(std::sqrt(e.lift*85.f)),1,9);
            auto at=[&](float t){return from+delta*t+up*(4*e.lift*t*(1-t));};
            // Only the afterimage separates into filaments. They rejoin
            // the original curve at the impact even on a steep descent.
            V3 a=at(tail);
            float w=.031f*paint.force;
            const V3 across=unit(cross(unit(delta),unit(from-eye)),right);
            for(int j=1;j<=steps;++j) {
                const float t=tail+(1-tail)*j/steps;
                V3 b=at(t);
                const float next=(.032f+std::min(.15f,.0031f*std::sqrt(dot(b-eye,b-eye))))*paint.force;
                pen.ray(a,b,w,next,print.dye*(.59f*level),.25f);
                a=b;
                w=next;
            }
            if(!paint.pellet) {
                // The complete exposure and contact are already present.
                // Concentrate the dying charge toward the end of the arc.
                const float length=std::sqrt(dot(delta,delta));
                const float head=1-.57f*(1-smooth(e.age/(.029f+.0007f*std::min(60.f,length))));
                const V3 tip=at(head);
                // An incoming near miss can pass straight through the eye.
                // Let the snap carry it once the glow would fill the view.
                const float proximity=smooth((std::sqrt(dot(tip-eye,tip-eye))-.11f)*2);
                const float hot=level*std::min(1.f,length*.4f)*(flashes?1.f:.64f)*proximity;
                const float size=paint.force*std::min(1.f,length*.38f);
                pen.ray(tip,at(std::max(tail,head-.23f)),size*.041f,.003f,print.dye*hot,1);
                pen.glow(tip,size*.146f,(print.dye+white*.47f)*hot);
                if(q && paint.pulse.frame==Keel) {
                    // A single helical afterimage unwinds around the rail
                    // shot. Its radius reaches zero at the surface.
                    const V3 x=perpendicular(unit(delta)),y=cross(unit(delta),x);
                    const int count=9*q;
                    const float turns=std::min(1.44f*q,length*.31f);
                    V3 last=at(tail);
                    for(int j=1;j<=count;++j) {
                        const float t=tail+(1-tail)*j/count;
                        const float phase=2*pi*(turns*t-1.71f*age)+float(e.seed%7);
                        const float radius=(.093f+.18f*age)*size*std::sin(pi*t);
                        const V3 point=at(t)+(x*std::cos(phase)+y*std::sin(phase))*radius;
                        pen.ray(last,point,.022f,.014f,(print.dye+blue*.32f)*level,.31f);
                        last=point;
                    }
                } else if(q) {
                    // Uneven breaks and hot flecks distinguish a flying
                    // round from the steady red sight mounted beside it.
                    Dice rng{e.seed};
                    const bool twin=paint.pulse.frame==Vesper;
                    const int count=twin?6:3;
                    for(int i=0;i<count;++i) {
                        const float u=(.14f+i+.41f*rng())/count;
                        const float t=tail+u*(1-tail);
                        const float a=(i%2?1.f:-1.f)*(.037f+.19f*age)*(.63f+.72f*rng());
                        const V3 split=across*(a*size*std::sin(pi*t));
                        const float end=std::min(1.f,t+(.037f+.46f/count)*(1-tail));
                        pen.ray(at(t)+split,at(end)+split*.59f,.019f,.002f,print.dye*level,.38f);
                        if(twin)pen.glow(at(t)+split,.038f*size,print.dye*level);
                    }
                }
            }
        }
        if(!e.surface && !e.actor)return true;
        const auto k=paint.kind;
        const bool plate=k==K::Plate || k==K::Break;
        const bool metal=plate || k==K::Sheet;
        const float d=std::sqrt(dot(p-eye,p-eye));
        if(d<.26f || d>39+q*8)return true;
        V3 n=e.surface?unpack(e.normal):unit(from-p);
        if(dot(n,eye-p)<0)return true;
        const float gain=(flashes?1.f:.34f)*(paint.pellet?.31f:1.f);
        const float size=(.73f+.27f*paint.force)*std::min(1.f,d*.43f);
        const float hot=1-smooth(e.age/(metal?.117f:.085f));
        const V3 at=p+n*.027f;
        const Color tint=plate?Color{.53f,.839f,1}:metal?Color{1,.52f,.13f}:print.dye;
        if(hot>.01f) {
            pen.glow(at,(metal?.75f:.48f)*size,tint*(gain*hot*.87f));
            pen.glow(at,.18f*size,(white+tint*.73f)*(gain*hot));
            if(metal) {
                pen.quad(at,right*(size*(plate?1.16f:.62f)),vertical*(size*.053f),tint*(gain*hot));
                const float rim=smooth(e.age/.121f);
                V3 edge=perpendicular(n),across=cross(n,edge);
                const float length=(k==K::Break?.53f:.29f)*size*(.37f+rim);
                const int sparks=plate?9:5;
                Dice rng{e.seed};
                for(int i=0;i<sparks;++i) {
                    const float angle=(i+rng()*.76f)*2*pi/sparks;
                    V3 dir=(edge*std::cos(angle)+across*std::sin(angle))*length;
                    V3 start=at+dir*.13f;
                    V3 arc=at+dir*.48f+n*(.07f*rng());
                    V3 end=at+dir*(.78f+.46f*rng());
                    pen.ray(start,arc,.025f,.017f,(tint+white*.68f)*(gain*hot));
                    pen.ray(arc,end,.016f,.002f,tint*(gain*hot));
                }
            }
        }
        if(metal || k==K::Water) {
            const bool water=k==K::Water;
            const float now=e.age+(water?.017f:.009f);
            const float fade=1-smooth(e.age/.32f);
            const V3 side=perpendicular(n),vertical=cross(n,side);
            const V3 bearing=unit(delta-up*(4*e.lift));
            const int count=paint.pellet?4:(water?7:10)+4*q;
            const Color ember=water?Color{.42f,.81f,1.f}:plate?Color{.63f,.91f,1.f}:Color{1.f,.446f,.069f};
            // Keep the hot centre just over one pixel wide at a distance.
            // Gravity and deflection match the opaque chip underneath.
            for(int i=0;i<count;++i) {
                const auto chip=fragment(i,e.seed,n,side,vertical,bearing,paint);
                if(!chip.spark && !water)continue;
                const V3 offset=chip.travel(now);
                if(dot(offset,n)<0)continue;
                const V3 origin=p+n*.014f;
                const V3 tip=origin+offset;
                const V3 tail=origin+chip.travel(std::max(.001f,now-(water?.03f:.057f)*fade));
                const float width=(.023f*chip.scale+.0036f*d)*fade;
                const float intensity=gain*fade*chip.brightness;
                pen.ray(tip,tail,width,.001f,ember*(1.54f*intensity),.82f);
                if(q && i%2)pen.glow(tip,width*2.64f,(white+ember)*(.56f*intensity));
            }
        }
        if(metal && e.surface)
            pen.glow(at,.178f*size,Color{1,.24f,.031f}*((1-smooth(e.age/.32f))*gain*.71f));
        return true;
    });
    // A hit on charged tissue throws a few threads of the victim's own
    // pigment into the spray. The interval and shape follow its species.
    auto arc=[&](const Splash &s) {
        if(!s.pigment || s.age>.156f || dist(s.origin,camera)>23)return false;
        const float level=(1-smooth(s.age/.156f))*(flashes?1.f:.29f);
        const V3 base=point(s.origin,s.height);
        const auto dye=luminous[s.pigment-1]*level;
        Dice rng{s.seed};
        for(int j=0;j<2+q;++j) {
            const float a=rng()*2*pi;
            const float reach=(.09f+s.age*3.6f)*(.41f+rng());
            const V3 dir=(right*std::cos(a)+vertical*std::sin(a))*reach;
            V3 last=base;
            for(int m=1;m<=4;++m) {
                V3 next=base+dir*(m*.25f)+vertical*(reach*.18f*rng.signedUnit());
                pen.ray(last,next,.023f,.009f,dye);
                last=next;
            }
        }
        return true;
    };
    strikes.newest(2,arc);
    pools.newest(2,arc);
}

void Impacts::vapour(Renderer &r,V3 eye,V3 right,V3 vertical,int quality) const {
    using K=impacts::Kind;
    const int q=clamp(quality,0,2);
    Sparks pen{r.data,right,vertical};
    exhaust.newest(2+2*q,[&](const MuzzleFlash &h) {
        const float t=h.age/MuzzleFlash::trailLife;
        const float d2=dot(h.at-eye,h.at-eye);
        if(d2>400 || d2<.024f)return false;
        const float density=smooth(t*6)*(1-smooth(t))*(1-.76f*h.aim)*
                            h.style.energy()*smooth((d2-.024f)*2.5f);
        if(density<.01f)return false;
        const auto print=h.style.print();
        const bool heavy=isShotgun(h.style.frame);
        Dice rnd{h.seed};
        for(int n=0;n<2+q;n++) {
            const float u=.24f*n+t;
            const float dir=rnd.signedUnit();
            V3 p=h.at+h.axis*(.045f+u*print.length*.51f);
            p=p+(h.side*((dir-.34f)*.12f*u)+up*(.54f*t*t+.023f*n))*h.scale;
            const float size=print.width*h.scale*(.51f+.81f*u);
            const auto dye=Color{.43f,.47f,.57f}+print.dye*(.31f*(1-smooth(t*2)));
            pen.puff(p,size,dye,density*(heavy?.51f:.38f),dir*2+t,t,61*rnd());
        }
        return true;
    });
    trails.newest(4+q*3,[&](const Trail &e) {
        const auto k=e.paint.kind;
        if(!e.surface && k!=K::Break)return false;
        const bool dust=k==K::Stone || k==K::Soil;
        const float t=e.age/(dust?.64f:k==K::Wood?.451f:.32f);
        if(t>=1)return false;
        const V3 p=unpack(e.to);
        if(dot(p-eye,p-eye)>1200)return false;
        const V3 n=e.surface?unpack(e.normal):unit(unpack(e.from)-p);
        if(dot(n,eye-p)<0)return false;
        const V3 side=perpendicular(n),along=cross(n,side);
        const Color tint=k==K::Soil?Color{.35f,.242f,.173f}:k==K::Wood?Color{.65f,.433f,.242f}:
                         k==K::Stone?Color{.74f,.698f,.659f}:Color{.53f,.666f,.76f};
        Dice rng{e.seed};
        const int count=e.paint.pellet?2:(dust?4:2)+q;
        const float power=e.paint.force;
        const float rise=1-(1-t)*(1-t);
        const float gain=(dust?.67f:.38f)*(1-smooth(t))*(.55f+.45f*power);
        for(int i=0;i<count;++i) {
            float angle=i*2.4f+rng();
            V3 turn=side*std::cos(angle)+along*std::sin(angle);
            V3 center=p+n*(.053f+rise*power*(.22f+.67f*rng()))+
                      turn*((.047f+rise*.42f)*power)+up*(t*t*.49f);
            float radius=(.093f+.135f*rng()+rise*(dust?.51f:.23f))*power;
            const float spin=angle+t*rng.signedUnit();
            pen.puff(center,radius,tint+e.paint.pulse.print().dye*(.29f*(1-smooth(t*5))),
                     gain,spin,t,rng()*58);
        }
        return true;
    });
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

// Draw in the existing alpha pass, after opaque geometry and before glow.
// No depth writes, separate scene copy or per-window draw call.
void Impacts::windows(Renderer &r,const Game &g,V3 eye,Vec look,int quality) const {
#ifdef DC_FULL_DISTRICTS
    const Vec camera{eye.x,eye.z};
    const auto &panes=trial::layout(g.bits.district).panes;
    auto shard=[&](V3 a,V3 b,V3 c,float l) {
        Color colour=Color{.548f,.83f,.914f}*l;
        r.data.push_back({a,colour,{1,0,0},108});
        r.data.push_back({b,colour,{0,1,0},108});
        r.data.push_back({c,colour*1.14f,{0,0,1},108});
    };
    const float range=quality<1?23.f:quality==1?33.f:48.f;
    for(unsigned i=0;i<panes.size();++i) {
        const auto &pane=panes[i];
        const Vec d=pane.pos-camera;
        if(d.x*d.x+d.z*d.z>range*range || d.x*look.x+d.z*look.z < -2.8f)continue;
        const Vec axis=pane.axis();
        auto at=[&](float u,float v) {
            const Vec p=pane.pos+axis*(u*pane.width*.5f);
            return V3{p.x,pane.sill+(.5f+.5f*v)*pane.height,p.z};
        };
        if(!g.glazing.broken(i)) {
            const V3 surface{pane.normal.x,pane.normal.z,(i%17)/17.f};
            const Color sky=i%3?Color{.369f,.682f,.762f}:Color{.55f,.57f,.814f};
            for(Vec uv:{Vec{-1,-1},Vec{1,-1},Vec{1,1},Vec{-1,-1},Vec{1,1},Vec{-1,1}})
                r.data.push_back({at(uv.x,uv.z),sky,{uv.x,uv.z,1},107,surface});
        } else if(d.x*d.x+d.z*d.z<17*17) {
            Dice rng{87641*i+3759};
            // Teeth of glass left in the glazing channel. The central
            // opening stays clear, including at oblique angles.
            for(float k:{-1.f,1.f})for(int j=0;j<6;++j) {
                float x=rng.signedUnit()*.86f;
                shard(at(x-.117f,k),at(x+.124f,k),at(x+.11f*rng.signedUnit(),k*(.97f-.17f*rng())),.71f+rng()*.49f);
                if(j<3)shard(at(k,x-.1f),at(k,x+.126f),at(k*(.99f-.115f*rng()),x),.74f+rng()*.44f);
            }
        }
    }
    glass.newest(5,[&](const Fracture &f) {
        if(dist(f.at,camera)>28)return false;
        Dice dice{f.seed};
        const float t=f.age;
        for(int j=0;j<(quality<1?12:29);++j) {
            const Vec scatter{dice.signedUnit(),dice.signedUnit()};
            Vec d=f.at+scatter*(.31f+1.35f*t)+f.direction*(t*(.13f+2.05f*dice()));
            const float y=f.height+.28f*dice.signedUnit()+(dice()*3.4f-.66f)*t-4.905f*t*t;
            float size=.016f+dice()*.072f;
            float yaw=6.28f*dice()+t*(8+12*dice());
            float pitch=yaw*1.74f;
            if(y<elevation(d,g.bits) || y<f.height-2.39f)continue;
            const V3 p{d.x,y,d.z};
            const V3 a{std::cos(yaw)*size,0,std::sin(yaw)*size};
            const V3 b{-a.z*std::cos(pitch),size*std::sin(pitch),a.x*std::cos(pitch)};
            shard(p+a,p+a*(-.41f)+b,p+b*(-1.27f),.87f+.49f*std::sin(pitch));
        }
        return true;
    });
#else
    (void)r;(void)g;(void)eye;(void)look;(void)quality;
#endif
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
        const auto print=e.paint.pulse.print();
        if(e.age>=(e.surface || e.actor?.43f:print.persistence) || brush.full())return false;
        V3 from=unpack(e.from),to=unpack(e.to),n=unpack(e.normal);
        if(segmentDistance(camera,from,to)>view+16)return false;
        if(e.visible && e.age<print.persistence)
            brush.ribbon(from,to,e.age/print.persistence,e.seed,e.lift,e.paint);
        if((e.surface || e.actor) && dist(camera,flat(to))<view) {
            V3 dir=unit(to-from-up*(4*e.lift));
            if(e.actor)n=dir*-1;
            brush.scatter(to+n*.014f,n,dir,e.age,e.seed,e.paint);
        }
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
        brush.spurt(at,direction,s.age,s.seed);
        brush.spray=false;
        brush.colour(start,s.pigment,1.07f);
        return true;
    };
    pools.newest(2 + q, [&](const Splash &s){return mist(s,true);});
    strikes.newest(detailLimit,[&](const Splash &s){return mist(s,false);});
    // Leave space for the primary contacts and stains. A new level of
    // detail only adds pieces, so fragments already in flight stay put.
    auto closeTier=[&](float d) {
        return std::min(r.detailTier,d<8?3:d<13?2:d<19?1:0);
    };
    if(r.detailTier && !brush.full(360))trails.newest(2+r.detailTier,[&](const Trail &e) {
        if(e.age>=.32f || !(e.surface || e.actor) || e.paint.kind==impacts::Kind::Contact ||
           brush.full(360))return false;
        V3 p=unpack(e.to);
        const float d=dist(camera,flat(p));
        int tier=closeTier(d);
        if(!tier || d<1)return false;
        V3 incoming=unit(p-unpack(e.from)-up*(4*e.lift));
        brush.flakes(p,e.actor?incoming*-1:unpack(e.normal),incoming,e.age,e.seed,e.paint,tier,camera);
        return true;
    });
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
            const auto frame=world(bits).barriers()[wall.door].shape();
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
        if (!e.surface || e.paint.kind==impacts::Kind::Water || brush.full(11 + 3 * q))
            return false;
        V3 p = unpack(e.to), n = unpack(e.normal);
        const float distance=dist(camera,flat(p));
        if (distance > view)
            return false;
        const size_t markStart = r.data.size();
        float base = elevation(flat(p), bits);
        bool ground = n.y > .7f && std::abs(p.y - base) < .06f;
        if (ground) n = up;
        float edge=0,jamb=0;
        if (e.door>=0) {
            const float gap=bits.aperture(e.door);
            if (gap>=1) return false;
            const auto &leaf=world(bits).barriers()[e.door];
            const auto frame=leaf.shape();
            float &coordinate=leaf.crosswise?p.z:p.x;
            const float center=leaf.crosswise?frame.z:frame.x;
            const float shift=std::copysign(leaf.width*.5f,coordinate-center);
            coordinate+=shift*(gap-e.travel);
            edge=center+shift*gap;
            jamb=center+shift;
            if ((coordinate-jamb)*shift>0) return false;
            if (std::abs(leaf.crosswise?n.x:n.z)>.5f) {
                brush.spray=true;
                brush.minimum=leaf.crosswise?Vec{p.x-.2f,std::min(edge,jamb)}:Vec{std::min(edge,jamb),p.z-.2f};
                brush.maximum=leaf.crosswise?Vec{p.x+.2f,std::max(edge,jamb)}:Vec{std::max(edge,jamb),p.z+.2f};
            }
        }
        p = p + n * .008f;
        V3 side = perpendicular(n), vertical = cross(n, side);
        Dice rng{e.seed};
        using K=impacts::Kind;
        const auto k=e.paint.kind;
        const bool wood=k==K::Wood, steel=k==K::Sheet;
        const float size=steel?.69f:k==K::Soil?1.36f:1.f;
        const float radius=(.047f+.039f*rng())*size*e.paint.force*
                           (1-smooth((e.age-scuffLife+2)*.5f));
        const Color rim=steel?Color{.68f,.629f,.567f}:wood?Color{.749f,.468f,.234f}:
                        k==K::Soil?Color{.261f,.183f,.122f}:Color{.644f,.606f,.524f};
        const V3 a=side*radius, b=vertical*((wood?2.f:1.f)*radius);
        brush.blot(p,a,b,n,rim,5+q,e.seed);
        brush.blot(p,a*.73f,b*.69f,n,ink,5+q,e.seed+17);
        for (int i = 0; i < 1 + q; ++i) {
            float a = 2 * pi * rng();
            V3 v = (side * std::cos(a) + vertical * std::sin(a)) * radius;
            brush.tri(p + v * .36f, p + v * .58f + cross(n, v) * .17f, p + v * (1.19f + .81f * rng()), n,
                      ink);
        }
        int tier=closeTier(distance);
        if(tier && radius>.005f && !brush.full(74))
            brush.fissures(p,n,side,vertical,unit(unpack(e.to)-unpack(e.from)-up*(4*e.lift)),
                           radius,k,rim,e.seed,tier);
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
