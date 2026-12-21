#pragma once
#include <fstream>
#include <iomanip>
#include "screen-lens.hpp"
// Production game camera for the three Studio districts. This renders the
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
        // Close views of the working wall. The three secondary buildings
        // share the existing shop cameras so both views retain their pin.
        auto equipment=[&](const string &name){
            struct Lens { const char *tag; Vec from,aim; };
            static const Lens views[]={
                {"Y-inside3",{-63.66f,-118.47f},{-60.78f,-120}},
                {"Y-inside4",{-108.28f,-144.63f},{-109,-143.28f}},
                {"Y-inside5",{40.017f,37.83f},{42.897f,36.3f}},
                {"Y-inside6",{10.02f,179.17f},{8.5f,182.22f}},
                {"Y-room4",{118.74f,-59.72f},{120.72f,-59}},
                {"B-inside2",{-3.421f,0.642f},{-1.441f,-0.078f}},
                {"B-inside5",{72.544f,-84.437f},{70.592f,-85.229f}},
                {"B-inside6",{58.28f,-22.74f},{59,-24.72f}},
                {"B-room10",{-40.012f,46.771f},{-37.929f,46.454f}},
                {"B-room8",{-26.361f,-12.657f},{-26.114f,-10.565f}},
                {"M-inside4",{-73.28f,150.43f},{-74,152.41f}},
                {"M-inside5",{96.184f,181.913f},{96.904f,183.893f}},
                {"M-inside6",{-117.97f,164.03f},{-115.09f,162.5f}},
            };
            const auto tag=prefix+name;
            for(const Lens &v:views)if(tag==v.tag){
                snap(name,v.from,v.aim,-.074f);
                return true;
            }
            return false;
        };
        for(int j=0;j<7;++j){
            const auto &c=m.views.at(j);
            // Leave room for the rooftop machinery, above the entrance.
            Vec toward=c.point+front(c.yaw)*10;
            if(area==0 && j==0) snap("front0",{34.3f,-133.85f},{29.25f,-125.75f},.162f);
            else if(area==0 && j==3) snap("front3",{-64,-131},{-71,-114},.42f);
            else if(area==0 && j==4) snap("front4",{-97,-150},{-111,-149},.23f);
            else if(area==0 && j==5) snap("front5",{50,30},{40.17f,40.8f},.32f);
            else if(area==0 && j==6) snap("front6",{23,155},{13,175},.33f);
            else if(area==1 && j==2) snap("front2",{8.65f,-4.72f},{-1.3f,-3.68f},.218f);
            else if(area==1 && j==3) snap("front3",c.point+Vec{-1.44f,1.44f},toward,.118f);
            else if(area==1 && j==5) snap("front5",{68,-65},{78,-79},.354f);
            else if(area==1 && j==6) snap("front6",{69,-10},{58,-19},.232f);
            else if(area==2 && j==0) snap("front0",{34,-38},{26.4f,-36},.164f);
            else if(area==2 && j==3) snap("front3",c.point+front(c.yaw)*3.f,toward,.162f);
            else if(area==2 && j==4) snap("front4",{-96,143},{-74,151},.36f);
            else if(area==2 && j==5) snap("front5",{97,192},{94,179},.19f);
            else if(area==2 && j==6) snap("front6",{-98.6f,158},{-112,161},.256f);
            else snap("front"+std::to_string(j),c.point,toward,.09f);
            const auto interior="inside"+std::to_string(j);
            if(equipment(interior))continue;
            const trial::Threshold *door=nullptr;
            float best=1e8f;
            for(const auto &t:m.thresholds) {
                float d=dist(m.rooms.at(j),t.at)+.15f*dist(c.point,t.at);
                if(j<6 && t.gate/2==j && t.gate>=0)d-=100;
                if(d<best){best=d;door=&t;}
            }
            if(door) {
                Vec from=door->at-door->out*.92f;
                if(area==2 && j==0)
                    snap("inside0",{21.72f,-33.68f},{13.16f,-36.28f},-.053f);
                else if(area==2 && j==2)
                    snap("inside2",{72.42f,30.51f},{71.55f,36.75f},-.1f);
                else
                    snap(interior,from,aisle(from,std::atan2(-door->out.x,door->out.z),false),-.084f);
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
            float step=area==2 && !j?2.51f:4.6f; // inside the garden wall
            snap("back"+std::to_string(j),gate-Vec{0.f,step},gate,.054f);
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
            const auto room="room"+std::to_string(j);
            if(!equipment(room))snap(room,c.inside,aisle(c.inside,c.facing,true),-.119f);
            snap("street"+std::to_string(j),c.street-front(c.heading)*5.f,c.inside,.08f);
        }
        for(int j=0;j<2;++j){
            const auto &q=m.sites[j];
            snap("job"+std::to_string(j),q,q.display(),q.pool==Pool::Files?-.693f:-.813f);
        }
        for(auto &q:m.sites)if(q.pool==Pool::AmmoBox){
            snap("ammo",q,q.display(),-.677f);break;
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
        // The seven mission slots keep their indices. Secondary landmarks
        // have street pins of their own, followed by views from the edge.
        if(area==0){
            snap("front7",{97,-61},{112,-56},.23f);
            snap("viaduct",{26,167},{33,210},.16f);
            snap("orchard",{-92,-135},{-103,-185},.13f);
            snap("kiln",{56.1f,-162},{53,-160},.03f);
            snap("works",{95,-50},{112,-56},.21f);
            snap("track",{-99.36f,172.13f},{-91.f,162.55f},.254f);
            snap("yard",{-104,148},{-55,127},.021f);
        }else if(area==1){
            snap("front7",{-37,2},{-28,-8},.26f);
            snap("front8",{-58,47},{-44,42},.28f);
            snap("harbour",{102,0},{149,-5},.2f);
            snap("cranes",{65,18},{145,23},.21f);
            snap("quay",{-31,29},{-43,42},.24f);
            snap("pier",{65,45},{86,28},.16f);
            snap("cold",{-45.26f,119.2f},{-37.12f,123.3f},.143f);
        }else{
            snap("clock",{87,127},{132,124},.23f);
            snap("skyline",{52,-138},{51,-191},.23f);
            snap("pines",{-46,158},{-44,192},.13f);
            snap("luna",{52,-158},{62,-176},.15f);
            snap("arcade",{9.35f,-33.47f},{14.3f,-36.25f},-.041f);
            snap("reverse",{16.99f,-38.42f},{13.84f,-35.73f},-.058f);
            snap("nightbus",{-32,120},{34,117},.014f);
        }
    }
    if(!taken) throw std::runtime_error("No matching raid cameras");
}
}
