#pragma once
#include <fstream>
#include <iomanip>
#include "screen-lens.hpp"
#include "weather-fixture.hpp"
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
        string prefix=string(1,"YBMH"[area])+"-";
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
            // Take the unlit horizons during the first ordinary lightning
            // pulse of this raid. Other views keep the ambient blackout.
            const bool horizon=tag=="B-harbour" || tag=="B-cranes" || tag=="B-quay" || tag=="B-pier" ||
                tag=="M-clock" || tag=="M-skyline" || tag=="M-pines" || tag=="M-luna";
            const auto savedTime=g.time;
            const auto savedWeather=g.bits.weatherSeed;
            if(night && horizon) {
                weatherTest::opening(g.bits,storm::Sky::Rubine);
                g.time=weatherTest::first(g.bits,0).frame+15;
            }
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
            g.time=savedTime;
            g.bits.weatherSeed=savedWeather;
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
        // Keep both lighting passes fixed to the working side of each
        // building. The three secondary rooms also serve their shop pins.
        auto picture=[&](const string &name){
            struct Lens { const char *tag; Vec from,aim; float pitch; };
            static const Lens views[]={
                {"Y-room0",{-73.04f,124.54f},{-73.93f,128.44f},-0.129f},
                {"Y-room11",{48.56f,89.553f},{51.008f,86.389f},-0.129f},
                {"B-room1",{49.32f,-150.18f},{52.924f,-151.916f},-0.106f},
                {"B-room3",{118.06f,-121.55f},{114.16f,-120.66f},-0.129f},
                {"B-room6",{-82.569f,-73.614f},{-78.722f,-72.52f},-0.129f},
                {"M-room2",{7.06f,-121.55f},{10.96f,-120.66f},-0.106f},
                {"M-room6",{-100.251f,-82.212f},{-104.097f,-83.311f},-0.129f},
                {"M-room8",{-78.658f,82.824f},{-74.685f,83.292f},-0.129f},
                {"Y-front0",{33.77f,-133.1f},{24,-126},0.247f},
                {"Y-front1",{57.7f,135.15f},{62,127},0.169f},
                {"Y-front2",{8,34},{14.5f,26.8f},0.19f},
                {"Y-front3",{-76,-135.05f},{-68,-121},0.252f},
                {"Y-front4",{-98,-144},{-108,-147},0.164f},
                {"Y-front5",{52,31},{40,40.6f},0.27f},
                {"Y-front6",{-1,180},{7,176},0.17f},
                {"Y-front7",{97.15f,-48},{106,-56},0.071f},
                {"Y-inside0",{21.68f,-116.18f},{17.68f,-116.18f},-0.129f},
                {"Y-inside1",{73.04f,126.04f},{72.15f,122.14f},-0.129f},
                {"Y-inside2",{11.792f,13.376f},{9.245f,16.461f},-0.106f},
                {"Y-inside3",{-64,-115.89f},{-71,-114},-0.092f},
                {"Y-inside4",{-108.928f,-145.581f},{-109,-143.28f},-0.056f},
                {"Y-inside5",{41.19f,36.85f},{42.897f,36.3f},-0.083f},
                {"Y-inside6",{9.18f,175.68f},{10.07f,171.78f},-0.129f},
                {"Y-room4",{111.537f,-52.302f},{109.785f,-53.15f},-0.183f},
                {"Y-track",{-102.94f,170.765f},{-91,164.1f},0.298f},
                {"Y-works",{104.8f,-68.7f},{104.8f,-56},-.046f},
                {"B-street0",{47.2f,155.39f},{49.5f,161.64f},0.136f},
                {"B-street2",{-94.68f,-142.1f},{-97,-149.64f},0.245f},
                {"B-cold",{-35,111},{-36,123},0.342f},
                {"B-front0",{-45,112},{-36,123},0.284f},
                {"B-front1",{58.86f,-34.251f},{72,-29},0.32f},
                {"B-front2",{6,-4.88f},{-1,-3},0.138f},
                {"B-front3",{14,-132},{22,-123},0.404f},
                {"B-front4",{-83,120},{-86,127},0.157f},
                {"B-front5",{81.5f,-95},{75,-86.57f},0.375f},
                {"B-front6",{67.3f,-24},{59,-18},0.19f},
                {"B-front7",{-41,-0.36f},{-30,-6},0.325f},
                {"B-front8",{-58,47},{-49,42},0.16f},
                {"B-inside0",{-28.52f,135.89f},{-24.916f,134.154f},-0.106f},
                {"B-inside1",{74.18f,-30.32f},{75.916f,-33.924f},-0.129f},
                {"B-inside2",{-6.331f,-3.078f},{-3.837f,-6.205f},-0.129f},
                {"B-inside3",{28.368f,-117.241f},{29.75f,-119.37f},-0.137f},
                {"B-inside4",{-83.847f,139.424f},{-85.5f,141.87f},-0.02f},
                {"B-inside5",{81.151f,-82.287f},{77.154f,-82.435f},-0.106f},
                {"B-inside6",{58.32f,-18.18f},{57.43f,-14.28f},-0.106f},
                {"B-quay",{-51.148f,25.148f},{-42.2f,32},0.123f},
                {"B-room8",{-26.361f,-12.657f},{-26.114f,-10.565f},-0.074f},
                {"B-room10",{-44.384f,44.612f},{-45.379f,40.738f},-0.106f},
                {"M-front0",{33,-34},{26,-36},0.142f},
                {"M-front1",{87.92f,-116.55f},{95,-112},0.215f},
                {"M-front2",{85.6f,35.21f},{76,31},0.213f},
                {"M-front3",{49,124},{49,118},0.217f},
                {"M-front4",{-83,172},{-74,154},0.375f},
                {"M-front5",{91.47f,166.79f},{95.02f,175.12f},0.145f},
                {"M-front6",{-98.6f,158},{-109,162},0.23f},
                {"M-inside0",{21.72f,-33.68f},{13.16f,-36.28f},-0.053f},
                {"M-inside1",{95.68f,-107.32f},{96.57f,-103.42f},-0.106f},
                {"M-inside2",{69.618f,30.561f},{71.192f,26.884f},-0.129f},
                {"M-inside3",{58.659f,110.172f},{57,107.943f},-0.117f},
                {"M-inside4",{-73.28f,150.43f},{-74,152.41f},-0.074f},
                {"M-inside5",{88.444f,183.183f},{92.344f,182.293f},-0.106f},
                {"M-inside6",{-111.11f,156.52f},{-111.11f,160.52f},-0.106f},
            };
            const auto tag=prefix+name;
            for(const Lens &v:views)if(tag==v.tag){
                float deck=0;
                if(tag=="Y-inside3"){
                    // The spinning floor is reached by the mill staircase.
                    // Take the same support height as a player upstairs.
                    const Vec mill=m.rooms.at(3);
                    auto stairs=std::min_element(m.stairs.begin(),m.stairs.end(),
                        [&](const auto &a,const auto &b){return dist(a.at,mill)<dist(b.at,mill);});
                    if(stairs==m.stairs.end())throw std::runtime_error("No mill staircase");
                    deck=stairs->height(1)-elevation(v.from,g.bits);
                    Actor runner{};
                    runner.pos=v.from;
                    runner.deck=deck;
                    if(!leanClear(runner,v.from,g.bits))throw std::runtime_error("Obstructed spinning floor");
                }
                snap(name,v.from,v.aim,v.pitch,deck);
                return true;
            }
            return false;
        };
        for(int j=0;j<7;++j){
            if(!picture("front"+std::to_string(j)) || !picture("inside"+std::to_string(j)))
                throw std::runtime_error("Missing building lens "+prefix+std::to_string(j));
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
            // Show both banks of coils and the usable perimeter. Keep
            // the dock gate clear of the fence at the end of the approach.
            static const float offset[][4]={{-2.87f,0.f,0.f,0.f},{3.23f,0.f,0.f,0.f},{0.f,0.f,0.f,2.7f},{0.f,0.f,0.f,0.f},{0.f,0.f,0.f,0.f}};
            static_assert(districtCount<=std::size(offset));
            Vec target=m.exits[j];
            float aim=offset[area][j];
            Vec from=target+Vec{aim,(target.z>0?-1.f:1.f)*(aim?6.38f:7.04f)};
            snap("exit"+std::to_string(j),from,target,.016f);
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
            if(!picture(room))snap(room,c.inside,aisle(c.inside,c.facing,true),-.119f);
            const auto street="street"+std::to_string(j);
            if(!picture(street))snap(street,c.street-front(c.heading)*5.f,c.inside,.08f);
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
        for(int j=0;j<2;++j)caseShot("job"+std::to_string(j),m.sites[j],j||area==1);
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
            if(s.level && s.pool==Pool::Medic && aid<0)aid=i;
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
        // The clinic can operate anywhere on an upper floor. Match its
        // actual building and deck, independent of distance to the landing.
        const auto owner=std::find_if(m.interiors.begin(),m.interiors.end(),
            [&](const trial::Interior &h){return h.contains(kit);});
        const auto stairs=std::find_if(m.stairs.begin(),m.stairs.end(),[&](const trial::Stair &s){
            return owner!=m.interiors.end() && owner->contains(s.at) && kit.level<s.levels &&
                std::abs(s.height(kit.level)-kit.standY())<.01f;
        });
        if(stairs==m.stairs.end())throw std::runtime_error("Missing first aid staircase");
        snap("stairs"+std::to_string(stairs-m.stairs.begin()),stairs->point(.55f,-2.16f),stairs->at,.06f);
        snap("aid"+std::to_string(aid),kit,kit.display(),std::atan2(-.73f,dist(kit,kit.display())),
             kit.standY()-elevation(kit,g.bits));
        for(auto &rack:m.receivers){
            const auto lens=screenLens(rack,g.bits);
            snap("screen",lens.a,rack.pos,std::atan2(lens.h-lens.y,dist(lens.a,rack.pos)));
            break;
        }
        // The seven mission slots keep their indices. Secondary landmarks
        // have street pins of their own, followed by views from the edge.
        if(area==0){
            picture("front7");
            snap("viaduct",{26,167},{33,210},.16f);
            snap("orchard",{-104,-151},{-108,-165},.013f);
            snap("kiln",{56.7f,-164.41f},{49.8f,-160},.099f);
            picture("works");
            picture("track");
            snap("yard",{-104,148},{-55,127},.021f);
        }else if(area==1){
            picture("front7");
            picture("front8");
            snap("harbour",{102,0},{149,-5},.2f);
            snap("cranes",{65,18},{145,23},.21f);
            picture("quay");
            snap("pier",{65,45},{86,28},.16f);
            picture("cold");
        }else if(area==mapSize::highcross){
            snap("crossing",{2,-10},{-2,-70},.152f);
            snap("gallery",{0,-27},{0,-105},.068f);
            snap("dispatch",{14,-117},{22,-111},.063f);
            snap("archive",{-13,-107},{-22,-100},.072f);
            snap("line",{-3.12f,57},{3,-72},.122f);
            snap("subway",{139.5f,-33},{143,-1},-.059f);
            snap("booth",{-8,45},{-15.6f,50},.084f);
        }else{
            snap("clock",{87,127},{132,124},.23f);
            snap("skyline",{52,-138},{51,-191},.23f);
            snap("pines",{-47,170},{-42,188},.038f);
            snap("luna",{52,-158},{62,-176},.15f);
            snap("arcade",{9.35f,-33.47f},{14.3f,-36.25f},-.041f);
            snap("reverse",{16.99f,-38.42f},{13.84f,-35.73f},-.058f);
            snap("nightbus",{-108,-177},{-111,-173},.031f);
        }
    }
    if(!taken) throw std::runtime_error("No matching raid cameras");
}
}
