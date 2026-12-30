#pragma once
// Included inside dc after the native site and door types.
// The simulation, solo web build and survey use the same packed district.
namespace trial {
struct Roof : Vec {float w,d,s,c;};
struct Camera {Vec street, inside; float heading, facing; const char *place,*room;};
struct Station {Vec point; float yaw,pitch; const char *tag,*name; float deck=0;};
struct Edge {Vec a,b;};
// Local +Z is the first climb. The district book exports the same
// nosings, intermediate landings and guard lines as the visible steps.
struct Stair {
    struct Run {
        Vec a,b;
        float span,lo,hi; // Fractions of a storey. Equal ends are flat.
        Vec direction() const { return (b-a)*(1.f/dist(a,b)); }
        Vec centre() const {return (a+b)*.5f;}
        Vec extent() const {
            return a.x==b.x ? Vec{span*.5f,std::abs(b.z-a.z)*.5f}
                            : Vec{std::abs(b.x-a.x)*.5f,span*.5f};
        }
        bool contains(Vec p,float pad=0) const {
            const Vec d=p-centre(),e=extent();
            return std::abs(d.x)<=e.x+pad && std::abs(d.z)<=e.z+pad;
        }
        float fraction(Vec p) const {
            const float t=a.x==b.x?(p.z-a.z)/(b.z-a.z):(p.x-a.x)/(b.x-a.x);
            return lo+(hi-lo)*clamp(t,0.f,1.f);
        }
    };
    struct Guard {
        Vec a,b;
        int gate; // Always closed, closed at ground only, closed at roof only.
        bool contact(Vec p,float radius) const {
            const float dx=p.x-clamp(p.x,std::min(a.x,b.x),std::max(a.x,b.x));
            const float dz=p.z-clamp(p.z,std::min(a.z,b.z),std::max(a.z,b.z));
            return dx*dx+dz*dz<radius*radius;
        }
    };
    // Older bundles and freestanding watchtowers have a one-bay stair.
    static constexpr float start=-1.18f, turn=.30f, back=1.18f, width=1.08f;
    Vec at,axis;
    float base,storey;
    int levels;
    uint8_t tread=0;
    float landing=0;
    vector<Run> runs{};
    vector<Guard> guards{};
    Vec side() const { return {axis.z,-axis.x}; }
    Vec point(float x,float z) const { return at+side()*x+axis*z; }
    Vec local(Vec p) const {
        const Vec d=p-at;
        return {d.x*axis.z-d.z*axis.x,d.x*axis.x+d.z*axis.z};
    }
    Vec point(Vec p) const { return point(p.x,p.z); }
    Vec departure() const {
        if(runs.empty())return point(.55f,-1.98f);
        return point(runs[0].a-runs[0].direction()*(landing*.5f));
    }
    Vec arrival(int branch=0) const {
        if(runs.empty())return point(-.55f,-1.98f);
        for(const auto &r:runs)if(r.hi==1 && branch--==0)
            return point(r.b+r.direction()*(landing*.5f));
        return at;
    }
    float reach() const {
        float r=3;
        for(const auto &run:runs)
            r=std::max(r,run.centre().len()+run.extent().len()+1.f);
        return r;
    }
    const Run *surface(Vec p,float pad=0) const {
        for(const auto &r:runs)if(r.contains(p,pad))return &r;
        return nullptr;
    }
    bool onTread(Vec at,float pad=0) const {
        const Vec p=local(at);
        if(!runs.empty())return surface(p,pad)!=nullptr;
        return std::abs(p.x)<=width+pad && p.z>=start-pad && p.z<=back+pad;
    }
    // A return flight encloses a lightwell or central divider. Only this
    // strip and the runs themselves displace the deck. The inside corner
    // of a quarter-turn stair is still part of the room.
    bool inOpening(Vec at,float pad=0) const {
        if(onTread(at,pad))return true;
        if(runs.empty() || runs.back().b.z>=runs.back().a.z)return false;
        const Vec p=local(at);
        const auto &a=runs.front(), &b=runs.back();
        return p.z>=a.a.z-pad && p.z<=a.b.z+pad &&
            p.x>=std::min(a.a.x,b.a.x)-a.span*.5f-pad &&
            p.x<=std::max(a.a.x,b.a.x)+a.span*.5f+pad;
    }
    float height(int level) const {return base+(level?storey*level:.06f);}
};
struct Threshold {Vec at,out;float width;int gate;};
struct Interior {
    int first,doors,job,jobs;
    Vec centre;
    float w,d,s,c,ceiling;
    struct Slab { Vec centre; float w,d; };
    vector<Slab> slabs{};
    uint32_t columns=0;
    vector<uint8_t> finishes{};
    float story=0;
    vector<uint8_t> upper{}; // Same local grid, level one then level two, etc.
    // The studio exports 3 m tiles in building space. Stay inside the
    // occupied cell even when a single rotated room has multiple finishes.
    uint8_t finish(Vec p,float deck=0) const {
        if(!columns)return 0;
        const int rows=int(finishes.size()/columns);
        const auto v=p-centre;
        const int col=int(std::floor((v.x*s-v.z*c)/3.f+.5f*columns));
        const int row=int(std::floor((v.x*c+v.z*s)/3.f+.5f*rows));
        if(col<0 || col>=int(columns) || row<0 || row>=rows)return 0;
        const size_t tile=row*columns+col;
        if(deck<=.2f)return finishes[tile];
        if(story<=0 || upper.empty())return 0;
        const int level=int(std::round(deck/story));
        if(level<1 || size_t(level)>upper.size()/finishes.size())return 0;
        return upper[(level-1)*finishes.size()+tile];
    }
    bool contains(Vec p) const {
        auto inside=[&](Vec delta,float x,float z) {
            return std::abs(delta.x*s-delta.z*c)<=x && std::abs(delta.x*c+delta.z*s)<=z;
        };
        if(!inside(p-centre,w,d))return false;
        if(slabs.empty())return true;
        // A millimetre of tolerance at seams between rotated cells.
        for(const auto &r:slabs)
            if(inside(p-r.centre,r.w+.001f,r.d+.001f))return true;
        return false;
    }
};
struct Source {Vec pos;float height;uint8_t kind,seed;};
struct PoleBeam {Vec direction; bool yard;};
inline constexpr uint8_t trafficSignal=17;  // seed selects the Z direction of the lens
struct Fixture {Vec pos,facing;float height;};
struct Link {Vec at,to; const char *name; float reach;};
struct Prize {int site; Item item; int perTenThousand;};
struct Pane {
    Vec pos,normal;
    float sill,width,height; // sill in metres above the world datum
    Vec axis() const {return {normal.z,-normal.x};}
};
// A half-open ray crossing at the local Z. Bucket the short list of
// candidate edges once at load time, including the inset used by spawners.
// This keeps both concave rail ends out of the human and creature graphs.
struct Cordon {
    static constexpr int stride=16;
    static constexpr float margin=2.f;
    static constexpr int count=2*mapSize::half/stride;
    array<vector<Edge>,count> bands;
    static int band(float z) {
        return int(clamp((z+mapSize::half)/stride,0.f,float(count-1)));
    }
    void build(const vector<Edge> &edges) {
        for(auto &b:bands)b.clear();
        for(auto e:edges) {
            const int end=band(std::max(e.a.z,e.b.z)+margin);
            for(int i=band(std::min(e.a.z,e.b.z)-margin);i<=end;++i)
                bands[i].push_back(e);
        }
    }
    bool contains(Vec p,float extra,const vector<Edge> &outline) const {
        bool within=false;
        const auto &candidates=std::abs(extra)>margin ? outline : bands[band(p.z)];
        for(const auto &[a,b]:candidates) {
            Vec d=b-a;
            if(extra && p.x>=std::min(a.x,b.x)-std::abs(extra) && p.x<=std::max(a.x,b.x)+std::abs(extra)) {
                const float len=d.x*d.x+d.z*d.z;
                const float u=len?clamp(((p.x-a.x)*d.x+(p.z-a.z)*d.z)/len,0.f,1.f):0.f;
                const Vec delta=p-(a+d*u);
                if(delta.x*delta.x+delta.z*delta.z<extra*extra)return extra>0;
            }
            if((a.z>p.z)!=(b.z>p.z) && p.x<a.x+(p.z-a.z)*d.x/d.z)within=!within;
        }
        return within;
    }
};
// Read-only, eight-metre tiles of audible stems. No collision or sight
// queries use these samples. Both pointers refer to the baked layout.
struct Planting {
    const uint32_t *starts=nullptr, *roots=nullptr;
};
struct Layout {
    Planting planting;
    vector<Pane> panes;
    vector<Block> blocks,trunks,bushes;
    vector<Roof> cover;
    vector<Vec> aisles;
    vector<Room> rooms;
    vector<Door> doors;
    // Physical bank for the release districts. Includes both thresholds
    // of each secured suite after the ordinary operable gates.
    vector<Door> shutters;
    vector<Vec> spawns,approaches,homes,nests,rivals,visits;
    vector<Edge> watches; // station and street sightline in district coordinates
    vector<Exit> exits;
    vector<Light> lamps;
    vector<uint32_t> streetlights; // indices of pole-mounted fittings in lamps
    vector<PoleBeam> beams; // same order as streetlights, empty in older plans
    vector<Site> sites;
    vector<RouteSegment> pathSegments;
    array<Vec,6> crossings{};
    array<float,6> crossingWidths{};
    array<Vec,12> crossingPosts{};
    vector<Camera> cameras;
    vector<Station> views;
    vector<Edge> perimeter, routes;
    Cordon cordon;
    vector<Threshold> thresholds;
    vector<Stair> stairs;
    vector<Interior> interiors;
    vector<Vec> workplaces;
    vector<Source> sources;
    vector<Fixture> phones,mounts,pilots,breakers,lifts,drips,screens,receivers;
    vector<Link> links;
    vector<Prize> prizes;
};
Layout &mutableLayout(int area);
const Layout &layout(int area);
bool loadLiveLayout(int area, const string &path);
bool loadLiveLayout(int area, const vector<uint8_t> &data);
inline bool roof(Vec p,int area){
    for(const auto &b:layout(area).cover){
        Vec delta=p-b;
        if(std::abs(delta.x*b.s-delta.z*b.c)<b.w*.5f &&
           std::abs(delta.x*b.c+delta.z*b.s)<b.d*.5f) return true;
    }
    return false;
}
inline const Link *link(Vec p,int area){
    for(auto &l:layout(area).links)if(dist(p,l.at)<l.reach)return &l;
    return nullptr;
}
}
#define DC_TRIAL_LIST(k) \
    inline const auto &blocks=trial::layout(k).blocks, &trunks=trial::layout(k).trunks, \
                      &bushes=trial::layout(k).bushes; \
    inline const auto &rooms=trial::layout(k).rooms; \
    inline const auto &doors=trial::layout(k).doors; \
    inline const auto &spawns=trial::layout(k).spawns, &approaches=trial::layout(k).approaches, \
                      &homes=trial::layout(k).homes; \
    inline const auto &exits=trial::layout(k).exits; \
    inline const auto &lamps=trial::layout(k).lamps; \
    inline const auto &sites=trial::layout(k).sites; \
    inline const auto &pathSegments=trial::layout(k).pathSegments; \
    inline const auto &crossings=trial::layout(k).crossings; \
    inline const auto &crossingWidths=trial::layout(k).crossingWidths;
DC_TRIAL_LIST(0)
namespace silt { DC_TRIAL_LIST(1) }
namespace kestrel2 { DC_TRIAL_LIST(2) }
#ifdef DC_HIGHCROSS
namespace highcross { DC_TRIAL_LIST(3) }
#endif
#ifdef DC_BLACKPINE
namespace blackpine { DC_TRIAL_LIST(4) }
#endif
#undef DC_TRIAL_LIST
// The old roadside kiosk is a separate space in the short map only.
inline constexpr Block kioskArea={},canopy={},apron={};
inline constexpr Vec kioskOpenings[3]{};
