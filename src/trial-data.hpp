#pragma once
// Included inside dc after the native site and door types.
// The simulation, solo web build and survey use the same packed district.
namespace trial {
struct Roof : Vec {float w,d,s,c;};
struct Camera {Vec street, inside; float heading, facing; const char *place,*room;};
struct Station {Vec point; float yaw,pitch; const char *tag,*name;};
struct Edge {Vec a,b;};
struct Threshold {Vec at,out;float width;int gate;};
struct Fixture {Vec pos,facing;float height;};
struct Link {Vec at,to; const char *name; float reach;};
struct Prize {int site; Item item; int perTenThousand;};
struct Layout {
    vector<Block> blocks,trunks,bushes;
    vector<Roof> cover;
    vector<Vec> aisles;
    vector<Room> rooms;
    vector<Door> doors;
    vector<Vec> spawns,approaches,homes,nests,rivals,visits;
    vector<Exit> exits;
    vector<Light> lamps;
    vector<Site> sites;
    vector<RouteSegment> pathSegments;
    array<Vec,6> crossings{};
    array<float,6> crossingWidths{};
    array<Vec,12> crossingPosts{};
    vector<Camera> cameras;
    vector<Station> views;
    vector<Edge> perimeter, routes;
    vector<Threshold> thresholds;
    vector<Fixture> phones,mounts,pilots,breakers,lifts,drips,screens;
    vector<Link> links;
    vector<Prize> prizes;
};
const Layout &layout(int area);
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
#undef DC_TRIAL_LIST
// The old roadside kiosk is a separate space in the short map only.
inline constexpr Block kioskArea={},canopy={},apron={};
inline constexpr Vec kioskOpenings[3]{};
