// The graph in the atlas is the plan. This walks the actual collision
// geometry used by the native offline build, with a raider's footprint.
#include "game.hpp"
#include "upper-route.hpp"
#include "navigation.hpp"
#include "audio.hpp"
#include "district-fog.hpp"
#include <cstdio>
using namespace dc;
namespace {
int errors=0,checks=0,journeys=0;
double metres=0;
void check(bool pass,const char *name,int index,Vec where={}) {
    ++checks;
    if(pass)return;
    ++errors;
    if(errors<=48)std::fprintf(stderr,"%s %d failed near (%.3f, %.3f)\n",name,index,where.x,where.z);
}
bool run(Vec from,Vec to,WorldState bits,const trial::Interior *room=nullptr) {
    vector<Vec> path;
    ++journeys;
    if(!(room?nav::floorPath(from,to,bits,path,*room):nav::path(from,to,bits,path)))return false;
    for(auto v=path.rbegin();v!=path.rend();++v) {
        if(room && !room->contains(*v))return false;
        float len=dist(from,*v);
        metres+=len;
        const int count=int(len/.053f)+14;
        for(int it=0;it<count && dist(from,*v)>.012f;++it) {
            Vec d=*v-from;
            move(from,d*std::min(.061f/d.len(),1.f),bits);
        }
        if(dist(from,*v)>.07f)return false;
    }
    return dist(from,to)<.09f;
}
void auditFloors(const trial::Layout &m,WorldState bits){
    // Walk the actual assault routes. A walk from the street to each
    // entrance alone would miss a partition stranding half the shop.
    int doors=0,work=0,n=0;
    for(const auto &h:m.interiors){
        check(h.first==doors && h.doors>=2 && h.job==work,"Floor record",n,h.centre);
        auto entry=[&](int d) {
            auto &s=m.thresholds.at(h.first+d);
            return s.at-s.out*.86f;
        };
        for(int i=0;i<h.doors;i++){
            Vec p=entry(i);
            check(h.contains(p),"Sill inside footprint",n,p);
            for(int k=i+1;k<h.doors;k++)
                check(run(p,entry(k),bits,&h),"Interior escape",n,p);
            for(int k=0;k<h.jobs;k++){
                Vec q=m.workplaces.at(h.job+k);
                check(h.contains(q)&&run(p,q,bits,&h),"Reach work from door",doors+i,q);
            }
        }
        doors+=h.doors;
        work+=h.jobs;
        ++n;
    }
    check(size_t(doors)==m.thresholds.size() && size_t(work)==m.workplaces.size(),"Floor total",n);
    std::printf("Walked %d buildings, %d sills and %d work areas\n",n,doors,work);
}
void auditShopSound(const trial::Layout &m,WorldState bits){
    check(!m.receivers.empty(),"Television on a counter",bits.district);
    if(m.receivers.empty())return;
    const auto rack=m.receivers.front();
    Mixer mixer;
    Actor ear{};
    for(float reach : {.72f,1.1f,1.45f,1.9f,2.35f}){
        ear.pos=rack.pos+rack.facing*reach;
        if(!blocked(ear.pos,bits))break;
    }
    const float bearing=std::atan2(-rack.facing.x,rack.facing.z);
    ear.yaw=bearing+1.5707963f;
    check(!blocked(ear.pos,bits),"Room to browse the sets",0,ear.pos);
    auto receiver=[&]() -> Mixer::Voice* {
        for(auto &v:mixer.voices)if(v.data==&mixer.valveBank && dist(v.source,rack.pos)<.01f)return &v;
        return nullptr;
    };
    mixer.districtSounds(ear,0,bits);
    auto v=receiver();
    check(v && v->background && v->route>=0,"Spatial snow",0,rack.pos);
    if(!v)return;
    float firstPan=v->toR-v->toL;
    // Two loops and a turn. The source must stay put with no retrigger.
    vector<float> samples(2*800);
    for(int i=1;i<=254;++i){
        if(i==100)ear.yaw=bearing-1.5707963f;
        mixer.ambience(ear,Player{},i,0,bits,{});
        mixer.mix(samples.data(),800);
    }
    check(receiver()==v && v->cursor<2*Mixer::hz && firstPan*(v->toR-v->toL)<0,"Pan after a turn",0);
    ear.pos=rack.pos+Vec{18,0};
    mixer.districtSounds(ear,255,bits);
    check(!receiver(),"TV stays in shop",0);
}
void auditEdge(const trial::Layout &m,WorldState bits){
    // Test physical cover every 18 cm. Calling blocked() alone would let
    // both the world clamp and a shallow water tag hide a missing wall.
    check(!m.perimeter.empty(),"Perimeter",bits.district);
    int n=0;
    Vec last=m.perimeter.back().b;
    for(auto edge:m.perimeter){
        check(dist(edge.a,last)<.0005f,"Boundary joint",n,edge.a);
        int steps=int(std::ceil(dist(edge.a,edge.b)/.18f));
        for(int i=0;i<steps;++i){
            Vec p=edge.a+(edge.b-edge.a)*(float(i)/steps);
            bool face=false;
            for(auto b:spatial(bits).get(p).solid)
                if(b->sheet!=-1 && !b->y && b->h>1.29f && inside(p,*b,.19f)){face=true;break;}
            check(face && inDistrict(p,.01f,bits.district) && std::abs(p.x)<mapSize::widthLimit(bits.district)-.61f &&
                  std::abs(p.z)<mapSize::depthLimit(bits.district)-.61f,"Solid edge inside clamp",n++,p);
        }
        last=edge.b;
    }
    std::printf("  physical boundary probes %d\n",n);
}
void auditStreets(const trial::Layout &m,WorldState bits){
    // Walking the full centre line catches rails across the inside of
    // bends and corners missed by a shortest path around the building.
    double length=0;
    for(int i=0;i<int(m.routes.size());++i){
        const auto &line=m.routes[i];
        for(bool reverse:{false,true}){
            Vec from=reverse?line.b:line.a,to=reverse?line.a:line.b;
            int steps=std::max(1,int(std::ceil(dist(from,to)/.062f)));
            Vec p=from;
            if(!reverse)length+=dist(from,to);
            check(!blocked(p,bits),"Start of street",i,p);
            for(int j=1;j<=steps;++j){
                const Vec goal=from+(to-from)*(float(j)/steps);
                move(p,goal-p,bits);
                if(dist(p,goal)>.002f){
                    check(false,reverse?"Street return":"Street approach",i,goal);
                    break;
                }
            }
            check(dist(p,to)<.01f,"Street end",i,p);
        }
    }
    std::printf("  %zu street segments  %.1f km in both directions\n",m.routes.size(),length/1000);
}
// These used to be straight runs between independently placed shells.
// Walk both directions around a west, centre and east block. The barrier
// should break line of sight and leave a useful way around it.
void auditBlocks(WorldState bits){
    struct Cut { float x,z,u,v; };
    constexpr Cut cuts[2][4]={
        {{209.74f,185.70f,208.82f,202.68f},{426.28f,211.10f,438.56f,211.10f},
         {231.72f,149.74f,231.72f,153.34f},{723.68f,120.27f,720.95f,122.61f}},
        {{414.23f,157.15f,426.95f,158.13f},{753.50f,369.56f,752.96f,361.82f},
         {198.71f,432.21f,195.11f,432.21f},{602.88f,404.88f,604.16f,401.51f}}
    };
    if(mapSize::full || bits.district>=2) return;
    int index=0;
    for(auto [x,z,u,v]:cuts[bits.district]){
        Vec a{z-275,500-x},b{v-275,500-u};
        check(!nav::walkable(a,b,bits)&&!clear(a,b,bits),"Street wall",index,a);
        for(int i=0;i<2;++i){
            const double start=metres;
            check(run(a,b,bits),"Way around block",index,a);
            check(metres-start>dist(a,b)+14 && metres-start<120,"Detour length",index,a);
            std::swap(a,b);
        }
        ++index;
    }
}
// Replay tight turns between workshop walls, fixtures and bridge rails.
void narrowRoutes(WorldState bits){
    if(mapSize::full || bits.district>=2) return;
    auto approach=[&](Vec at,int door){
        check(run(at,world(bits).doors.at(door),bits),"Alley approach",door,at);
    };
    if(!bits.district){
        approach({-64.2476f,122.4770f},3);
        approach({-36.6726f,120.9166f},2);
        approach({-45.0446f,123.1178f},2);
        approach({-64.6905f,117.8575f},3);
    }else{
        approach({92.1172f,141.7639f},0);
        Vec walk{166.44f,138.9242f},road{153.5048f,174.3524f};
        check(run(walk,road,bits)&&run(road,walk,bits),"Walkway between rails",0,walk);
        auto roundTrip=[&](Vec outside,Vec inside,const char* name){
            check(run(outside,inside,bits),name,0,inside);
            check(run(inside,outside,bits),name,1,outside);
        };
        roundTrip({17.786f,-281.201f},{4.211f,-282.034f},"Cooper's bench");
        roundTrip({17.602f,-278.207f},{4.028f,-279.039f},"Cooper's barrel row");
        roundTrip({-56.904f,279.739f},{-47.144f,271.457f},"Creamery cold store");
    }
}
// Compare the packed property lookup with a full scan of the selected
// row. Resolve each span at the actual half-metre cell boundary.
#include "highcross-footing.inc"
#include "blackpine-footing.inc"
Floor readFooting(Vec p,int area,Floor fallback){
    const int z=int(std::floor(p.z*2))+1024;
    if(z<0 || z>=2048 || p.x< -512 || p.x>=512)return fallback;
    const bool city=area==mapSize::highcross;
    const auto *rows=city?highcrossFooting::rows:blackpineFooting::rows;
    const auto *spans=city?highcrossFooting::spans:blackpineFooting::spans;
    for(auto i=rows[z];i<rows[z+1];++i){
        if(p.x>=(spans[i]%4096)*.5f-512)continue;
        const int kind=spans[i]/4096;
        return kind?Floor(kind-1):fallback;
    }
    return fallback;
}
// Check the broad phase against an independent, unindexed floor scan
// and the old obstruction test. Include cell boundaries, dense yards,
// diagonal rays, doors, steep banks and shots from the upper floors.
Floor surfaceAt(Vec p,WorldState bits){
    if(room(p,bits)>=0)return Metal;
    if(bits.district==mapSize::highcross)return readFooting(p,bits.district,Road);
    Floor hit=Earth;
    for(const auto &s:world(bits).paths){
        const Vec v=Vec{s.endX,s.endZ}-s,u=p-s;
        const float t=clamp((v.x*u.x+v.z*u.z)/(v.x*v.x+v.z*v.z),0.f,1.f);
        const Vec gap=u-v*t;
        if(gap.x*gap.x+gap.z*gap.z>s.r*s.r)continue;
        if(s.kind==3)return Timber;
        if(s.kind==1||s.kind==4)hit=Road;
    }
#ifdef DC_BLACKPINE
    if(bits.district==mapSize::blackpine && hit==Earth){
        hit=worksSurface(p);
        if(hit!=Metal && hit!=Timber)hit=readFooting(p,bits.district,hit);
    }
#endif
    return hit;
}
float scan(Ray ray,WorldState bits,bool sound){
    const auto &d=world(bits);
    if(ray.terrainHit(bits)<1)return 1;
    float a,b,loss=0;
    if(bits.liftTravel<44 && ray.intersectWorld(bits.shutter(),bits,a,b))return 1;
    for(int i=0;i<int(d.doors.size());i++)
        if(gateContact(bits,i,d.doors[i],[&](const Block &leaf){return ray.intersectWorld(leaf,bits,a,b);}))
            return 1;
    for(const auto &w:d.blocks)if(ray.intersectWorld(w,bits,a,b)){
        if(sound||w.masonry()||w.stair()||w.deck())return 1;
        loss+=(b-a)*std::hypot(dist(ray.a,ray.b),ray.h-ray.y)*1.42f;
    }
    if(!sound)for(const auto &w:d.trunks)if(ray.intersectWorld(w,bits,a,b))return 1;
    return std::min(1.f,loss);
}
// Clip independently against every enlarged footprint, including water.
// Ignore the real height so even the shallowest curb participates.
bool sweep(Vec a,Vec b,WorldState bits,float r){
    if(!inDistrict(a,0,bits.district)||!inDistrict(b,0,bits.district)||(a.x>mapSize::maxAcross)!=(b.x>mapSize::maxAcross))return false;
    auto hit=[&](const Block &w){
        float lo,hi;
        return Ray{a,b,1,1}.intersect({w,w.w+2*r,w.d+2*r,2},lo,hi);
    };
    if(bits.shutter().y<1.88f&&hit(bits.shutter()))return false;
    const auto &d=world(bits);
    for(int i=0;i<int(d.doors.size());++i)if(gateContact(bits,i,d.doors[i],hit))return false;
    for(auto &w:d.blocks)if(w.stopsWalk()&&hit(w))return false;
    for(auto &w:d.trunks)if(w.stopsWalk()&&hit(w))return false;
    return true;
}
void auditCells(const trial::Layout &m,WorldState bits){
    uint32_t seed=761303;
    auto roll=[&](){seed=1664525u*seed+1013904223u;return float(seed>>8)*(1.f/16777216);};
    for(const auto &s:m.pathSegments){
        Vec mid=(Vec{s.endX,s.endZ}+s)*.5f;
        for(auto p:{mid,mid+front(roll()*6.28f)*(s.r*1.065f)})
            check(ground(p,bits)==surfaceAt(p,bits),"Surface index",int(&s-m.pathSegments.data()),p);
    }
    for(int j=0;j<2048;++j){
        const auto &view=m.views[j%m.views.size()];
        Vec p=j%2?view.point:Vec{float(int(roll()*50)-25)*8,float(int(roll()*92)-46)*8};
        Vec dest=p+front(roll()*6.28318f)*(.27f+roll()*(j%7?66.f:340.f));
        Ray r{p,dest,elevation(p,bits)+.25f+roll()*2.2f,elevation(dest,bits)+.1f+roll()*3.4f};
        for(bool sound:{true,false})
            check(std::abs(r.loss(bits,sound)-scan(r,bits,sound))<.0001f,
                  sound?"Acoustic index":"Sight index",j,p);
        const float radius=j%4<2?.36f:.88f;
        bool clear=nav::walkable(p,dest,bits,radius);
        check(sweep(p,dest,bits,radius+(clear?-.0001f:.0001f))==clear,"Footprint index",j,p);
    }
}
void auditFog(){
    for(int i=0;i<96;++i){
        float t=.91f*i;
        Vec a={-24.1f+i*.43f,-143.f+4.1f*i},b=a+front(i*.49f)*42.f;
        float c=fog::contrast(a,b,.79f,2.03f,t);
        check(c>.05f && c<.52f,"Fog at mid distance",i);
        check(std::abs(c-fog::contrast(b,a,2.03f,.79f,t))<.0001f,"Reverse fog ray",i);
        check(fog::contrast(a,b,0,0,t)<=fog::contrast(a,b,6,6,t),"Fog settles",i);
        check(fog::recognition(a,a+Vec{9,0},1.62f,1.62f,t)>.99f,"Clear near focus",i);
        check(fog::recognition(a,a+Vec{81,0},1.62f,1.62f,t)==0,"Bot fog limit",i);
        check(fog::contrast(a,a+Vec{fog::horizon+1,0},8,8,t)==0,"No silhouette before cull",i);
    }
}
void auditStations(Game &g,const trial::Layout &m){
    const int area=g.bits.district;
    auto &v=g.a[0];
    const Vec start=world(g.bits).spawns[0];
    check(m.phones.size()==size_t(telephoneCount(g.bits)) && m.mounts.size()==m.phones.size(),"Line count",area);
    for(int k=0;k<telephoneCount(g.bits);k++){
        const auto &p=exchanges[area][k];
        g.time=p.first+2;
        v.pos=p.pos+p.facing*1.33f;
        v.yaw=std::atan2(-p.facing.x,p.facing.z);
        check(dist(p.pos,m.mounts[k].pos)<.7f,"Receiver mounting",k,p.pos);
        check(!blocked(v.pos,g.bits)&&g.canAnswer(0,k),"Use phone",k,v.pos);
        check(run(start,v.pos,g.bits),"Walk to phone",k,v.pos);
        v.yaw+=pi;
        check(!g.canAnswer(0,k),"Back to phone",k,v.pos);
    }
    const int first=g.conditions.first;
    for(int k:{first,1-first}){
        v.pos=cabinets[area][k].approach();
        check(run(start,v.pos,g.bits),"Breaker route",k,v.pos);
        check(!blocked(v.pos,g.bits)&&g.command(0,{Action::Switchboard,k}),"Trip breaker",k,v.pos);
    }
    check(g.conditions.breakers==3 && g.conditions.serviceUntil>g.time,"Restore power",area);
    const auto &lift=m.lifts.front();
    const Vec line=lift.pos+lift.facing*1.437f,door=lift.pos+lift.facing*2.25f;
    check(run(start,door,g.bits),"Reach lift",area,door);
    check(blocked(line,g.bits)&&!clear(lift.pos,door,g.bits),"Closed lift",area,line);
    vector<Vec> route;
    check(!nav::walkable(lift.pos,door,g.bits)&&!nav::path(start,lift.pos,g.bits,route),
          "Closed lift blocks patrol",area,line);
    v.pos=door;
    g.switchboard.liftUntil=g.time+Exchange::liftTicks;
    for(int j=0;j<44;j++){g.time++;g.phones();}
    check(clear(lift.pos,door,g.bits)&&!blocked(line,g.bits),"Open lift",area,line);
    check(run(start,lift.pos,g.bits),"Open lift route",area,line);
    Vec p=door;
    for(int j=0;j<45;j++)move(p,lift.facing*(-.05f),g.bits);
    check(dist(p,lift.pos)<.05f&&g.switchboard.platform(p,g.time,g.bits),"Board lift",area,p);
    v.pos=p;
    g.time=g.switchboard.liftUntil;
    for(int j=0;j<48;j++){g.time++;g.phones();}
    check(!blocked(line,g.bits)&&!g.switchboard.platform(v.pos,g.time,g.bits),"No trapped raider",area,p);
    v.pos=start;
    for(int j=0;j<46;j++){g.time++;g.phones();}
    check(blocked(line,g.bits),"Lift closes again",area,p);
    if(area==1 && !mapSize::full){
        check(m.screens.size()==1&&room(m.screens[0].pos,g.bits)==4,"Pine Lodge picture tube",area);
        check(m.drips.size()==3,"Ferry oilskins",area);
        for(const auto &drop:m.drips)check(room(drop.pos,g.bits)==6&&drop.height>.25,"Ferry coat hem",area,drop.pos);
    }
}
void audit(int area){
    auto ptr=std::make_unique<Game>(1986);
    auto &g=*ptr;
    g.selectDistrict(area);
    const auto &d=world(g.bits);
    const auto &m=trial::layout(area);
    WorldState openGates{0x3fff,uint8_t(area)};
    openGates.unlatched=7;
    check(g.command(0,{Action::Deploy}),"Deploy",area);
    const auto &b=g.p[0];
    check(b.exits==((d.spawns[b.spawn].z<0)?12:3),"Assigned two opposite exits",area);
    for(int i=0;i<int(d.spawns.size());++i){
        const Vec start=d.spawns[i];
        check(!blocked(start,g.bits,.59f),"Spawn",i,start);
        const auto delta=d.approaches[i]-start;
        check(delta.len()>1.5f && nav::walkable(start,start+delta*(1.5f/delta.len()),g.bits),"Spawn view",i,start);
        for(int j=0;j<4;++j)if((start.z>0)!=(d.exits[j].z>0)){
            check(run(start,d.exits[j],g.bits),"Extract",i*4+j,d.exits[j]);
            if(mapSize::full) {
                check(run(start,d.exits[j],{0,uint8_t(area)}),"Unpowered escape",i*4+j,d.exits[j]);
                check(dist(start,d.exits[j])>215.f,"Cross district",i*4+j,d.exits[j]);
            }
        }
        for(int j=0;j<6;++j)check(run(start,m.crossings[j],g.bits),"Span",i*6+j,m.crossings[j]);
    }
    for(int j=0;j<6;++j){
        Vec p=m.crossings[j];
        check(!blocked(p,g.bits,.55f),"Deck",j,p);
        if(!mapSize::full && area<2) check(std::abs(elevation(p,g.bits))<.02f,"Deck level",j,p);
        else if(area==mapSize::highcross && j==4) {
            check(std::abs(elevation(p,g.bits)+2.45f)<.08f && elevation({142,18},g.bits)<-2.7f,
                  "Subway ramp",j,p);
        }
        else check(elevation(p,g.bits)>-.5f && elevation(p,g.bits)<6.f,"Deck level",j,p);
    }
    auditCells(m,openGates);
    auditFloors(m,openGates);
    narrowRoutes(openGates);
    auditShopSound(m,openGates);
    auditEdge(m,openGates);
    auditStreets(m,openGates);
    auditBlocks(openGates);
    int wet=0,stashes=0,cars=0;
    for(auto &w:d.blocks)if(w.sheet==-1){
        ++wet;
        check(blocked(w,g.bits,.01f),"Channel",wet,w);
        check(w.h<.1f,"Water height",wet,w);
    }
    check((mapSize::full && (area==2 || area==mapSize::highcross || area==mapSize::blackpine))?wet==0:wet>10,"Channel survey",area);
    for(int j=0;j<int(m.thresholds.size());++j){
        const auto &l=m.thresholds[j];
        check(l.width>.8f && std::abs(l.out.len()-1.f)<.001f,"Sill dimensions",j,l.at);
        const auto inside=l.at-l.out*.86f, outside=l.at+l.out*.86f;
        check(nav::walkable(outside,inside,openGates),"Entry from street",j,l.at);
        // A walkable plan can still put a doorstep on the descending
        // edge of a canal. Sample both sides of the baked terrain at 25 cm.
        for(int k=-6;k<=6;++k) {
            Vec p=l.at+l.out*(k*.25f);
            check(std::abs(elevation(p,openGates)-elevation(p+l.out*.25f,openGates))<.11f,
                  "Steep doorstep",j,p);
        }
        check(sheltered(inside,openGates),"Inside sill covered",j,inside);
        check(run(d.spawns[j%d.spawns.size()],inside,openGates),"Entrance route",j,inside);
        if(l.gate>=0)check(dist(l.at,d.barriers().at(l.gate))<.002f,"Door location",j,l.at);
    }
    std::printf("Tested %zu exterior thresholds\n",m.thresholds.size());
    for(int j=0;j<int(m.cameras.size());++j){
        auto c=m.cameras[j];
        check(!blocked(c.street,g.bits),"Street camera",j,c.street);
        check(!blocked(c.inside,g.bits),"Interior camera",j,c.inside);
        check(sheltered(c.inside,g.bits),"Rain cover",j,c.inside);
        check(run(c.street,c.inside,openGates),"Entry",j,c.inside);
        check(run(d.spawns[j%d.spawns.size()],c.street,g.bits),"Approach",j,c.street);
    }
    for(int j=0;j<int(m.views.size());++j){
        const auto &view=m.views[j];
        check(standingRoom(view.point,view.deck,openGates),"Survey",j,view.point);
        if(!standingRoom(view.point,view.deck,openGates))std::fprintf(stderr,"  %s  %s\n",view.tag,view.name);
        check(std::isfinite(view.yaw) && std::abs(view.pitch)<1.f,"Aim",j,view.point);
    }
    for(int j=0;j<int(m.links.size());++j){
        const auto &l=m.links[j];
        check(!blocked(l.at,g.bits),"Landing",j,l.at);
        check(!blocked(l.to,g.bits),"Destination",j,l.to);
        check(trial::link(l.at,area)==&l,"Floor prompt",j,l.at);
        check(sheltered(l.at,g.bits),"Interior landing",j,l.at);
        if(l.at.x<300)check(run(d.spawns[j%d.spawns.size()],l.at,openGates),"Stair",j,l.at);
    }
    for(int j=0;j<int(m.doors.size());++j){
        const auto &door=m.doors[j];
        Vec n=door.crosswise?Vec{1,0}:Vec{0,1};
        WorldState closed=openGates;
        closed.doors^=1<<j;
        check(blocked(door,closed)&&!blocked(door,openGates),"Door collider",j,door);
        check(nav::walkable(door-n*.72f,door+n*.72f,openGates),"Threshold",j,door);
        check(!nav::walkable(door-n*.72f,door+n*.72f,closed),"Seal",j,door);
        check(run(door-n*.72f,door+n*.72f,closed),"Alternate door",j,door);
        if(mapSize::full) {
            for(float y:{.64f,1.18f,1.57f}) for(float sign:{-1.f,1.f}) {
                Vec a=door+n*(sign*.72f),b=door-n*(sign*.72f);
                Ray ray{a,b,elevation(a,closed)+y,elevation(b,closed)+y};
                check(ray.loss(closed)>0 && ray.loss(openGates)==0,"Door line of sight",j,door);
                check(g.sweep(clients,ray,{},closed,Game::NoTarget).loss>0 &&
                      g.sweep(clients,ray,{},openGates,Game::NoTarget).loss==0,"Door stops shots",j,door);
            }
        }
    }
    g.bits=openGates;
    for(int j=0;j<int(m.sites.size());++j){
        const auto &s=m.sites[j];
        stashes+=s.hidden();
        g.a[0].pos=s;
        if(s.level) {
            // Ground navigation terminates at the correct stair. The player
            // movement test walks both flights, then this last upstairs leg.
            check(!g.reachable(0,j),"Search through floor",j,s);
            auto route=upperRoute::find(s,g.bits);
            check(route.stair && route.stops.size()>=2,"Missing upstairs route",j,s);
            if(route.stair)
                check(run(d.spawns[j%d.spawns.size()],route.stair->departure(),g.bits),"Route to supply stair",j,s);
            g.a[0].deck=s.standY()-elevation(s,g.bits);
            check(g.a[0].deck>2 && g.reachable(0,j),"Upstairs search",j,s);
            g.a[0].deck=0;
            continue;
        }
        check(!blocked(s,g.bits),"Search position",j,s);
        check(g.reachable(0,j),"Reach loot",j,s);
        check(run(d.spawns[j%d.spawns.size()],s,g.bits),"Route to loot",j,s);
        if(s.boot()){
            ++cars;
            check(s.vertices>s.moving && s.moving>0 && s.hinge>.42f,"Boot hinge",j,s);
            check(!g.loot[j].searched && g.command(0,{Action::Inspect,j}) && g.loot[j].searched && b.opened==j,"Boot open",j,s);
            check(g.command(0,{Action::Close}) && g.loot[j].searched,"Remains open",j,s);
            g.a[0].pos=s.display()+(s.display()-s);
            check(!g.reachable(0,j),"Wrong side of car",j,s);
        }
        if(s.shelf()){
            check(dist(s,s.display())<2.43f,"Counter reach",j,s);
            if(mapSize::full)check(s.sy-elevation(s,g.bits)<=1.86f && s.sy-elevation(s,g.bits)>-.21f,"Reach height",j,s);
            else if(s.sy>.25f)check(s.sy<2.01f,"Shelf height",j,s);
            else check((!s.loose()||s.pool==Pool::WallGun||s.pool==Pool::RackGun) &&
                       std::abs(s.sy-elevation(s.display(),g.bits))<=.25f,"Floor support",j,s);
        }
    }
    if(mapSize::full){
        for(int i=0;i<int(d.spawns.size());i++){
            for(int j=0;j<i;j++) {
                check(dist(d.spawns[i],d.spawns[j])>=28 && !clear(d.spawns[i],d.spawns[j],g.bits),
                    "Insertion cover",i,d.spawns[i]);
            }
        }
        for(int e:{0,2})check(dist(d.exits[e],d.exits[e+1])>90.f,"Split exits",e,d.exits[e]);
    }
    auditStations(g,m);
    if(!mapSize::full && area<2) check(cars==17,"Boot count",area);
    check(stashes==((mapSize::full || area)?12:10),"Caches",area);
    for(const auto &job:jobs)if(job.district==area){
        auto &s=m.sites[job.site];
        check((job.building<0 || room(s,g.bits)==job.building) && !s.loose() && !s.hidden() &&
              (job.objective!=Objective::Recover || g.loot[job.site].bag[job.item]>0),"Job",job.site,s);
    }
    for(const auto &slot:m.prizes){
        const auto &s=m.sites[slot.site];
        check(s.loose() && slot.perTenThousand>0 && slot.perTenThousand<1000,"Rare",slot.site,s);
        for(auto &exit:d.exits)check(dist(s.display(),exit)>mapSize::edge*.55f,"Haul distance",slot.site,s);
    }
    std::printf("%s   %zu locations   %zu links   %zu sites   %d caches\n",d.name,m.cameras.size(),m.links.size(),m.sites.size(),stashes);
}
}
int main(){
    auditFog();
    for(int i:dc::mapSize::rotation)audit(i);
    std::printf("%d checks   %d journeys   %.1f km   %d failures\n",checks,journeys,metres/1000,errors);
    return errors?1:0;
}
