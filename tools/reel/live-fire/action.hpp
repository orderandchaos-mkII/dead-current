#pragma once
#include "device-reel.hpp"
#include <stdexcept>

// First-person negative. Positions in district metres, cues in 60 Hz host
// ticks. The other unit replays these inputs with a moving spectator.
namespace dc::livefire {
struct Scene {
    const char *name;
    Item gun;
    int district;
    Vec mark;
    float eighths;
    int time,coat;
    bool night;
    float heading() const {return eighths*pi/4;}
};
// Active districts only. Keep the subjects on open lanes with sufficient
// side clearance for the low tracking camera and the first-person strafe.
constexpr Scene scenes[]{
    {"vesper",Vesper,mapSize::highcross,{-185,-282},2,2310,1,false},  // Laundry Road
    {"kite",Kite,mapSize::highcross,{16,-26},0,2074,4,false},         // Station Avenue
    {"morrow",Morrow,mapSize::blackpine,{34,-127},.85f,1680,3,false}, // Charge Road
    {"lumen",Lumen,mapSize::blackpine,{-127,-301},-1.9f,2480,2,true}, // Log Deck
    {"keel",Keel,mapSize::blackpine,{143,278},2,2180,0,true},         // Test Gallery
    {"breaker",Breaker,mapSize::highcross,{-119,102},-2.3f,1195,1,true}, // Market Road
    {"shrike",Shrike,mapSize::blackpine,{20,-180},2,1920,4,true},     // Melt Shop
    {"toll",Toll,mapSize::highcross,{-36,8},2,2560,0,false},          // West Concourse
    {"kiln",Vesper,mapSize::blackpine,{84,10},-2.9f,1380,1,false}     // North Post
};
constexpr int length=288;
inline float ease(float n,float begin,float end){
    float t=clamp((n-begin)/(end-begin),0.f,1.f);
    return t*t*(3-2*t);
}
inline float bearing(Vec a,Vec b){return std::atan2(b.x-a.x,a.z-b.z);}
struct Unit {
    const Scene &s;
    Game &g;
    Actor &a;
    Player &p;
    Input &in;
    View v;
    int lead=clients+1,other=clients+3;
    bool finale;
    Vec along,across;
    Vec spot(float f,float side=0)const{return s.mark+along*f+across*side;}
    void lamp(float depth,float side,Item type) {
        int k=type==Flare?0:1;
        g.beacons[k]={spot(depth,side),g.time+390,type};
    }
    void hollow(int id,Hollow type,float f,float x,int hp) {
        auto &actor=g.a[id];auto &b=g.bots[id];
        actor={};actor.pos=spot(f,x);actor.hp=hp;actor.faction=2;
        actor.look=uint8_t(type<<4);
        actor.yaw=bearing(actor.pos,a.pos);
        b={};b.home=b.goal=actor.pos;
    }
    void rival(int id,float f,float x,Item gun,float wait) {
        auto &actor=g.a[id];auto &b=g.bots[id];
        actor={};actor.pos=spot(f,x);actor.hp=100;actor.faction=1;
        actor.look=uint8_t((id%3)<<4);actor.yaw=bearing(actor.pos,a.pos);
        b={};b.home=b.goal=b.station=actor.pos;
        b.sentry=true;b.patrol=a.pos;b.watchYaw=actor.yaw;b.post=0;
        b.cd=wait;b.issued={gun};b.issued.charge=b.issued.capacity();
    }
    void ox(float gap){
        lead=firstVisitor;
        auto &actor=g.a[lead];
        actor={};actor.pos=spot(gap);actor.hp=125;actor.faction=2;
        actor.look=uint8_t((int(Visitor::Kiln)<<4)|8);actor.yaw=s.heading()+pi;
        actor.animate(Gesture::Rest,0);
        g.bots[lead].home=g.bots[lead].goal=actor.pos;
        g.encounter[0].start=actor.pos;g.encounter[0].nextCall=g.time+35;
        g.provoke(lead,0,a.pos);
    }
    Unit(const Scene &scene,Game &game):s(scene),g(game),a(g.a[0]),p(g.p[0]),in(g.input[0]),
      finale(string(s.name)=="kiln"),along(front(s.heading())),across(right(s.heading())) {
        if(!g.selectDistrict(s.district)||!g.command(0,Command::dress(s.coat,wear::Outfit::issue(s.coat))))
            throw std::runtime_error("Cannot stage "+string(s.name));
        auto &gear=g.user[0].gear;
        gear={};gear.active=isSidearm(s.gun)?Holster:Sling;
        gear.worn[Head-Head]=Visor;gear.worn[Body-Head]=Weave;
        auto &gun=gear.arms[gear.active];
        gun={s.gun,deviceReel::direction(s.gun).parts};
        if(s.night)gun.parts[items[Torch].slot]=Torch;
        gun.charge=gun.capacity();
        gear.set(0,gun.ammo(),false,0,std::min(gun.capacity(),maxStack(gun.ammo())));
        if(!gun.valid()||!g.command(0,{Action::Deploy}))throw std::runtime_error("Invalid loadout");
        for(int j=clients;j<actors;j++){g.a[j]={};g.bots[j]={};}
        g.nextRival=g.relief.checkAt=g.relief.horrorAt=g.relief.waveAt=g.relief.musterAt=limit;
        g.events.clear();g.effects.clear();g.encounter={};g.invocation={};g.haunt={};
        g.switchboard={};g.beacons={};g.bolts={};g.choir={};g.pursuit={};
        g.night=s.night;g.time=s.time;g.round=2070+frameIndex(s.gun);
        a.pos=s.mark;
        a.yaw=v.yaw=in.yaw=s.heading();
        v.menu=false;v.quality=View::Ultra;v.optic=p.kit().zoom()>0;
        v.zoom=v.optic?std::max(p.kit().minZoom(),1.75f):1.32f;
        v.time=g.time*tick;v.pitch=-.048f;
        g.appearance(0);
        if(s.night && (!g.command(0,{Action::Light,0}) || !p.torch ||
                      !p.kit().has(Torch) || p.gear.helmetMod==Torch || p.vision))
            throw std::runtime_error("Cannot light the weapon rail in "+string(s.name));
        if(finale) {
            ox(15.4f);lamp(11,-2.7f,Flare);
        } else switch(s.gun) {
        case Vesper:
            hollow(lead,Rasp,8,-.55f,87);hollow(other,Venin,12,.94f,127);
            lamp(3.7f,-2.4f,Glowstick);break;
        case Kite:
            hollow(lead,Halo,11,-.41f,100);break;
        case Morrow:
            hollow(lead,Venin,7.8f,-1.07f,93);
            lamp(6,2,Flare);break;
        case Lumen:
            rival(lead,10,-.88f,Shrike,.38f);rival(other,15,.95f,Vesper,1.13f);
            lamp(7,-2,Glowstick);break;
        case Keel:
            rival(lead,19,.3f,Vesper,1.32f);
            lamp(20.5f,2.9f,Flare);
            break;
        case Breaker:
            rival(lead,6.4f,.2f,Lumen,.4f);rival(other,7.75f,-1.75f,Shrike,1.11f);
            g.a[lead].hp=76;
            lamp(5,.99f,Glowstick);break;
        case Shrike:
            hollow(lead,Halo,11,-.16f,202);hollow(other,Rasp,13.4f,2.21f,145);
            lamp(10.2f,1.86f,Flare);break;
        case Toll:
            hollow(lead,Venin,6.9f,-.06f,195);lamp(4,-1.93f,Flare);break;
        default:break;
        }
    }
    void aim(int id,float height,float rate=.175f) {
        auto &actor=g.a[id];
        Vec pos=actor.pos;
        const float range=std::max(.1f,dist(pos,a.pos));
        float yaw=bearing(a.pos,pos);
        float pitch=std::atan2(actor.floor(g.bits)+height-.49f*actor.crouch()+
            std::min(.58f,actor.jump)+p.kit().pulse().drop(range)-a.eye(g.bits),range);
        in.yaw+=clamp(std::remainder(yaw-p.kick.shift.x*.75f-in.yaw,2*pi)*rate,-.066f,.066f);
        in.pitch+=clamp((pitch-p.kick.shift.z*.77f-in.pitch)*rate,-.06f,.06f);
    }
    void advance(int n) {
        g.effects.clear();g.events.clear();
        in={v.yaw,v.pitch};
        auto &b=g.a[lead];
        int mark=lead;
        int load=185;
        if(!n){in.yaw+=s.gun==Kite?.056f:-.275f;in.pitch=.11f;}
        if(finale){
            in.z=n<35?1:n>84&&n<180?-1:0;
            in.x=n>=66&&n<100?1:0;
            aim(lead,1.28f+.14f*std::sin(n*.075f),.158f);
            in.fire=(n>=45&&n<89)||(n>=104&&n<212);
            load=237;
        } else switch(s.gun){
        case Vesper:
            mark=n>61?other:lead;
            in.z=n<33||n>136;
            in.x=n>=41&&n<70?1:0;
            aim(mark,1.06f,n<21?.132f:.219f);
            in.fire=(n>=23&&n<62)||(n>=78&&n<135);
            load=142;
            break;
        case Kite:
            // Put the six shots on consecutive quarter notes at 150 BPM.
            aim(lead,1.44f,n<45?.144f:.199f);
            in.x=n>=49&&n<82?-1:0;
            in.fire=n>=31&&n<=151&&(n-31)%24==0;load=155;
            break;
        case Morrow:
            in.z=n<49;
            in.x=n>93&&n<125?-1:0;
            aim(lead,1.11f,n<20?.106f:.165f);
            in.fire=n==46||n==89||n==134;load=154;
            break;
        case Lumen:
            mark=n>83?other:lead;
            in.z=n<33||n>=96;
            in.x=n>=42&&n<83?1:0;
            aim(mark,1.32f,n>83?.217f:.25f);
            in.fire=(n>=33&&n<84)||(n>=103&&n<160);
            in.ads=n>=92&&n<154;
            load=169;
            break;
        case Keel:
            in.z=n<39;
            aim(lead,1.61f,n<56?.056f:.219f);
            in.ads=n>=49&&n<117;
            in.fire=n==105;load=209;
            break;
        case Breaker:
            mark=n>56?other:lead;
            aim(mark,1.26f,.162f);
            in.z=n<29|| (n>53&&n<76);
            in.x=n>62&&n<101?-1:0;
            in.fire=n==41||n==97||n==158;load=184;
            break;
        case Shrike:
            // Step away from the Melt Shop machinery as the Rasp charges.
            in.z=n<45?1:n>=108&&n<154?-1:0;
            in.x=n>=35&&n<68?1:n>=108&&n<115?-1:0;
            mark=n>=80?other:lead;
            aim(mark,1.15f,.163f);
            in.fire=(n>=28&&n<82)||(n>=94&&n<148);
            load=177;
            break;
        case Toll:
            aim(lead,1.01f,.137f);
            in.z=n<35;
            in.fire=n==50||n==81||n==211;
            load=107;
            break;
        default:break;
        }
        if(n==load)g.command(0,{Action::Reload});
        if(n>=load){
            in.yaw=v.yaw+.0045f*std::sin(.043f*(n-load));
            in.pitch=v.pitch+.055f*(ease(n,load,load+64)-ease(n-1,load,load+64));
        }
        if(b.hp<=0&&mark==lead&&n>135&&!in.fire)in.x=0;
        v.yaw=in.yaw;v.pitch=in.pitch;
        g.step();
        v.time+=tick;v.gait.update(a,p,in,v.yaw,tick,g.held(0));
        v.ads+=(float(in.ads)-v.ads)*(1.f-std::exp(-tick*19.f));
        v.flare=std::max(0.f,v.flare-tick*8);
        v.hurt=std::max(0.f,v.hurt-tick*2);
        if(p.hitTick&&g.time+1>=p.hitTick)v.hurt=std::max(v.hurt,.35f*std::exp(-.0525f*(g.time+1-p.hitTick)));
        for(auto e:g.events)if(e.who==0&&e.kind==Sound::Pulse)v.flare=1;
    }
};
} // namespace dc::livefire
