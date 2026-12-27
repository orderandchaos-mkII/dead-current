#pragma once
#include "stills.hpp"
#include "archive.hpp"
namespace dc {
inline void visitorStills(App &app,const string &folder) {
    auto &g=app.game;
    g=Game(1986);
    if(!g.command(0,{Action::Deploy}))throw std::runtime_error("Visitor stills");
    g.a={};g.loot.clear();g.night=false;g.events.clear();
    auto &me=g.a[0];me.hp=100;
    auto &v=g.a[firstVisitor];v.faction=2;v.hp=255;
    View cam{};cam.menu=false;cam.quality=3;cam.ads=1;cam.zoom=1.84f;
    constexpr int w=560,h=590;
    Sheet group(w*3,h*3);
    for(int i=0;i<visitorCount;++i) {
        auto kind=Visitor(i);
        const auto &spec=profile(kind);
        Sheet row(w*4,h);
        for(int j=0;j<4;++j) {
            v.pos={.01f,71.4f};v.yaw=pi+array<float,4>{.21f,1.39f,3.62f,-.36f}[j];
            v.look=uint8_t((i<<4)|8);
            v.speed=(j==1 || j==2)?spec.pace:0;
            v.stride=(i*3+j*18)%64;v.focusHeight=30;
            v.animate(j==3?Gesture::Coil:j==1?Gesture::Listen:Gesture::Rest,j==3?.82f:.31f);
            g.time=514+31*i+6*j;cam.time=tick*g.time;
            float range=5.87f*spec.height/2.74f;
            if(kind==Visitor::Hart || kind==Visitor::Moth || kind==Visitor::Kiln)range+=.98f;
            if(kind==Visitor::Bell)range+=.68f;
            if(kind==Visitor::Moth)range+=1.37f;
            me.pos=v.pos+Vec{0,range};
            cam.pitch=std::atan2(.49f*spec.height-1.62f,range);
            app.scene.render(g,0,cam,w,h);
            row.take(j*w,0,w,h);
            if(!j)group.take((i%3)*w,(i/3)*h,w,h);
        }
        row.save(folder+"visitor-"+std::to_string(i));
    }
    group.save(folder+"visitors");
}
// The witness is a dead, unspawned player slot. A cut changes the camera
// only. Sound stays at the caller's ear so the sentence is uninterrupted.
struct VisitorFilm {
    App &app;
    string prefix;
    std::ofstream track;
    bool still;
    VisitorFilm(App &app,const string &folder,const string &name,bool film):
        app(app),prefix(folder+name),still(!film) {
        if(film)track.open(prefix+".f32",std::ios::binary);
    }
    void reset(unsigned seed=1986) {
        Game &g=app.game;
        g=Game(seed);g.cast=app.audio.mixer.cast;
        if(!g.command(0,{Action::Deploy}))throw std::runtime_error("Visitor reel could not deploy");
        for(int i=clients;i<actors;++i){g.a[i]={};g.bots[i]={};}
        g.encounter={};g.events.clear();g.effects.clear();
        g.nextRival=g.relief.checkAt=limit;
        g.invocation.remaining=0;
        app.audio.mixer.voices={};
        app.scene.fxRound=-1;
    }
    void take(int f,int id,View cam,bool key,int ear=0,float fade=1) {
        auto &g=app.game;
        const auto &v=g.a[ear];
        app.scene.updateEffects(g,tick,id);
        if(!still) {
            auto &mix=app.audio.mixer;
            for(auto &e:g.events)if(dialogue::valid(e))mix.prepare(e.recording);
            mix.followCast(g,true);
            mix.ambience(v,g.p[ear],g.time,ear,g.bits,g.switchboard);
            for(auto &e:g.events)mix.sound(e,v,ear,g.bits);
            mix.impactsFor(g,v,ear);
            float pcm[1600];mix.mix(pcm,800);
            if(fade<1)for(float &x:pcm)x*=fade;
            track.write(reinterpret_cast<const char*>(pcm),sizeof(pcm));
            if(!track)throw std::runtime_error("Short visitor sound file");
        }
        g.events.clear();g.effects.clear();
        if(still?!key:f%2)return;
        cam.time=g.time*tick;
        cam.menu=false;
        app.scene.render(g,id,cam,1280,720);
        Sheet image(1280,720);
        image.take(0,0,1280,720);
        image.save(prefix+"-"+std::to_string(1000+f/2));
    }
};

// Replay the impact and settled corpse through updateEffects. The
// impulse is the same small, quantized contact used in a live raid.
inline void visitorFalls(App &app,const string &folder) {
    VisitorFilm scene(app,folder,"visitor-fall",false);
    auto &g=app.game;
    constexpr int w=554,h=374;
    Sheet all(w*4,h*visitorCount);
    for(int i=0;i<visitorCount;++i) {
        scene.reset(2036+i);
        auto &v=g.a[firstVisitor];
        auto &eye=g.a[0];
        v.pos={.01f,71.4f};v.hp=255;v.faction=2;v.yaw=pi;
        v.look=uint8_t(8|(i<<4));
        auto &form=profile(v.visitor());
        v.speed=form.pace;v.stride=22;
        v.animate(Gesture::Listen,.63f);
        v.bearing=0;v.jump=i==2 || i==5?.48f:0;
        g.time=623;g.night=false;
        for(auto &box:g.loot){box={};box.pos={-98,-98};}
        const Vec at=v.pos;
        eye.pos=at+Vec{-3.35f,3.75f};eye.jump=.34f;
        View cam{};cam.menu=false;cam.quality=3;cam.ads=1;cam.zoom=1.57f;
        if(v.visitor()==Visitor::Moth)cam.zoom=1.084f;
        if(v.visitor()==Visitor::Bell || v.visitor()==Visitor::Negative)cam.zoom=1.397f;
        // The porter's four physical pockets precede the body.
        const int index=int(g.loot.size())+(v.visitor()==Visitor::Porter ? carriedBags : 0);
        for(int f=0;f<=336;f++) {
            g.time++;
            if(f==1) {
                Vec hit{.41f,-.88f};
                auto push=FallImpulse::contact(hit,-.07f,1.55f,Zone::Chest,{.16f,.03f},1.26f);
                g.damage(firstVisitor,2300,0,Zone::Chest,Impact::Standard,Harm::Blow,HeadPart::Crown,push);
                if(!push.active() || g.effects.empty() || !g.effects.back().valid() ||
                   g.effects.back().kind!=Fx::Fall || g.loot.back().outfit!=13+i)
                    throw std::runtime_error("Bad contact for "+string(form.name));
            }
            app.scene.updateEffects(g,tick,0);
            g.effects.clear();g.events.clear();
            if(f!=0 && f!=7 && f!=33 && f!=336)continue;
            float targetY=form.height*.47f+v.jump;
            Vec centre=at;
            if(f>0) {
                bool found=false;
                for(auto &fall:app.scene.fallen)if(fall.index==index && fall.visitor) {
                    const auto root=fall.visitor->center();
                    centre={root.x,root.z};
                    targetY=root.y+.16f;
                    found=true;
                    for(auto &p:fall.visitor->pose())if(!std::isfinite(p.x+p.y+p.z) ||
                       dist(at,{p.x,p.z})>5 || p.y>elevation(at,g.bits)+3.86f)
                        throw std::runtime_error("Unstable fall "+string(form.name));
                    if(f==336 && !fall.visitor->asleep())throw std::runtime_error("No rest "+string(form.name));
                }
                if(!found)throw std::runtime_error("Invisible corpse "+string(form.name));
            }
            if(f==336)eye.jump=1.94f;
            Vec dir=centre-eye.pos;
            eye.yaw=cam.yaw=std::atan2(dir.x,-dir.z);
            cam.time=g.time*tick;
            cam.pitch=std::atan2(targetY-eye.eye(g.bits),dir.len());
            app.scene.render(g,0,cam,w,h);
            if(f==336)app.scene.render(g,0,cam,w,h); // settled mesh cache
            all.take((f==0?0:f==7?1:f==33?2:3)*w,i*h,w,h);
        }
    }
    all.save(folder+"visitor-falls");
}

struct VisitorScene {
    Game &g;
    Visitor kind;
    bool hit=false, wind=false, release=false;
    int first=-1;
    explicit VisitorScene(Game &sim,Visitor k) :g(sim),kind(k) {
        auto &v=g.a[firstVisitor];
        auto &b=g.bots[firstVisitor];
        auto &q=g.a[0];
        int i=int(k);
        // Reserve the real site indices. A killed raider must use the
        // corpse path, never an empty catalogue index for a supply crate.
        for(auto &box:g.loot) {box={};box.pos={-98,-98};}
        g.time=k==Visitor::Kiln?191:620+237*i;g.night=false;
        q.pos=i%2?Vec{.01f,71.3f}:Vec{0,5};
        if(k==Visitor::Operator)q.pos={.01f,71.3f};
        v.pos=q.pos+Vec{0,-6.f};
        if(k==Visitor::Porter || k==Visitor::Collector)v.pos.z+=.55f;
        if(k==Visitor::Negative || k==Visitor::Operator)v.pos.z+=1.58f;
        if(k==Visitor::Bell || k==Visitor::Hart || k==Visitor::Kiln)v.pos.z-=1.55f;
        v.yaw=pi-.41f;v.faction=2;v.hp=255;v.look=uint8_t(8|(i<<4));
        q.yaw=g.input[0].yaw=0;
        b.home=v.pos;b.goal=v.pos+Vec{0,2};b.until=g.time+420;
        auto &e=g.encounter[0];e.start=v.pos;e.nextCall=g.time+1;
        if(blocked(v.pos,g.bits,profile(k).radius) || !clear(v.pos,q.pos,g.bits))
            throw std::runtime_error("Street blocked for "+string(profile(k).name));
    }
    void step(int f) {
        auto &v=g.a[firstVisitor];
        auto &q=g.a[0];
        if(f==26) {
            if(kind==Visitor::Moth || kind==Visitor::Negative) {
                g.p[0].torch=1;q.look|=8;
            }
            if(kind==Visitor::Porter)g.rummage(0,1);
            else g.provoke(firstVisitor,0,q.pos);
        }
        if(kind==Visitor::Collector) {
            g.input[0].x=f>=29 && f<98?(f<63?1:-1):0;
            g.input[0].ads=1;
        }
        g.step();
        wind|=v.action()==Gesture::Coil;
        if(!release && v.action()==Gesture::Strike)first=f;
        release|=v.action()==Gesture::Strike;
        hit|=q.hp<100;
    }
};

// One native Moth at three ranges. The first shot follows a real patrol.
// The second and third replay the same lamp strike from two viewpoints.
inline void mothStudy(App &app,const string &folder,bool film) {
    VisitorFilm reel(app,folder,"moth",film);
    Game &g=app.game;
    for(int take=0;take<3;++take) {
        reel.reset();
        VisitorScene scene(g,Visitor::Moth);
        auto &v=g.a[firstVisitor],&q=g.a[0];
        auto &b=g.bots[firstVisitor];
        auto &eye=g.a[take==2?0:1];
        v.pos={.01f,62.93f};
        q.pos=take?Vec{.01f,71.53f}:Vec{.01f,78.94f};
        g.time=1062;
        b.home=b.goal=v.pos;
        g.encounter[0].start=v.pos;
        g.p[0].torch=g.p[0].vision=0;
        q.look&=~8;
        if(!clear(v.pos,q.pos,g.bits) || blocked(v.pos,g.bits,.4f))
            throw std::runtime_error("Moth alley blocked");
        float hit=0;
        for(int f=0;f<240;++f) {
            const float time=f/239.f;
            if(!take) {
                if(f==83)b.goal=v.pos+Vec{1.739f,4.112f};
                g.step();
            } else {
                if(f==50) {g.p[0].torch=1;q.look|=8;}
                g.step();
                if(v.action()==Gesture::Strike && !scene.release)scene.first=f;
                scene.release|=v.action()==Gesture::Strike;
                scene.hit|=q.hp<100;
            }
            View cam{};
            cam.quality=3;cam.ads=1;cam.zoom=1.32f;
            Vec focus=v.pos;
            float high=1.756f+v.jump*.65f;
            if(!take) {
                float theta=.79f-1.153f*Haunting::curve(time);
                float radius=6.3f+.832f*std::sin(pi*time);
                eye.pos=focus+Vec{std::sin(theta),std::cos(theta)}*radius;
                eye.pose=1;
                cam.zoom=1.414f;
            } else if(take==1) {
                float u=Haunting::curve((f-95)/68.f);
                eye.pos={-6.955f+.966f*time,69.55f+3.382f*time};
                float k=.42f*(1-u)+.12f*u;
                focus=v.pos*(1-k)+q.pos*k;
                eye.jump=.093f+.335f*std::sin(time*pi);
                cam.zoom=1.058f+.25f*u;
            } else {
                cam.ads=0;
                // A raider looking straight at the light. The observer
                // leaves the controls alone after switching the torch on.
                focus={.01f,62.93f};high=1.764f;
                if(q.hp<100 && hit==0)hit=float(f);
                if(hit>0)cam.hit=clamp(1-(f-hit)*.036f,0.f,1.f);
            }
            float range=dist(focus,eye.pos);
            eye.yaw=cam.yaw=std::atan2(focus.x-eye.pos.x,eye.pos.z-focus.z);
            cam.pitch=std::atan2(elevation(focus,g.bits)+high-eye.eye(g.bits),range);
            int age=f-scene.first;
            bool key=f==19 || f==79 || f==93 || f==198 ||
                    (take?(scene.release && (age==5 || age==19 || age==29 || age==38)):f==112 || f==139 || f==163 || f==225);
            reel.take(take*240+f,take==2?0:1,cam,key,take==2?0:1,clamp(std::min(f,239-f)/6.f,0.f,1.f));
        }
        std::cout<<"Moth take "<<take<<", strike "<<scene.first<<", hp "<<q.hp<<std::endl;
        if(take && (!scene.release || !scene.hit || g.p[0].torch))
            throw std::runtime_error("Missed Moth encounter");
    }
}

// Three real casts. Start at the target's eye for the warning, cut across
// the street on release. The projectile position, impacts, sound and slick
// all come from the same 60 Hz simulation as the raid.
inline void ordnanceStudy(App &app,const string &folder,bool film) {
    VisitorFilm reel(app,folder,"ordnance",film);
    auto &g=app.game;
    for(int j=0;j<3;j++) {
        reel.reset(2028+j);
        for(auto &box:g.loot){box={};box.pos={-98,-98};}
        auto &v=g.a[clients],&q=g.a[0],&cam=g.a[1];
        auto &b=g.bots[clients];
        g.time=1934+j*816;g.night=false;
        Hollow k=Hollow(j+1);
        q.pos={.01f,74.42f};q.yaw=0;
        v.pos={.01f,63.72f};v.yaw=pi;v.hp=255;v.faction=2;v.look=uint8_t(k<<4);
        b.goal=q.pos;b.target=0;
        b.sightHeight=elevation(q.pos,g.bits)+q.eye();
        b.alert=true;
        cam.pos=q.pos;cam.yaw=0;
        int start=0,hit=0;
        for(int f=0;f<240;++f) {
            ++g.time;
            auto prior=v;
            if(f==6)g.creatureCue(clients,4,.83f);
            if(f==36 || b.release)g.hunt(clients);
            g.perform(clients,prior);
            g.hazards();
            auto &shot=g.bolts[0];
            if(!start && shot.fired)start=f;
            if(!hit && shot.impact)hit=f;
            View view{};view.quality=3;view.ads=1;
            int since=f-start;
            const bool follow=start && since>4;
            float high=1.42f;
            Vec focus=v.pos;
            if(!follow) {
                cam.pos=q.pos;
                cam.jump=0;
                view.zoom=1.393f+.392f*Haunting::curve(f/87.f);
            } else {
                float phase=shot.impact?1:shot.fraction(g.time);
                float settle=hit?Haunting::curve((f-hit)/49.f):0;
                Vec end=shot.impact?shot.end:shot.pos(g.time);
                focus=end*.809f+q.pos*.191f;
                high=shot.impact?shot.h:shot.height(g.time);
                high+=k==Canker?.51f*phase:.02f;
                cam.jump=.21f+.67f*phase+settle*(k==Canker?1.41f:.19f);
                cam.pos=focus+Vec{-4.71f-settle*(k==Canker?1.31f:0),2.42f-1.95f*phase+settle*1.37f};
                view.zoom=1.31f+.19f*phase-.19f*settle;
            }
            Vec dir=focus-cam.pos;
            cam.yaw=view.yaw=std::atan2(dir.x,-dir.z);
            view.pitch=std::atan2(high+(!follow?elevation(v.pos,g.bits):0)-cam.eye(g.bits),dir.len());
            bool key=f==46 || (start && (since==3 || since==14)) ||
                     (hit && (f-hit==6 || f-hit==19 || (j==2 && f-hit==53)));
            reel.take(j*240+f,follow?1:0,view,key,follow?1:0,clamp(std::min(f,239-f)/6.f,0.f,1.f));
        }
        std::cout<<"Cast "<<j+1<<" launched "<<start<<" impact "<<hit<<" hp "<<q.hp<<std::endl;
        if(!start || !hit || q.hp==100)throw std::runtime_error("Missed Hollow cast");
    }
}

// Witness and first person replays of the same two unassisted throws.
// The only intervention is the initial placement and spectator camera.
inline void throwStudy(App &app,const string &folder,bool film) {
    VisitorFilm reel(app,folder,"throws",film);
    auto &g=app.game;
    for(int cut=0;cut<4;cut++) {
        const bool pov=cut%2,wall=cut<2;
        reel.reset(1986);
        auto &v=g.a[0];
        auto &eye=g.a[pov?0:1];
        auto &c=g.choir;
        g.night=false;
        if(wall) {
            g.time=800;
            v.pos={.01f,9.05f};v.yaw=g.input[0].yaw=0;
            g.haunt.choirAt=1;
            c.pos={.01f,7.31f};c.health=Choir::strength;c.stage=Choir::Hunt;c.since=g.time;
            auto &h=g.pursuit;
            h.quarry=0;h.seen=g.time;h.goal=v.pos;h.visible=true;h.aim={0,1};
            h.swingAt=h.rushAt=h.singAt=g.time;
        } else {
            g.haunt.breachAt=g.time;
            g.haunt.breach={58.7f,40.36f};
            v.pos=g.haunt.breach+Vec{0,6.8f};
            v.yaw=g.input[0].yaw=0;
        }
        int wait=0;
        while(wall?!(c.stage==Choir::Hold && c.age(g.time)==Choir::grip-45)
                  :!(g.haunt.holds(0) && g.haunt.heldTicks(g.time)==Haunting::spit-45)) {
            if(++wait>610 || !v.hp)throw std::runtime_error("Failed to reach the capture in throw study");
            g.step();
            g.events.clear();g.effects.clear();
        }
        bool struck=false;
        const Vec where=v.pos;
        View cam{};cam.quality=3;
        for(int f=0;f<180;f++) {
            g.step();
            if(v.fall.wall)struck=true;
            if(!pov) {
                const float follow=Haunting::curve((f-32)/65.f);
                Vec focus=where*(1-follow)+v.pos*follow;
                focus.z-=1.09f*(1-follow);
                if(wall) {
                    eye.pos={5.63f-.676f*follow,9.59f-.62f*follow};
                    eye.jump=.56f+.477f*follow;
                } else {
                    eye.pos=where+Vec{5.21f-.24f*follow,-.53f+1.13f*follow};
                    eye.jump=1.062f-.34f*follow;
                }
                eye.yaw=cam.yaw=std::atan2(focus.x-eye.pos.x,eye.pos.z-focus.z);
                float high=1.85f-1.21f*follow+.44f*Haunting::curve((f-118)/37.f);
                cam.pitch=std::atan2(elevation(focus,g.bits)+high-eye.eye(g.bits),dist(focus,eye.pos));
                cam.ads=1;cam.zoom=1.19f+follow*.43f;
            } else {
                cam.yaw=0;cam.pitch=-.053f;
            }
            bool key=f==9 || f==49 || f==60 || f==69 || f==81 || f==94 || f==109 || f==115 || f==120 || f==124 || f==139 || f==165;
            reel.take(cut*180+f,pov?0:1,cam,key,pov?0:1,clamp(std::min(f,179-f)/5.f,0.f,1.f));
        }
        std::cout<<"Throw "<<cut<<" wall="<<struck<<" travelled="<<dist(where,v.pos)
                 <<" hp="<<v.hp<<std::endl;
        if(wall!=struck || v.hp<=0 || g.held(0))throw std::runtime_error("Throw did not finish as staged");
    }
}

// The complete walk, a stationary exposure, a short scissor lunge and
// a six-limbed collapse. The camera never supplies a target to the AI.
inline void negativeStudy(App &app,const string &folder,bool film) {
    VisitorFilm reel(app,folder,"negative",film);
    Game &g=app.game;
    for(int take=0;take<3;++take) {
        reel.reset();
        VisitorScene scene(g,Visitor::Negative);
        auto &v=g.a[firstVisitor],&q=g.a[0],&eye=g.a[1];
        auto &b=g.bots[firstVisitor];
        v.pos={.01f,62.93f};v.yaw=pi;
        q.pos=v.pos+Vec{0,take==0?14.f:take==1?5.52f:2.21f};
        g.time=1123;
        b.home=b.goal=g.encounter[0].start=v.pos;
        g.p[0].torch=g.p[0].vision=0;
        q.look&=~8;
        const int corpse=int(g.loot.size());
        bool dropped=false;
        for(int f=0;f<240;++f) {
            const float time=f/239.f;
            if(!take) {
                if(f==58)b.goal=v.pos+Vec{.6f,4.863f};
                g.step();
            } else scene.step(f);
            if(take==2 && f==114) {
                auto shove=FallImpulse::contact({.24f,-.97f},-.089f,1.59f,Zone::Chest,{.11f,.04f},1.22f);
                g.damage(firstVisitor,2300,0,Zone::Chest,Impact::Standard,Harm::Blow,HeadPart::Crown,shove);
            }
            View cam{};
            cam.quality=3;cam.ads=1;cam.zoom=1.32f;
            Vec focus=v.pos;
            float high=1.755f;
            if(!take) {
                float turn=Haunting::curve(time);
                float theta=.22f-1.65f*turn;
                float radius=4.93f+.345f*std::sin(pi*time);
                eye.pos=focus+Vec{std::sin(theta),std::cos(theta)}*radius;
                eye.pose=1;
                cam.zoom=1.43f-.113f*turn;
            } else if(take==1) {
                float pan=Haunting::curve((f-32)/64.f)*(1-.69f*Haunting::curve((f-121)/115.f));
                eye.pos={-2.81f-2.66f*pan,66.94f+1.448f*pan};
                float k=.496f*pan;
                focus=v.pos*(1-k)+q.pos*k;
                eye.jump=.59f+1.22f*pan;
                high-=.414f*pan;
                cam.zoom=1.74f-.5f*pan;
            } else {
                float pan=Haunting::curve((f-95)/95.f);
                eye.pos={4.45f-.42f*pan,65.43f+1.84f*pan};
                eye.jump=.353f+1.229f*pan;
                focus=v.pos*.76f+q.pos*.24f;
                for(auto &fall:app.scene.fallen)if(fall.index==corpse && fall.visitor) {
                    V3 root=fall.visitor->center();
                    focus=focus*(1-pan)+Vec{root.x,root.z}*pan;
                    high=high*(1-pan)+(root.y+.24f-elevation(focus,g.bits))*pan;
                    dropped=true;
                }
                cam.zoom=1.233f+.393f*pan;
            }
            eye.yaw=cam.yaw=std::atan2(focus.x-eye.pos.x,eye.pos.z-focus.z);
            cam.pitch=std::atan2(elevation(focus,g.bits)+high-eye.eye(g.bits),dist(focus,eye.pos));
            int age=f-scene.first;
            bool key=f==18 || f==77 || f==102 || f==133 || f==171 || f==231 || (!take && f>=186 && f%12==0) ||
                    (take && scene.release && (age==2 || age==7 || age==13));
            reel.take(take*240+f,1,cam,key,1,clamp(std::min(f,239-f)/6.f,0.f,1.f));
        }
        std::cout<<"Negative take "<<take<<", strike "<<scene.first<<", hp "<<q.hp<<std::endl;
        if((take && (!scene.release || !scene.hit)) || (take==2 && !dropped))
            throw std::runtime_error("Missed Negative encounter");
    }
}

// The third take holds a single, full-body view across both swings and
// the leap. The raider is in range and takes the actual host contacts.
inline void porterCombo(VisitorFilm &reel,int base) {
    auto &app=reel.app;
    auto &g=app.game;
    reel.reset();
    VisitorScene scene(g,Visitor::Porter);
    auto &eye=g.a[1],&q=g.a[0],&v=g.a[firstVisitor];
    // Keep the world ticking when the first fighter dies. The second
    // player is outside every sight line and the observer stays intangible.
    if(!g.command(2,{Action::Deploy}))throw std::runtime_error("Raid witness");
    v.pos=q.pos-Vec{0,1.72f};
    g.bots[firstVisitor].home=v.pos;
    v.yaw=pi-.197f;
    Vec start=v.pos;
    bool landed=false;
    for(int f=0;f<300;f++) {
        scene.step(f);
        auto t=f-scene.first;
        if(v.action()==Gesture::Strike && t==threat::porter::impact)landed=true;
        View cam{};cam.quality=3;cam.ads=1;
        float u=Haunting::curve((f-18)/181.f);
        float az=-.21f-.67f*u,range=5.573f+.78f*Haunting::curve((f-39)/46.f);
        Vec at=start+Vec{0,.753f};
        eye.pos=at+Vec{std::sin(az),std::cos(az)}*range;
        eye.yaw=cam.yaw=std::atan2(at.x-eye.pos.x,eye.pos.z-at.z);
        eye.jump=.266f+.397f*u;
        float high=1.398f+.24f*(1-u)+.381f*v.jump;
        cam.pitch=std::atan2(elevation(at,g.bits)+high-eye.eye(g.bits),range);
        cam.zoom=1.486f-.182f*u;
        bool key=f==4 || f==71 || (scene.release && (t==1 || t==8 || t==13 || t==19 || t==28 ||
                 t==34 || t==42 || t==49 || t==65 || t==83 || t==94 || t==100 || t==103 ||
                 t==110 || t==124 || t==166));
        reel.take(base+f,1,cam,key,1,clamp(std::min(f,299-f)/9.f,0.f,1.f));
    }
    if(!scene.hit || !landed || v.action()==Gesture::Strike)throw std::runtime_error("No close slam recovery");
}
// Reproduce the search from the user's actual view, down to the last
// simulated pose. Do not aim at the centre of the spawn cell.
inline void porterLoot(App &app,const string &folder) {
    VisitorFilm reel(app,folder,"haul",false);
    reel.reset();
    auto &g=app.game;
    VisitorScene scene(g,Visitor::Porter);
    auto &q=g.a[0],&v=g.a[firstVisitor];
    Vec at=v.pos;
    q.pos=at+Vec{0,2.46f};
    app.alive=true;app.show(Raid);
    app.scene.updateEffects(g,tick,0);
    g.damage(firstVisitor,3000,0);
    int body=int(g.loot.size())-1;
    if(g.luggageBody(body)!=body)throw std::runtime_error("No worn luggage");
    for(int i=0;i<300;i++) {
        ++g.time;app.scene.updateEffects(g,tick,0);g.effects.clear();
    }
    auto &cam=app.v;
    cam.menu=false;cam.quality=3;cam.time=g.time*tick;
    auto save=[&](const char *name){
        app.draw();Sheet image(1280,720);image.take(0,0,1280,720);image.save(folder+name);
    };
    // Pick a facet of the stationary shoulder or waist bag that is
    // actually visible. Assert F opens the mesh under the prompt.
    int chosen=-1;
    for(auto &f:app.scene.fallen)if(f.index==body && f.visitor) {
        auto &r=app.scene;
        r.data.clear();r.drawFallen(q.pos);r.data.clear();
        const V3 eye{q.pos.x,q.eye(g.bits),q.pos.z};
        for(int piece:{1,0,2,3}) {
            const auto [first,last]=f.bags[piece];
            for(size_t j=first;j+2<last && j+2<f.rest.size();j+=99) {
                V3 aim=(f.rest[j].p+f.rest[j+1].p+f.rest[j+2].p)*(1.f/3)-eye;
                Renderer::LootFocus ray{};
                ray.begin(g,eye,V3::unit(aim));ray.test(body,f.rest,0,&f.bags);
                if(ray.target(g)!=body-carriedBags+piece)continue;
                cam.yaw=q.yaw=std::atan2(aim.x,-aim.z);
                cam.pitch=q.pitch=std::atan2(aim.y,std::hypot(aim.x,aim.z));
                r.render(g,0,cam,1280,720);
                auto cmd=app.nearby();
                if(cmd.op==Action::Inspect && cmd.k==ray.target(g)){chosen=cmd.k;break;}
            }
            if(chosen>=0)break;
        }
        break;
    }
    if(chosen<0)throw std::runtime_error("Worn bag not under crosshair");
    save("porter-aim");
    SDL_Event key{};key.type=SDL_EVENT_KEY_DOWN;key.key.scancode=SDL_SCANCODE_F;app.event(key);
    if(app.page!=Pack || app.pack().opened!=chosen)throw std::runtime_error("Wrong pocket");
    app.scene.render(g,0,cam,1280,720);
    save("porter-rummage");
    finishSearch(g);
    app.scene.render(g,0,cam,1280,720);save("porter-pocket");
    for(int width:{1280,960}) {
        app.ui.w=float(width);
        InventoryLayout l(app.ui.w);
        const float size=l.end-l.left;
        const float first=l.left+(size<1020 ? 120 : 211)+125;
        const float step=std::floor((l.end-(size<1100?355:430)-6-first)/(carriedBags+1));
        for(int i=0;i<=carriedBags;++i) {
            app.mx=first+(i+.5f)*step;app.my=34;app.click=true;
            app.scene.render(g,0,cam,width,720);app.draw();
            if(app.pack().opened!=body-carriedBags+i)
                throw std::runtime_error("Inaccessible luggage pocket "+std::to_string(i));
            finishSearch(g);
        }
        if(width==960) {
            app.scene.render(g,0,cam,width,720);app.draw();
            Sheet frame(width,720);frame.take(0,0,width,720);
            frame.save(folder+"porter-small");
        }
    }
}

// Isolate the ground pass from the character so neither the harness nor
// the feet can hide a broken edge. All geometry is the live district mesh.
inline void porterFloors(App &app,const string &folder) {
    auto &g=app.game;
    constexpr int w=456,h=330;
    for(int area:mapSize::rotation) {
        g=Game(1986);
        if(!g.selectDistrict(area) || !g.command(0,{Action::Deploy}))
            throw std::runtime_error("Rupture study could not deploy");
        const auto &sites=world(g.bits).sites;
        g.a={};g.events.clear();g.night=false;
        auto &me=g.a[0];
        me.hp=100;g.p[0].torch=false;me.look=0;
        Sheet steps(4*w,5*h);
        int row=0;
        for(int i=0;i<int(sites.size());++i) {
            const auto &site=sites[i];
            if(!site.luggage())continue;
            Vec direction=area?Vec{1,0}:Vec{0,1};
            for(int j=0;j<16;++j) {
                Vec d=front(j*pi/8);
                if(!blocked(site+d*.72f,g.bits,.65f) && !blocked(site-d*1.28f,g.bits,.33f)) {direction=d;break;}
            }
            me.pos=site-direction*1.28f;
            g.time=1249;g.raidSeed=0;
            while(!BagWake::triggers(g.raidSeed,area,i))++g.raidSeed;
            g.bags={};g.a[BagWake::slot]={};
            if(!g.snareBag(0,i))throw std::runtime_error("No rupture at "+std::to_string(i));
            g.a[BagWake::slot]={};
            const auto c=g.bags.center(site);
            for(int f=0;f<4;f++) {
                int age=std::array<int,4>{29,86,98,169}[f];
                g.time=g.bags.began+age;
                me.pos=c+Vec{0,.84f};
                me.jump=(f>=2?.12f:.87f);
                View cam{};cam.quality=3;cam.menu=false;cam.time=tick*g.time;
                me.yaw=cam.yaw=0;
                me.pitch=cam.pitch=std::atan2(site.sy-me.eye(g.bits),.84f);
                cam.ads=f>=2?.9f:.04f;
                app.scene.render(g,0,cam,w,h);
                steps.take(f*w,row*h,w,h);
            }
            ++row;
        }
        if(row!=5)throw std::runtime_error("Expected five sites per district");
        steps.save(folder+(area?"silt-ruptures":"kestrel-ruptures"));
    }
}

// The opener and an elevated witness share a raid clock. Both views use
// the ordinary search trigger. Follow the scar until the last stone settles.
inline void porterStudy(App &app,const string &folder,bool film) {
    VisitorFilm reel(app,folder,"porter",film);
    auto &g=app.game;
    constexpr int length=420,press=54;
    for(int take=0;take<(film?2:6);++take) {
        reel.reset();
        const bool overhead=take%2;
        constexpr Pool types[]{Pool::Duffel,Pool::Field,Pool::Suitcase};
        const auto &sites=world(g.bits).sites;
        int k=0;
        while(k<int(sites.size()) && sites[k].pool!=types[take/2])++k;
        if(k>=int(sites.size()))throw std::runtime_error("No matching bag");
        const auto &site=sites[k];
        auto &v=g.a[BagWake::slot],&q=g.a[0],&watcher=g.a[1];
        auto &in=g.input[0];
        g.time=1249;g.night=false;
        g.invocation.bellIn=0;
        g.p[0].vision=0;g.p[0].torch=1;q.look|=8;
        g.raidSeed=0;
        while(!BagWake::triggers(g.raidSeed,0,k))++g.raidSeed;
        float yaw=0;
        bool found=false;
        for(int i=0;i<36 && !found;i++) {
            yaw=.216f+((i+1)/2)*(i%2?-1:1)*pi/18;
            q.pos=site-front(yaw)*1.27f;
            found=true;
            for(float n:{-2.67f,-1.95f,-1.26f,-.8f,.72f}) {
                Vec p=site+front(yaw)*n;
                if(blocked(p,g.bits,.649f)|| !clear(p,site,g.bits))found=false;
            }
        }
        if(!found)throw std::runtime_error("No approach to "+string(site.name));
        std::cout<<"porter "<<take<<" start "<<q.pos.x<<","<<q.pos.z<<" yaw "<<yaw<<" site "<<k<<"\n";
        int hurt=-1;
        Vec start=q.pos;
        for(int f=0;f<length;f++) {
            int age=f-press;
            if(f==press) {
                if(!g.command(0,{Action::Inspect,k}) || !v.emerging())
                    throw std::runtime_error("No snare "+string(site.name));
            }
            float lift=Haunting::curve((age-14)/40.f);
            float shock=age<=14?0:std::exp(-(age-14)*.087f)*std::sin(.879f*(age-14));
            float y=.17f+1.48f*lift+.084f*shock;
            Vec aim=site*(1-lift)+v.pos*lift;
            q.yaw=in.yaw=std::atan2(aim.x-q.pos.x,q.pos.z-aim.z);
            q.pitch=in.pitch=std::atan2(site.sy+y-q.eye(g.bits),dist(q.pos,aim));
            in.z=age>23 && age<93?-1:0;
            if(f>0 && f!=press)g.step();
            if(q.hp<100 && hurt<0)hurt=f;
            View cam{};cam.quality=3;
            bool witness=f>=226 || overhead;
            if(overhead && f<226) {
                const Vec mid=(age>=0?g.bags.center(site):Vec{site.x,site.z});
                const float u=Haunting::curve((age-105)/59.f);
                watcher.pos=Vec{site.x,site.z}-front(yaw+1.48f)*(1.62f-.389f*u);
                watcher.jump=2.35f-2.04f*u;
                watcher.yaw=cam.yaw=std::atan2(mid.x-watcher.pos.x,watcher.pos.z-mid.z);
                cam.pitch=std::atan2(site.sy+.26f*(1-u)-watcher.eye(g.bits),dist(mid,watcher.pos));
                cam.ads=.71f;
            } else if(!witness) {
                cam.yaw=q.yaw;cam.pitch=q.pitch;
                if(hurt>=0)cam.hit=clamp(1-(f-hurt)/28.f,0.f,1.f);
            } else {
                const float u=(f-226)/193.f;
                float yaw2=yaw+.928f-.22f*u;
                Vec mid=start*.75f+site*.25f;
                watcher.pos=mid-front(yaw2)*3.42f;
                if(blocked(watcher.pos,g.bits,.27f) || !clear(watcher.pos,mid,g.bits))
                    watcher.pos=mid-front(yaw-.82f)*3.19f;
                watcher.jump=.647f+.284f*u;
                Vec focus=mid*.4f+v.pos*.6f;
                watcher.yaw=cam.yaw=std::atan2(focus.x-watcher.pos.x,watcher.pos.z-focus.z);
                cam.pitch=std::atan2(1.46f+site.sy-watcher.eye(g.bits),dist(focus,watcher.pos));
                cam.ads=.05f;cam.zoom=1.041f;
            }
            bool key=f==52 || f==54 || f==74 || f==82 || f==92 || f==112 || f==124 || f==138 || f==152 || f==162 || f==178 ||
                     f==206 || f==226 || f==326 || f==418;
            reel.take(take*length+f,witness?1:0,cam,key,0,clamp((length-f)/9.f,0.f,1.f));
        }
    }
    if(film)porterCombo(reel,2*length);
}

inline void visitorAttacks(App &app,const string &folder,bool film) {
    VisitorFilm reel(app,folder,"visitors",film);
    auto &g=app.game;
    for(int index=0;index<visitorCount;++index) {
        reel.reset();
        Visitor kind=Visitor(index);
        VisitorScene scene(g,kind);
        auto &eye=g.a[1];
        auto &v=g.a[firstVisitor];auto &q=g.a[0];
        const auto &p=profile(kind);
        Vec start=v.pos,track=q.pos;
        constexpr int side=-1;
        int cut=kind==Visitor::Collector?111:72;
        for(int f=0;f<240;++f) {
            scene.step(f);
            View cam{};cam.quality=3;cam.ads=1;
            Vec focus;float high;
            if(f<cut) {
                float t=f/float(cut);
                const float theta=(.61f-.43f*Haunting::curve(t))*side;
                float radius=(1.71f-.29f*t)*p.height;
                if(kind==Visitor::Negative)radius=5.81f-.42f*t;
                if(kind==Visitor::Moth || kind==Visitor::Kiln)radius+=.91f;
                eye.pos=v.pos+Vec{std::sin(theta),std::cos(theta)}*radius;
                focus=v.pos;
                eye.pose=1;
                cam.zoom=1.604f;
                high=p.height*(.48f+.094f*t);
                if(kind==Visitor::Negative){high=1.774f+.118f*t;cam.zoom=1.48f;}
            } else {
                float t=(f-cut)/float(240-cut);
                const float towards=Haunting::curve((t-.36f)*1.76f);
                eye.pose=0;
                eye.jump=.292f*(1-towards);
                float x=(5.74f-1.58f*towards)*side;
                if(kind==Visitor::Bell)x-=1.26f+.72f*towards;
                if(kind==Visitor::Moth || kind==Visitor::Negative)x-=.75f;
                track=track+(q.pos-track)*.146f;
                Vec centre=start*.48f+track*.52f;
                // The camera moves on a rail while the actual lunge, fall
                // and recovery proceed at the simulation's own speed.
                eye.pos={x,centre.z+1.18f+1.89f*t};
                float shift=Haunting::curve((f-(cut+6))/37.f);
                focus=centre*(1-shift)+(v.pos*.58f+track*.42f)*shift;
                high=p.height*.47f+v.jump*(kind==Visitor::Moth?.72f:.52f);
                cam.zoom=1.14f+.22f*t;
            }
            float radius=dist(eye.pos,focus);
            eye.yaw=cam.yaw=std::atan2(focus.x-eye.pos.x,eye.pos.z-focus.z);
            cam.pitch=std::atan2(elevation(focus,g.bits)+high-eye.eye(g.bits),radius);
            int event=f-scene.first;
            bool key=f==14 || f==cut-6 || (scene.release && (event==2 || event==p.rush/2 || event==p.rush
                       || (kind==Visitor::Kiln && event==p.rush+threat::ventAt+1)
                       || (kind==Visitor::Bell && (event==threat::bellPeriod+12 || event==15)))) || f==221;
            reel.take(240*index+f,1,cam,key,1,clamp(std::min(f,239-f)/5.f,0.f,1.f));
        }
        if(!scene.wind || !scene.release || !scene.hit)
            throw std::runtime_error("Missing attack by "+string(p.name));
    }
}
// Authored encounter portraits in the same rooms and open ground as
// each territory. Only the camera and the instant of the shot are staged.
inline float plateSite(Game &g,int i) {
    struct Frame {int area;Vec mark;float yaw,distance;int tick;Gesture pose;float phase;};
    constexpr Frame frames[]{
        {0,{3.01f,-62.19f},  2.84f,3.67f,751, Gesture::Challenge,.49f},
        {1,{42,51},          -1.02f,4.08f,1974,Gesture::Coil,.71f},
        {0,{-50,-25},        1.87f,4.95f,920,Gesture::Listen,.45f},
        {0,{-5,-57},          .31f,4.38f,1289,Gesture::Rest,.32f},
        {1,{-4,48},          -1.28f,5.35f,733,Gesture::Coil,.31f},
        {0,{37,-25},          .57f,5.83f,992,Gesture::Challenge,.54f},
        {1,{54,56},           1.37f,3.82f,1276,Gesture::Challenge,.65f},
        {0,{-42,14},         -1.53f,5.22f,719,Gesture::Rest,.36f},
        {0,{2,3},             2.18f,5.14f,1811,Gesture::Coil,.33f},
    };
    static_assert(std::size(frames)==visitorCount);
    const Frame &x=frames[i];const auto &p=species[i];
    g=Game(1986);
#ifdef DC_FULL_DISTRICTS
    int area=mapSize::rotation[i%mapSize::rotation.size()];
    Vec mark=trial::layout(area).visits.at(i);
#else
    int area=x.area;
    Vec mark=x.mark;
#endif
    if(!g.selectDistrict(area) || !g.command(0,{Action::Deploy}))
        throw std::runtime_error("Cannot enter visitor territory");
    for(int j=clients;j<actors;++j)g.a[j]={};
    g.night=false;g.loot.clear();
    g.time=x.tick;
    auto &v=g.a[firstVisitor];auto &eye=g.a[0];
    if(!g.placeVisitor(firstVisitor,Visitor(i),mark))
        throw std::runtime_error("Cannot stage "+string(p.name));
    v.animate(x.pose,x.phase);v.focusHeight=27;
    for(int j=0;j<80;++j) {
        v.yaw=x.yaw+(.189f*((j+1)/2))*(j%2?-1:1);
        eye.pos=v.pos+front(v.yaw)*x.distance;
        if(!blocked(eye.pos,g.bits,.14f) && clear(eye.pos,v.pos,g.bits))return v.yaw;
    }
    throw std::runtime_error("No clear view of "+string(p.name));
}
inline void visitorField(App &app,const string &folder) {
    Game &g=app.game;
    for(int i=0;i<visitorCount;++i) {
        plateSite(g,i);
        const float range=dist(g.a[firstVisitor].pos,g.a[0].pos);
        auto &v=g.a[firstVisitor];auto &eye=g.a[0];
        View cam{};ultraStill(cam);cam.menu=false;cam.time=g.time*tick;cam.ads=1;cam.zoom=1.37f;
        const auto &p=species[i];
        eye.pose=i%3==0 || i==8;
        eye.yaw=cam.yaw=v.yaw+pi;
        v.yaw+=i%2?.19f:-.21f;
        cam.pitch=std::atan2(.49f*p.height+elevation(v.pos,g.bits)-eye.eye(g.bits),range);
        std::cout<<p.name<<" "<<v.pos.x<<","<<v.pos.z<<" view "<<eye.pos.x<<","<<eye.pos.z<<'\n';
        app.scene.render(g,0,cam,stillWidth,stillHeight);
        Sheet frame(stillWidth,stillHeight);
        frame.take(0,0,stillWidth,stillHeight);
        frame.save(folder+"field-"+folio::stems[p.folio]);
    }
}
inline void receiverPlates(App &app,const string &folder) {
    auto &g=app.game;
    Sheet plates(5*512,6*288);
    for(int area=0,col=0;area<2;area++)for(int k=0;k<(area?2:3);++k,++col) {
        g=Game(1986);
        if(!g.selectDistrict(area) || !g.command(0,{Action::Deploy}))throw std::runtime_error("Cannot deploy");
        for(int i=clients;i<actors;++i)g.a[i]={};
        g.invocation.remaining=0;
        auto &q=g.a[0];
        const auto &phone=exchanges[area][k];
        q.yaw=std::atan2(-phone.facing.x,phone.facing.z);
        g.time=phone.first;
        bool found=false;
        for(float reach:{1.24f,1.46f,1.73f}) {
            for(float offset:{0.f,.42f,-.42f,.72f,-.72f}) {
                q.pos=phone.pos+phone.facing*reach+right(q.yaw)*offset;
                if(!blocked(q.pos,g.bits) && g.canAnswer(0,k)){found=true;break;}
            }
            if(found)break;
        }
        if(!found)throw std::runtime_error("Inaccessible receiver");
        View cam{};cam.quality=3;cam.menu=false;
        for(int row=0;row<6;++row) {
            if(row==1 && !g.command(0,{Action::Answer,k}))throw std::runtime_error("Receiver refused");
            if(row==2)g.time+=Connection::lift/2;
            if(row==3)g.time+=Connection::lift;
            if(row==4) {q.yaw+=pi;g.hangup(k,false);g.time+=Connection::lower/2;}
            if(row==5) {q.yaw-=pi;g.time+=Connection::lower;g.phones();}
            cam.time=g.time*tick;
            cam.pitch=std::atan2(phone.height-1.71f,dist(q.pos,phone.pos));
            cam.yaw=row==4?q.yaw:std::atan2(phone.pos.x-q.pos.x,q.pos.z-phone.pos.z);
            app.scene.render(g,0,cam,512,288);
            plates.take(col*512,row*288,512,288);
        }
    }
    plates.save(folder+"receiver-test");
}
inline void operatorStudy(App &app,const string &folder,bool film) {
    VisitorFilm reel(app,folder,"operator",film);
    reel.reset();
    auto &g=app.game;
    auto &v=g.a[0];auto &look=g.input[0];
    auto &op=g.a[operatorSlot];
    const auto &phone=exchanges[0][0];
    v.pos=phone.pos+phone.facing*1.33f;
    v.yaw=look.yaw=0;
    g.time=phone.first-12;
    g.callDeck.shuffle(g.raidSeed);
    g.callDeck.order[0]=handset::Extension;
    constexpr int pickup=80,end=pickup+Connection::lift+handset::duration(handset::Extension)-1;
    bool called=false,attacked=false;
    for(int f=0;f<780;++f) {
        if(f==pickup && !g.command(0,{Action::Answer,0}))throw std::runtime_error("Receiver out of reach");
        float glance=Haunting::curve((f-end-38)/57.f);
        look.yaw=-.021f-.1f*std::sin(f*.022f)*Haunting::curve((f-100)/93.f)*(1-glance)-1.49f*glance;
        look.pitch=-.081f-.168f*std::sin(pi*Haunting::curve((f-156)/260.f))+.113f*glance+
            .128f*Haunting::curve((f-end-151)/7.f);
        g.step();
        if(f==end)called=op.named() && op.visitor()==Visitor::Operator && g.switchboard.answered==1;
        if(op.action()==Gesture::Strike && v.hp<100)attacked=true;
        View cam{};cam.quality=2;
        bool witness=f>=160 && f<288;
        if(witness) {
            auto &observer=g.a[1];
            observer.pos=v.pos+Vec{1.24f-.0012f*(f-160),.813f};
            Vec focus=v.pos+Vec{0,-.29f};
            observer.yaw=cam.yaw=std::atan2(focus.x-observer.pos.x,observer.pos.z-focus.z);
            cam.pitch=-.101f;cam.quality=3;cam.ads=1;cam.zoom=1.71f;
        } else {
            cam.yaw=look.yaw;cam.pitch=look.pitch;
            if(v.hp<100)cam.hurt=std::max(0.f,1.f-(g.time-g.p[0].hitTick)/23.f);
        }
        bool key=f==44 || f==80 || f==86 || f==92 || f==100 || f==160 || f==200 || f==286 || f==368 ||
                  f==end || f==end+8 || f==end+92 || f==end+133 || f==end+160 || f==end+263;
        reel.take(f,witness?1:0,cam,key,0,std::min(1.f,(779-f)/18.f));
    }
    if(!called || !attacked)throw std::runtime_error("Missed Operator call or strike");
}
} // namespace dc
