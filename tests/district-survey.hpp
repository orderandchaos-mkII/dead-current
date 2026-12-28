#pragma once
#include "district-fog.hpp"
#include "floor-survey.hpp"
#include "district-occupied.hpp"
#include "raid-survey.hpp"
#include "storm-survey.hpp"
#include "weather-film.hpp"
#include <filesystem>
#include "health-stills.hpp"
#include "publication.hpp"
#ifdef DC_HIGHCROSS
#include "highcross-survey.hpp"
#endif
#ifdef DC_DISTRICT_TRIAL
#include "interior-survey.hpp"
#include "district-utilities.hpp"
#endif
// Run against the desktop GL frontend or the software fallback. No profile
// path, network client, game window or asset substitution is involved.
namespace dc {
inline void survey(App &app,int argc,char **argv){
    const string which=argc>4?argv[4]:"pins";
    const string folder=argv[2];
#ifdef DC_HIGHCROSS
    if(which=="highcross" && argc==6)return guideExposures(app,mapSize::highcross,folder,argv[5]);
    if(which=="highcross-rooms" && argc==6)return guideExposures(app,mapSize::highcross,folder,argv[5],1280);
#endif
#ifdef DC_BLACKPINE
    if(which=="blackpine" && argc==6)return guideExposures(app,mapSize::blackpine,folder,argv[5]);
    if(which=="blackpine-rooms" && argc==6)return guideExposures(app,mapSize::blackpine,folder,argv[5],1280);
#endif
    if(which=="floor-book" && argc==6)return floorBook(app,folder,argv[5]);
    if(which=="raids" || which=="night")return raidSurvey(app,folder,which=="night",argc,argv);
    const int w=which=="interiors"?960:which=="fixtures"?stillWidth:1280,h=w*9/16;
    if(which=="publication" && argc>5)return publication(app,folder,argv[5]);
    if(which=="storm")return stormSurvey(app,folder);
    if(which=="weather")return weatherStudy(app,folder);
    if(which=="weather-film"
#ifdef DC_HIGHCROSS
        || (which=="highcross-film" && argc==6)
#endif
#ifdef DC_BLACKPINE
        || (which=="blackpine-film" && argc==6)
#endif
    ){
        // A raw capture would consume 18 GB. Stream straight to the encoder.
        if(!std::filesystem::is_fifo(folder+"front.rgba"))
            throw std::runtime_error("Use tools/weather-film.py to start the video pipe");
        std::ofstream film(folder+"front.rgba",std::ios::binary);
        std::ofstream audio(folder+"front.f32",std::ios::binary);
        if(!film || !audio)throw std::runtime_error("Capture streams unavailable");
        vector<unsigned char> pixels(stillWidth*stillHeight*4);
        auto frame=[&](const View &v,bool record){
            app.scene.updateEffects(app.game,tick,0);
            if(!record)return;
            app.scene.render(app.game,0,v,stillWidth,stillHeight);
            glReadPixels(0,0,stillWidth,stillHeight,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
            film.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());
            if(glGetError() || !film)throw std::runtime_error("Film capture failed");
        };
#ifdef DC_HIGHCROSS
        if(which=="highcross-film")return guideWalk(app,mapSize::highcross,argv[5],audio,frame);
#endif
#ifdef DC_BLACKPINE
        if(which=="blackpine-film")return guideWalk(app,mapSize::blackpine,argv[5],audio,frame);
#endif
        weatherFilm(app.game,app.audio.mixer,audio,[&](const Actor &eye,bool record){
            View v;
            ultraStill(v);
            v.menu=false;v.time=app.game.time*tick;v.yaw=eye.yaw;v.pitch=eye.pitch;
            frame(v,record);
        });
        return;
    }
    if(which=="injuries")return healthStills(app,folder);
    if(which=="fixtures" && argc>=6) {
        // Inspect solved furniture and two states of the actual raid stock.
        // This mode consumes the same placement checks as field-geometry.
        auto &g=app.game;
        Sheet frame(w,h);
        app.ui.w=w;
        for(int area:mapSize::rotation){
            string name=mapSize::slug(area);
            std::ifstream in(argv[5]+name+".checks");
            if(!in)throw std::runtime_error("Missing placement checks");
            g.bits.district=area;
            g.reset();g.time=593;g.night=false;
            g.a={};app.me().hp=maxHealth;
            auto shot=[&](Vec at,Vec aim,float pitch,string tag) {
                View v{};
                v.menu=false;ultraStill(v);v.time=g.time*tick;
                app.me().pos=at;v.pitch=app.me().pitch=pitch;
                v.yaw=app.me().yaw=std::atan2(aim.x-at.x,at.z-aim.z);
                app.scene.updateEffects(g,tick,0);
                app.scene.render(g,0,v,w,h);
                frame.take(0,0,w,h);
                frame.save(folder+name+"-"+tag);
            };
            const auto &map=trial::layout(area);
            const auto &lift=map.lifts.front();
            g.night=true;
            shot(lift.pos+lift.facing*6.f,lift.pos,.033f,"lift-off");
            g.switchboard.liftUntil=g.time+600;
            g.bits.liftTravel=44;
            shot(lift.pos+lift.facing*6.f,lift.pos,.033f,"lift-on");
            g.switchboard.liftUntil=0;
            g.bits.liftTravel=0;
            g.night=false;
            if (map.stairs.empty())throw std::runtime_error("Missing stairs");
            const auto &s=map.stairs.front();
            auto stairShot=[&](float x,float z,float y,Vec aim,float pitch,const char *tag){
                const Vec at=s.point(x,z);
                app.me().deck=std::max(0.f,y-elevation(at,g.bits));
                shot(at,aim,pitch,tag);
            };
            if(!s.runs.empty()){
                const auto &run=s.runs.front();
                const Vec foot=s.departure(),head=s.arrival();
                const auto &last=s.runs.back();
                const Vec ahead=head-s.point(last.b);
                app.me().deck=0;
                shot(foot,s.point(run.b),.14f,"stair-entry");
                const float turn=s.height(0)+(s.height(1)-s.height(0))*run.hi;
                const Vec rest=s.point(run.b+run.direction()*(s.landing*.5f));
                app.me().deck=turn-elevation(rest,g.bits);
                shot(rest,foot,-.42f,"stair-turn");
                app.me().deck=s.height(1)-elevation(head,g.bits);
                shot(head,s.point(last.a),-.52f,"stair-return");
                shot(head,head+ahead,-.18f,"upper");
                shot(head,s.point(last.a),-.15f,"landing");
            }else{
            stairShot(.55f,-2.16f,s.height(0),s.at,.06f,"stair-entry");
            stairShot(.55f,.73f,(s.height(0)+s.height(1))*.5f,s.point(-.55f,-.36f),-.19f,"stair-turn");
            stairShot(-.55f,-1.98f,s.height(1),s.point(-.55f,0.f),-.69f,"stair-return");
            stairShot(-.55f,-1.65f,s.height(1),s.point(-.55f,-5.f),-.26f,"upper");
            stairShot(-.55f,-1.65f,s.height(1),s.point(-.55f,-5.f),-.08f,"landing");
            }
            for (const auto &site:map.sites)if(site.level && site.pool==Pool::Medic) {
                app.me().deck=site.standY()-elevation(site,g.bits);
                shot(site,site.display(),std::atan2(-.73f,dist(site,site.display())),"upper-kit");
                if(app.nearby().k!=int(&site-map.sites.data()) || app.nearby().op!=Action::Inspect)
                    throw std::runtime_error("Aid kit did not focus");
                break;
            }
            app.me().deck=0;
            for(const auto &t:map.thresholds)if(t.width>2.26f && t.width<2.35f) {
                Vec from=t.at-t.out*2.8f;
                if (blocked(from,g.bits))continue;
                shot(from,t.at,.14f,"shutter");
                break;
            }
            // Pick an accessible approach to a working gate. Advance the
            // same travel clock that controls the player's passage.
            bool opened=false;
            for(const auto &t:map.thresholds)if(t.gate>=0) {
                const Vec from=t.at+t.out*3.6f;
                if(blocked(from,g.bits))continue;
                const WorldState saved=g.bits;
                g.bits=WorldState(uint16_t(0x3fff^(1<<t.gate)),area);
                g.shiftDoor(t.gate);
                for(int i=0;i<=WorldState::travel;++i){
                    if(i)g.slideDoors();
                    if(i==0 || i==WorldState::travel/2 || i==WorldState::travel)
                        shot(from,t.at,-.025f,"gate-"+std::to_string(i==0?0:i==WorldState::travel?2:1));
                }
                opened=g.bits.aperture(t.gate)>.99f;
                g.bits=saved;
                break;
            }
            if(!opened)throw std::runtime_error("Missing working gate in "+name);
            int racks=0,lathes=0;
            Vec a,b;
            float y;
            string kind;
            while(in>>kind>>a.x>>y>>a.z>>b.x>>y>>b.z){
                bool rack=kind=="walk-warehouse-rack",lathe=kind=="walk-lathe";
                if(!(rack || lathe) || (rack?racks:lathes)>=2)continue;
                Vec center=(a+b)*.5f,side=(b-a)*(1/dist(a,b)),normal{-side.z,side.x};
                Vec from=center+normal*.45f-side*.34f;
                if(blocked(from,g.bits))from=center;
                shot(from,center-normal*.78f,rack?-.36f:-.46f,kind+std::to_string(rack?racks++:lathes++));
            }
            const auto &sites=world(g.bits).sites;
            bool seen[3]={};
            for(int j=0;j<int(sites.size());++j) {
                const auto &s=sites[j];
                if(!s.rack || !g.loot[j].stocked())continue;
                float rise=s.sy-elevation(s,g.bits);
                int tier=rise<.55f?0:rise<1.1f?1:2;
                if(seen[tier])continue;
                float pitch=std::atan2(rise+.055f-1.62f,dist(s,s.display()));
                shot(s,s.display(),pitch,"shelf-"+std::to_string(tier));
                seen[tier]=true;
            }
            for(int j=0;j<int(sites.size());++j)if(sites[j].pool==Pool::Freight) {
                const auto &s=sites[j];
                for(bool open:{false,true}){
                    g.loot[j].searched=open;
                    shot(s,s.display(),-.73f,open?"open":"closed");
                    if(app.nearby().k!=j || app.nearby().op!=Action::Inspect)
                        throw std::runtime_error("Case did not focus");
                }
                break;
            }
        }
        return;
    }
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
            if(!game.selectDistrict(mapSize::rotation[i%mapSize::rotation.size()])||!app.dispatch({Action::Deploy}))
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
                float light=fog::contrast(start,target.pos,1.62f,1.62f,g.time*tick,
                                         fog::forecast(g.bits,g.time),&g.bits);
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
