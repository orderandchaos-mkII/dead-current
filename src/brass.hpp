#pragma once
#include "puddles.hpp"
#include "vec3.hpp"

namespace dc {
// Time from trigger to extraction. Toll waits for the hinge to open.
constexpr float shellEjection(Item frame,float reloadSpan=0) {
    return frame==Toll ? .24f*reloadSpan : frame==Keel ? .26f : frame==Breaker ? .32f : 0.f;
}
constexpr float shellDelay(Item frame,int pose) {
    return shellEjection(frame)+(pose==2 ? .28f : pose==1 ? .42f : .52f);
}

// Reports still identify a frame for ambient fire and NPCs.
// The legacy fourth report belongs to patrols, outside the equipment set.
constexpr Item reportFrame(int tone) {
    return tone<0 || tone>frameCount || tone==3 ? None : frames[tone-(tone>3)];
}
struct WeaponCue {
    Item frame=None;
    float age=2, remain=0, span=0;
    int rounds=0;
    uint8_t timbre=0;
    unsigned seed=0;
    bool vented=false;
    bool railTorch=false;
    HeldWeapon gun{};
    Item muzzle=None;
    WeaponCue forGrip(bool compact) const {
        return isFrame(frame) && compact==isSidearm(frame) ? *this : WeaponCue{compact?Kite:Lumen};
    }
    // A report supplies timing, never ownership. Discard the old cycle
    // immediately when another gun replaces it, even within one grip.
    WeaponCue carriedBy(const Actor &a) const {
        const bool compact=a.swing.grip==Grip::Short;
        if(!isFrame(a.weapon.frame) || isSidearm(a.weapon.frame)!=compact)return forGrip(compact);
        auto cue=frame==a.weapon.frame?*this:WeaponCue{a.weapon.frame};
        cue.gun=a.weapon;
        cue.railTorch=(a.look&8) && a.weapon.parts[items[Torch].slot]==Torch;
        return cue;
    }
};
struct SpentCase {
    Item frame=None;
    V3 start{},stop{};
    Vec contact{};
    Floor floor=Road;
    float elapsed=0, flight=0, spin=0, hand=1;
    float extraction=0, travel=0, height=0;
    int owner=-1;
    bool local=false;
    float delay() const {return extraction+flight;}
    float handoff() const {return local ? std::min(flight*.91f,hand<0?.26f:.156f) : 0.f;}
    V3 position() const;
};

// Resolve this once from the replicated event. The mixer and the renderer
// can consume it independently, even after the shooter has turned or died.
inline SpentCase shellContact(const Event &e,WorldState bits,int tickNow,int index=0) {
    const bool load=e.kind==Sound::Mag;
    if(!load && e.kind!=Sound::Pulse)return {};
    const Item frame=load ? (e.tone<frameCount?frames[e.tone]:None) :
                     e.tone==3 ? Vesper : reportFrame(e.tone);
    if(!isFrame(frame) || load!=(frame==Toll) || index<0 ||
       index>=(load?std::min(2,int(e.hit)):1))return {};
    SpentCase h;
    h.frame=frame;
    h.owner=e.who;
    h.hand=index?-1:1;
    h.extraction=shellEjection(frame,load?e.mass*.05f:0.f);
    h.elapsed=-h.extraction;
    h.spin=std::fmod((e.who*43+e.take*7+index*13+frame)*.73f,2*pi);

    const float yaw=e.bearing*(pi/128);
    const Vec across=right(yaw),along=front(yaw);
    const int pose=load?e.timbre:e.mass;
    const float nominal=shellDelay(frame,pose)-shellEjection(frame);
    const float radius=isShotgun(frame)?.0155f:.010f;
    const float margin=isShotgun(frame)?.041f:.024f;
    const float portHeight=pose==2?.32f:pose==1?.889f:1.469f;
    const Vec port=e.pos+along*.273f+across*(load?.05f*h.hand:.127f);
    h.start={port.x,elevation(e.pos,bits)+portHeight,port.z};
    const Vec speed=(across*(h.hand*(1.32f+.26f*std::sin(h.spin)))+
                     along*(-.43f+.38f*std::cos(h.spin)))*(1/.52f);
    constexpr float gravity=8.27f; // half the downward acceleration
    const float rise=gravity*nominal-(portHeight-radius)/nominal;
    auto altitude=[&](float t){return h.start.y+t*(rise-gravity*t);};

    // Sweep a tumbling rim, including the live pair of leaves. A side
    // impact kills the sideways travel. A top face catches the case at
    // counter height instead of letting the clink fall through to the road.
    auto clip=[&](const Ray &r,float &nearest,bool &top) {
        auto visit=[&](Block b) {
            b.w+=2*margin;
            b.d+=2*margin;
            b.y-=radius;
            b.h+=2*radius;
            float lo,hi;
            if(!r.intersectWorld(b,bits,lo,hi) || lo>=nearest)return;
            nearest=lo;
            top=r.h<r.y && r.y+(r.h-r.y)*lo>=elevation(b,bits)+b.y+b.h-.0001f;
        };
        spatial(bits).visitSolids(r.a,r.b,visit);
#ifdef DC_FULL_DISTRICTS
        if(bits.liftTravel<44)visit(bits.shutter());
#endif
        const auto &doors=world(bits).barriers();
        for(int i=0;i<int(doors.size());++i) {
            if(std::abs(doors[i].x-r.a.x)>doors[i].width+.5f ||
               std::abs(doors[i].z-r.a.z)>doors[i].width+.5f)continue;
            gateContact(bits,i,doors[i],[&](const Block &leaf){visit(leaf);return false;});
        }
    };
    const float step=nominal/10;
    h.travel=nominal*2;
    bool shelf=false;
    for(int i=0;i<20;i++) {
        const float a=i*step,b=(i+1)*step;
        Ray r{port+speed*std::min(a,h.travel),port+speed*std::min(b,h.travel),altitude(a),altitude(b)};
        float hit=1;
        bool top=false;
        clip(r,hit,top);
        if(hit<1 && !top) {
            // Back off by a millimetre and repeat this short chord with
            // only its downward motion. This also handles shut gates.
            h.travel=std::min(h.travel,a+std::max(0.f,hit*step-.0005f));
            r.b=port+speed*h.travel;
            hit=1;
        }
        const float groundHit=Ray{r.a,r.b,r.y-radius,r.h-radius}.terrainHit(bits);
        if(groundHit<hit){hit=groundHit;top=false;}
        if(hit==1 && i!=19)continue;
        h.flight=a+hit*step;
        h.travel=std::min(h.travel,h.flight);
        h.contact=port+speed*h.travel;
        h.height=top ? r.y+(r.h-r.y)*hit : elevation(h.contact,bits)+radius;
        shelf=top;
        break;
    }
    // Interior slabs are above the terrain grid. Raise the whole path
    // when landing on a floor, keeping its flight time and speed intact.
    float slab=room(h.contact,bits)>=0 ? .028f : 0.f;
#ifdef DC_FULL_DISTRICTS
    const auto &map=trial::layout(bits.district);
    if(!shelf && !slab)for(const auto &space:map.interiors)if(space.contains(h.contact)) {
        slab=!map.receivers.empty() && space.contains(map.receivers.front().pos) ? 4/64.f : 2/64.f;
        break;
    }
#endif
    if(!shelf){h.start.y+=slab;h.height+=slab;}
    h.floor=rainfall::surface(h.contact,bits,tickNow+int(std::round(h.delay()/tick)));
    h.stop={h.contact.x,h.height,h.contact.z};
    if(!shelf && h.floor!=Waterway && h.travel==h.flight) {
        const Vec end=h.contact+speed*.051f;
        const float y=elevation(end,bits)+radius+slab;
        bool top=false;
        float hit=1;
        clip({h.contact,end,h.height,y},hit,top);
        if(hit==1 && std::abs(y-h.height)<.022f && inDistrict(end,0,bits.district))
            h.stop={end.x,y,end.z};
    }
    return h;
}
} // namespace dc
