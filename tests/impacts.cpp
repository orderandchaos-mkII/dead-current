#include "impacts.hpp"
#include "impact-surface.hpp"
#include "particle-fx.hpp"
#include "render.hpp"
#include "spatter.hpp"
#include <iostream>
#include <set>
#include <stdexcept>

using namespace dc;
namespace {
#define CHECK(expr)                                                                                        \
    do {                                                                                                   \
        if (!(expr))                                                                                       \
            throw std::runtime_error(std::to_string(__LINE__) + " " + #expr);                              \
    } while (false)

using Mesh = vector<Vertex>;
bool same(V3 p, V3 q) {
    return p.x == q.x && p.y == q.y && p.z == q.z;
}
bool matches(const Mesh &a, const Mesh &b) {
    if (a.size() != b.size())
        return false;
    for (size_t i = 0; i < a.size(); ++i)
        if (!same(a[i].p, b[i].p) || !same(a[i].c, b[i].c) || !same(a[i].n, b[i].n) || !same(a[i].paint,b[i].paint) ||
            a[i].material != b[i].material)
            return false;
    return true;
}
Mesh render(const Impacts &fx, Vec camera = {}, WorldState bits = {}, int q = 1, int tier = 0) {
    Renderer r;
    r.detailTier=tier;
    // Existing geometry must survive, and the limit only counts this pass.
    r.data.push_back({{5, 6, 7}, {}, {}, 0});
    fx.draw(r, camera, bits, q);
    CHECK(!r.data.empty() && same(r.data[0].p, {5, 6, 7}));
    r.data.erase(r.data.begin());
    CHECK(r.data.size() % 3 == 0 && int(r.data.size()) <= 3 * Impacts::triangleLimit(q));
    for (auto &v : r.data) {
        for (auto a : {v.p, v.c, v.n})
            CHECK(std::isfinite(a.x) && std::isfinite(a.y) && std::isfinite(a.z));
        CHECK(v.material == 0 || v.material == 1 || v.material == 18 || v.material == 19 ||
              v.material == 50 || v.material == 51);
        CHECK(std::abs(v.n.x * v.n.x + v.n.y * v.n.y + v.n.z * v.n.z - 1) < 1.e-4f);
    }
    for (size_t i = 0; i < r.data.size(); i += 3) {
        V3 a = r.data[i].p, b = r.data[i + 1].p + a * -1, c = r.data[i + 2].p + a * -1;
        V3 n{b.y * c.z - b.z * c.y, b.z * c.x - b.x * c.z, b.x * c.y - b.y * c.x};
        CHECK(n.x * n.x + n.y * n.y + n.z * n.z >= 1.e-16f);
    }
    return std::move(r.data);
}
void tracers() {
    Impacts fx;
    CHECK(render(fx).empty());
    V3 a{-50, 1, 0}, b{50, 1, 0};
    float nan = std::numeric_limits<float>::quiet_NaN();
    fx.trace(a, a, {}, true, false, 7);
    fx.trace(a, {0, nan, 0}, {}, true, false, 8);
    fx.blood({}, {nan, 0}, true, {}, 10);
    CHECK(render(fx).empty());
    fx.trace(a, b, {}, false, false, 41);
    auto t = render(fx);
    CHECK(!t.empty() && std::all_of(t.begin(), t.end(), [](auto &v) { return v.material == 1; }));
    CHECK(render(fx, {0, 80}).empty());
    fx.advance(nan);
    fx.advance(-10);
    CHECK(matches(t, render(fx)));
    fx.advance(.063f);
    CHECK(!matches(t, render(fx)));
    fx.advance(.31f);
    CHECK(render(fx).empty());

    fx.trace({0, 4, 0}, {0, 0, 0}, {}, true, false, 32);
    CHECK(!render(fx).empty());
    fx.advance(.6f);
    auto mark = render(fx);
    CHECK(!mark.empty());
    for (auto &v : mark)
        CHECK(v.material == 0 && v.p.y > .028f && v.p.y < .05f && v.n.y > .99f);
    fx.advance(25);
    CHECK(render(fx).empty());
    fx.trace({0, 1, 0}, {0, 1, -2}, {}, true, true, 32);
    fx.advance(.5f);
    CHECK(render(fx).empty());
}

float area(const Mesh &mesh) {
    // A stencil is mostly transparent. Rasterise its coverage into the
    // same world grid so overlaps and empty corners do not count twice.
    static const Spatter atlas;
    constexpr int res=80;
    std::set<std::pair<int,int>> pixels;
    for (size_t i = 0; i < mesh.size(); i += 3) {
        if (mesh[i].n.y != 1)
            continue;
        V3 a = mesh[i].p, b = mesh[i + 1].p, c = mesh[i + 2].p;
        float det=(b.x-a.x)*(c.z-a.z)-(b.z-a.z)*(c.x-a.x);
        if(std::abs(det)<1.e-8f)continue;
        for(int x=int(std::floor(std::min({a.x,b.x,c.x})*res));x<=std::max({a.x,b.x,c.x})*res;++x)
            for(int z=int(std::floor(std::min({a.z,b.z,c.z})*res));z<=std::max({a.z,b.z,c.z})*res;++z) {
                float dx=(x+.5f)/res-a.x,dz=(z+.5f)/res-a.z;
                float u=(dx*(c.z-a.z)-dz*(c.x-a.x))/det;
                float v=(dz*(b.x-a.x)-dx*(b.z-a.z))/det;
                if(u<0 || v<0 || u+v>1)continue;
                auto uv=mesh[i].paint*(1-u-v)+mesh[i+1].paint*u+mesh[i+2].paint*v;
                int ix=clamp(int(uv.x*atlas.edge),0,atlas.edge-1),iy=clamp(int(uv.y*atlas.edge),0,atlas.edge-1);
                int layer=int(uv.z+.5f);
                CHECK(layer>=0 && layer<atlas.planes);
                if(atlas.ink[(layer*atlas.edge+iy)*atlas.edge+ix]>60)pixels.emplace(x,z);
            }
    }
    return float(pixels.size())/(res*res);
}

void stains(WorldState bits) {
    auto &d = world(bits);
    const auto &room = d.rooms.front();
    const float wall = room.x - room.w * .5f + .2f;
    Vec at{wall + .45f, room.z};
    Impacts fx;
    fx.blood({at.x, 1.26f, at.z}, {-2, 0}, true, bits, 317);
    auto start = render(fx, at, bits);
    CHECK(!start.empty());
    fx.advance(.48f);
    auto early = render(fx, at, bits);
    fx.advance(3.1f);
    auto spread = render(fx, at, bits);
    const auto before=area(early),after=area(spread);
    std::cout<<"Painted floor at wall "<<before<<" to "<<after<<" square metres\n";
    CHECK(after>2*before);
    auto inspect = [&](const Mesh &mesh) {
        float bottom = 2;
        for (const auto &v : mesh) {
            CHECK(v.p.x >= wall - .001f);
            if (v.n.x > .99f) {
                CHECK(std::abs(v.p.x - wall) < .012f);
                if (v.material==51) bottom=std::min(bottom,v.p.y); // descending runs, not stencil edges
            } else
                CHECK(v.n.y > .99f && v.p.y > .028f && v.p.y < .046f);
        }
        CHECK(bottom > .035f && bottom < 1.26f);
        return bottom;
    };
    CHECK(inspect(spread) < inspect(early));
    CHECK(matches(spread, render(fx, at, bits)));
    CHECK(render(fx, {80, -80}, bits).empty());
    fx.advance(50);
    CHECK(area(render(fx, at, bits)) > 0);
    fx.advance(70);
    CHECK(render(fx, at, bits).empty());

    auto door = d.doors.front();
    Vec camera{door.x, door.z + 1};
    WorldState openDoor = bits;
    openDoor |= 1;
    fx.blood({camera.x, 1, camera.z}, {0, -1}, false, bits, 21);
    fx.advance(1);
    auto closed = render(fx, camera, bits), opened = render(fx, camera, openDoor);
    CHECK(closed.size() > opened.size() && !opened.empty());
    for (auto &v : opened)
        CHECK(v.n.y == 1);
    for (auto &v : closed)
        if (v.n.z > .99f)
            CHECK(std::abs(v.p.z - door.z - .13f) < .012f);
    auto half=openDoor;
    half.position(0,16);
    bool left=false,right=false;
    for (const auto &v:render(fx,camera,half)) if(v.n.z>.99f) {
        const float x=v.p.x-door.x;
        CHECK(std::abs(x)>=half.aperture(0)*1.6f-.0001f && std::abs(x)<1.601f);
        left|=x<0;
        right|=x>0;
    }
    CHECK(left && right);
    fx.reset();
    fx.trace({camera.x, 1, camera.z}, {door.x, 1, door.z + .13f}, {0, 0, 1}, true, false, 28,0,bits);
    fx.advance(1);
    CHECK(!render(fx, camera, bits).empty() && render(fx, camera, openDoor).empty());
    for(int tier=0;tier<=3;++tier) {
        CHECK(render(fx,camera,openDoor,2,tier).empty());
        for(const auto &v:render(fx,camera,half,2,tier))
            CHECK(v.p.x>=door.x+half.aperture(0)*1.6f-.0001f);
    }
    fx.reset();
    fx.trace({camera.x,1,camera.z},{door.x-1.1f,1,door.z+.13f},{0,0,1},true,false,28,0,half);
    fx.advance(1);
    const auto travelling=render(fx,camera,half), seated=render(fx,camera,bits);
    CHECK(!travelling.empty() && travelling.size()==seated.size());
    for (size_t j=0;j<seated.size();++j)
        CHECK(std::abs(seated[j].p.x-travelling[j].p.x-half.aperture(0)*1.6f)<.0001f);
    fx.reset();
    CHECK(render(fx, camera, bits).empty());
}

void hillside(WorldState bits) {
    Vec at = bits.district ? Vec{-71.43f, -37.37f} : Vec{-73.43f, 30.63f};
    float ground = elevation(at, bits);
    CHECK(std::abs(ground) > .25f);
    auto inspect = [&](const Mesh &geometry) {
        CHECK(!geometry.empty());
        bool tilted = false;
        for (const auto &v : geometry) {
            float y = v.p.y - elevation({v.p.x, v.p.z}, bits);
            CHECK(std::abs(y - .008f) < .0001f && v.n.y > .7f);
            tilted |= v.n.y < .999f;
        }
        // A triangle with three correctly projected vertices can still pass
        // below a ridge or bridge a hollow. Probe the interior too.
        for (size_t i = 0; i < geometry.size(); i += 3) {
            auto centre = (geometry[i].p + geometry[i + 1].p + geometry[i + 2].p) * (1.f / 3);
            float offset = centre.y - elevation({centre.x, centre.z}, bits);
            CHECK(offset > .005f && offset < .011f);
        }
        CHECK(tilted);
    };
    Impacts fx;
    // Absolute contact heights must not be lifted twice.
    fx.trace({at.x, ground + 1, at.z}, {at.x, ground, at.z}, {0, 1, 0}, true, false, 42);
    fx.advance(.51f);
    inspect(render(fx, at, bits));
    fx.reset();
    // Blood originates in body coordinates, including during the first burst.
    fx.blood({at.x, 1.18f, at.z}, {1, 0}, true, bits, 335);
    auto burst = render(fx, at, bits);
    CHECK(std::any_of(burst.begin(), burst.end(), [&](const auto &v) {
        return v.p.y - ground > .89f && v.p.y - ground < 1.48f;
    }));
    fx.advance(3.2f);
    for (int q = 0; q <= 2; ++q) inspect(render(fx, at, bits, q));
}

void tracks() {
    Game g(2017);
    CHECK(g.command(0,{Action::Deploy}));
    for(int id:{0,clients,firstScav,clients+1}) {
        g.a={};g.time=5;
        auto &actor=g.a[id];
        actor.hp=126;actor.pos={0,72};
        actor.faction=id==0?0:id==firstScav?scavFaction:id==clients?1:2;
        int source=id ? 0:clients;
        g.a[source].pos={0,78};
        Impacts fx;
        fx.follow(g);
        CHECK(render(fx,actor.pos).empty());
        g.damage(id,31,source,Zone::LeftArm);
        CHECK(actor.hp>0 && actor.wound!=Bleed::None);
        fx.follow(g);
        auto initial=render(fx,actor.pos);
        CHECK(!initial.empty());
        for(auto &v:initial)CHECK(v.material==(actor.faction==2 ? 50:19));
        fx.follow(g);
        CHECK(matches(initial,render(fx,actor.pos)));
        for(int i=0;i<9;++i) {
            actor.pos.x+=.23f;
            g.time+=4;
            fx.follow(g);
        }
        auto moving=render(fx,actor.pos);
        CHECK(moving.size()>initial.size()*2);
        g.time+=2;actor.pos.x+=5;
        fx.follow(g);
        CHECK(matches(moving,render(fx,actor.pos))); // no bridge across a network jump
        actor.wound=Bleed::None;
        for(int i=0;i<16;i++) {g.time+=9;actor.pos.x-=.25f;fx.follow(g);}
        CHECK(matches(moving,render(fx,actor.pos)));
        fx.advance(60);
        CHECK(render(fx,actor.pos).empty());
    }
    for(int pigment=1;pigment<=4;++pigment) {
        Impacts fx;
        fx.blood({0,1.36f,72},{1,0},false,g.bits,731,pigment);
        fx.advance(.21f);
        auto spray=render(fx,{0,72},g.bits,2);
        CHECK(!spray.empty());
        for(const auto &v:spray)CHECK(v.material==18 || v.material==50);
        Renderer r;
        fx.halos(r,{0,72},0,g.bits,1);
        CHECK(!r.data.empty() && r.data[0].material==7);
        fx.advance(1);
        auto landed=render(fx,{0,72},g.bits,2);
        CHECK(!landed.empty() && landed.size()<spray.size());
    }
}
Mesh exposure(const Impacts &fx,int q=2,bool flashes=true) {
    Renderer r;
    const V3 camera{0,1,0},right{1,0,0},up{0,1,0};
    fx.phosphor(r,camera,right,up,q,flashes);
    fx.vapour(r,camera,right,up,q);
    CHECK(r.data.size()%6==0);
    for(const auto &v:r.data) {
        CHECK(v.material==7 || v.material==101 || v.material==102);
        for(auto p:{v.p,v.n,v.paint,v.c})CHECK(std::isfinite(p.x+p.y+p.z));
    }
    return std::move(r.data);
}
void discharge() {
    using K=impacts::Kind;
    const V3 a{0,1,0},b{.62f,1.09f,-16},barrel{.16f,.88f,-.8f};
    Strike slug{Fx::Surface,2};
    slug.strength=14;
    Strike other=slug;
    other.frame++;
    Strike wound=slug;
    wound.kind=Fx::Blood;
    CHECK(!scatterTrace({slug,other,wound},slug));
    other.frame=slug.frame;
    other.owner++;
    CHECK(!scatterTrace({slug,other},slug));
    CHECK(scatterTrace({slug,slug},slug));
    auto volley=std::make_unique<Game>();
    volley->events={{{},1,Sound::PlateHit,1},{{},1,Sound::PlateBreak,1}};
    CHECK(plateContact(*volley,slug)==&volley->events.back());
    slug.to={0,.91f};
    CHECK(!plateContact(*volley,slug));
    StrikePaint paint{{Keel,0},K::Stone,1,2};
    Impacts fx;
    fx.trace(a,b,{},false,false,33,.32f,{},paint);
    CHECK(exposure(fx).empty() && render(fx).empty());
    fx.anchor(1,barrel);
    CHECK(exposure(fx).empty());
    fx.anchor(2,barrel);
    auto flight=exposure(fx);
    CHECK(!flight.empty());
    auto reduced=exposure(fx,2,false);
    CHECK(flight.size()==reduced.size() && reduced.front().c.z<flight.front().c.z*.66f);
    // Centre of the outgoing strip is exactly on the barrel and the
    // far tip of the core is at the confirmed hit on the very first frame.
    CHECK(same((flight[0].p+flight[1].p)*.5f,barrel));
    auto mesh=render(fx);
    CHECK(std::any_of(mesh.begin(),mesh.end(),[&](auto &v){
        return std::abs(v.p.z-b.z)<.0001f && std::abs(v.p.y-b.y)<.0001f;
    }));
    fx.anchor(2,barrel+V3{.04f,.08f,.17f});
    CHECK(matches(flight,exposure(fx)));
    fx.advance(.25f);
    CHECK(exposure(fx).empty());
    fx.trace(a,barrel*.5f+a*.5f,{},false,false,77,0,{},paint);
    fx.anchor(2,barrel);
    CHECK(exposure(fx).empty() && render(fx).empty());

    paint.owner=-1;
    Mesh previous;
    for(auto k:{K::Stone,K::Sheet,K::Soil,K::Water,K::Wood,K::Plate,K::Break}) {
        fx.reset();
        paint.kind=k;
        bool body=k==K::Plate || k==K::Break;
        fx.trace(a,b,{0,0,1},!body,body,77,.012f,{},paint);
        CHECK(!matches(exposure(fx),exposure(fx,2,false)));
        fx.advance(.102f);
        auto debris=render(fx);
        CHECK(!debris.empty() && !matches(debris,previous));
        previous=std::move(debris);
        CHECK(matches(exposure(fx),exposure(fx)));
        fx.advance(.63f);
        CHECK(exposure(fx).empty());
        CHECK(render(fx).empty()==(body || k==K::Water));
    }
    // Budget is per frame, including when an entire magazine lands together.
    paint.kind=K::Break;
    fx.reset();
    for(int i=0;i<200;++i)fx.trace(a,b,{},false,true,i,7,{},paint);
    for(int q=0;q<3;++q) {
        auto mesh=exposure(fx,q);
        CHECK(!mesh.empty() && mesh.size()<=size_t((6+4*q)*6*70));
        CHECK(matches(mesh,exposure(fx,q)));
    }
    WorldState bits{};
    const auto &w=world(bits);
    const auto &gate=w.doors.front();
    CHECK(impactSurface(gate,elevation(gate,bits)+1,0,bits,0)==Metal);
    for(auto &tree:w.trunks)
        CHECK(impactSurface(tree,elevation(tree,bits)+tree.y+.1f,0,bits,0)==Timber);
    for(auto p:w.spawns)for(int time:{0,2137})
        CHECK(impactSurface(p,elevation(p,bits),1,bits,time)==rainfall::surface(p,bits,time));
}

void materialDetail() {
    using K=impacts::Kind;
    constexpr Vec near{0,4},far{0,26};
    for(auto k:{K::Stone,K::Sheet,K::Soil,K::Water,K::Wood,K::Plate,K::Break}) {
        const bool body=k==K::Plate || k==K::Break;
        Impacts fx;
        fx.trace({.72f,3.6f,4},{0,3,0},{0,0,1},!body,body,71,.02f,{},{{Keel,0},k});
        fx.advance(.075f);
        CHECK(matches(render(fx,far,{},2),render(fx,far,{},2,3)));
        auto previous=render(fx,near,{},2);
        auto lights=[](const Mesh &m) {
            return std::count_if(m.begin(),m.end(),[](auto &v) {return v.material==1;});
        };
        for(int tier=1;tier<=3;++tier) {
            auto current=render(fx,near,{},2,tier);
            CHECK(current.size()>previous.size() && lights(current)==lights(previous));
            CHECK(matches(current,render(fx,near,{},2,tier)));
            previous=std::move(current);
        }
        fx.advance(.6f);
        auto settled=render(fx,near,{},2,3);
        if(body || k==K::Water)CHECK(settled.empty());
        else {
            CHECK(settled.size()>render(fx,near,{},2).size());
            for(auto &v:settled)CHECK(std::abs(v.p.z-.008f)<.0001f && v.material==0);
        }
    }
    auto game=std::make_unique<Game>();
    game->particle={{0,0},1,42};
    game->time=1+ParticleFall::impact+10;
    auto trail=[&](int tier,float d,bool lightning) {
        Renderer r;
        r.detailTier=tier;
        View v;
        v.quality=2;v.lightning=lightning;
        particle_fx::drawFall(r,*game,{0,1,d},{1,0,0},{0,1,0},v);
        CHECK(!r.data.empty() && r.data.size()<3*600);
        for(auto &v:r.data)
            for(auto p:{v.p,v.n,v.c})CHECK(std::isfinite(p.x+p.y+p.z));
        return std::move(r.data);
    };
    CHECK(matches(trail(0,53,true),trail(3,53,true)));
    for(int tier=1;tier<=3;tier++) {
        auto hot=trail(tier,7,true),dim=trail(tier,7,false);
        CHECK(hot.size()==dim.size() && matches(hot,trail(tier,7,true)));
        auto count=std::count_if(hot.begin(),hot.end(),[](auto &v){return v.material==101;});
        CHECK(count==6*(tier+1)*50);
        for(size_t i=0;i<hot.size();++i)
            if(hot[i].material==101)CHECK(dim[i].c.z<hot[i].c.z*.62f);
    }
}
void budgets() {
    Impacts a, b;
    for (int i = 0; i < 2000; ++i) {
        auto emit = [&](Impacts &fx) {
            fx.trace({0, 1, 0}, {-12.8f, 1.2f, 0}, {1, 0, 0}, true, false, i);
            fx.blood({-12.3f, 1, 0}, {-1, 0}, i % 4 == 0, {}, i);
        };
        emit(a);
        if (i >= 1800)
            emit(b);
    }
    size_t previous = 0;
    for (int q = 0; q < 3; ++q) {
        auto full = render(a, {}, {}, q);
        CHECK(full.size() > previous && matches(full, render(b, {}, {}, q)));
        previous = full.size();
        std::cout << "Quality " << q << " stress " << full.size() / 3 << " of " << Impacts::triangleLimit(q)
                  << " triangles\n";
    }
    for (float dt : {.062f, .07f, .143f, .056f, .18f, 1.f, 22.f, 17.f, 69.4f, 1.f}) {
        a.advance(dt);
        b.advance(dt);
        for (int q = 0; q < 3; ++q)
            for(int tier=0;tier<=3;++tier)
                CHECK(matches(render(a, {}, {}, q,tier), render(b, {}, {}, q,tier)));
    }
    CHECK(render(a).empty());
    a.reset();
    CHECK(render(a).empty());
}
} // namespace
int main() {
    try {
        tracers();
        discharge();
        materialDetail();
        for (int i = 0; i < districtCount; ++i) {
            stains({0, uint8_t(i)});
            hillside({0, uint8_t(i)});
        }
        tracks();
        budgets();
        std::cout << "Transient trails, contact marks, door occlusion and stain growth passed\n";
    } catch (const std::exception &e) {
        std::cerr << "Impacts test failed: " << e.what() << '\n';
        return 1;
    }
}
