#pragma once
#include <fstream>
#include <sstream>

// The room guide uses the same standing point for the plan and the photograph.
// Fail on stale cameras, especially when a fitting moves into the aisle.
namespace dc {
inline bool floorCameraFits(const Actor &eye,WorldState bits) {
    if(eye.deck<.1f)return !blocked(eye.pos,bits,.41f);
    for(Vec delta:{Vec{.012f,0},Vec{-.012f,0},Vec{0,.012f},Vec{0,-.012f}}) {
        Actor test=eye;
        walkPlayer(test,delta,bits);
        if(dist(test.pos,eye.pos+delta)>.002f || std::abs(test.floor(bits)-eye.floor(bits))>.091f)return false;
    }
    return true;
}

inline void floorBook(App &app,const string &folder,const string &path) {
    std::ifstream views(path);
    std::ofstream log(folder+"survey.tsv");
    if(!views || !log)throw std::runtime_error("Cannot open floor camera table");
    auto &g=app.game;
    Sheet room(1280,720),window(1024,576);
    string line,key;
    int district=-1,photos=0;
    while(std::getline(views,line)) {
        int pane;
        Vec pos;
        float deck,yaw,pitch;
        std::istringstream row(line);
        if(!(row>>key>>pos.x>>pos.z>>deck>>yaw>>pitch>>pane) ||
            key.find_first_not_of("YBMH0123456789-b")!=string::npos || pane < -1)
            throw std::runtime_error("Invalid floor camera "+line);
        const auto area=string("YBMH").find(key.front());
        if(area>=districtCount)throw std::runtime_error("Unknown district "+key);
        if(int(area)!=district) {
            district=int(area);
            g.bits.district=district;
            g.reset();
            g.night=false;
            g.time=593;
            g.a={};
            g.a[0].hp=maxHealth;
            app.pack().exits=15;
            app.pack().torch=app.pack().vision=0;
            g.bits.doors=0;
        }
        Actor &eye=g.a[0];
        eye.pos=pos;
        eye.deck=deck;
        if(!floorCameraFits(eye,g.bits))throw std::runtime_error("No footing for "+key);
        View v{};
        ultraStill(v);
        v.menu=false;
        v.time=g.time*tick;
        v.pitch=eye.pitch=pitch;
        v.yaw=eye.yaw=yaw;
        auto &frame=pane<0?room:window;
        app.ui.w=frame.w;
        auto save=[&](const string &tag) {
            app.scene.render(g,0,v,frame.w,frame.h);
            frame.take(0,0,frame.w,frame.h);
            frame.save(folder+tag);
            ++photos;
        };
        if(pane<0) {
            app.scene.updateEffects(g,tick,0);
            save(key);
            log<<key<<'\t'<<pos.x<<'\t'<<pos.z<<'\t'<<deck<<'\t'<<yaw<<'\t'<<pitch<<'\t'<<app.scene.tris<<'\n';
            continue;
        }
        // One real shot. Keep the same fragments in flight across all frames.
        const auto &win=trial::layout(district).panes.at(pane);
        const auto stem="pane-"+std::to_string(pane)+"-"+key+"-";
        g.glazing={};
        g.effects.clear();
        g.events.clear();
        app.scene.updateEffects(g,1.6f,0);
        save(stem+"a");
        const Ray ray{pos,win.pos+win.normal*.32f,eye.eye(g.bits),win.sill+win.height*.51f};
        g.fireTrail(g.sweep(0,ray,{},g.bits,Game::NoTarget).trail);
        if(!g.glazing.broken(pane))throw std::runtime_error("Shot missed "+stem);
        app.scene.updateEffects(g,tick,0);
        g.effects.clear();
        for(int t=1;t<=100;++t) {
            app.scene.updateEffects(g,tick,0);
            if(t==6 || t==16 || t==100)save(stem+(t==6?"b":t==16?"c":"d"));
        }
        g.glazing={};
    }
    if(!photos || !log.flush())throw std::runtime_error("Incomplete room photographs");
}
} // namespace dc
