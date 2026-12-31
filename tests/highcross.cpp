// Field tests cover every door, landing, item and road sample in all
// districts. These are the Highcross sections that a generic tour can
// miss by going round the block, and positions outside the older maps.
#include "navigation.hpp"
#include "net.hpp"
#include "puddles.hpp"
#include "../tools/districts/field-journeys.hpp"

#include <algorithm>
#include <bitset>
#include <cstdio>
#include <fstream>
#include <stdexcept>

using namespace dc;
namespace {
#define VERIFY(x) do { if (!(x)) throw std::runtime_error(std::to_string(__LINE__)+" " #x); } while (0)
constexpr int area=mapSize::highcross;
static_assert(area==3 && area<districtCount);
const WorldState state{0,area,1991};

void programme() {
    const auto &m=trial::layout(area);
    VERIFY(m.interiors.size()==105 && m.spawns.size()==24 && m.exits.size()==4);
    // Each visitor gets one of five haunts in its own strip of the city.
    // Collapsing to the small district grid leaves the outer streets quiet.
    VERIFY(m.visits.size()==15);
    for(int strip=0;strip<3;++strip) {
        const auto first=m.visits.begin()+strip*5;
        VERIFY(std::any_of(first,first+5,[](Vec p){return p.z < -240;}));
        VERIFY(std::any_of(first,first+5,[](Vec p){return p.z > 150;}));
        for(int i=0;i<5;++i) {
            const Vec p=first[i];
            VERIFY(!blocked(p,state,.86f));
            VERIFY((strip==0 && p.x < -90) || (strip==1 && std::abs(p.x)<40) ||
                   (strip==2 && p.x > 90));
            for(Vec spawn:m.spawns)VERIFY(dist(p,spawn)>=50);
        }
    }
    int floors=0;
    for(const auto &b:m.interiors) {
        VERIFY(!b.finishes.empty() && b.upper.size()%b.finishes.size()==0);
        floors+=1+int(b.upper.size()/b.finishes.size());
    }
    VERIFY(floors==170 && m.stairs.size()==50 && m.thresholds.size()>=270);
    VERIFY(m.cameras.size()==12);
    VERIFY(m.cameras[0].street.x<m.cameras[0].inside.x);
    VERIFY(m.cameras[1].street.x>m.cameras[1].inside.x);
    // One working fluorescent under the Public Records canopy.
    VERIFY(std::count_if(m.lamps.begin(),m.lamps.end(),[](const auto &l){
        return dist(l,{-20.544f,-100.5f})<.1f && l.tint==2;
    })==1);
#ifdef DC_DISTRICT_TRIAL
    VERIFY(m.views.size()>=47);
    VERIFY(std::count_if(m.views.begin(),m.views.end(),[](auto &v){return v.deck>0;})>=9);
    // A flat ground test would accept positions in the void over a yard.
    VERIFY(!standingRoom({0,-102},3.84f,state));
    for(const auto &v:m.views)VERIFY(standingRoom(v.point,v.deck,WorldState{0x3fff,area,1991}));
#endif
    VERIFY(std::count_if(m.sources.begin(),m.sources.end(),
        [](const auto &s){return s.kind==trial::trafficSignal;})==48);
    for(Vec p : {Vec{-160.41f,-273.25f},Vec{0,-102},Vec{0,10},Vec{142,18}}) {
        VERIFY(!blocked(p,state) && underCanopy(p,state));
        VERIFY(rainfall::surface(p,state,900)==Road);
    }
    VERIFY(!sheltered({0,75},state));
    VERIFY(!sheltered({142,-25},state) && !sheltered({142,62},state));
    // Across the avenue the viaduct is at a skew, not a square roof.
    VERIFY(underCanopy({-250,47.5f},state));
    VERIFY(underCanopy({250,-27.5f},state));
}

// The side lanes pass the grilles, the centre lane passes both way-out
// signs. Test the moving player in both directions through both portals.
void subway() {
    for(float x : {139.f,142.f,145.f})for(float dir : {-1.f,1.f}) {
        Actor a{};
        a.hp=maxHealth;
        const Vec start{x,18-dir*44};
        a.pos=start;
        VERIFY(nav::walkable(start,{x,18+dir*44},state));
        for(int step=1;step<=880;++step) {
            Vec delta{0,.1f*dir};
            walkPlayer(a,delta,state);
            const Vec target{x,start.z+dir*.1f*step};
            const float ramp=clamp((40-std::abs(target.z-18))/12.f,0.f,1.f);
            VERIFY(dist(a.pos,target)<.003f && std::abs(a.floor(state)+2.75f*ramp)<.004f);
            VERIFY(ground(a.pos,state)==Road);
        }
    }
}

// Sweep from outside the sill onto the floor with the shutter raised.
// Width alone misses the lintel, door return and furniture on the inside.
void clearance(std::ostream *out) {
    WorldState open{0x3fff,area,1991};
    open.unlatched=7;
    int count=0,small=0,large=0;
    for(const auto &d:trial::layout(area).thresholds) {
        const Vec a=d.at+d.out*1.36f,b=d.at-d.out*1.36f;
        const auto fits=[&](nav::Hull body){return nav::horrorWalk(a,b,open,body);};
        VERIFY(nav::walkable(a,b,open));
        const bool operatorFits=fits(nav::body(Visitor::Operator));
        const bool collectorFits=fits(nav::body(Visitor::Collector));
        VERIFY(!collectorFits || operatorFits);
        for(const auto &h:nav::hollowBodies)VERIFY(!fits(h));
        for(int i=0;i<visitorCount;++i)
            if(Visitor(i)!=Visitor::Operator && Visitor(i)!=Visitor::Collector)
                VERIFY(!fits(nav::visitorBodies[i]));
        VERIFY(!fits(nav::choirBody) && !fits(nav::tideBody));
        if(out)*out<<(count?",":"")<<"["<<d.at.x<<","<<d.at.z<<","<<d.width<<","
                   <<(operatorFits+collectorFits)<<"]";
        ++count;
        small+=operatorFits;
        large+=collectorFits;
    }
    VERIFY(count==274 && large>0 && small>large && small<count);
    std::printf("%d entrances / %d Operator / %d Collector / %d exclude all Horrors\n",count,small,large,count-small);
}

// The field guide uses these exact walks, including the deviation around
// cover. Recompute them against the new solids on every field test.
void checkApproaches(const char *output) {
    std::ofstream out;
    if(output) {
        out.exceptions(std::ios::failbit|std::ios::badbit);
        out.open(output);
        out<<"{\"routes\":[";
    }
    for(int slot=0;slot<journey::starts;++slot) {
        Vec start=world(state).spawns[slot];
        for(bool skirt:{false,true}) {
            vector<Vec> way;
            VERIFY(journey::trace(slot,skirt,state,way) && !way.empty());
            if(output)out<<(slot||skirt?",":"")<<"[["<<start.x<<","<<start.z<<"]";
            Vec prev=start;
            float length=0;
            for(auto p=way.rbegin();p!=way.rend();++p) {
                VERIFY(nav::walkable(prev,*p,state));
                length+=dist(prev,*p);
                if(output)out<<",["<<p->x<<","<<p->z<<"]";
                prev=*p;
            }
            const int end=journey::walk(slot,area).end;
            VERIFY(length>(slot<6 ? 800.f : 400.f) && dist(prev,world(state).spawns[end])<.1f);
            if(output)out<<"]";
        }
    }
    if(output)out<<"],\"doors\":[";
    clearance(output?&out:nullptr);
    if(output)out<<"]}\n";
}

// The same stride begins inside both districts. Only the Blackpine
// envelope contains its landing. Check both the local and packed forms.
void edgeCrossing() {
    // The clinic service boundary bends in from (225,-284) towards
    // (216,-255). The same stride stays inside the works slag yard.
    const Vec takeoff{220,-270};
    Vault v{};
    v.origin=takeoff;
    v.dir={1,0};
    v.hand=takeoff+v.dir*.5f;
    v.near=.5f; v.far=.88f; v.distance=1.65f;
    v.rise=12; v.cross=9; v.drop=8; v.frame=2;
    v.lipY=v.handY=.67f;
    v.entry=4.f;
    VERIFY(v.valid(mapSize::blackpine) && !v.valid(area));
    VERIFY(!inDistrict({315,-270},0,area) && inDistrict({315,-270},0,mapSize::blackpine));

    Choir singer{};
    singer.stage=Choir::Rising;
    singer.health=Choir::strength;
    singer.origin=takeoff;
    singer.pos=takeoff+v.dir*v.distance;
    VERIFY(singer.valid(20,0,mapSize::blackpine) && !singer.valid(20,0,area));
    for(int district:mapSize::rotation) {
        auto host=std::make_unique<Game>(1991);
        auto copy=std::make_unique<Snapshot>();
        auto &g=*host;
        VERIFY(g.selectDistrict(district));
        VERIFY(g.command(0,{Action::Deploy}));
        g.time=120;
        for(int id : {0,1}) {
            auto &a=g.a[id];
            const Actor previous=a;
            if(id)a=g.a[0];
            a.yaw=pi*.5f;
            a.vault=v;
            float feet;
            a.pos=v.at(v.frame,feet);
            const float groundY=elevation(a.pos,g.bits);
            a.vault.startY=a.vault.endY=groundY;
            a.vault.lipY=a.vault.handY=groundY+v.lipY;
            a.jump=feet;
            VERIFY(inDistrict(a.pos,0,district));
            VERIFY(decodeSnapshot(encodeSnapshot(g,0),*copy)==(district==mapSize::blackpine));
            if(district==mapSize::blackpine)VERIFY(copy->a[id].vault.active());
            a=previous;
        }
    }
}

// Exercise a full party on distinct starts. A single-player walk never decodes
// someone else's compressed movement or switches the observer's loot table.
void fullParty(int district,unsigned seed) {
    auto host=std::make_unique<Game>(seed);
    auto peers=std::make_unique<Game[]>(clients);
    auto rep=std::make_unique<Replication[]>(clients);
    auto sync=std::make_unique<StorageSync[]>(clients);
    auto frame=std::make_unique<Snapshot>();
    auto whole=std::make_unique<Snapshot>();
    auto &g=*host;
    VERIFY(g.selectDistrict(district));
    std::bitset<journey::starts> starts;
    std::array<vector<Vec>,clients> walks;
    for(int id=0;id<clients;++id) {
        VERIFY(g.command(id,{Action::Deploy}));
        const int slot=g.p[id].spawn;
        VERIFY(!starts.test(slot));
        starts.set(slot);
        VERIFY(journey::trace(slot,id%2,g.bits,walks[id]));
    }
    size_t peak=0,near=0,far=0,crowded=0;
    for(int t=0;t<90*60 && g.live();++t) {
        for(int id=0;id<clients;++id) {
            auto &path=walks[id];
            auto &input=g.input[id];
            const auto &actor=g.a[id];
            while(!path.empty() && dist(actor.pos,path.back())<.095f)path.pop_back();
            if(!actor.hp || path.empty()) { input.z=0; continue; }
            const Vec delta=path.back()-actor.pos;
            input.yaw=std::atan2(delta.x,-delta.z);
            input.z=1;
        }
        g.step();
        // The host sends movement on every second 60 Hz frame.
        if(t%2==0)for(int id=0;id<clients;++id) {
            auto &stream=rep[id];
            auto &peer=peers[id];
            auto &reader=sync[id];
            if(stream.refresh(g,id))VERIFY(reader.receive(stream.contents,peer,id));
            auto packet=stream.motion(g,id);
            if(packet.data.at(0)==uint8_t(Type::CrowdMotion) && !crowded++) {
                // Corrupt each boundary, the block of coordinates and the
                // compressed checksum. The next valid frame must stand alone.
                const auto seq=reader.sequence;
                for(size_t byte : {size_t(1),size_t(3),size_t(5),packet.size-1}){
                    auto changed=packet;
                    changed.data.at(byte)^=1;
                    VERIFY(!reader.observe(changed,*frame,peer,id));
                }
                auto cut=packet;
                --cut.size;
                VERIFY(!reader.observe(cut,*frame,peer,id));
                auto extended=packet;
                extended.put(uint8_t(1));
                VERIFY(!reader.observe(extended,*frame,peer,id));
                VERIFY(reader.sequence==seq);
            }
            VERIFY(packet.size<1350 && reader.observe(packet,*frame,peer,id));
            VERIFY(reader.ready() && peer.bits.district==district && frame->bits.district==district);
            peak=std::max(peak,packet.size);
            VERIFY(dist(frame->a[id].pos,g.a[id].pos)<.035f);
            // The full snapshot sends ordinary bytes. Verify the motion
            // bit planes against it as the crowd fills and slots vanish.
            if(id==0 && t%60==0) {
                VERIFY(decodeSnapshot(encodeSnapshot(g,id),*whole));
                for(int j=0;j<actors;++j) {
                    const auto &a=whole->a[j],&b=frame->a[j];
                    VERIFY(a.faction==b.faction && a.wound==b.wound && a.limp==b.limp);
                    VERIFY(a.look==b.look && a.laser==b.laser && a.braced==b.braced);
                }
            }
            if(id==0)for(int j=0;j<actors;++j){
                const auto &sample=frame->a[j],&actor=g.a[j];
                if(!actor.hp)continue;
                VERIFY(sample.hp && dist(sample.pos,actor.pos)<.035f);
                const float gap=dist(actor.pos,g.a[id].pos);
                const float error=std::abs(std::remainder(actor.yaw-sample.yaw,2*pi));
                if(j<clients || gap<63.95f){++near;VERIFY(error<.0002f);}
                else {++far;VERIFY(error<=pi/256+.0001f);}
            }
        }
        g.events.clear();
        g.effects.clear();
    }
    for(int id=0;id<clients;++id)VERIFY(sync[id].sequence>0);
    VERIFY(near && far);
    if(seed==429541u)VERIFY(crowded);
    std::printf("%s / seed %u / six clients / %zu bytes peak motion / %zu crowded frames\n",
                world(g.bits).name,seed,peak,crowded);
}

void outerBlocks() {
    const WorldState original{0,2};
    auto host=std::make_unique<Game>(1991);
    auto copy=std::make_unique<Snapshot>();
    auto &g=*host;
    VERIFY(g.selectDistrict(area));
    VERIFY(g.command(0,{Action::Deploy}));
    g.time=120;
    for(Vec p : world(state).spawns) {
        VERIFY(ParticleFall::onMap(p,state) && !blocked(p,state));
        if(std::abs(p.x)>210 || std::abs(p.z)>381) {
            VERIFY(!ParticleFall::onMap(p,original) && blocked(p,original));
        }
        g.a[0].pos=p;
        g.particle={p,g.time-30,12};
        VERIFY(decodeSnapshot(encodeSnapshot(g,0),*copy));
        VERIFY(copy->bits.district==area && dist(copy->particle.site,p)<.016f);
    }
    g.particle={{308,-80},g.time-30,12};
    VERIFY(!decodeSnapshot(encodeSnapshot(g,0),*copy));
}
}
int main(int argc,char **argv) {
    programme();
    subway();
    outerBlocks();
    edgeCrossing();
    if(argc==1)for(int k:mapSize::rotation){
        fullParty(k,19911224u);
        fullParty(k,429541u);
    }
    checkApproaches(argc==2?argv[1]:nullptr);
    std::puts("Highcross: 170 floors, three subway lanes and 48 cross-district routes passed.");
}
