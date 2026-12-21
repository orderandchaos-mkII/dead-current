// Check the actual triangles sent to the workbench and the first-person
// renderer. All distances below are in the model's local drawing units.
#include "render.hpp"
#include "device-inspection.hpp"
#include <iostream>
#include <stdexcept>
#include <set>

using namespace dc;
namespace {
using namespace dc::fit;
float dot3(V3 a,V3 b) {return a.x*b.x+a.y*b.y+a.z*b.z;}
struct Box {
    V3 lo{1e6,1e6,1e6}, hi{-1e6,-1e6,-1e6};
    void add(V3 p) {
        lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
        hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
    }
    float distanceSq(Box b) const {
        const auto a=lo-b.hi,c=b.lo-hi;
        const V3 d{std::max({0.f,a.x,c.x}),std::max({0.f,a.y,c.y}),std::max({0.f,a.z,c.z})};
        return dot3(d,d);
    }
    bool meets(Box b) const {
        return lo.x<=b.hi.x && lo.y<=b.hi.y && lo.z<=b.hi.z &&
               hi.x>=b.lo.x && hi.y>=b.lo.y && hi.z>=b.lo.z;
    }
};
struct Face {
    V3 v[3];
    Box bounds;
    // An edge must cross a face, not just rest on it. Two flush mating
    // faces and coplanar decal edges are intentional contacts.
    bool hit(V3 p,V3 q,V3 &where) const {
        const auto a=v[1]-v[0],b=v[2]-v[0],d=q-p;
        const auto c=V3::cross(d,b);
        const float det=dot3(a,c);
        if(std::abs(det)<.0001f)return false;
        const auto delta=p-v[0];
        const float u=dot3(delta,c)/det;
        if(u<0 || u>1)return false;
        const auto h=V3::cross(delta,a);
        const float w=dot3(d,h)/det;
        if(w<0 || u+w>1)return false;
        const float t=dot3(b,h)/det;
        if(t<=.0001f || t>=.9999f)return false;
        where=p+d*t;
        return true;
    }
    bool edges(const Face &other,V3 &where) const {
        for(int i=0;i<3;++i)if(other.hit(v[i],v[(i+1)%3],where))return true;
        return false;
    }
};
struct Shape {
    Box bounds;
    vector<Face> faces;
    void load(const Renderer &r,Range range) {
        bounds=Box{};
        faces.resize((range.last-range.first)/3);
        size_t i=range.first;
        for(auto &f:faces) {
            f.bounds=Box{};
            for(auto &v:f.v) {
                v=r.data.at(i++).p*1000;
                f.bounds.add(v);
                bounds.add(v);
            }
        }
    }
    bool intersects(const Shape &other,V3 &where) const {
        const auto gap=bounds.lo-other.bounds.hi,back=other.bounds.lo-bounds.hi;
        if(std::max({gap.x,gap.y,gap.z,back.x,back.y,back.z})>=-.02f)return false;
        for(auto &f:faces) {
            if(!f.bounds.meets(other.bounds))continue;
            for(auto &g:other.faces) {
                if(f.bounds.meets(g.bounds) && (f.edges(g,where)||g.edges(f,where)))return true;
            }
        }
        return false;
    }
    // Using each face's enclosing box gives a conservative lower bound.
    // A pass guarantees the gap, including along the sides of broad faces.
    float clearance(const Shape &other,float limit,V3 &nearest) const {
        float d=limit*limit;
        if(bounds.distanceSq(other.bounds)>=d)return limit;
        for(const auto &f:faces) {
            if(f.bounds.distanceSq(other.bounds)>=d)continue;
            for(const auto &g:other.faces) {
                const float gap=f.bounds.distanceSq(g.bounds);
                if(gap>=d)continue;
                d=gap;
                nearest=(f.bounds.lo+f.bounds.hi)*.5f;
            }
        }
        return std::sqrt(d);
    }
    bool blocks(V3 from,V3 to) const {
        V3 where;
        for(const auto &face:faces)if(face.hit(from,to,where))return true;
        return false;
    }
};
struct Audit {
    Renderer r;
    std::array<Shape,Groups> shapes;
    std::set<string> errors;
    Kit k{};
    Sections parts;
    DevicePose pose{};
    int poses=0, checks=0, samples=40;
    size_t budget=0;
    void draw(Kit kit,const DevicePose &action={},const Gait &gait={}) {
        k=kit;
        pose=action;
        if(!k.valid())throw std::logic_error("invalid fixture");
        r.data.clear();
        parts=inspect(r,k,pose,gait);
        for(int i=0;i<Groups;i++)shapes[i].load(r,parts[i]);
        ++poses;
        budget=std::max(budget,r.data.size());
    }
    string name(int group) const {
        if(group==fit::Body)return "body";
        if(group==Feed)return "feed";
        if(group==Right)return "right";
        if(group==Left)return "left";
        return k.parts.at(group)==None?"irons":items[k.parts[group]].name;
    }
    void fault(const string &reason,V3 where={}) {
        const string msg=string(items[k.frame].name)+" "+reason;
        if(!errors.insert(msg).second)return;
        std::cerr<<msg<<" @ "<<int(where.x)<<","<<int(where.y)<<","<<int(where.z)
                 <<" t="<<pose.time<<" stroke="<<pose.pump+pose.slide<<" f="<<int(k.parts[6])<<" m="<<int(k.parts[9])<<"\n";
    }
    void clear(int a,int b) {
        V3 where;
        ++checks;
        if(shapes[a].intersects(shapes[b],where))fault(name(a)+" hits "+name(b),where);
    }
    void room(int hand,int part) {
        if(shapes[part].faces.empty())return;
        // Reserve an additional finger radius beyond the visible glove.
        constexpr float gap=12;
        ++checks;
        V3 nearest{};
        const float space=shapes[hand].clearance(shapes[part],gap,nearest);
        if(space<gap)fault(name(hand)+" crowded by "+name(part)+" ("+std::to_string(int(space))+")",nearest);
    }
    void held() {
        if(!pose.loading) {
            // On sidearms both hands intentionally wrap the socket itself.
            if(!isSidearm(k.frame)) {
                room(Left,Feed);
                room(Right,Feed);
                room(Left,Right);
            }
            for(int i:{0,1,2,3,4,7,8,9}) {
                room(Left,i);
                room(Right,i);
            }
            room(Right,6);
        }
        clear(Right,Feed);
        clear(Left,Feed);
        clear(Right,Left);
        clear(Feed,fit::Body);
        clear(Left,fit::Body);
        clear(Right,fit::Body);
        for(int i=0;i<partCount;i++) {
            if(shapes[i].faces.empty())continue;
            clear(Right,i);
            clear(Left,i);
            if(i!=9 || !pose.draw)clear(Feed,i); // the extension travels rigidly on its heel
            // The muzzle and barrel ride the same hinge. Their shared
            // seating face is already checked in the closed pose.
            for(int j=i+1;j<partCount;++j)
                if(i!=2 || j!=8 || !pose.open)clear(i,j);
        }
    }
    void probe(int group,V3 a,V3 b,bool blocked,const string &reason) {
        ++checks;
        if(shapes[group].blocks(a,b)!=blocked)fault(reason,a);
    }
    void seat(Item part) {
        // Two short probes across the same plane catch a floating shoe
        // even when the separate teeth and clamp probes would pass.
        const int slot=items[part].slot;
        if(slot==0 || slot==6) {
            const bool lower=slot==6;
            const V3 step{0,.25f,0};
            for(float side:{-1.f,1.f}) {
                const V3 on{side*15,lower?railBottom:railTop,(lower?layout(k.frame).fore:62)+9};
                probe(fit::Body,on-step,on+step,true,"missing rail face");
                probe(slot,on-step,on+step,true,name(slot)+" unseated on rail");
            }
        }
        if(part==Stub) {
            const bool twin=k.frame==Toll;
            const auto stop=stubSeat(k.frame);
            const auto on=twin?stop+V3{0,-64,-21}:stop+V3{0,51.5f,0};
            const V3 d{0,0,.25f};
            probe(fit::Body,on-d,on+d,true,"missing sleeve stop");
            probe(slot,on-d,on+d,true,"unseated sleeve");
            for(float x:{-37.f,0.f,37.f})
                probe(slot,stop+V3{x,0,-25},stop+V3{x,0,20},false,"closed sleeve");
        }
        if(part==Flux || part==Flywheel) {
            const V3 face{-84,6,70},step{.25f,0,0};
            probe(fit::Body,face-step,face+step,true,"missing core socket");
            probe(slot,face-step,face+step,true,name(slot)+" unseated on socket");
            for(float y:{-7.f,-1.f})for(float z:{57.f,79.f}) {
                probe(fit::Body,{-86,y,z},{-88,y,z},true,"missing core tab");
                probe(slot,{-83,y,z},{-88,y,z},false,"blocked core recess");
                probe(slot,{-88,y,z},{-90,y,z},true,"open back on core");
            }
        }
    }
    void sockets(Item frame) {
        const auto &m=layout(frame);
        const bool small=isSidearm(frame);
        Kit kit{frame};
        kit.parts[0]=Pinpoint;
        if(!small)kit.parts[6]=Post;
        draw(kit);
        for(bool bottom:{false,true}) {
            if(bottom && small)continue;
            const int slot=bottom?6:0;
            auto point=[&](float x,float y,float z) {
                return V3{x,bottom?railBottom-y:railTop+y,(bottom?m.fore:62)+z};
            };
            // The shoe wraps the flange on both sides, and a central
            // key locates between two complete teeth.
            for(float side:{-1.f,1.f}) {
                for(int i=0;i<8;i++) {
                    const float z=i*18-63;
                    probe(fit::Body,point(side*18,-10,z),point(side*18,2,z),true,"missing rail tooth");
                }
                probe(fit::Body,point(side*18,-10,0),point(side*18,2,0),false,"closed rail slot");
                probe(slot,point(side*18,-13,9),point(side*18,-8.5f,9),true,"missing clamp return");
                probe(slot,point(side*27,-13,9),point(side*27,7,9),true,"missing clamp jaw");
            }
            probe(slot,point(2,-6.9f,0),point(2,-3,0),true,"missing rail key");
        }
        const auto &body=shapes[fit::Body];
        if(frame==Toll) {
            for(float x:{-37.f,37.f})for(float dx:{-17.f,0.f,17.f}) {
                probe(fit::Body,{x+dx,6,159},{x+dx,6,255},false,"sealed chamber");
                probe(fit::Body,{x+dx,6,159},{x+dx,6,259},true,"missing chamber stop");
            }
        } else if(frame==Breaker) {
            for(float z:{151.f,197.f,230.f})
                probe(fit::Body,{0,-92,z},{0,-28,z},false,"sealed loading port");
            probe(fit::Body,{0,-48,226},{0,-48,341},false,"sealed tube");
        } else {
            const auto joint=small?handleJoint():WeaponJoint::pose({0,0,m.feed});
            const float mouth=small?pistolMouth:wellMouth,roof=small?pistolRoof:wellRoof;
            for(float x:{-16.f,0.f,16.f})for(float z:{-20.f,0.f,20.f}) {
                const auto from=joint.at({x,mouth-6,z}),to=joint.at({x,roof-1,z});
                probe(fit::Body,from,to,false,"obstructed well");
                probe(fit::Body,from,joint.at({x,roof+2,z}),true,"missing feed stop");
                probe(Feed,from,to,true,"pack misses recess");
            }
            for(float x:{-1.f,1.f}) {
                const auto lip=(small?30:34)*x;
                probe(fit::Body,joint.at({lip,mouth-3,0}),joint.at({lip,mouth+3,0}),true,"missing lip");
            }
        }
        // Keep a real opening for the index finger.
        if(body.blocks({-48,-92,m.trigger+88},{48,-92,m.trigger+88}))fault("closed trigger guard");
        if(frame==Shrike) {
            // Keep the rear spool under the housing even on a bare frame.
            // Its centre should be about one and a half spool diameters
            // behind the grip, with a visible length of tail beyond it.
            const auto &reel=shapes[Feed].bounds;
            const float width=reel.hi.z-reel.lo.z;
            const float behind=m.trigger-(reel.lo.z+reel.hi.z)*.5f;
            checks+=2;
            if(behind<=0 || behind>1.6f*width)fault("misplaced rear spool");
            if(reel.lo.z-body.bounds.lo.z<.75f*width)fault("missing tail behind spool");
        }
    }
    void inspection(Item frame) {
        Kit kit{frame};
        for(Item part:{Pinpoint,QuickMag,Drum,Rake,Spur})
            if(frameAccepts(frame,part))kit.parts[items[part].slot]=part;
        if(!kit.valid())throw std::logic_error("invalid workbench fixture");
        k=kit;
        r.data.clear();
        const auto ranges=inspect(r,k,{},{},false);
        if(ranges[Right].last || ranges[Left].last)fault("gloves in exploded view");
        const auto original=r.data;
        for(float t:{release*.5f,release,1.f}) {
            r.data=original;
            separate(r.data,k,ranges,t);
            auto moves=[&](size_t i,V3 delta) {
                const auto error=(r.data[i].p-original[i].p)*1000-delta;
                if(dot3(error,error)>.001f)fault("incorrect inspection travel",original[i].p*1000);
            };
            for(int slot:{0,6}) {
                if(kit.parts[slot]==None)continue;
                const auto jaw=ranges.jaws[slot==6];
                const auto lift=t==1?travel(frame,slot):V3{};
                moves(ranges[slot].first,lift);
                for(size_t i=jaw.first;i<jaw.last;i++) {
                    const float opening=jawOpening*std::min(t/release,1.f);
                    moves(i,lift+V3{original[i].p.x<0?-opening:opening,0,0});
                }
                ++checks;
            }
            if(!isShotgun(frame)) {
                moves(ranges[Feed].first,feedTravel(frame)*t);
                moves(ranges[9].first,(feedTravel(frame)+V3{0,-85,0})*t);
                checks+=2;
            }
            for(size_t i=ranges[fit::Body].first;i<ranges[fit::Body].last;i++)moves(i,{});
            ++checks;
        }
    }
    void separatePair(Item a,Item b) {
        // Exercise every fitted pair on the way out. Registration tabs
        // initially sit inside their own mounts, so check against the host
        // after release. The sleeve and feed must slide clear throughout.
        const auto closed=r.data;
        for(float t:{.04f,.15f,release,.27f,.5f,.75f,1.f}) {
            r.data=closed;
            separate(r.data,k,parts,t);
            if(b==None) {
                if(!isShotgun(k.frame))shapes[Feed].load(r,parts[Feed]);
                if(a==None) {
                    if(!isShotgun(k.frame))clear(Feed,fit::Body);
                    continue;
                }
                const int s=items[a].slot;
                shapes[s].load(r,parts[s]);
                if(!isShotgun(k.frame))clear(Feed,s);
                if(k.parts[0]==None)clear(s,0);
                if(t>release || a==Stub)clear(fit::Body,s);
            } else {
                const int x=items[a].slot,y=items[b].slot;
                shapes[x].load(r,parts[x]);
                shapes[y].load(r,parts[y]);
                clear(x,y);
            }
        }
    }
    void pairs(Item frame) {
        // Web packs share a trigger pose and key the other glove by the
        // foregrip. Any new dependency in the live pose must break this
        // contract before it can ship with a stale hand on that build.
        std::map<int,vector<V3>> grips;
        auto compare=[&](int hand,int key) {
            auto &points=grips[key];
            auto range=this->parts[hand];
            if(points.empty()) {
                for(size_t i=range.first;i<range.last;i++)points.push_back(r.data[i].p);
            }
            ++checks;
            if(points.empty()||points.size()!=range.last-range.first)return fault("changed hand mesh");
            for(size_t i=0;i<points.size();i++) {
                auto d=r.data[range.first+i].p-points[i];
                if(dot3(d,d)>1.e-12f)return fault("unregistered web hand pose");
            }
        };
        vector<Item> parts{None};
        for(int i=0;i<Count;i++)if(frameAccepts(frame,i))parts.push_back(Item(i));
        for(Item a:parts)for(Item b:parts) {
            if(a>b || (a!=None && b!=None && items[a].slot==items[b].slot))continue;
            Kit kit{frame};
            for(Item p:{a,b})if(p!=None)kit.parts.at(items[p].slot)=p;
            if(kit.has(Glass) && kit.parts[0]==None)kit.parts[0]=Prism;
            if(kit.has(Echo) && kit.parts[1]==None)kit.parts[1]=Flux;
            if(!kit.valid())continue;
            draw(kit);
            compare(Right,-1);compare(Left,kit.parts[6]);
            if(b==None && a!=None)seat(a);
            if(b==None || kit.parts[6]!=None)held();
            else clear(items[a].slot,items[b].slot);
            separatePair(a,b);
        }
    }
    void sleeves(float age=2,const Gait &gait={},float ads=0) {
        Player p;
        p.gear.active=isSidearm(k.frame)?Holster:Sling;
        p.gear.arms[p.gear.active]=k;
        p.shotAge=age;
        p.reload=pose.loading?1-pose.time:0;
        p.reloadCount=pose.count;
        p.changeLoad=pose.change;
        p.reloadSpan=1;
        View v;
        v.ads=ads;
        v.gait=gait;
        r.data.clear();
        r.device(p,v,Swing{p.grip()});
        budget=std::max(budget,r.data.size());
        Shape cuffs;
        const auto start=parts[Left].last+((k.zoom()&&ads>.14f&&pose.lift<.1f)?18:0);
        if(start>=r.data.size())throw std::logic_error("missing sleeves");
        cuffs.load(r,{start,r.data.size()});
        for(int i=0;i<=Feed;++i) {
            if(parts[i].first==parts[i].last)continue;
            shapes[i].load(r,parts[i]);
            ++checks;
            V3 where;
            if(cuffs.intersects(shapes[i],where))fault("sleeve hits "+name(i),where);
        }
    }
    void cycle(Item frame) {
        const bool small=isSidearm(frame),twin=frame==Toll,tube=frame==Breaker;
        for(int i=0;i<(frame==Shrike?6:5);i++) {
            Kit kit{frame};
            if(i>0) {
                kit.parts={small?Pinpoint:frame==Keel?Horizon:Prism,
                           hasCoil(frame)?(i==1?Drum:i==2?Reservoir:Flux):None,
                           isShotgun(frame)?Choke:Surge,(i==3&&hasCoil(frame))?Echo:i==1?Gyro:Cascade,
                           i==2?Laser:Torch,i==1?Walnut:Spur,small||i==3?None:i==1?Post:Rake,
                           small?None:i==1?Cradle:Strut,small?None:i==1?Lance:Stub,
                           isShotgun(frame)?None:i==1?QuickMag:small?HeelMag:frameAccepts(frame,WellMag)?WellMag:SpineMag};
            }
            if(i==4) {
                // The largest mesh on each frame, including the extra
                // optic layer where it costs more than a separate chip.
                if(frameAccepts(frame,Horizon))kit.parts[0]=Horizon;
                if(hasCoil(frame))kit.parts[1]=Drum;
                kit.parts[2]=Veil;
                kit.parts[3]=kit.parts[0]==Prism?Glass:Gyro;
                kit.parts[4]=Laser;
                if(!isShotgun(frame))kit.parts[9]=frameAccepts(frame,SpineMag)?SpineMag:QuickMag;
                if(!small) {
                    kit.parts[7]=Cradle;
                    kit.parts[8]=Lance;
                }
            }
            if(i==5) {
                // The 36-round Fray build that used to bury the firing hand.
                kit.parts={None,Drum,None,None,None,None,Rake,None,None,QuickMag};
                kit.choose(Fray);
                if(kit.capacity()!=36)throw std::logic_error("wrong Shrike configuration");
            }
            for(float t:{.026f,.312f}) {
                draw(kit,DevicePose(kit,t,0,0,0));
                held();
                sleeves(t);
                sleeves(t,{},1);
            }
            const int stride=std::max(8,samples/5);
            for(int j=0;j<2*stride;++j) {
                Gait g;
                g.move=g.run=1;
                g.phase=j*2*pi/stride;
                g.side=j%2?1:-1;
                if(j>=stride) {
                    g.run=0;g.crawl=1;
                    g.impact=j%2;
                    g.turn=j%3?1:-1;
                    g.lean=g.turn;
                }
                draw(kit,{},g);
                held();
                sleeves(2,g);
            }
            for(int j=1;j<samples;++j) {
                draw(kit,DevicePose(kit,2,1-float(j)/samples,1,tube?1:twin?2:kit.capacity()));
                held();
                if(j%std::max(1,samples/40)==0)sleeves();
                // Insert only the second round, keeping the first chamber
                // occupied. Also exercise repeated loading of the tube.
                if((twin||tube) && i==1) {
                    auto partial=kit;
                    partial.charge=1;
                    draw(partial,DevicePose(partial,2,1-float(j)/samples,1,twin?1:kit.capacity()-1));
                    held();
                    if(j%std::max(1,samples/40)==0)sleeves();
                }
            }
        }
    }
};
}
int main(int argc,char **argv) {
    Audit audit;
    if(argc>1)audit.samples=std::stoi(argv[1]);
    for(Item f:frames){audit.sockets(f);audit.inspection(f);audit.pairs(f);audit.cycle(f);}
    if(audit.budget>=27000)audit.fault("exceeds vertex budget");
    std::cout<<audit.poses<<" poses, "<<audit.checks<<" checks, "<<audit.budget/3<<" peak triangles, "<<audit.errors.size()<<" conflicts\n";
    return audit.errors.empty()?0:1;
}
