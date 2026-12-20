#pragma once
#include "district-fog.hpp"
#include "district-occupied.hpp"
#include "raid-survey.hpp"
#ifdef DC_DISTRICT_TRIAL
#include "interior-survey.hpp"
#include "district-utilities.hpp"
#include "storm-survey.hpp"
#endif
// Run against the desktop GL frontend or the software fallback. No profile
// path, network client, game window or asset substitution is involved.
namespace dc {
inline void survey(App &app,int argc,char **argv){
    const string which=argc>4?argv[4]:"pins";
    const string folder=argv[2];
    if(which=="raids" || which=="night")return raidSurvey(app,folder,which=="night",argc,argv);
    const int w=which=="interiors"?960:1280,h=w*9/16;
    if(which=="occupied"){occupiedSurvey(app,folder);return;}
    if(which=="redeploy"){
        auto &game=app.game;
        app.ui.w=w;
        Sheet frame(w,h);
        auto snap=[&](string name){
            app.scene.render(game,0,app.v,w,h);
            app.draw();
            frame.take(0,0,w,h);
            frame.save(folder+name);
            std::cout<<name<<"  hp "<<app.me().hp<<" captive "<<int(game.haunt.captive)
                     <<" descent "<<app.v.descent<<" draw "<<app.scene.draws<<std::endl;
        };
        app.update(0);
        snap("base");
        for(int i=0;i<3;++i){
            if(i)app.show(Base);
            if(!game.selectDistrict(i%2)||!app.dispatch({Action::Deploy}))
                throw std::runtime_error("Failed to deploy in capture");
            // Replay a late animation sample before the first frame, then
            // exercise the ordinary completion and skip paths.
            if(i){app.v.descent=31;app.v.gripAtDeath=29;}
            app.update(0);
            if(!app.alive || app.v.descent>=0 || app.v.gripAtDeath!=0 ||
               app.v.liveBite(game,0))throw std::runtime_error("Mouth visible at deployment");
            snap("entry-"+std::to_string(i));
            for(int j=0;j<15;++j)app.update(tick);
            snap("running-"+std::to_string(i));
            if(i==2)break;
            auto &h=game.haunt;
            h.breachAt=game.time;h.leapAt=Haunting::commit;h.captive=0;
            h.breach=app.me().pos;h.aimZ=420;
            game.time+=h.leapAt+Haunting::bite+29;
            snap("held-"+std::to_string(i));
            game.damage(0,2000,tideSource,Zone::Chest,Impact::Standard,Harm::Lash);
            app.update(tick);
            snap("consumed-"+std::to_string(i));
            if(i){
                SDL_Event esc{};
                esc.type=SDL_EVENT_KEY_DOWN;esc.key.scancode=SDL_SCANCODE_ESCAPE;
                app.event(esc);
            }else for(int j=0;j<Haunting::swallow;++j)app.update(tick);
            snap("report-"+std::to_string(i));
        }
        return;
    }
#ifndef DC_DISTRICT_TRIAL
    throw std::runtime_error("This camera requires the district trial build");
#else
    app.ui.w=w;
    auto &g=app.game;
    app.v.quality=2;
    const auto match=[&](const string &key){
        if(argc<=5)return true;
        for(int i=5;i<argc;++i)if(key.compare(0,string(argv[i]).size(),argv[i])==0)return true;
        return false;
    };
    int photos=0;
    Sheet frame(w,h);
    auto photograph=[&](const string &key,bool hud=false){
        if(blocked(app.me().pos,g.bits))throw std::runtime_error("View obstructed at "+key);
        app.message=0;
        app.scene.updateEffects(g,tick,0);
        app.scene.render(g,0,app.v,w,h);
        if(hud)app.draw();
        if(key.empty())return;
        frame.take(0,0,w,h);
        frame.save(folder+key);
        ++photos;
    };
    for(int i=0;i<2;++i){
        string key=i?"S":"K";
        app.chooseDistrict(i);
        app.show(Briefing);
        app.walkTrial();
        app.update(.019f);
        if(!g.walking || !app.alive || app.page!=Raid)throw std::runtime_error("Walk did not start");
        app.v.time=7.05f;
        const auto &m=trial::layout(i);
        auto serial=[](int n){return (n<9?"0":string())+std::to_string(n+1);};
        if(which=="interiors"){
            interiors::survey(app,folder,key,photograph);
        }else if(which=="utilities"){
            inspectUtilities(app,key,photograph,match);
        }else if(which=="faults"){
            inspectFaults(app,key,photograph,match);
        }else if(which=="storm"){
            stormSurvey(app,key,photograph);
        }else if(which=="fog"){
            // Find a real straight, level, unoccluded stretch in the baked
            // layout. Use exactly the same time and camera for each range.
            Actor &target=g.a[clients];
            Vec start{},line{};
            float yaw=0;
            for(const auto &seg:m.pathSegments){
                Vec direction=Vec{seg.endX,seg.endZ}-seg;
                if(direction.len()<12 || seg.r<1.25f)continue;
                direction=direction*(1.f/direction.len());
                for(float sign:{1.f,-1.f}){
                    Vec axis=direction*sign;
                    bool level=true;
                    for(int j=0;j<96 && level;++j){
                        Vec p=seg+axis*float(j);
                        level=!blocked(p,g.bits,.52f)&&std::abs(elevation(p,g.bits))<.09f;
                    }
                    if(!level||!clear(seg,seg+axis*95,g.bits))continue;
                    start=seg;line=axis;
                    yaw=std::atan2(axis.x,-axis.z);break;
                }
                if(line.len()>.5f)break;
            }
            if(line.len()<.5f)throw std::runtime_error("No 95 m test range");
            app.goTo(start,yaw,0,"");
            target.yaw=yaw+pi;target.faction=1;target.speed=0;target.pose=0;
            photograph(key+"-empty");
            const auto empty=frame.pixels;
            for(int metres:{10,35,55,65,74,83,92}){
                target.pos=start+line*float(metres);
                target.hp=100;
                photograph(key+"-fog-"+std::to_string(metres));
                int changed=0,peak=0;
                for(int z=h/3;z<h*2/3;++z)for(int x=w/2-36;x<w/2+36;++x)for(int c=0;c<3;++c){
                    const int at=(z*w+x)*4+c;
                    int delta=std::abs(int(empty[at])-int(frame.pixels[at]));
                    peak=std::max(peak,delta);changed+=delta>4;
                }
                float light=fog::contrast(start,target.pos,1.62f,1.62f,g.time*tick);
                std::printf("  %dm   contrast %.3f   peak %d   samples >4 %d\n",metres,light,peak,changed);
                if((metres<=35 && changed<5)||(metres>=fog::horizon+1 && changed>0))
                    throw std::runtime_error("Target failed range check");
            }
            target.hp=0;
        }else if(which=="cars"){
            int count=0;
            for(const auto &site:m.sites)if(site.boot()){
                int index=app.visitCar(count);
                const string tag=key+"-car-"+serial(count++);
                const bool show=count==1 || (argc>5 && match(tag));
                photograph(show?tag+"-closed":"",show);
                Command pick=app.nearby();
                if(index<0 || pick.op!=Action::Inspect || pick.k!=index || !g.command(0,pick))
                    throw std::runtime_error("Closed lid pick "+tag);
                g.command(0,{Action::Close});
                app.v.time+=.48f;
                photograph(show?tag+"-open":"",show);
                pick=app.nearby();
                if(pick.op!=Action::Inspect || pick.k!=index)throw std::runtime_error("Open boot pick "+tag);
                std::cout<<tag<<" checked\n";
            }
        }else if(which=="angles"){
            for(int j=0;j<int(m.views.size());++j){
                const string tag=m.views[j].tag;
                if(!match(tag))continue;
                app.visitView(j);
                photograph(tag);
            }
        }else if(which=="starts"){
            for(int j=0;j<int(m.spawns.size());++j){
                Vec start=m.spawns[j],dir=m.approaches[j]-start;
                app.goTo(start,std::atan2(dir.x,-dir.z),0,"");
                photograph(key+serial(j)+"-spawn",true);
            }
        }else{
            for(int j=0;j<int(m.cameras.size());++j){
                if(which=="sample" && j!=(i?6:3))continue;
                for(int k=0;k<2;++k){
                    string tag=key+serial(j)+(k?"-inside":"-street");
                    if(!match(tag))continue;
                    app.visitPin(j,k);
                    photograph(tag,which=="hud");
                }
            }
        }
        app.leaveTrial();
        if(g.walking || app.alive || app.page!=Briefing)throw std::runtime_error("Walk did not end");
    }
    if(!photos)throw std::runtime_error("No matching cameras");
#endif
}
}
