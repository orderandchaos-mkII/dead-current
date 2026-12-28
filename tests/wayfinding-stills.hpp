#pragma once
#include "stills.hpp"
#include "search-fixture.hpp"

namespace dc {
inline void wayfindingStills(App &app,const string &folder,const string &study) {
    auto &g=app.game;
    for (int area=0;area<districtCount;++area) {
        app.alive=false;
        g=Game(1986);
        if(!g.selectDistrict(area))throw std::runtime_error("No district");
        const string region=area?"silt-":"";
        app.show(Briefing);
        app.mx=0; app.my=0; app.message=0;
        auto shot=[&](string name,bool hud=false,int w=1280) {
            app.ui.w=w;
            app.scene.render(g,app.id,app.v,w,720);
            if(hud)app.draw();
            Sheet image(w,720);image.take(0,0,w,720);
            image.save(folder+region+name);
        };
        auto read=[&](Item note,string title,int width=1280) {
            app.ui.w=width;
            int pos=app.store()->anchor(note);
            if(pos<0)throw std::runtime_error("No paper found");
            app.scroll=std::max(0,pos/storeWidth-3);
            auto bounds=InventoryLayout(app.ui.w).storage(pos,app.scroll);
            SDL_Event e{};
            e.type=SDL_EVENT_MOUSE_BUTTON_DOWN;
            e.button.x=bounds.x+15;e.button.y=bounds.y+12;e.button.button=SDL_BUTTON_LEFT;e.button.clicks=2;
            app.event(e);
            if(app.inv.reading!=note)throw std::runtime_error("Cannot unfold the paper");
            shot(title,true,width);
            e={};e.type=SDL_EVENT_KEY_DOWN;e.key.scancode=SDL_SCANCODE_ESCAPE;
            app.event(e);
            if(app.page!=Pack || app.inv.reading!=None)throw std::runtime_error("Cannot fold paper");
        };
        if(study=="paper") {
            int job=0;
            while(job<jobCount && (jobs[job].district!=area || !jobOpen(job,0) || enclosure[job]==None))++job;
            if(job==jobCount)throw std::runtime_error("Missing starter job");
            app.vendor=jobs[job].vendor;app.contract=job;
            app.show(Shop);
            if(!g.command(app.id,{Action::Accept,job,app.vendor}))throw std::runtime_error("No contract");
            shot("job",true);
            app.show(Pack);
            shot("enclosed",true);
            read(enclosure[job],"enclosure");
            app.show(Briefing);
        }
        if(study=="all"||study=="ui") {
            shot("briefing",true);
            shot("briefing-small",true,960);
            app.show(Shop);
            shot("contact",true);
            app.show(Briefing);
            if(study=="ui")continue;
        }
        app.deploy();app.update(.021f);app.message=0;
        if(app.page!=Raid)throw std::runtime_error("Cannot start location tour");
        for(int i=clients;i<actors;i++)g.a[i].hp=0;
        g.time=484;
        app.v.quality=3;app.v.ink=1;app.v.time=8.067f;
        auto &a=app.me();
        auto aim=[&](Vec from,Vec target,float y) {
            a.pos=from;
            if(blocked(a.pos,g.bits))throw std::runtime_error("Obstructed view at "+std::to_string(a.pos.x)+", "+std::to_string(a.pos.z));
            auto dir=target-a.pos;
            app.v.yaw=a.yaw=std::atan2(dir.x,-dir.z);
            app.v.pitch=a.pitch=std::atan2(y-elevation(a.pos,g.bits)-1.6f,dist(from,target));
            app.scene.updateEffects(g,tick,0);
        };
        if(study=="paper") {
            g.invocation.remaining=0;
            const int start=area?ChapelSlip:RelaySlip;
            for(int index=0;index<4;++index) {
                Item note=Item(start+index);
                int site=0;
                while(site<int(g.loot.size()) && !g.loot[site].bag[note])++site;
                if(site>=int(g.loot.size()))throw std::runtime_error("Missing local print");
                a.pos=g.loot[site].pos;
                if(!g.command(app.id,{Action::Inspect,site}))throw std::runtime_error("Cannot reach local print");
                app.show(Pack);
                finishSearch(g);
                read(note,"scrap-"+std::to_string(index),index==3?960:1280);
                app.show(Raid);
            }
            continue;
        }
        if(study=="canopy") {
            // Match ground cover, the crown silhouette and the gap between
            // trunks from the same standing height across quality levels.
            struct Viewpoint {Vec from, to; float height;};
            constexpr Viewpoint shots[2][4]={
                {{{-45,-65},{-42.64f,-66.76f},5.8f},{{65,-35},{62.7f,-32.79f},3.4f},
                 {{-65,5},{-61.94f,8.18f},1.05f},{{35,5},{36.28f,.48f},1.4f}},
                {{{-65,-60},{-71.68f,-58.19f},3.1f},{{65,-35},{62.7f,-32.79f},2.f},
                 {{-50,50},{-49.48f,51.51f},1.f},{{20,60},{19.2f,62.35f},1.1f}}
            };
            g.night=false;
            for (int i=0;i<4;i++) {
                auto p=shots[area][i];
                aim(p.from,p.to,elevation(p.to,g.bits)+p.height);
                for(int quality:{0,3}) {
                    app.v.quality=quality;
                    shot("canopy-"+std::to_string(i)+"-"+std::to_string(quality));
                }
            }
            continue;
        }
        if(!area && (study=="all" || study=="station")) {
            aim({9.14f,-18.9f},{16.75f,-28.46f},2.59f);
            app.v.quality=2;
            shot("forecourt",true);
            app.v.quality=3;
            shot("forecourt-print");
            aim({17.65f,-28.34f},{16.23f,-34.f},1.71f);
            shot("forecourt-entry");
            aim({15.08f,-33.61f},{20.4f,-36.42f},1.55f);
            shot("forecourt-counter");
        }
        if(study=="all" || study=="clues") {
            Vec cage=Exchange::cage(g.bits);
            Vec side{0,area?-1.f:1.f};
            aim(cage+side*4.2f,cage,1.44f);
            shot("lift-idle");
            g.switchboard.liftUntil=g.time+Exchange::liftTicks-56;
            shot("lift-live");
            auto &box=cabinets[area][0];
            aim(box.approach(),box.centre,elevation(box.centre,g.bits)+1.16f);
            shot("breaker");
            g.rite.seals=7;
            shot("breaker-live");
            auto mark=Haunting::choir(world(g.bits).rooms[0]);
            aim(mark+Vec{.2f,2.638f},mark,.67f);
            shot("offer");
            app.ui.w=1280;
            for(int k=0;k<telephoneCount(g.bits);k++){
                auto &phone=exchanges[area][k];
                g.time=phone.first+4;
                bool placed=false;
                for(float d:{1.14f,1.45f,1.73f}) {
                    const Vec eye=phone.pos+phone.facing*d;
                    if(blocked(eye,g.bits))continue;
                    aim(eye,phone.pos,phone.height);
                    if(!g.canAnswer(app.id,k)) continue;
                    placed=true;
                    break;
                }
                if(!placed)throw std::runtime_error("Phone cannot be reached");
                shot("pickup-"+std::to_string(k),true);
            }
            g.rite={}; g.switchboard={}; g.time=484;
        }
        if (study=="all" || study=="day" || study=="night" || study=="reverse") {
            const Vec approach[2][4]={{{-60.4f,-62.8f},{66,55},{57.7f,-10.4f},{-52,58}},
                                      {{-65.8f,-55},{52.4f,65},{62,-23},{-39,57}}};
            for(int k=0;k<4;k++){
                Vec gate=world(g.bits).exits[k];
                app.pack().exits=1<<k;
                const float y=area ? (k==0?4.f:2.6f) : (k==3?3.5f:2.9f);
                auto point=approach[area][k];
                if(study=="all"||study=="day"){
                    g.night=false;app.pack().torch=false;
                    aim(point,gate,y);
                    shot("exit-"+std::to_string(k));
                }
                if(study=="all"||study=="night"){
                    g.night=true;app.pack().torch=true;
                    aim(point,gate,y);
                    shot("dark-"+std::to_string(k));
                }
                if(study=="all"||study=="reverse"){
                    g.night=false;app.pack().torch=false;
                    auto rear=gate+(gate-point)*.63f;
                    for(int j=0;j<20 && blocked(rear,g.bits,.44f);++j)rear=rear+(gate-rear)*.05f;
                    aim(rear,gate,y);
                    shot("back-"+std::to_string(k));
                }
            }
        }
    }
}
} // namespace dc
