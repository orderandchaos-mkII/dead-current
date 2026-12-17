#pragma once
#include "visitor-stills.hpp"

namespace dc {
// Fixed lights, bearing and eye height for repeatable comparisons. The
// strike is on the next roll and runs the raid simulation in real time.
inline void kilnPlates(App &app,const string &folder) {
    VisitorFilm reel(app,folder,"kiln",false);
    reel.reset();
    auto &g=app.game;
    VisitorScene set(g,Visitor::Kiln);
    auto &v=g.a[firstVisitor],&eye=g.a[0];
    v.pos={.01f,.36f};
    v.yaw=pi;
    g.time=826;
    g.p[0].exits=0;
    g.haunt={};g.beacons={};
    auto frame=[&](string name,float theta,float high,float range,float level,float zoom,int quality=3){
        eye.pos=v.pos+Vec{std::sin(theta),std::cos(theta)}*range;
        eye.jump=high-1.62f;
        View cam{};cam.menu=false;cam.quality=quality;cam.ads=quality==0?0:1;cam.zoom=zoom;
        eye.yaw=cam.yaw=std::atan2(v.pos.x-eye.pos.x,eye.pos.z-v.pos.z);
        cam.pitch=std::atan2(level+elevation(v.pos,g.bits)-eye.eye(g.bits),range);
        cam.time=g.time*tick;
        constexpr int w=1280,h=720;
        app.scene.render(g,0,cam,w,h);
        Sheet image(w,h);image.take(0,0,w,h);image.save(folder+"kiln-"+name);
    };
    frame("front",.117f,.77f,5.6f,1.264f,2.06f);
    frame("profile",1.574f,1.22f,5.86f,1.25f,2.18f);
    frame("rear",3.56f,1.62f,5.83f,1.26f,2.12f);
    frame("three",-.81f,.84f,5.76f,1.26f,1.97f);
    frame("top",.58f,4.124f,4.52f,1.36f,1.897f);
    frame("skull",.12f,1.321f,4.39f,1.379f,2.49f);
    frame("eco",.16f,1.12f,5.63f,1.269f,1.91f,0);
    frame("eco-near",.11f,1.55f,9.07f,1.241f,1.f,0);
    frame("eco-far",.11f,1.55f,9.61f,1.241f,1.f,0);
    v.animate(Gesture::Coil,.94f);
    frame("brace",.45f,.77f,5.4f,1.217f,1.906f);
    v.animate(Gesture::Strike,.43f);v.jump=.37f;v.focusHeight=43;
    frame("charge",1.24f,1.286f,4.671f,1.429f,1.47f);
    v.jump=0;
    v.animate(Gesture::Land,.21f);
    frame("vent",1.01f,1.343f,6.64f,1.24f,1.61f);
    frame("head-on",.27f,1.04f,6.26f,1.23f,1.75f);
    v.animate(Gesture::Land,.471f);
    frame("exposed",-.326f,.73f,5.3f,1.205f,1.846f);
    frame("eco-open",.11f,1.55f,9.61f,1.241f,1.f,0);
    v.look|=2;
    v.animate(Gesture::Land,.21f);
    frame("cold",.44f,.913f,5.39f,1.221f,1.853f);
    // A long lens should preserve the ribs across the old 15 m cutoff.
    v.look&=~2;
    v.pos={.01f,62.74f};
    v.animate(Gesture::Rest,0);
    for(bool far:{false,true}) {
        float range=far?15.24f:14.76f;
        frame(far?"long-far":"long-near",.134f,1.51f,range,1.291f,range*.355f);
    }
}

// Four takes from the raid simulation. A moving camera never participates
// in targeting. The last shot is a staged fatal hit on the open firebox.
inline void kilnStudy(App &app,const string &folder,bool film) {
    VisitorFilm reel(app,folder,"kiln",film);
    auto &g=app.game;
    for(int take=0;take<4;take++) {
        reel.reset();
        VisitorScene scene(g,Visitor::Kiln);
        auto &v=g.a[firstVisitor],&q=g.a[0],&eye=g.a[1];
        auto &b=g.bots[firstVisitor];
        if(take==0) {
            v.pos={.01f,62.74f};q.pos={.01f,78.67f};g.time=518;
        } else if(take==2) {
            q.pos={42,55};v.pos={42,49.5f};g.time=654;
        } else if(take==3) {
            v.pos={.01f,64.9f};q.pos={.01f,71.22f};g.time=527;
        }
        // A distant survivor keeps the simulation ticking if the vent
        // kills its target. A solo raid would freeze on the death screen.
        g.a[2].hp=100;
        g.a[2].pos=world(g.bits).spawns.front();
        v.yaw=pi+(take==3?1.886f:0);
        b.home=b.goal=g.encounter[0].start=v.pos;
        b.until=g.time+380;
        g.encounter[0].nextCall=g.time+1;
        g.p[0].torch=g.p[0].vision=0;
        q.look&=~8;
        const int corpse=int(g.loot.size());
        bool dropped=false,cooled=false,moving=false;
        for(int f=0;f<240;f++) {
            const float time=f/239.f,pan=Haunting::curve(time);
            if(!take) {
                if(f==19)b.goal=v.pos+Vec{.11f,5.943f};
                g.step();
            } else scene.step(f);
            moving|=v.speed>1;
            cooled|=(v.look&2)!=0;
            int age=f-scene.first;
            if(take==3 && scene.release && age==59) {
                // Set up a finishing shot. Trace it through the same volumes
                // as a normal round, including material and impulse response.
                const auto core=bodyPoint(v,Zone::Chest,g.time);
                const auto &weapon=g.p[0].kit();
                const auto round=weapon.pulse();
                Ray ray{q.view(),core.pos,q.eye(g.bits),core.y+elevation(v.pos,g.bits)};
                auto shot=g.sweep(0,ray,round,g.bits);
                if(shot.target!=firstVisitor || shot.zone!=Zone::Chest)
                    throw std::runtime_error("Kiln finishing shot missed the firebox");
                v.hp=1;
                g.pulseDamage(0,shot,round.power*round.retained(shot.distance),
                              Impact::Standard,chargeHarm(weapon.ammo()));
                g.effect(shot.trail);
                g.emit(Sound::Pulse,0,q.pos,1,0,true);
            }
            View cam{};cam.quality=3;cam.ads=1;cam.zoom=1.71f;
            Vec focus=v.pos;
            float high=1.189f+.67f*v.jump;
            if(take==0) {
                float theta=2.218f-1.887f*pan;
                float radius=4.644f-.652f*std::sin(pi*time);
                eye.pos=focus+Vec{std::sin(theta),std::cos(theta)}*radius;
                eye.jump=.468f-.946f*pan;
                // Clearance for the leading fist as it swings past the lens.
                const float side=std::sin(time*pi);
                high-=.148f*side;
                cam.optic=false;
                cam.ads=1-.628f*side*side;
            } else if(take==1) {
                float chase=Haunting::curve((f-81)/67.f);
                float panBack=Haunting::curve((f-146)/90.f);
                eye.pos={-5.625f-.6f*chase+.31f*panBack,.093f+5.11f*chase+2.279f*panBack};
                focus=v.pos+(q.pos-v.pos)*(.096f+.189f*chase-.248f*panBack);
                eye.jump=-.719f+.746f*chase;
                cam.zoom=1.746f-.27f*chase+.375f*panBack;
            } else if(take==2) {
                float angle=.196f+.512f*pan;
                eye.pos=focus+Vec{std::sin(angle),std::cos(angle)}*(5.713f-.56f*pan);
                eye.jump=.017f+.547f*pan;
                cam.zoom=1.815f+.106f*pan;
            } else {
                float widen=Haunting::curve((f-56)/66.f);
                float fall=Haunting::curve((f-148)/59.f);
                eye.pos={-1.03f-1.167f*pan,69.341f+4.963f*widen};
                for(auto &body:app.scene.fallen)if(body.index==corpse && body.visitor) {
                    V3 root=body.visitor->center();
                    focus=focus*(1-fall)+Vec{root.x,root.z}*fall;
                    high=high*(1-fall)+(root.y+.162f-elevation(focus,g.bits))*fall;
                    dropped=true;
                }
                eye.jump=-.524f+.99f*fall;
                cam.zoom=2.113f-.621f*widen+.496f*fall;
            }
            eye.yaw=cam.yaw=std::atan2(focus.x-eye.pos.x,eye.pos.z-focus.z);
            cam.pitch=std::atan2(elevation(focus,g.bits)+high-eye.eye(g.bits),dist(focus,eye.pos));
            bool key=!take?f%20==0 || f==144:
                    (take==3 && (f==31 || f==36 || f==41)) ||
                    f==4 || f==62 || f==86 || f==146 || f==210 || f==238 ||
                    (scene.release && (age==8 || age==17 || age==28 || age==38 || age==65 || age==96));
            reel.take(take*240+f,1,cam,key,1,clamp(std::min(f,239-f)/6.f,0.f,1.f));
        }
        std::cout<<"Kiln take "<<take<<" rush "<<scene.first<<" hp "<<q.hp
                 <<" quenched "<<cooled<<" fell "<<dropped<<std::endl;
        if(!moving || (take && (!scene.release || !scene.hit)) || cooled!=(take==2) || dropped!=(take==3))
            throw std::runtime_error("Incomplete Ox sequence");
    }
}
} // namespace dc
