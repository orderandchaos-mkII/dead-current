#pragma once
#include <fstream>
#include <iomanip>
#include "screen-lens.hpp"
#include "weather-fixture.hpp"
// Production game camera for the playable districts. This renders the
// baked meshes with player optics, weather and ordinary visibility rules.
namespace dc {
inline void raidSurvey(App &app,const string &folder,bool night,int argc,char **argv){
    auto &g=app.game;
    constexpr int w=stillWidth,h=stillHeight;
    Sheet frame(w,h);
    app.ui.w=w;
    std::ofstream log(folder+"cameras.tsv");
    if(!log) throw std::runtime_error("Cannot write survey log");
    log<<std::setprecision(9);
    int taken=0;
    for(int area:mapSize::rotation){
        string prefix=area==mapSize::highcross?"H-":"P-";
        g.bits.district=area;
        g.reset();
        g.night=night;
        g.bits.doors=0x3fff;
        weatherTest::opening(g.bits,night?storm::Sky::Rubine:storm::Sky::Clear);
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
            if(!standingRoom(where,deck,g.bits))throw std::runtime_error("No footing "+tag);
            Vec dir=to-where;
            View v{};
            // Illuminate the same work surfaces with the player's lamp
            // during blackout. Both visits keep exactly the same lens.
            p.torch=night && (sheltered(where,g.bits) || deck>0 || name.rfind("job",0)==0);
            eye.pos=where;eye.deck=deck;v.menu=false;ultraStill(v);v.time=g.time*tick;
            v.pitch=eye.pitch=pitch;
            v.yaw=eye.yaw=std::atan2(dir.x,-dir.z);
            app.scene.updateEffects(g,tick,0);
            app.scene.render(g,0,v,w,h);
            frame.take(0,0,w,h);
            log<<tag<<'\t'<<where.x<<'\t'<<where.z<<'\t'<<v.yaw<<'\t'<<pitch<<'\n';
            std::cout<<where.x<<", "<<where.z<<" yaw "<<v.yaw<<" pitch "<<pitch
                     <<" draws "<<app.scene.draws<<" tris "<<app.scene.tris<<" ";
            frame.save(folder+tag);++taken;
            if(glGetError()!=GL_NO_ERROR)throw std::runtime_error("Failed to draw "+tag);
        };
        // Look down an open aisle. Include both edges of the image when
        // choosing a bearing so the camera doesn't hug a partition.
        auto aisle=[&](Vec from,float bearing,bool shop) {
            Vec aim=from+front(bearing)*5.f;
            if(shop && clear(from,from+front(bearing)*2.f,g.bits))return aim;
            const int count=shop?8:6;
            const float spread=shop?.21f:.24f;
            float best=-1.f;
            for(int step=-count;step<=count;++step){
                const float yaw=bearing+step*(shop?pi/12:.205f);
                float score=-(shop?.18f:.17f)*std::abs(step);
                for(float side:{-spread,0.f,spread})for(int r=1;r<=(shop?8:13);++r){
                    if(!clear(from,from+front(yaw+side)*r,g.bits))break;
                    score+=side==0.f?(shop?1.f:.8f):(shop?.4f:.36f);
                }
                if(score>best){best=score;aim=from+front(yaw)*(shop?5.f:6.f);}
            }
            return aim;
        };
        // The survey stations and cameras come from the playable lot
        // export. A station faces its working entrance from the street.
        for(int j=0;j<int(m.rooms.size());++j){
            const auto &site=m.rooms[j];
            const auto &v=m.views.at(j);
            const auto id=std::to_string(j);
            snap("front"+id,v.point,v.point+front(v.yaw)*10,.13f);
            const auto door=std::find_if(m.thresholds.begin(),m.thresholds.end(),
                [&](const auto &t){return j<6?t.gate==j*2:inside(t.at,site,.38f);});
            if(door==m.thresholds.end())throw std::runtime_error("Missing threshold "+prefix+id);
            Vec insideDoor=door->at-door->out*1.32f;
            const auto camera=std::find_if(m.cameras.begin(),m.cameras.end(),
                [&](const auto &c){return inside(c.inside,site);});
            const Vec at=camera==m.cameras.end()?insideDoor:camera->inside;
            const auto yaw=camera==m.cameras.end()?std::atan2(-door->out.x,door->out.z):camera->facing;
            snap("inside"+id,at,aisle(at,yaw,true),-.102f);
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
        for(int j=0;j<int(m.spawns.size());j++)
            snap("spawn"+std::to_string(j),m.spawns[j],m.approaches[j],-.03f);
        for(int j=0;j<4;j++){
            Vec target=m.exits[j];
            Vec from=target+Vec{0.f,target.z>0?-7.04f:7.04f};
            snap("exit"+std::to_string(j),from,target,.016f);
        }
        for(int j=0;j<2;++j){
            auto f=m.breakers[j];
            snap("power"+std::to_string(j),f.pos+f.facing*2.44f,f.pos,-.091f);
            const auto &gate=m.doors.at(12+j);
            const Vec side=gate.crosswise?Vec{4.6f,0}:Vec{0,4.6f};
            snap("gate"+std::to_string(j),gate+side,gate,.054f);
            snap("back"+std::to_string(j),gate-side,gate,.054f);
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
            if(std::any_of(m.rooms.begin(),m.rooms.end(),[&](const auto &r){return inside(c.inside,r);}))continue;
            snap("room"+std::to_string(j),c.inside,aisle(c.inside,c.facing,true),-.119f);
            snap("street"+std::to_string(j),c.street,c.inside,.105f);
        }
        auto caseShot=[&](const string &name,const Site &q,bool right){
            // Offset from the actual case, even after a new furniture
            // solve. Keep the wall and at least one side in the frame.
            const Vec to=q.display(),front=(Vec(q)-to)*(1.f/std::max(.01f,dist(q,to)));
            for(float side:{right?1.184f:-1.28f,right?-1.28f:1.184f,0.f}){
                const Vec pos=to+front*(side>0?1.57f:side<0?1.411f:2.19f)+Vec{front.z,-front.x}*side;
                if(!blocked(pos,g.bits) && clear(pos,q,g.bits)){
                    snap(name,pos,to,side>0?-.534f:-.484f);
                    return;
                }
            }
            snap(name,q,to,q.pool==Pool::Files?-.693f:-.813f);
        };
        for(const auto &job:jobs)if(job.district==area) {
            const auto &site=m.sites.at(job.site);
            const string tag="job"+std::to_string(job.site);
            if(combatJob(job)) {
                // Show the approach to the hunt, rather than the container
                // used to anchor its radius.
                auto closest=[&](const auto &door){return dist(door.at,site.display());};
                auto door=std::min_element(m.thresholds.begin(),m.thresholds.end(),
                    [&](auto &a,auto &b){return closest(a)<closest(b);});
                if(door==m.thresholds.end())throw std::runtime_error("Missing approach "+tag);
                Vec side{door->out.z,-door->out.x};
                snap(tag,door->at+door->out*7.3f+side*2.8f,door->at,.043f);
            }else if(site.level) {
                snap(tag,site,site.display(),std::atan2(-.79f,dist(site,site.display())),
                     site.standY()-elevation(site,g.bits));
            }else caseShot(tag,site,job.site%2!=0);
        }
        for(const auto &q:m.sites)if(q.pool==Pool::AmmoBox){
            caseShot("ammo",q,false);break;
        }
        // Bind every example to an actual site. Dusk and blackout replay
        // the same raid seed and show the same pickup on the same shelf.
        int rack=-1,freight=-1,aid=-1;
        float score=-100;
        for(int i=0;i<int(m.sites.size());++i){
            const auto &s=m.sites[i];
            if(s.pool==Pool::Freight && freight<0)freight=i;
            if(s.level && s.pool==Pool::Medic && aid<0 &&
               std::none_of(std::begin(jobs),std::end(jobs),[&](auto &j){return j.district==area&&j.site==i;}))aid=i;
            if(!s.rack || !g.loot[i].stocked())continue;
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
        // The clinic can operate anywhere on an upper floor. Match its
        // actual building and deck, independent of distance to the landing.
        const auto owner=std::find_if(m.interiors.begin(),m.interiors.end(),
            [&](const trial::Interior &h){return h.contains(kit);});
        const auto stairs=std::find_if(m.stairs.begin(),m.stairs.end(),[&](const trial::Stair &s){
            return owner!=m.interiors.end() && owner->contains(s.at) && kit.level<s.levels &&
                std::abs(s.height(kit.level)-kit.standY())<.01f;
        });
        if(stairs==m.stairs.end())throw std::runtime_error("Missing first aid staircase");
        const Vec foot=stairs->departure();
        snap("stairs"+std::to_string(stairs-m.stairs.begin()),foot,foot+stairs->axis*3.f,.14f);
        snap("aid"+std::to_string(aid),kit,kit.display(),std::atan2(-.73f,dist(kit,kit.display())),
             kit.standY()-elevation(kit,g.bits));
        for(auto &rack:m.receivers){
            const auto lens=screenLens(rack,g.bits);
            snap("screen",lens.a,rack.pos,std::atan2(lens.h-lens.y,dist(lens.a,rack.pos)));
            break;
        }
        // Additional hand-composed angles share the location guides'
        // camera data. They use these passes' dusk and blackout lighting.
        std::ifstream guide(folder+"lenses.tsv");
        string tag;
        Vec at,to;
        float pitch,deck;
        int weather,time;
        while(guide>>tag>>at.x>>at.z>>to.x>>to.z>>pitch>>weather>>time>>deck){
            if(tag.rfind(prefix,0)!=0)continue;
            if(weather<0 || weather>int(storm::Sky::Aurora))throw std::runtime_error("Bad weather "+tag);
            weatherTest::opening(g.bits,storm::Sky(weather));
            g.time=time;
            snap(tag.substr(prefix.size()),at,to,pitch,deck);
        }
        if(!guide.eof())throw std::runtime_error("Incomplete atlas lens list");
    }
    if(!taken) throw std::runtime_error("No matching raid cameras");
}
}
