#include "weather-fixture.hpp"
#include "muzzle-cover.hpp"
#include "render.hpp"
#include "field-lanes.hpp"
#include "device-fit.hpp"
#include "device-pose.hpp"
#include "human-pose.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;

namespace {
Item subject=None;
void check(bool pass,const char *why) {
    if(!pass)
        throw std::runtime_error((subject==None ? string() : string(items[subject].name)+" ")+why);
}
float lengthSq(V3 p){return p.x*p.x+p.y*p.y+p.z*p.z;}
void validate(const Renderer &r) {
    check(r.data.size()>=300 && r.data.size()<27000 && r.data.size()%3==0,"weapon mesh budget");
    for(const auto &v:r.data) {
        check(lengthSq(v.p)<4 && lengthSq(v.paint)<4,"invalid vertex");
        check(std::abs(lengthSq(v.n)-1)<.002f,"invalid normal");
    }
}
Kit &equip(Player &p,Item frame) {
    p.gear.active=isSidearm(frame)?Holster:Sling;
    auto &k=p.gear.arms[p.gear.active];
    k={frame};
    k.charge=k.capacity();
    return k;
}
void pose(Renderer &r,const Player &p,View view={}) {
    r.data.clear();
    r.device(p,view,Swing{p.grip()});
    validate(r);
}

// Intersect a ray along the sightline with the actual triangle stream.
// Any opaque insert, barrel, foregrip or hand in front of the dot fails.
const Vertex *centre(const Renderer &r) {
    const Vertex *hit=nullptr;
    float distance=100;
    for(size_t i=0;i<r.data.size();i+=3) {
        const V3 a=r.data[i].p,b=r.data[i+1].p,c=r.data[i+2].p;
        if(std::min({a.x,b.x,c.x})>0 || std::max({a.x,b.x,c.x})<0 ||
           std::min({a.y,b.y,c.y})>0 || std::max({a.y,b.y,c.y})<0)continue;
        auto cross=[](V3 p,V3 q){return p.x*q.y-q.x*p.y;};
        const float area=cross(b-a,c-a);
        if(std::abs(area)<1.e-12f)continue;
        const float u=cross(b,c)/area,v=cross(c,a)/area,w=cross(a,b)/area;
        if(std::min({u,v,w})<-.0001f)continue;
        const float depth=u*a.z+v*b.z+w*c.z;
        if(depth>.035f && depth<distance) {
            hit=&r.data[i];
            distance=depth;
        }
    }
    return hit;
}
void sights(Renderer &r,Player &p) {
    View v;
    v.ads=1;
    for(bool optic:{false,true}) {
        v.optic=optic;
        pose(r,p,v);
        const auto *hit=centre(r);
        check(hit && hit->material==1 && hit->c.x>.51f,"occluded sight");
        const float y=optic && p.kit().zoom() ? .128f : .096f;
        check(std::abs(hit->paint.y-y)<.0051f ||
              (optic && p.kit().zoom() && hit->paint.y==0),"sight height");
    }
}
void surfaceDetail(Renderer &r) {
    for(auto frame:frames) {
        subject=frame;
        Player p;
        auto &k=equip(p,frame);
        size_t base=0,previous=0;
        for(int tier=0;tier<=3;++tier) {
            r.detailTier=tier;
            pose(r,p);
            const size_t clean=r.data.size();
            check(clean>previous,"missing finish");
            if(!tier)base=clean;
            previous=clean;
            p.health.bleed[zoneIndex(Zone::LeftArm)]=Bleed::Heavy;
            pose(r,p);
            check(tier?r.data.size()>clean:r.data.size()==clean,"left sleeve stain");
            p.health.bleed[zoneIndex(Zone::LeftArm)]=Bleed::None;
            sights(r,p);
            k.parts[0]=isSidearm(frame)?Pinpoint:frameAccepts(frame,Horizon)?Horizon:Prism;
            sights(r,p);
            k.parts[0]=None;
        }
        r.detailTier=0;
        pose(r,p);
        check(r.data.size()==base,"finish persisted after quality change");
    }
    // The largest kit, including wound ink on both fitted sleeves, must
    // leave the dot unobstructed and stay inside the foreground budget.
    subject=Keel;
    Player p;
    auto &k=equip(p,Keel);
    k.parts={Horizon,Drum,Veil,Gyro,Laser,Spur,Rake,Cradle,Lance,
             frameAccepts(Keel,SpineMag)?SpineMag:QuickMag};
    k.parts[coilSlot]=DuskCoil;
    k.charge=k.capacity();
    check(k.valid(),"detail kit");
    p.health.bleed[zoneIndex(Zone::LeftArm)]=p.health.bleed[zoneIndex(Zone::RightArm)]=Bleed::Heavy;
    wear::Outfit look;
    look.set(wear::Coat,wear::Dock);
    look.set(wear::Armwear,wear::WorkCuffs);
    View v;
    v.ads=1;v.optic=true;
    for(int tier=1;tier<=3;++tier) {
        r.detailTier=tier;
        r.data.clear();
        r.device(p,v,Swing{p.grip()},{},{},1.47f,look);
        validate(r);
        auto hit=centre(r);
        check(hit && hit->material==1 && hit->c.x>.51f,"blocked detail optic");
    }
    r.detailTier=0;
}
void sockets(Renderer &r) {
    Player p;
    auto &k=equip(p,subject);
    r.data.clear();
    deviceModel(r,k,k.capacity(),true,false);
    validate(r);
    const auto stock=r.data.size();
    for(int i=0;i<Count;++i) {
        if(!frameAccepts(k.frame,i))continue;
        k.parts={};
        if(i==Glass)k.parts[0]=Prism;
        k.parts[items[i].slot]=Item(i);
        r.data.clear();
        deviceModel(r,k,k.capacity(),true,i==Torch);
        validate(r);
        check(r.data.size()!=stock,"no visible module");
        sights(r,p);
    }
    k.parts={isSidearm(subject)?Pinpoint:frameAccepts(subject,Oracle)?Oracle:Prism,
             isSidearm(subject)||isShotgun(subject)?None:Drum,Hush,
             isSidearm(subject)?Gyro:Glass,Laser,Walnut};
    if(!isSidearm(subject)) {
        k.parts[6]=Post;
        k.parts[7]=Cradle;
        k.parts[8]=Lance;
    }
    sights(r,p);
    check(lengthSq(weaponPoint(p,{},{})-weaponPoint(p,{},{},true))>.005f,"two ports merged");
}

void magazines(Renderer &r) {
    auto same=[](const Vertex &a,const Vertex &b) {
        return lengthSq(a.p-b.p)==0 && lengthSq(a.n-b.n)==0 &&
               lengthSq(a.c-b.c)==0 && a.material==b.material;
    };
    for(auto part:{QuickMag,WellMag,SpineMag,HeelMag}) {
        vector<Vertex> reference;
        int hosts=0;
        for(auto f:frames) {
            if(!frameAccepts(f,part))continue;
            subject=f;
            ++hosts;
            Player p;
            auto &k=equip(p,f);
            auto draw=[&] {
                r.data.clear();
                deviceModel(r,k,0,true,true);
                validate(r);
                return r.data;
            };
            // The workbench and icon atlas share a single plate per
            // accessory. Adding it may not remove or alter a stock vertex.
            for(bool fitted:{false,true}) {
                k.parts={};
                if(fitted) {
                    k.parts={Pinpoint,hasCoil(f)?Drum:None,Veil,Gyro,Laser,Spur};
                    if(hasCoil(f)) {k.parts[6]=Rake;k.parts[7]=Cradle;k.parts[8]=Stub;}
                }
                auto bare=draw();
                k.parts[9]=part;
                k.charge=k.capacity();
                check(k.valid(),"invalid magazine build");
                auto with=draw();
                check(with.size()>bare.size() &&
                      std::equal(bare.begin(),bare.end(),with.begin(),same),"magazine changed stock mesh");
                vector<Vertex> plate(with.begin()+bare.size(),with.end());
                if(reference.empty())reference=plate;
                check(reference.size()==plate.size(),"inconsistent plate size");
                const auto delta=plate.front().p-reference.front().p;
                for(size_t i=0;i<plate.size();i++) {
                    const auto &a=plate[i],&b=reference[i];
                    check(lengthSq(a.p-b.p-delta)<1.e-12f && lengthSq(a.c-b.c)==0 &&
                          lengthSq(a.n-b.n)<1.e-12f && a.material==b.material,"magazine must only translate");
                }
                sights(r,p);
                k.charge=0;
                p.reloadSpan=k.reloadSeconds();
                p.reloadCount=k.capacity();
                for(int i=0;i<=40;i++) {
                    p.reload=p.reloadSpan*(1-i/40.f);
                    pose(r,p);
                }
            }
        }
        check(hosts==(part==QuickMag?6:2),"wrong magazine hosts");
    }
    for(Item f:frames)if(hasCoil(f)) {
        subject=f;
        Player p;
        auto &k=equip(p,f);
        for(int i=0;i<3;i++) {
            k.parts[coilSlot]=windings[i].part;
            r.data.clear();
            const auto ranges=fit::inspect(r,k,{});
            const auto coil=ranges[coilSlot];
            check(coil.first<coil.last && coil.last==ranges[fit::Feed].first,"missing coil");
            float lo=1.f,hi=0;
            int lit=0;
            for(size_t j=coil.first;j<coil.last;j++) {
                const auto &v=r.data[j];
                lo=std::min(lo,v.p.z);hi=std::max(hi,v.p.z);
                if(v.material<.5f)continue;
                ++lit;
                check(i==0?v.c.y>.9f && v.c.x<.15f:
                      i==1?v.c.z>.9f && v.c.x<.15f:
                           v.c.x>.9f && v.c.z<.15f,"wrong winding glass");
            }
            check(lit==(i==1?7:i==2?6:5)*8*6,"unreadable coil turns");
            check(std::abs(lo-.001f*fit::coilStart(f))<.0001f &&
                  std::abs(hi-lo-.001f*fit::coilLength)<.0001f,"unseated coil");
            k.charge=1;k.spent=2;
            DevicePose load{};
            load.added=2;
            check(load.display(k,k.shots())==(3*ticksPerUnit-2)/windings[i].draw,"reload readout");
            k.charge=k.capacity();k.spent=0;
            sights(r,p);
        }
    }
}
void handling(Renderer &r) {
    Player p;
    auto &k=equip(p,subject);
    const auto rest=weaponPoint(p,{},{});
    p.shotAge=.034f;
    pose(r,p);
    const auto kick=weaponPoint(p,{},{});
    check(kick.y>rest.y+.005f && kick.z<rest.z,"recoil direction");
    p.shotAge=k.cooldown();
    check(lengthSq(weaponPoint(p,{},{})-rest)<.0000001f,"sights failed to settle");
    p.shotAge=.318f;
    if(subject==Keel)check(DevicePose(p).slide>.95f,"bolt extraction");
    if(subject==Breaker)check(DevicePose(p).pump>.99f,"pump extraction");
    p.shotAge=2;
    k.charge=0;
    p.reloadCount=k.capacity();
    p.reloadSpan=1.81f*k.reloadSeconds();
    auto at=[&](float t){
        p.reload=p.reloadSpan*(1-t);
        return DevicePose(p);
    };
    for(int i=0;i<=60;i++) {
        auto a=at(i/60.f);
        if(i<60)check(std::abs(a.time-i/60.f)<.00001f,"timing under injury");
        pose(r,p);
        if(subject==Toll)check(lengthSq(a.hinge.at(a.pin)-a.pin)<.00001f,"drifting hinge pin");
    }
    if(subject==Toll) {
        check(at(.29f).open>.99f && at(.53f).added==0 && at(.60f).added==2,"paired extraction");
    } else if(subject==Breaker) {
        for(int n=1;n<=5;n++) {
            p.reloadCount=n;
            p.reloadSpan=k.reloadSeconds(n);
            for(int i=0;i<n;i++) {
                float insertion=.16f+.70f*(i+.5f)/n;
                check(at(insertion-.001f).added==i && at(insertion+.001f).added==i+1,"tube count");
                check(at(insertion).press>.99f,"thumb at gate");
            }
        }
    } else {
        check(at(.33f).draw>.4f && !at(.33f).fresh,"cell extraction");
        check(at(.56f).draw>.4f && at(.56f).fresh,"cell insertion");
        check(at(.68f).added==k.capacity() && at(.82f).rack>.99f,"seat and rack");
    }
    p.changeLoad=1;
    k.charge=k.capacity()-1;
    p.reloadCount=1;
    check(at(.91f).display(k,k.shots())==1,"ammo switch display");
    at(1);
    for(int i=0;i<swings[int(p.grip())].finish;++i) {
        r.data.clear();
        r.device(p,{},Swing{p.grip(),uint8_t(i)});
        validate(r);
    }
}
// The appearance packet must be sufficient for a quiet player. Start
// with a stale shot from another frame, then exercise fitted gestures
// without relying on a firing event or access to that player's inventory.
void carriedWeapons(Renderer &r) {
    for(Item frame:frames)for(bool modified:{false,true}) {
        subject=frame;
        const bool pistol=isSidearm(frame);
        Kit k{frame};
        if(modified) {
            k.parts={pistol?Pinpoint:frame==Keel?Horizon:Prism,hasCoil(frame)?Drum:None,
                     isShotgun(frame)?Choke:Veil,Gyro,Laser,Walnut,pistol?None:Post,
                     pistol?None:Cradle,pistol?None:Lance,
                     isShotgun(frame)?None:pistol?HeelMag:frameAccepts(frame,SpineMag)?SpineMag:WellMag};
            if(hasCoil(frame))k.parts[coilSlot]=DuskCoil;
        }
        check(k.valid(),"observer fixture");
        Actor a{};
        a.hp=maxHealth;a.swing={pistol?Grip::Short:Grip::Long};
        a.weapon={frame,k.parts};a.laser=k.laser();
        const WeaponCue stale{frame==Vesper?Lumen:Vesper,.034f,.5f,1,2};
        auto cue=stale.carriedBy(a);
        check(cue.frame==frame && cue.gun.parts==k.parts &&
              cue.age==2 && cue.remain==0,"stale remote gun");
        for(int stance=0;stance<3;++stance) {
            a.pose=stance;
            for(int sample=0;sample<16;++sample) {
                a.weapon.raised=sample==1;
                cue.age=sample==2?.045f:2.f;
                cue.span=1;cue.rounds=2;
                cue.remain=sample>2?(sample-2)/13.f:0;
                HumanPose pose(a,1.3f,true);
                r.data.clear();r.fieldDevice(pose,cue,a.laser);
                check(pose.gloved && r.data.size()<27000,"missing or over-budget field hands");
                for(int side:{-1,1}) {
                    const auto arm=pose.arm(side);
                    const auto wrist=side>0?pose.triggerWrist:pose.guide;
                    check(lengthSq(wrist-arm.glove)<1.e-6f,"detached glove");
                    check(lengthSq(arm.shoulder-arm.elbow)<.12f && lengthSq(arm.glove-arm.elbow)<.12f,
                          "stretched field arm");
                }
            }
        }
        HumanPose far(a,1.3f,false);
        r.data.clear();r.fieldDevice(far,cue,a.laser,false);
        check(r.data.size()>180 && r.data.size()<1200,"distant weapon detail");
    }
}
void witnesses(Renderer &r,Game &g) {
    auto &a=g.a[1];
    a.hp=100;
    a.swing.grip=isSidearm(subject)?Grip::Short:Grip::Long;
    r.handling={};
    r.casings={};
    Event e{};
    e.who=1;
    e.kind=Sound::Pulse;
    e.tone=frameIndex(subject)+(frameIndex(subject)>=3);
    e.pos=a.pos;
    g.events={e};
    r.weaponEffects(g,0,0);
    check(r.handling[1].frame==subject,"report mapping");
    auto amount=[&]{
        return std::count_if(r.casings.begin(),r.casings.end(),[](auto &h){return h.frame!=None;});
    };
    check(amount()==(subject==Toll?0:1),"ejection timing");
    e.kind=Sound::Mag;
    e.mass=40;
    e.hit=2;
    e.tone=frameIndex(subject);
    g.events={e};
    r.weaponEffects(g,0,0);
    check(amount()==(subject==Toll?2:1),"reload ejection");
    g.events.clear();
    for(int i=0;i<25;++i) {
        const auto &cue=r.handling[1];
        HumanPose pose(a,0,true);
        r.data.clear();
        r.fieldDevice(pose,cue);
        validate(r);
        auto arm=pose.arm(-1);
        check(lengthSq(arm.elbow-arm.glove)<.12f && lengthSq(arm.shoulder-arm.elbow)<.12f,"wrist reach");
        r.weaponEffects(g,.0833f,0);
    }
    for(auto &h:r.casings)if(h.frame!=None) {
        check(lengthSq(h.position()-h.stop)<.000001f,"settled case");
        if(subject!=Toll) {
            e.kind=Sound::Pulse;
            e.tone=frameIndex(subject)+(frameIndex(subject)>=3);
            e.mass=a.pose;
        }
        const auto replay=shellContact(e,g.bits,g.time,h.hand<0);
        check(replay.delay()==h.delay() && dist(replay.contact,h.contact)<.0001f &&
              replay.floor==h.floor,"case clock");
    }
    r.weaponEffects(g,10,0);
    check(amount()==0,"expired case");
}
void brass() {
    auto impact=[](SpentCase h) {
        check(h.frame!=None && h.flight>0 && h.travel<=h.flight,"invalid casing flight");
        h.elapsed=h.flight;
        const auto p=h.position();
        check(dist(h.contact,{p.x,p.z})<.0001f && std::abs(p.y-h.height)<.0001f,
              "audible contact displaced from rendered case");
        h.elapsed+=.25f;
        check(lengthSq(h.position()-h.stop)<.000001f,"unsettled casing");
    };
    Event e{};
    e.kind=Sound::Pulse;
    for(int area:dc::mapSize::rotation) {
        WorldState bits(0,area);
        for(auto f:frames) {
            subject=f;
            e.pos=field::level[area];
            e.bearing=0;
            e.tone=frameIndex(f)+(frameIndex(f)>=3);
            for(int pose=0;pose<3;pose++) {
                e.mass=pose;
                auto h=shellContact(e,bits,20);
                if(f==Toll) {
                    check(h.frame==None,"early break-action ejection");
                    continue;
                }
                impact(h);
                check(h.frame==f && std::abs(h.delay()-shellDelay(f,pose))<.0001f,"level ground delay");
                check(h.contact.x>e.pos.x,"wrong case direction");
                check(shellContact(e,bits,20,1).frame==None,"duplicate casing");
            }
        }
        subject=Lumen;
        e.tone=e.mass=0;
        auto &door=world(bits).doors.front();
        const Vec axis=door.crosswise?Vec{1,0}:Vec{0,1};
        e.pos=door+axis*.55f;
        e.bearing=door.crosswise?128:192;
        auto closed=shellContact(e,bits,10);
        impact(closed);
        check(closed.travel<closed.flight*.45f && !inside(closed.contact,door.shape(),.02f),
              "shell crossed shut gate");
        bits.doors=1;
        auto open=shellContact(e,bits,10);
        impact(open);
        check(open.travel==open.flight && dist(open.contact,closed.contact)>.65f,"gate never cleared");

        // Stand on dry ground near a wet road edge. Use the surface at
        // the point of impact, with the storm level at the future tick.
        constexpr Vec dry[]={{-1,-.5f},{3.5f,-5.5f},{2,0},{-2,35.5f},{-32,-97}};
        static_assert(std::size(dry)>=districtCount);
        e.pos=dry[area];
        e.bearing=0;
        weatherTest::opening(bits,storm::Sky::Rubine);
        auto splash=shellContact(e,bits,2200);
        impact(splash);
        check(rainfall::surface(e.pos,bits,2200)!=Waterway && splash.floor==Waterway,
              "splash chosen at shooter");
        splash.elapsed=splash.flight+.058f;
        check(lengthSq(splash.position()-splash.stop)<.00001f,"bounce on water");
    }

    // The Vault Intake dispatch counter in Highcross catches a spent cell.
    WorldState bits{};
    e.pos={195.638f,-133.432f};
    check(!blocked(e.pos,bits,.45f),"blocked ejection stance");
    e.bearing=128;
    auto ledge=shellContact(e,bits,100);
    impact(ledge);
    check(ledge.height-elevation(ledge.contact,bits)>.88f && ledge.flight<.30f,"missed counter");
    subject=Toll;
    e.pos=field::level[bits.district];
    e.kind=Sound::Mag;
    e.tone=frameIndex(Toll);
    e.mass=28;
    e.hit=2;
    e.timbre=1;
    const auto left=shellContact(e,bits,100);
    const auto right=shellContact(e,bits,100,1);
    impact(left);
    impact(right);
    check(left.contact.x<e.pos.x && right.contact.x>e.pos.x,"paired casings");
    check(std::abs(left.delay()-(1.4f*.24f+.42f))<.001f,"delayed hinge contact");
    e.hit=1;
    check(shellContact(e,bits,100,1).frame==None,"spurious second extraction");
    e.kind=Sound::Handling;
    check(shellContact(e,bits,100).frame==None,"casing from handling cue");
}
// Compare the beam strip to the actual diameter and normal of the pink
// glass in the drawn triangles. This catches errors in either transform,
// including a barrel that moves separately from the stock.
void checkRail(Renderer &r,Game &g,const View &v,float distance,float focal,float cant) {
    const auto &a=g.a[0];
    const auto at=a.view();
    const bool observer=distance>0;
    const auto eye=V3{at.x+distance,a.eye(g.bits),at.z};
    r.data.clear();
    r.drawLasers(g,observer?1:0,v,eye,focal,cant);
    check(r.data.size()>=12,"missing shaft in motion");
    auto centreAt=[&](int i,int j) {
        V3 p=(r.data[i].p+r.data[j].p)*.5f;
        if(observer)return p-V3{0,elevation(a.pos,g.bits),0};
        p=p-eye;
        const float f=p.x*std::sin(v.yaw)-p.z*std::cos(v.yaw);
        const float x=p.x*std::cos(v.yaw)+p.z*std::sin(v.yaw);
        const float y=p.y*std::cos(v.pitch)-f*std::sin(v.pitch);
        const float c=std::cos(cant),s=std::sin(cant),k=focal/View::deviceFocal;
        return V3{(x*c-y*s)*k,(x*s+y*c)*k,f*std::cos(v.pitch)+p.y*std::sin(v.pitch)};
    };
    const auto lens=centreAt(0,5);
    const auto forward=V3::unit(centreAt(1,2)-lens);
    if(!observer && !a.swing.frame && !v.ads && !v.gait.move && !g.p[0].reload) {
        const auto zero=lens+forward*((14-lens.z)/forward.z);
        check(zero.x*zero.x+zero.y*zero.y<.000004f,"hip fire laser lost its zero");
    }
    r.data.clear();
    if(observer)r.human(a,g.time*tick,{eye.x,eye.z},0,{},1,-1,&r.handling[0]);
    else r.device(g.p[0],v,a.swing);
    for(size_t i=0;i<r.data.size();i+=3) {
        const auto &t=r.data[i];
        if(t.material!=1 || lengthSq(t.c-pink)>1.e-8f)continue;
        for(int j=0;j<3;++j) {
            const V3 mid=(r.data[i+j].p+r.data[i+(j+1)%3].p)*.5f;
            if(lengthSq(mid-lens)<1.e-7f && lengthSq(t.n-forward)<1.e-6f)return;
        }
    }
    check(false,observer?"remote beam missed lens or axis":"local beam missed lens or axis");
}

void muzzleCover() {
    static_assert(sizeof(Event)==28,"Muzzle ID must fit the original wire layout");
    for(int area:mapSize::rotation) {
        const auto &gates=world(WorldState{0,uint8_t(area)}).doors;
        for(int i=0;i<int(gates.size());++i)for(float direction:{-1.f,1.f}) {
            WorldState bits{0,uint8_t(area)};
            const auto &gate=gates[i];
            const Vec axis=gate.crosswise?Vec{1,0}:Vec{0,1};
            const Vec side{-axis.z,axis.x};
            const Vec p=gate+axis*(direction*1.6f);
            const V3 eye{p.x,elevation(gate,bits)+1.4f,p.z};
            auto covered=[&](float offset) {
                MuzzleCover cover(bits,eye);
                const Vec test=gate+side*offset-p;
                for(int i=0;i<cover.count;i++) {
                    auto box=cover.bounds.data()+6*i;
                    if(box[0]<test.x && box[3]>test.x && box[1]<0 && box[4]>0 && box[2]<test.z && box[5]>test.z)
                        return true;
                }
                return false;
            };
            check(covered(0),"closed gate admitted a flash");
            bits.reverse(i);
            bits.position(i,16);
            check(!covered(0) && covered(-gate.width*.38f) && covered(gate.width*.38f),"sliding gate cover");
            bits.position(i,0);
            check(!covered(0) && !covered(gate.width*.38f),"open gate blocked a flash");
        }
    }
    auto energy=[](Item muzzle,Item coil=None){
        Kit k{Lumen};
        k.parts[2]=muzzle;k.parts[coilSlot]=coil;
        return PulseStyle{k.frame,k.reportTone(),muzzle};
    };
    auto stock=energy(None),hush=energy(Hush),veil=energy(Veil),surge=energy(Surge);
    check(stock.flash()==1 && hush.flash()==.23f && veil.flash()==.075f && surge.flash()>1,"muzzle scale");
    check(veil.energy()==stock.energy() && hush.energy()==stock.energy(),"can dimmed the flight mark");
    check(energy(Hush,DuskCoil).flash()<hush.flash() && energy(Veil,RedlineCoil).flash()>veil.flash(),"coil + muzzle");
}
void muzzles(Renderer &r,Game &g) {
    g.a={};g.p={};g.bits={};
    g.events.clear();g.effects.clear();g.switchboard={};
    r.handling={};
    auto &a=g.a[0];
    a.pos=field::level[g.bits.district];
    a.hp=100;
    auto &p=g.p[0];
    p.shotAge=.014f;
    const V3 eye{a.pos.x,a.eye(g.bits),a.pos.z};
    View view;
    view.menu=false;
    constexpr float roll=.16f;
    for(Item gun:frames) {
        r.marks.reset();
        subject=gun;
        equip(p,gun);
        a.swing={p.grip()};
        Event shot{a.pos,1,Sound::Pulse,0,Road};
        shot.tone=frameIndex(gun)+(frameIndex(gun)>=3);
        shot.take=3;
        r.handling={};
        view.flare=1;
        auto keyframe=r.gunfire(g,0,view,eye,1.47f,roll);
        check(keyframe.source==0 && r.handling[0].frame==None,"scripted flare affected raid cues");
        check(!keyframe.flashes[0].fresh,"scripted flare made exhaust");
        view.flare=0;
        g.events={shot};
        r.weaponEffects(g,0,0);
        for(float ads:{0.f,1.f}) {
            view.ads=ads;
            float focal=1.47f+ads*1.76f;
            auto fx=r.gunfire(g,0,view,eye,focal,roll);
            check(fx.count==1 && fx.source==0,"missing muzzle");
            auto &flash=fx.flashes[0];
            check(flash.local && flash.style.frame==gun,"wrong emitter");
            check(flash.light==1.f,"zoom changed world light");
            check(flash.owner==0 && flash.fresh==(ads==0),"exhaust did not follow a single report");
            V3 d=flash.at-eye;
            V3 lens{(d.x*std::cos(roll)-d.y*std::sin(roll))*focal/View::deviceFocal,
                    (d.x*std::sin(roll)+d.y*std::cos(roll))*focal/View::deviceFocal,-d.z};
            check(lengthSq(lens-weaponPoint(p,view,a.swing))<1.e-7f,"flash missed barrel");
            check(std::abs(lengthSq(flash.axis)-1)<.001f,"bad direction");
            r.data.clear();
            fx.glow(r,eye,{1,0,0},{0,1,0},2);
            check(!r.data.empty() && r.data.size()<450,"invalid muzzle budget");
            view.lightning=false;
            auto reduced=r.gunfire(g,0,view,eye,focal,roll);
            check(reduced.flashes[0].light<flash.light*.3f,"flash reduction");
            check(!reduced.flashes[0].fresh,"repeated draw made more exhaust");
            view.lightning=true;
        }
        view.ads=0;
        auto remote=r.gunfire(g,1,view,eye+V3{1,0,-2},1.47f,0);
        check(remote.count==1 && !remote.flashes[0].local,"missing witness flash");
        if(gun==Toll) {
            r.weaponEffects(g,0,1);
            auto second=r.gunfire(g,1,view,eye+V3{1,0,-2},1.47f,0);
            check(second.count==1 && lengthSq(remote.flashes[0].at-second.flashes[0].at)>.001f,
                  "second barrel did not fire");
        }
        g.events[0].timbre=4;
        r.weaponEffects(g,0,0);
        auto sleeve=r.gunfire(g,1,view,eye+V3{1,0,-2},1.47f,0);
        check(sleeve.flashes[0].owner==0 && sleeve.flashes[0].fresh,"witness missed exhaust");
        check(sleeve.count==1 && lengthSq(sleeve.flashes[0].at-remote.flashes[0].at)>.001f,
              "witness flash missed sleeve");
        auto quiet=r.gunfire(g,0,view,eye,1.47f,0);
        check(quiet.source==0 && quiet.flashes[0].light<.25f,"suppressed blast");
        g.events.clear();
        r.weaponEffects(g,.14f,0);
        auto after=r.gunfire(g,0,view,eye,1.47f,0);
        check(after.source==-1,"light outlived ignition");
        r.data.clear();
        r.marks.advance(.14f);
        r.marks.vapour(r,eye,{1,0,0},{0,1,0},2);
        // A second ordinary shell was fired from the other barrel on Toll.
        const size_t shots=gun==Toll?3:2;
        check(r.data.size()==4*shots*6,"missing or duplicated exhaust");
        r.marks.advance(.42f);
        r.data.clear();
        r.marks.vapour(r,eye,{1,0,0},{0,1,0},2);
        check(r.data.empty(),"stale exhaust");
        r.weaponEffects(g,.42f,0);
        check(!r.gunfire(g,0,view,eye,1.47f,0).count,"stale ignition");
    }
    r.handling={};
}
void lasers(Renderer &r,Game &g) {
    // Look north at the closed south shutter of Furnace Control.
    g.bits={0,mapSize::blackpine};
    g.a={};
    g.p={};
    g.events.clear();
    g.effects.clear();
    g.switchboard={};
    g.haunt={};
    g.choir={};
    auto &a=g.a[0];
    const auto &shutter=world(g.bits).doors.at(0);
    a.pos=shutter+Vec{0,4};
    check(!blocked(a.pos,g.bits) && !shutter.crosswise,"laser lane occupied");
    a.hp=100;
    a.swing={Grip::Long};
    const V3 eye{a.pos.x,a.eye(g.bits),a.pos.z};
    const V3 origin=eye+V3{0,-.23f,0};
    const V3 end=origin-V3{0,0,20};
    auto wall=traceLaser(r,g,0,origin,end);
    check(wall.contact && std::abs(wall.end.z-shutter.z)<.2f,"missed shutter");
    auto clear=traceLaser(r,g,0,origin,origin-V3{0,0,1});
    check(!clear.contact && lengthSq(clear.end-origin)>.99f,"air received a dot");
    {
        // The barrel meets the closed shutter. The flash lights the firing
        // side, without a spray of luminous quads through the metal.
        equip(g.p[0],Lumen);
        r.handling[0]={Lumen,0};
        View aim;
        aim.menu=false;
        const V3 close{eye.x,eye.y,wall.end.z+.33f};
        const auto seated=r.gunfire(g,0,aim,close,1.47f,0);
        check(seated.count==1 && seated.source==0,"no light against closed shutter");
        const auto &h=seated.flashes[0];
        check(h.blocked && h.light>0 && !h.fresh && h.at.z>wall.end.z && h.at.z<close.z,
              "barrel crossed shutter");
        r.data.clear();
        seated.glow(r,close,{1,0,0},{0,1,0},2);
        check(r.data.empty(),"clipped barrel drew flash geometry");
        r.handling={};
    }
    auto &target=g.a[1];
    target=a;
    target.pos.z-=3;
    auto body=traceLaser(r,g,0,origin,end);
    check(body.contact && body.end.z>target.pos.z && body.end.z<origin.z-.8f,"passed through actor");
    // Add a thin triangular display panel in the cell between them. Collision
    // alone cannot resolve it. The test uses the same packed data as a bake.
    constexpr int side=mapSize::half/2;
    r.cover.resize(side*side);
    r.coverData.append({});
    r.coverData.order.push_back(0);
    auto setPanel=[&](float z) {
        r.cover.assign(side*side,{});
        r.cover[int((origin.x+mapSize::half)/4)+side*int((z+mapSize::half)/4)]={0,1};
        auto &p=r.coverData.pages.front().front().p;
        const V3 tri[3]{{origin.x-2,eye.y-3,z},{origin.x+2,eye.y-3,z},{origin.x,eye.y+2,z}};
        for(int i=0;i<3;i++) {
            p[3*i]=int16_t(tri[i].x*mapSize::units);
            p[3*i+1]=int16_t(tri[i].y*mapSize::units);
            p[3*i+2]=int16_t(tri[i].z*mapSize::units);
        }
    };
    const float panel=std::round((origin.z-1.6f)*mapSize::units)/mapSize::units;
    setPanel(panel);
    auto face=traceLaser(r,g,0,origin,end);
    check(face.contact && std::abs(face.end.z-panel)<.001f && face.normal.z>.99f,"missed near mesh");

    auto &p=g.p[0];
    auto &kit=equip(p,Lumen);
    View v;
    v.menu=false;
    auto draw=[&](int viewer) {
        r.data.clear();
        V3 camera=viewer ? eye+V3{1,0,-2}:eye;
        r.drawLasers(g,viewer,v,camera,1.47f);
        check(r.data.size()<=144 && r.data.size()%6==0,"beam budget");
        for(auto &b:r.data)check(b.material==7 && b.p.z>=panel-.001f,"beam crossed panel");
        return !r.data.empty();
    };
    check(!draw(0),"laser shown without attachment");
    kit.parts[4]=Laser;
    check(draw(0),"missing local beam");
    check(!draw(1),"beam leaked from local gear");
    a.laser=true;
    check(draw(1),"missing remote beam");
    p.holstered=1;
    check(!draw(0),"laser during holster");
    p.holstered=0;
    a.swing.grip=Grip::Fists;
    check(!draw(1),"beam on empty hands");
    a.swing.grip=Grip::Long;
    setPanel(origin.z-.225f);
    check(!draw(0) && !draw(1),"emitter crossed thin cover");
    r.handling[0]={Lumen,0};
    check(!r.gunfire(g,0,v,eye,1.47f,0).count,"flash crossed thin cover");

    // A replay may identify the lamp mount from a known inventory. A normal
    // observer must not infer a rail from the replicated light bit alone.
    Renderer::RailLight lamp;
    auto &cue=r.handling[0];
    auto lit=[&](){return r.railLight(g,0,target.pos,lamp);};
    a.look|=8;
    a.laser=false;
    kit.parts[items[Torch].slot]=Torch;
    cue={Lumen};
    setPanel(panel);
    check(!lit(),"helmet light mistaken for a rail");
    cue.railTorch=true;
    check(lit() && lamp.owner==0 && lamp.lens.z<origin.z-.24f &&
          std::abs(lengthSq(lamp.axis)-1)<.001f,"missing rail light");
    const auto still=lamp;
    r.data.clear();
    r.lampHaze(g,eye+V3{1,0,0},lamp);
    check(!r.data.empty() && r.data.size()<=60 && r.data.size()%6==0,"torch beam budget");
    for(auto &b:r.data)
        check(b.material==7 && std::isfinite(lengthSq(b.p)) && b.p.z>=panel-.001f,
              "torch scattered through the panel");
    cue.age=.043f;
    check(lit() && lengthSq(lamp.lens-still.lens)>.000001f,"rail missed recoil");
    a.look&=~8;
    check(!lit(),"torch visible while off");
    a.look|=8;
    setPanel(origin.z-.225f);
    check(!lit(),"torch emitter crossed thin cover");
    a.look&=~8;
    a.laser=true;
    cue={};
    r.cover.clear();
    r.coverData.clear();
    v.yaw=a.yaw=.28f;
    v.pitch=a.pitch=.105f;
    a.lean=.13f;
    for(Item frame:frames) {
        subject=frame;
        p={};
        auto &k=equip(p,frame);
        k.parts[4]=Laser;
        a.pose=0;
        a.swing={p.grip()};
        auto sample=[&](float focal=1.47f) {
            r.handling[0]={frame,p.shotAge,p.reload,p.reloadSpan,p.reloadCount};
            for(float d:{0.f,2.f,29.f})checkRail(r,g,v,d,focal,.12f);
        };
        sample();
        v.gait.move=.86f;
        v.gait.phase=1.1f;
        v.gait.run=.74f;
        sample();
        v.gait={};
        v.ads=1;
        p.shotAge=.047f;
        sample(3.61f);
        p.shotAge=2;
        v.ads=0;
        k.charge=0;
        p.reloadCount=k.capacity();
        p.reloadSpan=k.reloadSeconds(p.reloadCount);
        for(int i=0;i<=30;++i) {
            p.reload=p.reloadSpan*(1-i/30.f);
            sample();
        }
        p.reload=p.reloadSpan=p.reloadCount=0;
        k.charge=k.capacity();
        const auto &s=a.swing.rule();
        // A miss follows through. A hit holds briefly and springs back.
        for(bool contact:{false,true})for(int t=1;t<s.finish;++t) {
            a.swing.frame=t;
            a.swing.contact=contact && t>=s.strike?s.strike:0;
            sample();
        }
        a.swing={p.grip()};
        for(int stance:{1,2}) {
            a.pose=stance;
            sample();
        }
    }
    check(g.effects.empty() && g.events.empty() && target.hp==100,"aim altered raid");
}
} // namespace

int main() {
    auto game=std::make_unique<Game>(1986);
    auto renderer=std::make_unique<Renderer>();
    surfaceDetail(*renderer);
    check(reportFrame(3)==None && reportFrame(255)==None,"invalid report");
    for(Item frame:frames) {
        subject=frame;
        sockets(*renderer);
        handling(*renderer);
        witnesses(*renderer,*game);
    }
    carriedWeapons(*renderer);
    magazines(*renderer);
    brass();
    muzzleCover();
    muzzles(*renderer,*game);
    subject=Laser;
    lasers(*renderer,*game);
    std::cout<<"Eight frames, sockets, sightlines, cycles, witnesses, lasers, rail lights and spent cases checked\n";
}
