#include "navigation.hpp"
#include "leap.hpp"
#include "rooms.hpp"
#include <cstdlib>
#ifdef DC_HIGHCROSS
#include <zlib.h>
#endif
#include <queue>
#include <stdexcept>

namespace dc::nav {
namespace {
constexpr float linkRange=10.f, padding=.388f, cornerOffset=.47f, broad=.56f;
// A furnished district can have more than 65,535 corners.
using NodeId=uint32_t;
constexpr NodeId none=UINT32_MAX;
float square(Vec a) {return a.x*a.x+a.z*a.z;}
float length(Vec a) {return std::sqrt(square(a));}
bool onMap(Vec a,WorldState bits) {return inDistrict(a,0,bits.district);}

// Segment vs. a box expanded by the walker's half-width. Check X, Z
// and the normal to the segment. This also catches a thin obstacle cut
// diagonally between two walk samples. Overhead lintels have no footprint.
struct Sweep {
    Vec mid,half,extent;
    float radius;
    Sweep(Vec a,Vec b,float r):mid((a+b)*.5f),half((b-a)*.5f),
        extent{std::abs(half.x),std::abs(half.z)},radius(r) {}
    bool touches(const Block &wall) const {
        const float x=mid.x-wall.x,w=radius+wall.w*.5f;
        if (std::abs(x)>=w+extent.x) return false;
        const float z=mid.z-wall.z,d=radius+wall.d*.5f;
        if (std::abs(z)>=d+extent.z) return false;
        return std::abs(x*half.z-z*half.x)<=w*extent.z+d*extent.x;
    }
    // Index stores every solid in all cells within a metre of its bounds.
    // Walk just the cells crossed by the centre line. A cell's first hit
    // can stop a visibility query, including on a long diagonal across town.
    template<class F> bool visit(WorldState bits,F stop) const {
        const auto &index=spatial(bits);
        const Vec a=mid-half,b=mid+half;
        int x=Index::at(a.x),z=Index::at(a.z);
        const int lastX=Index::at(b.x),lastZ=Index::at(b.z);
        const int sx=half.x<0?-1:1,sz=half.z<0?-1:1;
        for(;;) {
            for(auto wall:index.cells[x+z*Index::side].solid)
                if(wall->stopsWalk() && stop(*wall))return true;
            if(x==lastX && z==lastZ)return false;
            // Compare parameters at the next vertical and horizontal edge
            // without dividing by zero on an axis-aligned leg.
            constexpr int pitch=mapSize::half*2/Index::side;
            const float dx=((x+(sx>0))*pitch-mapSize::half-a.x)*sx;
            const float dz=((z+(sz>0))*pitch-mapSize::half-a.z)*sz;
            if(z==lastZ || (x!=lastX && dx*extent.z<dz*extent.x))x+=sx;
            else z+=sz;
        }
    }
    // A construction pass tests every outgoing chord against up to four
    // body widths. Visit the spatial index once for the widest case and
    // tighten the surviving band as each obstruction is encountered.
    int fit(WorldState bits,const array<float,4> &widths) {
        int band=3;
        radius=widths[band];
        visit(bits,[&](const Block &wall){
            while(touches(wall)){
                if(--band<0)return true;
                radius=widths[band];
            }
            return false;
        });
        return band;
    }
    bool fixed(WorldState bits) const {
        if(radius<=1) return visit(bits,[&](const Block &wall){return touches(wall);});
        bool hit=false;
        Vec reach=extent+Vec{radius,radius};
        spatial(bits).visitSolids(mid-reach,mid+reach,[&](const Block &wall){
            if (!hit && wall.stopsWalk() && touches(wall)) hit=true;
        });
        return hit;
    }
    // A link stores broad-phase candidates, never an unlock decision.
    // Share six buckets with the added shutters. The exact local bounds
    // below reject unrelated gates without enlarging every graph link.
    static uint16_t bucket(int i) {return uint16_t(1u<<(i%WorldState::gates));}
    bool gates(WorldState bits,uint16_t mask=0x3fff) const {
        const auto &doors=world(bits).barriers();
        for (int i=0;i<int(doors.size());i++) {
            if (!(mask&bucket(i)) || std::abs(doors[i].z-mid.z)>extent.z+radius+doors[i].shape().d*.5f) continue;
            if (gateContact(bits,i,doors[i],[&](const Block &leaf){return touches(leaf);})) return true;
        }
        return false;
    }
    uint16_t crossings(WorldState bits) const {
        uint16_t mask=0;
        const auto &doors=world(bits).barriers();
        for(int i=0;i<int(doors.size());i++) if (touches(doors[i].shape())) mask|=bucket(i);
        return mask;
    }
};

// Squared distance between a travel segment and a solid footprint. A
// rounded shoulder can turn a jamb diagonally without clipping the inside
// corner. Testing only the two endpoints misses a thin wall in mid-stride.
struct BodySweep : Sweep {
    Vec a,b,delta;
    float inverse;
    BodySweep(Vec start,Vec end,float r):Sweep(start,end,r),a(start),b(end),
        delta(end-start),inverse(1.f/std::max(1.e-12f,square(delta))) {}
    float projection(Vec p) const {
        const Vec d=p-a;
        return clamp((delta.x*d.x+delta.z*d.z)*inverse,0.f,1.f);
    }
    float gap2(const Block &wall) const {
        const float w=wall.w*.5f,d=wall.d*.5f;
        auto endpoint=[&](Vec p){
            return square({std::max(0.f,std::abs(p.x-wall.x)-w),std::max(0.f,std::abs(p.z-wall.z)-d)});
        };
        if(a.x==b.x && a.z==b.z)return endpoint(a);
        if(Sweep(a,b,0).touches(wall))return 0;
        float nearest=std::min(endpoint(a),endpoint(b));
        for(float x:{wall.x-w,wall.x+w})for(float z:{wall.z-d,wall.z+d}){
            const Vec corner{x,z};
            nearest=std::min(nearest,square(corner-a-delta*projection(corner)));
        }
        return nearest;
    }
    float underside(const Block &wall,WorldState bits) const {
        // Ground obstacles still block a pounce. Raised slabs and lintels
        // are measured from their own foundations, including on a slope.
        if(wall.y<=0 || wall.stair())return 0;
        const float ground=std::max({elevation(a,bits),elevation(b,bits),
                                    elevation(a+delta*projection(wall),bits)});
        return elevation(wall,bits)+wall.y-ground;
    }
    bool hits(const Block &wall,float height,WorldState bits) const {
        return touches(wall) && gap2(wall)<radius*radius && underside(wall,bits)<height;
    }
    bool doors(WorldState bits,float height) const {
#ifdef DC_FULL_DISTRICTS
        if(bits.liftTravel<44 && hits(bits.shutter(),height,bits))return true;
#endif
        const auto &bank=world(bits).barriers();
        for(int i=0;i<int(bank.size());++i) {
            if(!touches(bank[i].shape()))continue;
            if(gateContact(bits,i,bank[i],[&](const Block &leaf){return hits(leaf,height,bits);}))return true;
        }
        return false;
    }
};

// The creature graph has the same eight-byte links. One bit per build
// replaces the human clearance bands. The high bit means a moving leaf
// or lift can invalidate this link at runtime.
constexpr float creature=visitorBodies[0].radius;
constexpr int builds=int(std::size(hollowBodies)+std::size(visitorBodies))+2;
static_assert(builds<=15);
constexpr uint16_t dynamic=1u<<15, allBodies=(1u<<builds)-1;
constexpr Hull buildAt(int i) {
    if(i<4)return hollowBodies[i];
    if(i<4+visitorCount)return visitorBodies[i-4];
    return i==builds-2?choirBody:tideBody;
}
uint16_t bodyMask(Hull body) {
    for(int i=0;i<builds;i++) {
        const auto h=buildAt(i);
        if(h.radius==body.radius && h.height==body.height)return uint16_t(1u<<i);
    }
    return 0;
}
// Coarse connectivity can rule out a whole sealed block without touching
// A*. Each group overestimates reachability. The exact link mask has the
// final say (a short, wide body may pass where a tall, narrow one can't).
constexpr int group(float radius) {
    return radius>=2.1f?3:radius>=1.62f?2:radius>=1.f?1:0;
}
constexpr uint16_t groupMask(int band) {
    uint16_t mask=0;
    for(int i=0;i<builds;i++)if(group(buildAt(i).radius)==band)mask|=1u<<i;
    return mask;
}
constexpr array<uint16_t,4> groups{groupMask(0),groupMask(1),groupMask(2),groupMask(3)};
constexpr float widest() {
    float radius=0;
    for(int i=0;i<builds;i++)radius=std::max(radius,buildAt(i).radius);
    return radius;
}
uint16_t travelMask(Vec a,Vec b,WorldState bits) {
    const BodySweep leg(a,b,widest());
    const Vec reach=leg.extent+Vec{leg.radius,leg.radius};
    uint16_t fits=allBodies;
    spatial(bits).visitSolids(leg.mid-reach,leg.mid+reach,[&](const Block &wall) {
        if(!fits || !leg.touches(wall))return;
        const float gap=leg.gap2(wall);
        if(gap>=leg.radius*leg.radius)return;
        const float height=leg.underside(wall,bits);
        for(int i=0;i<builds;i++){
            const Hull h=buildAt(i);
            if(gap<h.radius*h.radius && height<h.height)fits&=~(1u<<i);
        }
    });
    if(!fits)return 0;
    for(const auto &door:world(bits).barriers())if(leg.touches(door.shape()))return fits|dynamic;
#ifdef DC_FULL_DISTRICTS
    if(leg.touches(bits.shutter()))return fits|dynamic;
#endif
    return fits;
}

// Fixed landmarks form a sparse visibility graph. Only the open width of
// a gate changes during a raid. All other links are checked once, at load.
// Four calibrated clearance bands fit in the two bits unused by the
// fourteen gate flags. Keep the graph at eight bytes per directed link.
static_assert(WorldState::gates==14);
struct Link {
    NodeId to;
    // Edges span at most 10 m in plan and follow the terrain. Round up
    // by <1 mm, keeping the straight-line heuristic a lower bound.
    uint16_t millimetres,flags;
    uint16_t gates() const { return flags&0x3fff; }
    float cost() const { return float(millimetres)*.001f; }
    int band() const { return flags>>14; }
};
static_assert(sizeof(Link)==8);
struct Node {Vec at;uint32_t start;array<uint8_t,4> component{};};
uint16_t walkLength(Vec a,Vec b,float dy){
    // One calculation for both the source and the packed graphs. Keep
    // millimetre rounding stable between native and browser arithmetic.
    const double x=double(a.x)-b.x,z=double(a.z)-b.z;
    const double m=std::sqrt(x*x+z*z+double(dy)*dy);
    return m>65. ? 0 : uint16_t(std::max(1.,std::ceil(m*1000.)));
}
struct Graph {
    const float clearance;
    const array<float,4> widths;
    vector<Node> nodes;
    vector<Link> links;
    std::array<vector<NodeId>,Index::side*Index::side> cells;
    template<class F> void near(Vec p,float r,F visit) const {
        for(int z=Index::at(p.z-r);z<=Index::at(p.z+r);++z)
            for(int x=Index::at(p.x-r);x<=Index::at(p.x+r);++x)
                for(NodeId id:cells[z*Index::side+x])
                    if (square(nodes[id].at-p)<=r*r) visit(id);
    }
    template<class Add> void horrorLandmarks(WorldState bits,Add add) const {
        const auto &map=world(bits);
        // Corners for a human are usually inside a Horror's shoulders.
        // Give each entrance a straight approach on both sides and cover
        // open streets with turns that can fit a full stride. Share these
        // landmarks across all builds instead of baking fifteen graphs.
        auto approach=[&](Vec at,Vec out,float width) {
            if(width<2*creature)return;
            add(at);
            for(float sign:{-1.f,1.f}) {
                add(at+out*(sign*1.48f),.24f);
                add(at+out*(sign*2.63f),.31f);
            }
        };
        for(const auto &d:map.doors)approach(d,d.crosswise?Vec{1,0}:Vec{0,1},d.width);
#ifdef DC_FULL_DISTRICTS
        const auto &layout=trial::layout(bits.district);
        for(const auto &d:layout.thresholds)approach(d.at,d.out,d.width);
        for(Vec p:layout.aisles)add(p,1.14f);
        for(Vec p:layout.nests)add(p,.5f);
#endif
        for(const auto &r:map.paths){add(r,1.7f);add({r.endX,r.endZ},1.7f);}
        for(Vec p:passages(bits))add(p,.41f);
        int east=int(mapSize::widthLimit(bits.district))-1,north=int(mapSize::depthLimit(bits.district))-1;
#ifdef DC_FULL_DISTRICTS
        if(layout.perimeter.size()==4){
            east=int(layout.perimeter[2].a.x);
            north=int(layout.perimeter[2].a.z);
        }
#endif
        for(int x=-east;x<=east;x+=3)
            for(int z=-north;z<=north;z+=3)add({float(x),float(z)},1.20f);
    }
    template<class Add> void humanLandmarks(WorldState bits,Add add) const {
        const auto &map=world(bits);
        // Keep the two sides distinct. Losing sight through a closing
        // threshold leaves a reachable point on the listener's side.
        for (const auto &p:map.doors)
            for (float s:{-1.f,1.f}) add(p+(p.crosswise?Vec{s*.89f,0}:Vec{0,s*.89f}));
        for (Vec p:passages(bits)) {
            add(p);
            for (float s:{-1.f,1.f}) add(p+(bits.district==mapSize::blackpine ? Vec{s*1.35f,0}:Vec{0,s*1.35f}));
        }
#ifdef DC_FULL_DISTRICTS
        const auto &layout=trial::layout(bits.district);
        for(const auto &lift:layout.lifts){
            add(lift.pos);
            add(lift.pos+lift.facing*2.25f);
            add(lift.pos+lift.facing*3.8f);
        }
        for(Vec p:layout.aisles)add(p,.29f);
        for(Vec p:layout.workplaces)add(p,.42f);
#endif
        for (Vec p:map.spawns) add(p);
        for (Vec p:map.approaches) add(p);
        for (Vec p:map.exits) add(p);
        for (Vec p:map.sites) add(p,.75f);
        auto corners=[&](const Block &b) {
            if (!b.stopsWalk()) return;
            for (float sx:{-1.f,1.f}) for (float sz:{-1.f,1.f}) {
                // A human waypoint 47 cm off the wall is inside a broad
                // shoulder. Preserve the far corner as well as a closer
                // alternative where two cabinets make an especially tight bend.
                if (clearance==broad) {
                    auto corner=[&](float offset){
                        return Vec{b.x+sx*(b.w*.5f+offset),b.z+sz*(b.d*.5f+offset)};
                    };
                    Vec far=corner(.966f);
                    // Do not build a row of invisible turns in a continuous
                    // wall. Probe either leg of the turn at the widest band
                    // that can actually reach this point.
                    auto turn=[&](Vec p,float r,float spacing) {
                        if(!blocked(p-Vec{sx*.145f,0},bits,r) &&
                           !blocked(p-Vec{0,sz*.145f},bits,r))add(p,spacing);
                    };
                    if(!blocked(far,bits,.88f))turn(far,.88f,.26f);
                    else {
                        turn(far,clearance,.26f);
                        turn(corner(.671f),clearance,.17f);
                    }
                    continue;
                }
                Vec p{b.x+sx*(b.w*.5f+cornerOffset),b.z+sz*(b.d*.5f+cornerOffset)};
                // A few service alleys have just 80 cm between the backs
                // of props. Retain a way out for someone pressed into one.
                if (blocked(p,bits,padding)) p=p-Vec{sx*.075f,sz*.075f};
                // Reject the interior corners of joined panels.
                if (blocked(p-Vec{sx*.17f,0},bits,padding) ||
                    blocked(p-Vec{0,sz*.17f},bits,padding)) continue;
                add(p);
            }
        };
        for (auto &b:map.blocks) corners(b);
        for (auto &b:map.trunks) corners(b);
        // Authored kerb, boardwalk and trail bends. Fill long, empty
        // stretches where there are no natural corners to turn around.
        for (auto &r:map.paths) {
            add(r,1.87f);add({r.endX,r.endZ},1.87f);
        }
        const int east=mapSize::full?int(mapSize::widthLimit(bits.district))-1:84,
                  north=mapSize::full?int(mapSize::depthLimit(bits.district))-1:84;
        for (int x=-east;x<=east;x+=6)
            for (int z=-north;z<=north;z+=6) add({float(x),float(z)},2.9f,mapSize::full);
#ifdef DC_FULL_DISTRICTS
        // A narrow walk between a pair of long walls or bridge rails can
        // fall entirely between grid lines. Only fill the gaps where an
        // existing corner on the same side cannot cover the next section.
        for(const auto &b:map.blocks) {
            const float span=std::max(b.w,b.d);
            if(!b.stopsWalk() || b.sheet==-1 || span<8.f)continue;
            const int sections=int(std::ceil(span/7.f));
            for(int n=1;n<sections;n++)for(float side:{-1.f,1.f}) {
                const float off=side*(.5f*std::min(b.w,b.d)+(clearance==broad?.966f:cornerOffset));
                const float along=span*(float(n)/sections-.5f);
                const Vec p=b+(b.d>b.w?Vec{off,along}:Vec{along,off});
                if(blocked(p,bits,clearance))continue;
                bool covered=false;
                near(p,3.45f,[&](NodeId i){
                    if(!covered&&!Sweep(p,nodes[i].at,clearance).fixed(bits))covered=true;
                });
                if(!covered)add(p);
            }
        }
#endif
    }
    explicit Graph(float radius):clearance(radius),
        widths(radius==broad?array<float,4>{broad,.59f,.71f,.88f}:array<float,4>{padding,.40f,.46f,.5f}) {}
    explicit Graph(WorldState bits,float radius=padding):Graph(radius) {
        bits.doors=0x3fff;
        bits.unlatched=7;
        vector<float> heights;
        auto add=[&](Vec p,float spacing=.12f,bool requireVisible=false) {
            if(!onMap(p,bits) || (clearance==creature?!fits(p,bits,body(Visitor::Operator)):blocked(p,bits,clearance)))return;
            bool close=false;
            // A corner on the far side of a wall cannot replace a grid
            // point in the lane. Skipping one leaves a 12 m gap between
            // neighbours, beyond the 10 m connection range.
            near(p,spacing,[&](NodeId i){
                if(!close && (!requireVisible || !Sweep(p,nodes[i].at,clearance).fixed(bits)))close=true;
            });
            if (close) return;
            if (nodes.size()>=none) {
#ifdef __cpp_exceptions
                throw std::length_error("District navigation graph");
#else
                // The web runtime has no exceptions. Never wrap a node ID.
                std::abort();
#endif
            }
            cells[Index::at(p.z)*Index::side+Index::at(p.x)].push_back(NodeId(nodes.size()));
            nodes.push_back({p,0});
            heights.push_back(elevation(p,bits));
        };
        if(clearance==creature)horrorLandmarks(bits,add);
        else humanLandmarks(bits,add);
        vector<vector<Link>> adjacent(nodes.size());
        auto connect=[&](NodeId i) {
            const Node &a=nodes[i];
            near(a.at,linkRange,[&](NodeId j) {
                if (j>=i) return;
                const Node &b=nodes[j];
                uint16_t mask;
                if(clearance==creature) {
                    mask=travelMask(a.at,b.at,bits);
                    if(!mask)return;
                } else {
                    Sweep leg(a.at,b.at,clearance);
                    const int band=leg.fit(bits,widths);
                    if(band<0)return;
                    mask=uint16_t(leg.crossings(bits)|(band<<14));
                }
                const float dy=heights[j]-heights[i];
                const auto mm=walkLength(a.at,b.at,dy);
                if(!mm)return;
                adjacent[i].push_back({j,mm,mask});
                adjacent[j].push_back({i,mm,mask});
            });
        };
        for(NodeId i=0;i<nodes.size();++i)connect(i);
#ifdef DC_FULL_DISTRICTS
        // A close pair of rotated display cases can clip both conventional
        // corner samples yet leave a full-width walk between them. Look for
        // a usable bend only in pockets without a link back to the street.
        // Every new segment goes through the normal swept-volume tests.
        if(clearance==padding && !nodes.empty()) {
            const NodeId fixed=NodeId(nodes.size());
            vector<uint8_t> marked(fixed);
            auto flood=[&](NodeId start,uint8_t tag){
                vector<NodeId> visit{start};
                marked[start]=tag;
                while(!visit.empty()){
                    auto i=visit.back(); visit.pop_back();
                    for(auto &e:adjacent[i])if(!marked[e.to]){
                        marked[e.to]=tag;visit.push_back(e.to);
                    }
                }
            };
            flood(0,1);
            for(NodeId i=0;i<fixed;i++)if(!marked[i]){
                flood(i,2);
                const Vec start=nodes[i].at;
                // Search locally. Sealed courtyards and remote floors can
                // legitimately remain separate from the street network.
                constexpr int half=40,side=2*half+1,root=half*(side+1);
                auto sample=[&](int t){
                    return start+Vec{(t%side-half)*.165f,(t/side-half)*.165f};
                };
                vector<int> parent(side*side,-1),queue{root};
                parent[root]=root;
                for(size_t step=0;step<queue.size();++step){
                    int t=queue[step];Vec p=sample(t);
                    bool exit=false;
                    near(p,2.55f,[&](NodeId j) {
                        if(!exit && j<fixed && marked[j]==1 && !Sweep(p,nodes[j].at,padding).fixed(bits))exit=true;
                    });
                    if(exit){
                        while(t!=root) {
                            add(sample(t),.012f);
                            int next=parent[t];
                            while(next!=root && !Sweep(sample(t),sample(parent[next]),padding).fixed(bits))
                                next=parent[next];
                            t=next;
                        }
                        break;
                    }
                    for(int q:{t+1,t-1,t+side,t-side}){
                        if(q<0 || q>=side*side || parent[q]>=0 || std::abs(q%side-t%side)>1)continue;
                        Vec to=sample(q);
                        if(!onMap(to,bits) || Sweep(p,to,padding).fixed(bits))continue;
                        parent[q]=t;queue.push_back(q);
                    }
                }
            }
            adjacent.resize(nodes.size());
            for(NodeId i=fixed;i<nodes.size();++i)connect(i);
        }
#endif
        // Floors, courtyards and narrow walks can be separate islands,
        // especially for larger actors. Tag each clearance independently.
        // Extra islands share the last tag; that only costs a search.
        // Moving gates and hazards stay out of this permanent partition.
        vector<NodeId> pending;
        for(int band=0;band<4;++band) {
            int count=0;
            for(NodeId start=0;start<nodes.size();++start) {
                if(nodes[start].component[band])continue;
                const uint8_t tag=uint8_t(std::min(++count,255));
                nodes[start].component[band]=tag;
                pending.push_back(start);
                while(!pending.empty()) {
                    const NodeId current=pending.back();pending.pop_back();
                    for(const auto &link:adjacent[current]) {
                        if(nodes[link.to].component[band])continue;
                        if(clearance==creature ? !(link.flags&groups[band]) : link.band()<band)continue;
                        nodes[link.to].component[band]=tag;
                        pending.push_back(link.to);
                    }
                }
            }
        }
        size_t edgeCount=0;
        for(const auto &list:adjacent)edgeCount+=list.size();
        links.reserve(edgeCount);
        for (size_t i=0;i<nodes.size();++i) {
            nodes[i].start=uint32_t(links.size());
            links.insert(links.end(),adjacent[i].begin(),adjacent[i].end());
        }
        nodes.shrink_to_fit();links.shrink_to_fit();
    }
    size_t bytes() const {
        size_t used=sizeof(Graph)+sizeof(Node)*nodes.capacity()+sizeof(Link)*links.capacity();
        for (auto &c:cells) used+=sizeof(NodeId)*c.capacity();
        return used;
    }
};
using Graphs=std::array<std::unique_ptr<Graph>,districtCount>;
Graphs creatureGraphs, broadGraphs, humanGraphs;
#ifdef DC_HIGHCROSS
#include "navigation-cache.hpp"
#endif
const Graph &cachedGraph(Graphs &cache,WorldState bits,float clearance) {
    auto &entry=cache[bits.district];
#ifdef DC_HIGHCROSS
    if(!entry && clearance!=broad && !routesFile::checked[bits.district]){
        routesFile::checked[bits.district]=true;
        const auto path=routesFile::directory+mapSize::slug(bits.district)+"-paths.bin.gz";
        routesFile::load(bits,path,humanGraphs,creatureGraphs);
    }
#endif
    if(!entry)entry=std::make_unique<Graph>(WorldState{0x3fff,bits.district},clearance);
    return *entry;
}
const Graph &horrorGraph(WorldState bits) {
    return cachedGraph(creatureGraphs,bits,creature);
}
const Graph &graph(WorldState bits,float radius=padding) {
    // Once the footprint extends beyond a human turn its wall corners
    // cannot be used. Start on the wide graph even for intermediate sizes.
    if(radius>cornerOffset)return cachedGraph(broadGraphs,bits,broad);
    return cachedGraph(humanGraphs,bits,padding);
}

// A long leg must not cut through a nest just because its two ends are
// outside. A runner starting within an avoidance radius can still leave.
struct Hazards {
    struct Circle {Vec at;float r;};
    array<Circle,firstScav-clients+1> data;
    int count=0;
#ifdef DC_FULL_DISTRICTS
    const trial::Interior *room=nullptr;
#endif
    Hazards(const Game *game,Vec from,float buffer,bool avoidNests) {
        if (!game) return;
        std::bitset<watchPosts> posts;
        float nest=avoidNests?std::min(11.f,game->nestDistance(from))-.035f:0;
        for (int id=clients;id<firstScav;++id) {
            const auto &b=game->bots[id];
            if (id<particleSlot && game->a[id].faction==2 && nest>0) data[count++]={b.home,nest};
            else if (buffer>0 && b.post>=0 && b.post<watchPosts && game->a[id].hp>0 && !posts[b.post]) {
                posts.set(b.post);
                const float r=std::min(buffer,length(from-b.station))-.16f;
                if (r>0) data[count++]={b.station,r};
            }
        }
    }
    bool crosses(Vec a,Vec b) const {
#ifdef DC_FULL_DISTRICTS
        if(room && (!room->contains(b) || !room->contains(a)))return true;
#endif
        Vec d=b-a;
        for (int i=0;i<count;++i) {
            const auto &c=data[i];
            Vec off=c.at-a;
            if (std::abs(off.x)>std::abs(d.x)+c.r || std::abs(off.z)>std::abs(d.z)+c.r) continue;
            float t=clamp((d.x*off.x+d.z*off.z)/std::max(1.e-8f,square(d)),0.f,1.f);
            if(square(off-d*t)<c.r*c.r)return true;
        }
        return false;
    }
};
} // namespace

bool horrorWalk(Vec a,Vec b,WorldState bits,Hull hull) {
    if(!onMap(a,bits) || !onMap(b,bits))return false;
#ifdef DC_FULL_DISTRICTS
    if(mapSize::remoteFloor(bits.district,a.x)!=mapSize::remoteFloor(bits.district,b.x))return false;
#endif
    const BodySweep leg(a,b,hull.radius);
    if(leg.doors(bits,hull.height))return false;
    const Vec reach=leg.extent+Vec{hull.radius,hull.radius};
    bool hit=false;
    spatial(bits).visitSolids(leg.mid-reach,leg.mid+reach,[&](const Block &wall){
        if(!hit && leg.hits(wall,hull.height,bits))hit=true;
    });
    return !hit;
}

#include "leap.inc"

Vec firstStride(Vec at,WorldState bits,Hull hull,int phase) {
    // A pocket between counters can fit a standing monster and still
    // leave it trapped. Require one clear lane on this side of the wall.
    const int room=acoustic::roomAt(at,bits);
    for(int i=0;i<16;++i) {
        const Vec end=at+front(((phase+7*i)&15)*pi/8)*2.f;
        if(acoustic::roomAt(end,bits)==room && horrorWalk(at,end,bits,hull))return end;
    }
    return at;
}

bool roamingStart(Vec at,WorldState bits,Hull hull) {
    return fits(at,bits,hull) && dist(at,firstStride(at,bits,hull))>1.f;
}

void moveHorror(Actor &v,Vec delta,WorldState bits) {
    const auto hull=body(v).lifted(v.jump);
    auto step=[&](Vec d) {
        if(!horrorWalk(v.pos,v.pos+d,bits,hull))return false;
        v.pos=v.pos+d;
        return true;
    };
    if(step(delta) || !delta.x || !delta.z)return;
    step({delta.x,0});
    step({0,delta.z});
}

float safeRise(const Actor &v,float requested,WorldState bits) {
    if(requested<=0)return 0;
    const auto hull=body(v);
    const BodySweep leg(v.pos,v.pos,hull.radius);
    const Vec reach{hull.radius,hull.radius};
    auto limit=[&](const Block &wall) {
        if(wall.y>0 && leg.touches(wall) && leg.gap2(wall)<hull.radius*hull.radius)
            requested=std::min(requested,leg.underside(wall,bits)-hull.height);
    };
    spatial(bits).visitSolids(v.pos-reach,v.pos+reach,limit);
#ifdef DC_FULL_DISTRICTS
    if(bits.liftTravel<44)limit(bits.shutter());
#endif
    return std::max(requested,0.f);
}

bool walkable(Vec a,Vec b,WorldState bits,float radius) {
    if (!onMap(a,bits) || !onMap(b,bits)) return false;
    const Sweep leg(a,b,radius);
#ifdef DC_FULL_DISTRICTS
    if(mapSize::remoteFloor(bits.district,a.x)!=mapSize::remoteFloor(bits.district,b.x))return false;
    const auto lift=bits.shutter();
    if(lift.y<1.88f && leg.touches(lift))return false;
#endif
    return !leg.fixed(bits) && !leg.gates(bits);
}

#ifdef DC_HIGHCROSS
void assets(const std::string &directory){routesFile::directory=directory;}
#ifndef DC_WEB
bool bake(const std::string &path,int district){
    WorldState bits(0x3fff,uint8_t(district));
    auto small=std::make_unique<Graph>(bits,padding);
    auto large=std::make_unique<Graph>(bits,creature);
    gzFile f=gzopen(path.c_str(),"wb6");
    if(!f)return false;
    const routesFile::MapHeader header{routesFile::format,bits.district,routesFile::geometry(bits)};
    const bool ok=gzwrite(f,&header,sizeof(header))==sizeof(header) &&
        routesFile::write(f,*small,bits) && routesFile::write(f,*large,bits);
    if(gzclose(f)!=Z_OK || !ok)return false;
    Graphs people,beasts;
    return routesFile::load(bits,path,people,beasts) &&
        routesFile::same(*small,*people[district]) && routesFile::same(*large,*beasts[district]);
}
#endif
#endif

void prepare(WorldState state) { (void)graph(state);(void)horrorGraph(state); }

Stats stats(WorldState bits,float radius) {
    auto &mesh=graph(bits,radius);
    return {mesh.nodes.size(),mesh.links.size()/2,mesh.bytes()};
}

static bool solve(Vec from,Vec goal,WorldState bits,vector<Vec> &out,const Hazards &avoidances,float radius=0,Hull hull={}) {
    out.clear();
    const bool beast=hull.height>0;
    if (!onMap(from,bits) || !onMap(goal,bits))return false;
    if (beast ? !fits(from,bits,hull) || !fits(goal,bits,hull) : blocked(from,bits) || blocked(goal,bits))return false;
    // Plan around a closing gate immediately, unless already crossing it.
    if (bits.moving())
        for (int i=0;i<WorldState::gates;i++)
            if (!open(bits,i) && bits.remaining(i) && !inside(from,world(bits).doors[i].shape(),beast?hull.radius:padding))
                bits.position(i,0);
    if (avoidances.crosses(goal,goal)) return false;
    // An agent can be pressed against a wall by the previous movement. It
    // still has to clear its full footprint on the way back to the graph.
    const float pad=radius>0 ? radius : blocked(from,bits,padding) || blocked(goal,bits,padding) ? .36f : padding;
    auto straight=[&](Vec a,Vec b) {
        return !avoidances.crosses(a,b) && (beast?horrorWalk(a,b,bits,hull):walkable(a,b,bits,pad));
    };
    if (straight(from,goal)) {out.push_back(goal);return true;}
    const Graph &mesh=beast?horrorGraph(bits):graph(bits,pad);
    int band=0;
    while(band<3 && mesh.widths[band+1]<=pad)++band;
    const bool measured=pad<=mesh.widths[band];
    const auto mask=beast?bodyMask(hull):0;
    if(beast)band=mask?group(hull.radius):0;

    // A small goal bias on cross-town journeys avoids expanding most of
    // both river banks before choosing a bridge. Keep exact A* in close
    // encounters. All paths still obey the same sweeps and exclusions.
    const float weight=mapSize::full && square(goal-from)>64*64 ? 1.08f : 1.f;
    struct Record {float cost=1e10f;NodeId parent=none;bool finish=false,closed=false,probed=false;};
    struct Step {
        float distance,estimate;
        NodeId id;
        bool operator<(const Step &other) const {
            if (estimate!=other.estimate) return estimate>other.estimate;
            if (distance!=other.distance) return distance<other.distance;
            return id>other.id;
        }
    };
    // Most pursuits visit a few dozen nodes out of tens of thousands.
    // Reset only the entries reached by the previous search on this thread.
    struct Scratch {
        vector<Record> table;
        vector<NodeId> dirty;
        void begin(size_t size){
            for(auto id:dirty)table[id]={};
            dirty.clear();
            if(table.size()<size)table.resize(size);
        }
        Record &operator[](NodeId id){
            Record &v=table[id];
            if(v.cost==1e10f && !v.finish && !v.probed)dirty.push_back(id);
            return v;
        }
    };
#ifdef __EMSCRIPTEN__
    static Scratch state;
#else
    static thread_local Scratch state;
#endif
    state.begin(mesh.nodes.size());
    std::priority_queue<Step> queue;
    std::bitset<256> finishes;
    mesh.near(goal,linkRange,[&](NodeId i){
        const auto &node=mesh.nodes[i];
        if(!straight(node.at,goal))return;
        finishes.set(node.component[band]);
        state[i].finish=true;
    });
    if (finishes.none()) return false;
    // The first dirty records are exactly the possible final corners.
    const size_t finishCount=state.dirty.size();
    mesh.near(from,linkRange,[&](NodeId i){
        if(!finishes.test(mesh.nodes[i].component[band]))return;
        const Vec p=mesh.nodes[i].at;
        if (!straight(from,p)) return;
        state[i].cost=length(p-from);
        queue.push({state[i].cost,state[i].cost+weight*length(p-goal),i});
    });
#ifdef DC_FULL_DISTRICTS
    const auto lift=bits.shutter();
#endif
    auto linkEnd=[&](NodeId i) {
        return size_t(i+1)<mesh.nodes.size() ? mesh.nodes[i+1].start : mesh.links.size();
    };
    auto nearLift=[&]([[maybe_unused]] Vec at) {
#ifdef DC_FULL_DISTRICTS
        return lift.y<1.88f && inside(at,lift,linkRange+pad);
#else
        return false;
#endif
    };
    auto passable=[&](Vec a,Vec b,const Link &link,[[maybe_unused]] bool byLift) {
        if(beast) {
            if(!mask) {
                if(!horrorWalk(a,b,bits,hull))return false;
            } else {
                if(!(link.flags&mask))return false;
                if((link.flags&dynamic) && BodySweep(a,b,pad).doors(bits,hull.height))return false;
            }
        } else if(measured) {
            if(mesh.widths[link.band()]<pad)return false;
#ifdef DC_FULL_DISTRICTS
            if(byLift && Sweep(a,b,pad).touches(lift))return false;
#endif
            if(link.gates() && Sweep(a,b,pad).gates(bits,link.gates()))return false;
        } else if(!walkable(a,b,bits,pad))return false;
        return !avoidances.crosses(a,b);
    };
    // A shutter, an occupied post or a particular Hollow's shoulders can
    // isolate the destination inside a larger static component. For a long
    // search, check a small region backwards from all possible finishes.
    // Only an exhausted, disconnected region proves the goal unreachable.
    auto isolated=[&] {
        array<NodeId,256> pending;
        if(finishCount>pending.size())return false;
        size_t count=finishCount;
        std::copy_n(state.dirty.begin(),count,pending.begin());
        for(size_t n=0;n<count;++n) {
            const auto i=pending[n];
            if(state.table[i].cost<1e10f)return false;
            const auto end=linkEnd(i);
            for(size_t k=mesh.nodes[i].start;k<end;++k) {
                // Graph inserts both directions with identical flags. Test
                // the incoming direction, including any dynamic exclusions.
                const auto &edge=mesh.links[k];
                const auto j=edge.to;
                const auto &r=state.table[j];
                if(r.finish || r.probed)continue;
                const Vec p=mesh.nodes[j].at;
                if(!passable(p,mesh.nodes[i].at,edge,nearLift(p)))continue;
                if(r.cost<1e10f || count==pending.size())return false;
                state[j].probed=true;
                pending[count++]=j;
            }
        }
        return true;
    };
    int expanded=0;
    while (!queue.empty()) {
        auto top=queue.top();queue.pop();
        const NodeId i=top.id;
        if (state.table[i].closed || top.distance>state.table[i].cost)continue;
        state.table[i].closed=true;
        if (state[i].finish) {
            // Pull the route taut in reverse, retaining only corners that
            // cannot be skipped with the same clearance and hazard rules.
            out.push_back(goal);
            Vec last=mesh.nodes[i].at;
            for (NodeId n=state[i].parent;n!=none;n=state[n].parent) {
                const Vec p=mesh.nodes[n].at;
                if (!straight(p,out.back())) out.push_back(last);
                last=p;
            }
            if (!straight(from,out.back())) out.push_back(last);
            return true;
        }
        if(mapSize::full && ++expanded==512 && isolated())return false;
        const auto end=linkEnd(i);
        const bool byLift=nearLift(mesh.nodes[i].at);
        for (size_t k=mesh.nodes[i].start;k<end;++k) {
            const auto &link=mesh.links[k];
            const float next=top.distance+link.cost();
            Record &to=state.table[link.to];
            if (to.closed || next>=to.cost) continue;
            Vec p=mesh.nodes[link.to].at;
            if(!passable(mesh.nodes[i].at,p,link,byLift))continue;
            if(to.cost==1e10f && !to.finish && !to.probed)state.dirty.push_back(link.to);
            to.cost=next;
            to.parent=i;
            queue.push({next,next+weight*length(p-goal),link.to});
        }
    }
    return false;
}
// Wide bodies have little spare room around corners. Skip a corner
// only once the whole next leg fits, even within the arrival tolerance.
Vec nextCorner(Vec from,WorldState bits,float radius,vector<Vec> &path) {
    while (path.size()>1 && dist(from,path.back())<.18f &&
           walkable(from,path[path.size()-2],bits,radius)) path.pop_back();
    if(path.size()==1 && dist(from,path.back())<.008f)path.clear();
    return path.empty()?from:path.back();
}
Vec nextCorner(Vec here,WorldState bits,Hull hull,vector<Vec> &path) {
    while(path.size()>1 && dist(here,path.back())<.18f &&
          horrorWalk(here,path[path.size()-2],bits,hull))path.pop_back();
    if(path.size()==1 && dist(here,path.back())<.008f)path.clear();
    return path.empty()?here:path.back();
}

bool horrorPath(Vec from,Vec goal,WorldState bits,Hull hull,vector<Vec> &out) {
    return solve(from,goal,bits,out,Hazards(nullptr,from,0,false),hull.radius,hull);
}

// A player's last position can be inside a cupboard-sized alcove. Route
// to the actual evidence when possible, otherwise approach a real opening
// on the accessible side. Never substitute the player's current position.
static bool approach(Vec here,Vec goal,WorldState bits,Hull hull,const Hazards &avoid,vector<Vec> &out) {
    auto attempt=[&](Vec target){return solve(here,target,bits,out,avoid,hull.radius,hull);};
    const int dest=acoustic::roomAt(goal,bits);
    const bool entering=dest>=0 && acoustic::roomAt(here,bits)!=dest;
    Vec edge{};
    float best=1.e12f;
    bool entrance=false;
    auto consider=[&](Vec at,Vec outward,float width) {
        if(width>=2*hull.radius && fits(at,bits,hull))entrance=true;
        const Vec tangent{-outward.z,outward.x};
        for(float shift:{0.f,.65f,-.65f}) {
            const Vec point=at+outward*(hull.radius+.34f)+tangent*shift;
            float score=dist(here,point)+.47f*dist(point,goal);
            if(score<best && fits(point,bits,hull) && !avoid.crosses(point,point)){
                edge=point;
                best=score;
            }
        }
    };
    if(entering) {
#ifdef DC_FULL_DISTRICTS
        const auto &layout=trial::layout(bits.district);
        const auto &room=layout.interiors[dest];
        for(int i=room.first;i<room.first+room.doors;i++) {
            const auto &d=layout.thresholds[i];
            consider(d.at,d.out,d.width);
        }
#else
        for(const auto &door:world(bits).doors)if(door.room==dest) {
            const Vec d=door-world(bits).rooms[dest];
            consider(door,door.crosswise?Vec{std::copysign(1.f,d.x),0}:Vec{0,std::copysign(1.f,d.z)},door.width);
        }
#endif
    }
    if(!entering || entrance) {
        if(fits(goal,bits,hull)) {
            if(attempt(goal))return true;
        } else {
            const float az=std::atan2(here.x-goal.x,goal.z-here.z);
            int tries=0;
            for(int i=0;i<33 && tries<3;i++) {
                const int n=i%11;
                Vec spot=goal+front(az+(n%2?-1.f:1.f)*((n+1)/2)*.58f)*(.33f+hull.radius*(.55f+.55f*(i/11)));
                if(!fits(spot,bits,hull) || (!blocked(goal,bits) && !clear(spot,goal,bits)))continue;
                ++tries;
                if(attempt(spot))return true;
            }
        }
    }
    return best<1.e12f && attempt(edge);
}

bool approach(Vec here,Vec goal,WorldState bits,Hull hull,vector<Vec> &out) {
    out.clear();
    return approach(here,goal,bits,hull,Hazards(nullptr,here,0,false),out);
}

Vec stalk(Game &g,int id) {
    auto &b=g.bots[id];
    auto &r=b.route;
    const auto &v=g.a[id];
    const auto hull=body(v);
    const Vec here=v.pos;
    const auto bits=g.bits;
    const bool hunt=g.huntingRaiders(id) || g.time<b.clashUntil || b.investigating();
    const Hazards posts(hunt?nullptr:&g,here,v.named()?5.6f:7.f,false);
    if(!posts.crosses(here,b.goal) && horrorWalk(here,b.goal,bits,hull)) {
        r.corners.clear();r.retry=0;
        return b.goal;
    }
    // A gate may move across a planned leg after a reversal. Do not keep
    // steering into it or cut the inside of the turn on the next frame.
    if(r.doors!=bits.doors || g.time-r.last>2 ||
       (!r.corners.empty() && !horrorWalk(here,r.corners.back(),bits,hull))) {
        r.retry=0;r.corners.clear();
    }
    r.last=g.time;
    if(g.time>=r.retry && (r.corners.empty() || dist(r.goal,b.goal)>.84f)) {
        r.goal=b.goal;r.doors=bits.doors;r.corners.clear();
        const bool found=approach(here,b.goal,bits,hull,posts,r.corners);
        if(!found && !b.alert && !hunt && !v.named())b.goal=here;
        r.retry=g.time+(bits.moving()?5:found && dist(r.corners.front(),here)>.12f?9:32+id%7);
    }
    return nextCorner(here,bits,hull,r.corners);
}
bool broadPath(Vec from,Vec goal,WorldState bits,float radius,vector<Vec> &out) {
    return solve(from,goal,bits,out,Hazards(nullptr,from,0,false),radius);
}
#ifdef DC_FULL_DISTRICTS
bool floorPath(Vec from,Vec goal,WorldState bits,vector<Vec> &out,const trial::Interior &room) {
    Hazards bounds(nullptr,from,0,false);
    bounds.room=&room;
    return solve(from,goal,bits,out,bounds);
}
#endif
bool path(Vec from,Vec goal,WorldState bits,vector<Vec> &out,const Game *avoid,float postMargin,bool avoidNests) {
    return solve(from,goal,bits,out,Hazards(avoid,from,postMargin,avoidNests));
}
bool interrupted(Vec from,const vector<Vec> &route,WorldState bits,uint16_t &known) {
    const uint16_t shutting=known & ~bits.doors;
    known=bits.doors;
    if (!shutting) return false;
    // An unrelated gate across town doesn't invalidate every patrol.
    for(auto p=route.rbegin();p!=route.rend();++p) {
        if (Sweep(from,*p,.36f).crossings(bits)&shutting) return true;
        from=*p;
    }
    return false;
}

namespace {
// Find the first actual body contact on a proposed straight leg, including
// the thin slices used to represent an oblique fence. The route solver's
// normal edges remain strictly walkable.
float contactDistance(Vec from,Vec to,WorldState bits) {
    const Ray segment{from,to,0,0};
    float first=1;
    Sweep(from,to,.36f).visit(bits,[&](const Block &solid){
        Block b=solid;
        b.w+=.72f;b.d+=.72f;b.y=0;
        float lo,hi;
        if(segment.intersect(b,lo,hi))first=std::min(first,lo);
        return false;
    });
    return first*dist(from,to);
}

// A wide object needs a second, checked route off the top. Run the same
// support and gravity code used by a player before committing a bot to it.
bool through(const Game &g,int id,Vec start,Vec to,float speed,Vault &v,Vec &end,int &ticks) {
    const Vec delta=to-start;
    const float gap=delta.len();
    if(gap<1.05f)return false;
    Actor a=g.a[id];
    Player p{};
    p.health=g.bots[id].injury;
    a.pos=start;a.pose=0;
    v=planVault(a,p,delta*(1/gap),speed,g.bits);
    if(!v.active() || v.distance>gap+.10f)return false;
    ticks=v.duration();
    end=start+v.dir*v.distance;
    if(reserved(g,id,end))return false;
    if(v.climb()) {
        a.pos=end;
        a.deck=v.endY-elevation(end,g.bits);
        a.onCover=true;
        const Vec step=v.dir*(speed*tick);
        const int limit=std::min(225,int(4.35f/(speed*tick)));
        for(int n=0;n<limit && (a.onCover || a.jump);++n) {
            Vec d=step,vel{};
            traverse(a,p,{},d,vel,g.bits);
            ++ticks;
            if(dist(a.pos,end+step*(n+1))>.04f || a.floor(g.bits)+a.jump>v.endY+.085f)return false;
        }
        end=a.pos;
        if(a.onCover || a.jump || a.deck || dist(start,end)>gap+.10f ||
           v.endY-a.floor(g.bits)>1.49f || reserved(g,id,end))return false;
    }
    // A closing leaf must not take a landing away from a committed squad.
    const Sweep lane(start,end,.39f);
    if(lane.crossings(g.bits))return false;
#ifdef DC_FULL_DISTRICTS
    if(lane.touches(g.bits.shutter()))return false;
#endif
    return !blocked(end,g.bits) && walkable(end,to,g.bits);
}
} // namespace

bool shortcut(Game &g,int id,vector<Vec> &path,Vec goal,float pace,Intent intent) {
    if(id<clients || id>=actors)return false;
    auto &a=g.a[id];
    auto &b=g.bots[id];
    auto &c=b.crossing;
    if((a.faction!=1 && a.faction!=scavFaction) || a.hp<=0 ||
       a.deck || a.jump || a.fall.active() || a.vault.active() || b.usingCover() ||
       b.dazed>g.time || b.trapped>g.time || b.magAt>=0 || g.held(id))return false;
    const bool attack=intent==Intent::Attack,quiet=intent==Intent::Quiet;
    const bool direct=attack || path.empty();
    const float speed=pace*b.injury.pace();
    if(speed<.55f)return false;
    const Vec here=a.pos;
    auto index=[&]() {
        for(int j=int(path.size())-1;j>=0;--j)if(square(path[j]-c.via)<.001f)return j;
        return -1;
    };
    if(c.until<=g.time || dist(c.goal,goal)>.48f || (direct ? dist(c.via,goal)>.48f:index()<0)) {
        c.until=0;
        if(g.time<c.probe || (!direct && path.size()<2))return false;
        c.probe=g.time+10+id%6;
        const float margin=quiet && a.faction==scavFaction ? 14.f:0.f;
        const Hazards hazards(attack || intent==Intent::Hurry?nullptr:&g,here,margin,true);
        // Compare the actual time of the move with the walk around it.
        // A quiet looter needs a bigger saving than a fleeing patrol.
        float best=quiet?1.55f:intent==Intent::Travel?.61f:.14f;
        auto tryLeg=[&](Vec to,float walking) {
            const float straight=dist(here,to);
            if(straight<1.2f || straight>21.f || walking-straight<best*speed ||
               hazards.crosses(here,to) || blocked(to,g.bits))return;
            const float hit=contactDistance(here,to,g.bits);
            if(hit>7.f || hit>straight-.91f)return;
            const Vec start=here+(to-here)*(std::max(0.f,hit-.43f)/straight);
            if(!walkable(here,start,g.bits))return;
            Vault v;
            Vec landing;
            int ticks;
            if(!through(g,id,start,to,speed,v,landing,ticks))return;
            if(attack && (dist(landing,to)<3.65f || dist(here,start)>2.7f))return;
            const float gain=(walking-dist(here,start)-dist(landing,to))/speed-ticks*tick;
            if(gain<=best)return;
            best=gain;
            c.launch=start;c.via=to;c.goal=goal;
            c.until=g.time+35+int(dist(here,start)/(speed*tick));
        };
        if(direct)tryLeg(goal,99.f);
        else {
            Vec last=here;
            float length=0;
            for(int j=int(path.size())-1;j>=0 && int(path.size())-j<=6 && length<34.f;--j) {
                length+=dist(last,path[j]);
                if(j+1<int(path.size()))tryLeg(path[j],length);
                last=path[j];
            }
        }
        if(!c.until)return false;
    }
    const Vec approach=c.launch-here;
    const float step=approach.len();
    const Vec aim=c.via-here;
    a.yaw+=clamp(std::remainder(std::atan2(aim.x,-aim.z)-a.yaw,2*pi),-8.f*tick,8.f*tick);
    if(step>.055f) {
        if(!walkable(here,c.launch,g.bits)){c.until=0;return false;}
        g.walkNpc(id,approach*(std::min(step,pace*tick)/step));
        const float moved=dist(here,a.pos);
        if(moved<.0001f){c.until=0;return false;}
        a.speed=moved/tick;
        b.walk+=moved;
        if(b.walk>1.22f) {
            b.walk=0;
            g.emit(Sound::Step,id,a.pos,quiet?.41f:speed>3?.99f:.71f,
                   a.faction==scavFaction?g.scavs[id-firstScav].gear.weight():14.f);
        }
        return true;
    }
    if(std::abs(std::remainder(std::atan2(aim.x,-aim.z)-a.yaw,2*pi))>.36f) {
        a.speed=0;
        return true;
    }
    // A new obstacle, injury, order or squadmate may have changed the
    // choice on approach. Consume skipped corners only after revalidation.
    Vault v;
    int ticks;
    c.until=0;
    if(!through(g,id,here,c.via,speed,v,c.exit,ticks) || (attack && dist(c.exit,goal)<3.65f)) {
        c.probe=g.time+18;
        return false;
    }
    if(attack)b.standDown();
    else if(!direct)path.resize(index()+1);
    if(b.fleeing())b.escape.end+=ticks;
    c.moving=true;c.pace=speed;c.vertical=0;
    a.braced=false;a.pose=0;a.lean=a.duck=0;
    a.look&=~(listeningWalk|scavSearch);
    a.vault=v;
    g.crossCover(id);
    return true;
}

Vec steer(Game &g,int id) {
    if(g.a[id].faction==2)return stalk(g,id);
    auto &b=g.bots[id];
    const auto &v=g.a[id];
    auto &r=b.route;
    const Vec here=v.pos;
    const auto bits=g.bits;
    // Don't read the target here. A last sighting, sound or scheduled patrol
    // supplies b.goal. After losing contact this point stays put.
    const float moved=square(r.goal-b.goal);
    const bool changed=moved>.56f*.56f || (moved>.01f && square(here-r.goal)<1.f);
    const bool stopped=g.time==r.last+1 && g.time!=r.yielded+1 && square(here-r.previous)<1.e-9f && !r.corners.empty() &&
                       dist(here,r.corners.back())>.7f;
    r.previous=here;
    // Only a gate that blocked this goal can wake a waiting actor. Base
    // that decision on body clearance, including on a partial reversal.
    if (r.waiting & bits.doors)
        for (int i=0;i<WorldState::gates;i++)
            if ((r.waiting&(1<<i)) && open(bits,i) && !blocked(world(bits).doors[i],bits,padding)) {
                r.corners.clear();
                r.retry=0;
                break;
            }
    const bool closed=interrupted(here,r.corners,bits,r.doors);
    if (changed || closed || stopped || g.time-r.last>2) {
        r.corners.clear();
        r.retry=0;
    }
    r.last=g.time;
    while (r.corners.size()>1 && dist(here,r.corners.back())<.026f) r.corners.pop_back();
    if (r.corners.empty()) {
        if (g.time<r.retry) return here;
        r.goal=b.goal;
        r.waiting=0;
        Vec to=b.goal;
        // Noise often originates in a wall, closed leaf, or cabinet. Stop
        // on the near side without moving the evidence or opening the door.
        if (blocked(to,bits)) {
            r.waiting=Sweep(to,to,padding).crossings(bits);
            const float yaw=std::atan2(here.x-to.x,to.z-here.z);
            for(int k=0;k<24;k++) {
                const float angle=yaw+(k%2?-1.f:1.f)*float((k%8+1)/2)*pi*.25f;
                const Vec target=b.goal+front(angle)*(.69f+.43f*(k/8));
                if (!blocked(target,bits,padding)) {to=target;break;}
            }
        }
        const bool free=b.investigating() || g.huntingRaiders(id) || g.time<b.clashUntil;
        bool ok=path(here,to,bits,r.corners,free?nullptr:&g);
        if (!ok && !free && b.alert) ok=path(here,to,bits,r.corners);
        if (!ok) {
            // With both exits shut a pursuer walks to a real threshold.
            // The normal breach delay, sound and chance to escape still apply.
            const int src=room(here,bits),dest=room(to,bits);
            if (b.alert && src!=dest && (src>=0 || dest>=0)) {
                const int first=2*(src>=0?src:dest);
                for(int j:{first,first+1}) if(blocked(world(bits).doors[j],bits,padding)) r.waiting|=1u<<j;
                const auto &doors=world(bits).doors;
                const int near=dist(here,doors[first])<dist(here,doors[first+1]) ? first:first+1;
                for (int j:{near,near^1}) {
                    if (open(bits,j)) continue;
                    const float side=(j&1?1.f:-1.f)*(src>=0?-1.f:1.f);
                    if (path(here,doors[j]+Vec{0,.96f*side},bits,r.corners)) break;
                }
            }
            if (r.corners.empty()) {
                r.retry=g.time+(bits.moving()?5:26)+id%6;
                return here;
            }
        }
    }
    return r.corners.back();
}

// Only nearby, visible allies matter here. Route planning stays independent
// of moving bodies. Pass on the right in a head-on encounter. Give a walker
// already crossing a narrow threshold enough space to clear the opening.
Vec pass(Game &g,int id,Vec step) {
    const auto &v=g.a[id];
    auto &b=g.bots[id];
    const float gap=v.faction==2 ? 1.02f : .74f;
    const float lead=.37f;
    const float reach=gap+lead;
    array<Vec,firstScav-clients> near;
    array<int,firstScav-clients> ids;
    int count=0;
    for (int j=clients;j<firstScav;j++) {
        const auto &q=g.a[j];
        if (j==id || q.faction!=v.faction || q.hp<=0) continue;
        const Vec d=q.pos-v.pos;
        if (square(d)<reach*reach && walkable(v.pos,q.pos,g.bits,.05f)) {
            ids[count]=j;
            near[count++]=d;
        }
    }
    if (!count) return step;
    const float distance=length(step);
    if (distance<.00001f) return step;
    auto &r=b.route;
    auto &waypoints=r.last==g.time ? r.corners : b.approach;
    const float aheadDist=waypoints.empty() ? lead : std::min(lead,dist(v.pos,waypoints.back()));
    auto conflict=[&](Vec forward) {
        for (int j=0;j<count;++j) {
            const Vec d=near[j];
            float projection=forward.x*d.x+forward.z*d.z;
            if (projection<=.0001f) continue;
            if (square(d-forward*std::min(aheadDist,projection))<gap*gap) return j;
        }
        return -1;
    };
    const Vec ahead=step*(1/distance);
    const int j=conflict(ahead);
    if (j<0) return step;
    const int other=ids[j];
    if (r.passing<g.time-3) r.since=g.time;
    r.passing=g.time;
    // A stationary sentry may be standing on a mandatory corner. Price
    // a single local obstruction into a fresh route, leaving the shared
    // graph untouched. Keep all existing exclusions on the replacement.
    const bool holding=g.a[other].speed<.1f && g.bots[other].route.passing<g.time-3;
    if (g.time-r.since>(holding?14:id>other?45:92) &&
        !waypoints.empty() && g.time>=r.bypassAt && g.time>=b.evadeUntil) {
        const Vec centre=g.a[other].pos, goal=waypoints.front();
        if (square(centre-goal)>reach*reach) {
            r.bypassAt=g.time+51+id;
            const bool free=b.investigating() || g.huntingRaiders(id) || g.time<b.clashUntil || b.order==Bot::Order::Creep;
            Hazards avoid(free?nullptr:&g,v.pos,v.faction==2 ? 7.f:0.f,v.faction!=2);
            avoid.data[avoid.count++]={centre,clamp(dist(v.pos,centre)-.015f,.01f,gap+.21f)};
            vector<Vec> detour;
            const Hull hull=v.faction==2?body(v):Hull{};
            if (solve(v.pos,goal,g.bits,detour,avoid,hull.radius,hull)) {
                waypoints.swap(detour);
                r.yielded=g.time;
                return {};
            }
        }
    }
    // Stop behind the first listener rather than orbiting a sound forever.
    if (!(b.alert && b.target<0 && g.time>=b.evadeUntil && dist(v.pos,b.goal)<gap+1.f)) {
        // Walk a tangent around the closest body. With a shared heading
        // this favours the side we are already on, preventing left-right
        // oscillation at a tight corner.
        const float d=length(near[j]);
        const Vec axis=d>.001f ? near[j]*(1/d) : ahead;
        const Vec side{-axis.z,axis.x};
        const float s=std::min(1.f,(gap+.025f)/std::max(d,.001f));
        const float c=std::sqrt(1-s*s);
        const float sign=(side.x*ahead.x+side.z*ahead.z)<-.075f?-1.f:1.f;
        for (float turn:{sign,-sign}) {
            const Vec dir=axis*c+side*(s*turn);
            auto fitsStep=[&](Vec p,Vec q) {
                return v.faction==2?horrorWalk(p,q,g.bits,body(v)):walkable(p,q,g.bits);
            };
            if (conflict(dir)>=0 || !fitsStep(v.pos,v.pos+dir*lead)) continue;
            if (!waypoints.empty() && !fitsStep(v.pos+dir*distance,waypoints.back())) continue;
            return dir*distance;
        }
    }
    b.route.yielded=g.time;
    return {};
}
void reset(int area) {
    if(unsigned(area)>=districtCount)return;
#ifdef DC_HIGHCROSS
    // Live authoring replaces the geometry in place.
    routesFile::checked[area]=true;
#endif
    for(auto *pool:{&humanGraphs,&broadGraphs,&creatureGraphs})(*pool)[area].reset();
}
} // namespace dc::nav
