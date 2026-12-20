#pragma once
#include <fstream>
#include <iomanip>
#include "screen-lens.hpp"
// Production game camera for the three Studio districts. This renders the
// baked meshes with player optics, weather and ordinary visibility rules.
namespace dc {
inline void raidSurvey(App &app,const string &folder,bool night,int argc,char **argv){
    auto &g=app.game;
    const int w=1280,h=720;
    Sheet frame(w,h);
    app.ui.w=w;
    std::ofstream log(folder+"cameras.tsv");
    if(!log) throw std::runtime_error("Cannot write survey log");
    log<<std::setprecision(9);
    int taken=0;
    for(int area=0;area<districtCount;++area){
        string prefix=string(1,"YBM"[area])+"-";
        g.bits.district=area;
        g.reset();
        g.night=night;
        g.time=night?1834:593;
        auto &p=app.pack();
        p.exits=15;p.torch=p.vision=0;
        g.a={};
        Actor &eye=g.a[0];
        eye.hp=maxHealth;
        auto &m=trial::layout(area);
        auto snap=[&](string name,Vec point,Vec to,float pitch=0.f,float deck=0.f) {
            string tag=prefix+name;
            bool use=argc<=5;
            for(int i=5;i<argc;++i)use=use||tag.rfind(argv[i],0)==0;
            if(!use)return;
            Vec where=point;
            // Pick a clear footing near the specified camera, never a point
            // outside a wall or above the player. Report any displaced frame.
            for(int r=1;!deck && r<=18 && blocked(where,g.bits);++r){
                for(int k=0;k<16;k++){
                    where=point+front(k*pi/8)*(.21f*r);
                    if(!blocked(where,g.bits))break;
                }
            }
            if(!deck && blocked(where,g.bits))throw std::runtime_error("No footing "+tag);
            Vec dir=to-where;
            View v{};
            eye.pos=where;eye.deck=deck;v.menu=false;v.quality=3;v.time=g.time*tick;
            v.pitch=eye.pitch=pitch;
            v.yaw=eye.yaw=std::atan2(dir.x,-dir.z);
            app.scene.updateEffects(g,tick,0);
            app.scene.render(g,0,v,w,h);
            frame.take(0,0,w,h);
            log<<tag<<'\t'<<where.x<<'\t'<<where.z<<'\t'<<v.yaw<<'\t'<<pitch<<'\n';
            std::cout<<where.x<<", "<<where.z<<" yaw "<<v.yaw<<" pitch "<<pitch
                     <<" draws "<<app.scene.draws<<" tris "<<app.scene.tris<<" ";
            frame.save(folder+tag);++taken;
        };
        for(int j=0;j<7;++j){
            const auto &c=m.views.at(j);
            snap("front"+std::to_string(j),c.point,c.point+front(c.yaw)*10,.09f);
            const trial::Threshold *door=nullptr;
            float best=1e8f;
            for(const auto &t:m.thresholds) {
                float d=dist(m.rooms.at(j),t.at)+.15f*dist(c.point,t.at);
                if(j<6 && t.gate/2==j && t.gate>=0)d-=100;
                if(d<best){best=d;door=&t;}
            }
            if(door) {
                Vec from=door->at-door->out*.92f;
                // Look along a usable aisle, even when the first thing
                // opposite a side entrance is the back of a partition.
                Vec bestAim=from-door->out*6;
                float bestScore=-1;
                for(int t=-6;t<=6;t++) {
                    float angle=std::atan2(-door->out.x,door->out.z)+t*.205f;
                    float score=-.17f*std::abs(t);
                    for(float diff:{-.24f,0.f,.24f}){
                        for(int r=1;r<=13;++r){
                            Vec to=from+front(angle+diff)*r;
                            if(!clear(from,to,g.bits))break;
                            score+=diff==0?.8f:.36f;
                        }
                    }
                    if(score>bestScore){bestScore=score;bestAim=from+front(angle)*6;}
                }
                snap("inside"+std::to_string(j),from,bestAim,-.084f);
            }
        }
        for(int j=0;j<6;++j){
            Vec p=m.crossings[j];
            float best=-1;
            Vec aim{};
            for(const auto &r:m.pathSegments) {
                const Vec line=Vec{r.endX,r.endZ}-r;
                const float len=line.len();
                if(len<.1f)continue;
                const Vec n=line*(1.f/len),delta=p-r;
                float along=clamp(delta.x*n.x+delta.z*n.z,0.f,len);
                if(dist(p,r+n*along)>r.r+.4f)continue;
                for(float dir:{1.f,-1.f}){
                    float score=r.r;
                    for(float reach:{3.f,7.f,12.f,24.f,37.f,56.f}){
                        if(!clear(p,p+n*(dir*reach),g.bits))break;
                        score+=3;
                    }
                    if(score>best){best=score;aim=p+n*(dir*12);}
                }
            }
            snap("cross"+std::to_string(j),p,best>=0?aim:p+Vec{0,-12},-.052f);
        }
        for(int j=0;j<6;j++)
            snap("spawn"+std::to_string(j),m.spawns[j],m.approaches[j],-.03f);
        for(int j=0;j<4;j++){
            Vec target=m.exits[j],from=target+Vec{0,target.z>0?-6.f:6.f};
            snap("exit"+std::to_string(j),from,target,.112f);
        }
        for(int j=0;j<2;++j){
            auto f=m.breakers[j];
            snap("power"+std::to_string(j),f.pos+f.facing*2.44f,f.pos,-.091f);
            Vec gate=m.doors[12+j];
            // Both faces are useful when approaching from a different entry.
            snap("gate"+std::to_string(j),gate+Vec{0.f,4.6f},gate,.054f);
            snap("back"+std::to_string(j),gate-Vec{0.f,4.6f},gate,.054f);
        }
        if(!m.lifts.empty()) {
            auto lift=m.lifts.front();
            snap("lift",lift.pos+lift.facing*6.f,lift.pos,.033f);
        }
        for(int j=0;j<3;++j){
            auto f=m.phones[j];
            snap("phone"+std::to_string(j),f.pos+f.facing*2.6f,f.pos,-.138f);
        }
        for(int j=0;j<int(m.cameras.size());++j){
            auto &c=m.cameras[j];
            snap("room"+std::to_string(j),c.inside,c.inside+front(c.facing)*5.f,-.119f);
            snap("street"+std::to_string(j),c.street-front(c.heading)*5.f,c.inside,.08f);
        }
        for(int j=0;j<2;++j){
            const auto &q=m.sites[j];
            snap("job"+std::to_string(j),q,{q.sx,q.sz},-.47f);
        }
        for(auto &q:m.sites)if(q.pool==Pool::AmmoBox){
            snap("ammo",q,{q.sx,q.sz},-.54f);break;
        }
        // Bind every example to an actual site. Dusk and blackout replay
        // the same raid seed and show the same pickup on the same shelf.
        int rack=-1,freight=-1,aid=-1;
        float score=-100;
        for(int i=0;i<int(m.sites.size());++i){
            const auto &s=m.sites[i];
            if(s.pool==Pool::Freight && freight<0)freight=i;
            if(s.level && aid<0)aid=i;
            if(string(s.name).find("Rack ")!=0 || !g.loot[i].stocked())continue;
            const auto k=g.loot[i].find().item;
            const float value=(k==Cell || k==Motor || k==Coil || k==Torch ? 1.f : 0.f)
                -std::abs(s.sy-elevation(s,g.bits)-.83f);
            if(value>score){score=value;rack=i;}
        }
        if(rack<0 || freight<0 || aid<0)throw std::runtime_error("Missing example supplies");
        const auto &r=m.sites[rack], &box=m.sites[freight], &kit=m.sites[aid];
        snap("rack"+std::to_string(rack),r,r.display(),
             std::atan2(r.sy+.055f-elevation(r,g.bits)-1.62f,dist(r,r.display())));
        snap("freight"+std::to_string(freight),box,box.display(),-.73f);
        const auto stairs=std::find_if(m.stairs.begin(),m.stairs.end(),[&](const trial::Stair &s){
            return std::abs(s.height(1)-kit.standY())<.01f && std::abs(dist(s.point(0,-3),kit)-3)<.01f;
        });
        if(stairs==m.stairs.end())throw std::runtime_error("Missing first aid staircase");
        snap("stairs"+std::to_string(stairs-m.stairs.begin()),stairs->point(.55f,-2.16f),stairs->at,.06f);
        snap("aid"+std::to_string(aid),kit,kit.display(),-.71f,kit.standY()-elevation(kit,g.bits));
        for(auto &rack:m.receivers){
            const auto lens=screenLens(rack,g.bits);
            snap("screen",lens.a,rack.pos,std::atan2(lens.h-lens.y,dist(lens.a,rack.pos)));
            break;
        }
        if(area==0){
            snap("works",{-17,126},{-17,99},.032f);
            snap("track",{-68,166},{-90,163.2f});
            snap("yard",{-104,148},{-55,127},.021f);
        }else if(area==1){
            snap("quay",{-54,12},{-23,29},-.072f);
            snap("pier",{65,23},{94,2},-.056f);
            snap("cold",{-20,121},{-30,130},.026f);
        }else{
            snap("arcade",{3,-36},{32,-36},-.045f);
            snap("reverse",{22,-36},{-10,-36},-.037f);
            snap("nightbus",{-32,120},{34,117},.014f);
        }
    }
    if(!taken) throw std::runtime_error("No matching raid cameras");
}
}
