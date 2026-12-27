#pragma once
#include <fstream>
#include "district-activity.hpp"
// Observe real movement in the same raids as watch.cpp. Resolve each home
// BEFORE simulation and keep the camera out of the AI's world until the
// shutter tick. A second pass omitting the subject tests visibility only.
namespace dc {
inline void occupiedSurvey(App &app,const string &folder){
    struct Angle {
        int run,id,count,seconds;
        Vec eye,target,spawn;
        float yaw,pitch,score;
    };
    constexpr int w=stillWidth,h=stillHeight;
    Sheet photo(w,h),control(w,h);
    auto begin=[](int k,int run){
        auto game=std::make_unique<Game>(144451u+unsigned(run)*0x9e3779b9u);
        if(!game->selectDistrict(k)||!game->command(0,{Action::Deploy})||game->time!=0)
            throw std::runtime_error("Could not recreate raid");
        return game;
    };
    auto advance=[](Game &g,int seconds,auto onArrival){
        while(g.time<60*seconds && g.live()){
            if(g.time%60==0){g.events.clear();g.effects.clear();}
            const auto waiting=g.relief.opening;
            g.step();
            if(g.time>=militiaStart && g.time<=militiaReady && waiting!=g.relief.opening)
                for(int j=clients;j<firstVisitor;j++)
                    if(waiting[j] && !g.relief.opening[j] && g.a[j].hp>0)onArrival(j);
        }
    };
    for(int district:mapSize::rotation){
        const string key=district==mapSize::highcross?"H":"P";
        std::ofstream out(folder+key+"-points.tsv");
        if(!out)throw std::runtime_error("Missing survey folder");
        out.precision(9);
        const auto &m=trial::layout(district);
        auto nearest=[](Vec q,const vector<Vec> &homes){
            int j=-1;
            for(int k=0;k<int(homes.size());++k)
                if(j<0||dist(q,homes[k])<dist(q,homes[j]))j=k;
            if(j<0||dist(q,homes[j])>=14)throw std::runtime_error("No post");
            return j;
        };
        const auto &plan=activity::plan(district);
        const int visitsEnd=4+int(m.nests.size()+m.rivals.size()+m.visits.size());
        const int roamers=visitsEnd+int(m.watches.size()+plan.beats.size());
        auto zone=[&](const Game &g,int id){
            const auto &a=g.a[id];
            const int nestsEnd=4+int(m.nests.size());
            const int rivalsEnd=nestsEnd+int(m.rivals.size());
            if(id==particleSlot)return -1;
            if(id>=firstScav)return nestsEnd+nearest(a.pos,m.rivals);
            if(id>=firstVisitor){
                const int territory=g.encounter[id-firstVisitor].territory;
                if(territory<0 || territory>=int(m.visits.size()))
                    throw std::runtime_error("Missing visitor territory");
                return rivalsEnd+territory;
            }
            if(a.faction==1){
                const int post=g.bots[id].post;
                if(post<0 || post>=watchPosts)return -1;
                return post<4?post:visitsEnd+(post-4);
            }
            return id>=roamingStart?roamers+id-roamingStart:4+nearest(a.pos,m.nests);
        };
        vector<vector<Angle>> sites(roamers+plan.nests.size());
        auto patrol=[&](int k){return k<4 || (k>=visitsEnd && k<roamers);};
        for(int run=0;run<96;++run){
            if(run%12==0)std::cerr<<key<<" / evaluating raid "<<run+1<<" of 96\n";
            const auto game=begin(district,run);
            auto &g=*game;
            array<int,actors> home{},arrival{};
            array<Vec,actors> start{};
            for(int j=clients;j<actors;++j){
                start[j]=g.a[j].pos;
                home[j]=g.a[j].hp>0?zone(g,j):-1;
            }
            // Some ambush creatures wait for a clear route out of cover.
            // Prefer early frames and only wait longer for a vacant roll.
            for(int seconds=2;seconds<=24;seconds+=2){
                if(seconds>18){
                    bool need=false;
                    for(int k:home)if(k>=0 && sites[k].empty())need=true;
                    if(!need)break;
                }
                // Register the first tick each member of the staggered watch
                // appears, exactly as in the activity survey.
                advance(g,seconds,[&](int j){
                    if(home[j]>=0)return;
                    home[j]=zone(g,j);
                    arrival[j]=g.time;
                    start[j]=g.a[j].pos;
                });
                if(!g.live())break;
                for(int j=clients;j<actors;j++){
                    const auto &a=g.a[j];
                    int k=home[j];
                    if(k<0 || a.hp<=0 || a.speed<.28f)continue;
                    if(g.time-arrival[j]>8*60 && !sites[k].empty())continue;
                    float travel=dist(a.pos,start[j]);
                    if(travel<.5f || travel>12.f)continue;
                    // Repeated subjects can share the exact same beat across
                    // seeds. Keep a range of angles without recording duplicates.
                    if(!patrol(k) && sites[k].size()>6500)continue;
                    // Keep one patrol view in each district inside a
                    // defended workplace for the guarded interiors sheet.
                    // Prefer actual indoor sightings even when the group
                    // is more spread out and easier to frame in the yard.
                    const auto room= k==3
                        ?std::find_if(m.interiors.begin(),m.interiors.end(),
                            [&](const auto &b){return b.contains(a.pos);})
                        :m.interiors.end();
                    const bool human=a.faction!=2;
                    const float tall=human?1.83f:a.named()?profile(a.visitor()).height:2.35f;
                    const float target=elevation(a.pos,g.bits)+tall*(human?.56f:.53f);
                    const float range=std::max(3.7f,tall*1.55f)+(patrol(k)?.89f:0.f)+(a.visitor()==Visitor::Moth?1.55f:0.f);
                    for(int i=0;i<16;i++){
                        const float angle=a.yaw+(i%2?1:-1)*(.18f+.198f*(i/2));
                        for(float offset:{1.f,1.42f,.84f,1.94f}){
                            const Vec from=a.pos+front(angle)*(range*offset);
                            if(blocked(from,g.bits,.45f))continue;
                            const float eye=elevation(from,g.bits)+1.62f;
                            if(Ray{from,a.pos,eye,target}.loss(g.bits))continue;
                            const float yaw=std::atan2(a.pos.x-from.x,from.z-a.pos.z);
                            const float pitch=std::atan2(target-eye,dist(from,a.pos));
                            // Favour three-quarter steps, leaving space ahead of
                            // the moving figure. At a post, favour a patrol that
                            // can be read as separate silhouettes.
                            float stride=std::abs(std::sin(2*pi*a.stride/64.f));
                            float score=3.7f-2.47f*std::abs(std::abs(angle-a.yaw)-(human?.98f:.71f))
                                       -1.54f*std::abs(offset-1)+.24f*std::min(a.speed,2.5f)
                                       +.34f*std::min(travel,2.f)+.4f*stride-.024f*seconds;
                            const float ahead=human?.103f:.072f;
                            const float lens=yaw+(angle<a.yaw?ahead:-ahead);
                            int count=1;
                            for(float d:{-.5f,.5f}){
                                if(Ray{from,a.pos+right(yaw)*d,eye,target}.loss(g.bits))score-=1.4f;
                                if(Ray{from,a.pos,eye,target+d*tall*.86f}.loss(g.bits))score-=1.f;
                            }
                            for(int q=clients;q<actors;q++){
                                if(q==j||g.a[q].hp<=0)continue;
                                auto p=g.a[q].pos;
                                float depth=dist(from,p);
                                if(depth<2.3f)score-=7.f;
                                if(!patrol(k)||home[q]!=k||depth>16)continue;
                                float u=std::atan2(p.x-from.x,from.z-p.z);
                                const float difference=std::abs(std::remainder(u-yaw,2*pi));
                                if(difference<.13f&&depth<dist(from,a.pos))score-=4;
                                if(difference>.17f&&difference<.72f&&visitorPath(from,p,g.bits)){
                                    score+=1.91f-.05f*depth+(g.a[q].speed>.25f?.69f:0.f);
                                    ++count;
                                }
                            }
                            if(room!=m.interiors.end() && room->contains(from))score+=20.f;
                            sites.at(k).push_back({run,j,count,seconds,from,a.pos,start[j],lens,pitch,score});
                        }
                    }
                }
            }
        }
        for(int k=0;k<int(sites.size());++k){
            auto &list=sites[k];
            std::sort(list.begin(),list.end(),[](const Angle &a,const Angle &b){return a.score>b.score;});
            vector<Angle> exposed;
            const string id=key+"N"+(k<9?"00":k<99?"0":"")+std::to_string(k+1);
            std::printf("%s   %zu angles\n",id.c_str(),list.size());
            std::fflush(stdout);
            for(const auto &c:list){
                bool repeat=false;
                for(const auto &q:exposed)if(dist(c.eye,q.eye)<2.75f&&dist(c.target,q.target)<1.9f)repeat=true;
                if(repeat)continue;
                auto game=begin(district,c.run);
                auto &g=*game;
                bool matched=false;
                auto check=[&](int id){
                    if(id==c.id && !matched)
                        matched=zone(g,id)==k && dist(c.spawn,g.a[id].pos)<=.001f;
                };
                if(!patrol(k))check(c.id);
                advance(g,c.seconds,check);
                if(!matched)throw std::runtime_error("Wrong home "+id);
                Actor &player=g.a[0],&subject=g.a[c.id];
                if(subject.hp<=0||dist(c.target,subject.pos)>.001f||subject.speed<.28f||blocked(c.eye,g.bits))
                    throw std::runtime_error("Patrol diverged "+id);
                View v;
                v.time=g.time*tick;ultraStill(v);v.menu=false;
                player.pos=c.eye;
                player.yaw=v.yaw=c.yaw;player.pitch=v.pitch=c.pitch;
                app.scene.render(g,0,v,w,h);
                photo.take(0,0,w,h);
                subject.hp=0;
                app.scene.render(g,0,v,w,h);
                control.take(0,0,w,h);
                int pixels=0;
                // Keep the same centre crop and minimum visible fraction at 1080p.
                constexpr int half=285*w/1280;
                for(int y=44*h/720;y<h-55*h/720;++y)for(int x=w/2-half;x<w/2+half;++x){
                    const int i=4*(y*w+x);
                    int delta=0;
                    for(int b=0;b<3;b++)delta+=std::abs(int(photo.pixels[i+b])-int(control.pixels[i+b]));
                    if(delta>33)++pixels;
                }
                if(pixels<3500*w/1280*h/720)continue;
                exposed.push_back(c);
                const string file=id+"-"+std::to_string(exposed.size());
                photo.save(folder+file);
                out<<file<<'\t'<<c.run<<'\t'<<c.id<<'\t'<<c.eye.x<<'\t'<<c.eye.z
                   <<'\t'<<v.yaw<<'\t'<<v.pitch<<'\t'<<c.target.x<<'\t'<<c.target.z
                   <<'\t'<<pixels<<'\t'<<c.count<<'\t'<<c.seconds<<'\t'<<subject.speed
                   <<'\t'<<c.spawn.x<<'\t'<<c.spawn.z<<'\n';
                if(exposed.size()==1)break;
            }
            if(exposed.empty())std::cerr<<"No visible angle "<<id<<"\n";
        }
    }
}
}
