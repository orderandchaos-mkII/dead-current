#pragma once
#include "district-activity.hpp"
#include "navigation.hpp"
#include "return-fixture.hpp"
#include <cstdio>
#include <iostream>
#include <stdexcept>
namespace fieldnotes {
using namespace dc;

inline float angle(Vec d){return std::atan2(d.x,-d.z);}
inline float diff(float a,float b){return std::remainder(a-b,2*pi);}

// Offline controller. Every action after deployment goes through the
// ordinary solo commands and inputs. Movement follows the navigation graph.
// Treat these as directed runs, never as player footage or a difficulty test.
struct Runner {
    Game &g;
    Actor &me;
    Player &p;
    const District &worldMap;
    const activity::Plan &plan;
    int book;
    bool verbose;
    vector<Vec> path;
    vector<bool> visited;
    Vec goal{},anchor{},interest{};
    float yawSpeed=0,pitchSpeed=0,journey=0;
    int site=-1,stops=0,exit=-1,mark=0;
    int wake=0,focus=-1,saw=-120,aimFrom=0,reloadAt=-160,firstFire=-1;
    int shots=0,impacts=0,enemies=0,contacts=0,finds=0,lost=0,jams=0;
    int attending=0,carry=0,watch=0;
    float yaw=0,pitch=0;
    bool leaving=false,done=false,cleared=false;
    int limit=6900;
    explicit Runner(Game &game,int area,int preset,bool log=false)
        :g(game),me(game.a[0]),p(game.p[0]),worldMap(districts[area]),plan(activity::plan(area)),book(preset),
        verbose(log),visited(worldMap.sites.size()) {
        if(!g.selectDistrict(area))throw std::runtime_error("Bad district");
    }
    void equip(){
        if(!book)return;
        // One locally owned outer layer per run, visible in first person.
        if(g.bits.district){
            namespace w=wear;
            auto look=w::Outfit::issue(2);
            switch(g.bits.district){
                case 1: look.set(w::Jacket,w::Dock,w::Oxide);break;
                case 2: look.set(w::Coat,w::Courier,w::Cobalt);break;
                case 3: look.set(w::Jacket,w::Courier,w::Pearl);break;
                case 4: look.set(w::Coat,w::Dock,w::Saffron);break;
            }
            if(!g.command(0,Command::dress(2,look)))throw std::runtime_error("Starting outfit refused");
        }
        constexpr Item frames[]{Lumen,Shrike,Vesper,Lumen,Toll,Keel,Breaker};
        auto &kit=g.user[0].gear;
        kit={};kit.worn[Head-Head]=Visor;kit.worn[Body-Head]=Carapace;
        kit.worn[Rig-Head]=Webbing;kit.worn[Backpack-Head]=Survey;
        kit.active=Sling;
        Kit &arm=kit.arms[Sling];
        arm.frame=frames[book%7];
        if(arm.frame==Shrike)arm.parts={Prism,None,None,Cascade,Laser,None,Rake,None,None,SpineMag};
        else arm.parts={Prism};
        arm.charge=arm.capacity();
        if(!arm.valid())throw std::runtime_error("Incompatible weapon setup");
        for(int i=0;i<6;i++)kit.set(i,arm.ammo(),false,0,maxStack(arm.ammo()));
        for(Item k:{Trauma,Trauma,Patch,Water,Ration,Stim,Bandage}){
            bool turn=false;
            int pos=kit.space(k,turn);
            if(pos>=0)kit.set(pos,k,turn);
        }
    }
    void begin(){
        equip();
        if(!g.command(0,{Action::Deploy})) throw std::runtime_error("Deploy failed");
        yaw=me.yaw;pitch=me.pitch;
        anchor=me.pos;mark=g.time;
        if(verbose)std::cerr<<"Start "<<me.pos.x<<" "<<me.pos.z<<" frame "<<items[p.kit().frame].name<<" exit "<<int(p.exits)<<" sky "<<int(g.night)<<"\n";
    }
    void note(const char *what,int k=0){
        if(verbose)fprintf(stderr,"%6d  %-13s %4d  %7.2f %7.2f %7.2f %5d  %2d\n",
            g.time,what,k,me.pos.x,me.pos.z,yaw,p.health.total(),p.energy());
    }
    bool route(Vec position){
        path.clear();
        if(!nav::path(me.pos,position,g.bits,path))return false;
        goal=position;
        anchor=me.pos;mark=g.time;
        return true;
    }
    void choose(){
        if(g.time>limit || stops>=3+book%2 || lost>=5)leaving=true;
        if(!leaving){
            vector<std::pair<float,int>> options;
            for(int i=0;i<int(worldMap.sites.size());i++){
                auto &s=worldMap.sites[i];
                if(visited[i] || s.level || s.hidden() || s.pool==Pool::Body || s.pool==Pool::Field)continue;
                float range=dist(me.pos,s);
                if(range<(stops?24:17) || range>(stops?169:138))continue;
                if(s.loose() && !g.loot[i].find().units)continue;
                auto zone=plan.exposure(s.display(),g.conditions.surge);
                int bias=(s.loose()==(stops%2!=0))?10:0;
                float arrival=std::abs(diff(angle(s-me.pos),yaw));
                // Prefer a continuous route via a district's deliveries.
                float score=zone.risk*16+6*s.weapon()+bias+float((i*911+g.raidSeed)%3211)*.006f
                    -std::abs(range-(stops?95:65))*.176f-arrival*6;
                if(stops) {
                    float toward=999,from=999;
                    for(int k=0;k<4;k++)if(p.exits&(1<<k)){
                        toward=std::min(toward,dist(worldMap.exits[k],s));
                        from=std::min(from,dist(worldMap.exits[k],me.pos));
                    }
                    score+=clamp((from-toward)*.31f,-52.f,35.f);
                }
                options.emplace_back(-score,i);
            }
            std::sort(options.begin(),options.end());
            int tried=0;
            for(auto [score,index]:options){
                if(++tried>26)break;
                visited[index]=true;
                auto &target=worldMap.sites[index];
                if(!route(target))continue;
                site=index;
                note(target.name,site);
                if(verbose)std::cerr<<"  to "<<goal.x<<" "<<goal.z<<" via "<<path.size()<<" points\n";
                return;
            }
            leaving=true;
        }
        vector<std::pair<float,int>> options;
        for(int i=0;i<4;i++) if(p.exits&(1<<i)){
            Vec at=returnTest::approach(worldMap.exits[i],g.bits);
            options.emplace_back(dist(me.pos,at)+(i==exit?500:0),i);
        }
        std::sort(options.begin(),options.end());
        for(auto [d,i]:options){
            if(!route(returnTest::approach(worldMap.exits[i],g.bits)))continue;
            exit=i;site=-1;note("extract",i);
            if(verbose)std::cerr<<"  to "<<goal.x<<" "<<goal.z<<" via "<<path.size()<<" points\n";
            return;
        }
        done=true;note("no path");
    }
    float body(const Actor &a)const {
        return a.faction==2 ? a.floor(g.bits)+1.08f+a.jump : a.eye(g.bits)-.18f;
    }
    bool visible(int i,float range){
        auto &a=g.a[i];
        return range<57.f && std::abs(diff(angle(a.pos-me.pos),yaw))<(range<5?1.08f:.734f)
            && Ray{me.view(),a.pos,me.eye(g.bits),body(a)}.loss(g.bits,true)==0;
    }
    void look(){
        float best=999.f;
        int target=-1;
        for(int i=clients;i<actors;i++) {
            const auto &a=g.a[i];
            if(a.hp<=0 || !a.faction || a.fall.active())continue;
            float d=dist(a.pos,me.pos);
            if(!visible(i,d))continue;
            float interest=d+8*std::abs(diff(angle(a.pos-me.pos),yaw))-(focus==i?7.f:0.f);
            if(interest<best) {best=interest;target=i;}
        }
        if(target>=0){
            if(target!=focus){
                note("contact",target);++contacts;
                aimFrom=g.time;focus=target;
            }
            saw=g.time;
            interest=g.a[target].pos;
        }
        if(focus>=0 && g.a[focus].hp<=0){
            note("down",focus);
            ++enemies;focus=-1;
        }
        if(g.time-saw>24)focus=-1;
    }
    void aim(Input &in,Vec spot,float elevation,float speed){
        float a=diff(angle(spot-me.pos),yaw),b=elevation-pitch;
        const float cap=std::min(.068f,speed);
        yawSpeed+=.29f*(clamp(a*.124f,-cap,cap)-yawSpeed);
        pitchSpeed+=.28f*(clamp(b*.124f,-cap*.61f,cap*.61f)-pitchSpeed);
        yaw+=yawSpeed;pitch=clamp(pitch+pitchSpeed,-1.18f,1.16f);
        in.yaw=yaw;in.pitch=pitch;
    }
    void act(Input &in,int frame){
        auto siteInfo=[&]()->const Site &{return worldMap.sites[site];};
        float eye=me.eye(g.bits);
        auto lookAt=[&](Vec at,float h,float rate=.04f){
            aim(in,at,std::atan2(h-eye,std::max(.1f,dist(at,me.pos))),rate);
        };
        if(frame%3==0)look(); // vision at 20 Hz
        if(site<0 && exit<0)choose();
        if(done)return;
        if(!watch && p.health.bleeding() && frame>attending && frame-saw>15){
            if(g.command(0,{Action::Use,Trauma}) || g.command(0,{Action::Use,Bandage}))note("dress");
            attending=frame+130;
        }
        if((!p.energy()||(p.energy()<p.kit().capacity()*.51f && frame-saw>79)) &&
           !p.reload && frame>reloadAt+120) {
            reloadAt=frame;
            if(g.command(0,{Action::Reload}))note("reload");
        }
        if(focus>=0 && p.energy()+p.reload>0 && frame-aimFrom<477 && !p.portal.open() && !cleared){
            if(p.opened>=0){g.command(0,{Action::Close});watch=0;}
            const auto &a=g.a[focus];float range=dist(interest,me.pos);
            Vec kick=shooterAngles(p,frame);
            float turn=angle(interest-me.pos)-kick.x*.88f;
            float aimPitch=std::atan2(body(a)-eye+p.kit().pulse().drop(range),range)-kick.z*.91f;
            aim(in,me.pos+front(turn),aimPitch,.058f);
            in.ads=range>16 && !p.reload && frame-aimFrom>6;
            if(frame-aimFrom>13 && frame-saw<=5 && !p.reload && !p.triggerHeld &&
               !p.cd && std::abs(diff(turn,yaw))<.009f+.16f/(1.f+range) &&
               std::abs(pitch-aimPitch)<.011f+.21f/(1.f+range)) {
                in.fire=1;
            }
            if(range<6 && a.faction==2 && !p.portal.ticks)in.z=-1;
            mark=frame;anchor=me.pos;
            return;
        }
        if(focus<0 && frame-saw<22 && !p.portal.ticks && !watch){
            lookAt(interest,eye-.31f);
            mark=frame;
            return;
        }
        float delta=dist(goal,me.pos);
        if(site>=0 && (watch||delta<.31f)){
            auto &s=siteInfo();
            lookAt(s.display(),s.sy+(s.loose() ? .09f : .26f));
            if(!watch)watch=frame;
            int elapsed=frame-watch;
            if(elapsed==44) {
                if(s.loose()){
                    auto f=g.loot[site].find();
                    if(f.units && g.command(0,{Action::Pickup,site,g.round,{},{},0,f.units,f.item})){
                        ++finds;note("picked up",f.item);
                    }
                }else if(g.command(0,{Action::Inspect,site})){
                    note("inspect",site);carry=frame+42;
                }
            }
            if(p.opened==site && frame>=carry){
                const Bag &seen=g.visibleBag(0);
                for(int k=1;k<Count;k++) if(seen[k]&&g.command(0,{Action::Take,k})){
                    ++finds;note("took",k);carry=frame+24;break;
                }
            }
            if(elapsed>(s.loose()?83:232)) {
                if(p.opened>=0)g.command(0,{Action::Close});
                ++stops;watch=0;site=-1;
                note("resume",stops);
            }
            return;
        }
        if(exit>=0 && (delta<.32f || cleared)){
            Vec portal=worldMap.exits[exit];
            lookAt(portal,elevation(portal,g.bits)+1.31f);
            if(p.portal.open())cleared=true;
            if(cleared){
                in.z=1;
                if(dist(me.pos,portal)<.81f && me.jump<=0 && g.command(0,{Action::Jump})) note("crossing",exit);
                if(dist(me.pos,portal)>4){note("missed");done=true;}
            }
            return;
        }
        if(frame-mark>=70) {
            if(dist(me.pos,anchor)<.58f) {
                ++jams;
                if(jams%2 && g.command(0,{Action::Jump}))note("hop");
                else {
                    note("detour",site);++lost;
                    if(lost>8){done=true;return;}
                    site=-1;watch=0;choose();
                }
            }
            anchor=me.pos;mark=frame;
        }
        Vec corner=nav::nextCorner(me.pos,g.bits,.36f,path);
        if(path.empty()||nav::walkable(me.pos,goal,g.bits))corner=goal;
        Vec d=corner-me.pos;
        float direction=angle(d);
        float wander=.067f*std::sin(frame*.019f)+.035f*std::sin(frame*.043f);
        Vec glance=me.pos+front(direction+wander);
        float grade=std::atan2(elevation(corner,g.bits)-me.floor(g.bits),d.len()+.01f);
        float up=-.046f+clamp(grade,-.17f,.14f)+.018f*std::cos(frame*.018f);
        aim(in,glance,up,.044f);
        float offset=diff(direction,yaw);
        if(std::abs(offset)<1.46f) {
            in.z=std::abs(offset)<1.12f;
            if(std::abs(offset)>.47f)in.x=offset>0?1:-1;
            if(p.stam<25)wake=frame+255;
            if(frame>wake && delta>9 && d.len()>3.4f && std::abs(offset)<.36f)in.sprint=1;
        }
    }
    void step(){
        auto &in=g.input[0];
        in={yaw,pitch};
        act(in,g.time);
        Vec before=me.pos;
        g.step();
        journey+=dist(me.pos,before);
        for(auto &e:g.events) {
            if(e.kind==Sound::Pulse && e.who==0) {
                if(firstFire<0) firstFire=g.time;
                ++shots;if(e.hit)++impacts;
                if(verbose)note(e.hit?"hit":"shot");
            }
        }
        if(me.hp<=0)done=true;
    }
};
}
