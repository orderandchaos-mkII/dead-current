#pragma once
#include "stills.hpp"
namespace dc {
// Keep the arrival pictures at spawn height and show the actual opening
// direction between the two sides. No camera cuts through the boundary.
inline void arrivalStills(App &app,const string &folder) {
    constexpr int w=640,h=360,gap=4;
    for(int district=0;district<districtCount;district++) {
        auto &g=app.game;
        app.alive=false;
        g=Game(1986);
        if (!g.selectDistrict(district) || !app.dispatch({Action::Deploy}))
            throw std::runtime_error("No district for arrival study");
        app.update(.001f);app.message=0;app.v.time=4;
        app.v.quality=3;app.v.ink=1;g.time=240;
        const auto &starts=world(g.bits).spawns;
        Sheet sheet(3*(w+gap)-gap,int(starts.size())*(h+gap)-gap);
        for(int j=0;j<int(starts.size());j++) {
            auto &a=app.me();a.pos=starts[j];
            if(blocked(a.pos,g.bits,.55f))throw std::runtime_error("Obstructed start");
            for(int angle=-1;angle<=1;angle++) {
                const Vec dir=world(g.bits).approaches[j]-a.pos;
                app.v.yaw=a.yaw=std::atan2(dir.x,-dir.z)+angle*.95f;
                a.pitch=app.v.pitch=-.055f;
                app.scene.updateEffects(g,tick,0);
                app.scene.render(g,0,app.v,w,h);
                sheet.take((angle+1)*(w+gap),j*(h+gap),w,h);
            }
        }
        sheet.save(folder+(district?"marsh":"kestrel")+"-starts");
    }
}
// Actual deployment, camera and first HUD, one frame from every opening.
// The wider triptychs above are useful for checking the flanks separately.
inline void openingStills(App &app,const string &folder) {
    constexpr int w=1280,h=720,gap=6;
    auto &g=app.game;
    for(int area=0;area<districtCount;++area) {
        Sheet sheet(2*(w+gap)-gap,3*(h+gap)-gap);
        int covered=0;
        for (unsigned seed=1986;seed<2120 && covered!=63;seed++) {
            app.alive=false;
            g=Game(seed);
            if (!g.selectDistrict(area)) throw std::runtime_error("No district");
            int slot=int(g.raidSeed%clients);
            if (covered&(1<<slot)) continue;
            app.show(Map);
            app.deploy();
            app.update(.02f);
            if (app.page!=Raid || app.pack().spawn!=slot || app.v.yaw!=app.me().yaw)
                throw std::runtime_error("Unexpected arrival camera");
            covered|=1<<slot;
            app.ui.w=w;app.v.quality=3;
            app.scene.updateEffects(g,tick,0);
            app.scene.render(g,0,app.v,w,h);
            app.draw();
            sheet.take((slot%2)*(w+gap),(slot/2)*(h+gap),w,h);
        }
        if(covered!=63) throw std::runtime_error("Missing start");
        sheet.save(folder+(area?"marsh":"kestrel")+"-deploy");
    }
}

inline void growthStills(App &app,const string &folder) {
    constexpr int w=896,h=504,gap=4;
    auto &g=app.game;
    struct Shot {Vec at,toward;float pitch;};
    const Shot views[][6]={
        {{{-28,-53},{-65,-95},.85f},{{-22,-65},{-8,-107},.84f},
         {{26,-68},{48,-93},.87f},{{32,-39},{48,-93},.79f},
         {{10,-23},{0,-6},.31f},{{0,68},{4,50},.28f}},
        {{{-7,-32},{-16,-34},.223f},{{11,32},{19,32},.171f},
         {{39.7f,36},{36,28},.248f},{{16,-36},{12,-28},.299f},
         {{59,37},{59,28},.14f},{{-10,-39},{-16,-34},.262f}}
    };
    for(int district=0;district<districtCount;district++) {
        app.alive=false;
        g=Game(1986);
        if (!g.selectDistrict(district) || !app.dispatch({Action::Deploy}))
            throw std::runtime_error("Cannot load scenery");
        app.update(.01f);
        app.v.time=6.71f;app.v.quality=3;app.v.ink=1;g.time=400;
        Sheet sheet(2*(w+gap)-gap,3*(h+gap)-gap);
        int i=0;
        for (auto s:views[district]) {
            auto &a=app.me();
            a.pos=s.at;
            for(int t=1;t<=96 && blocked(a.pos,g.bits,.51f);++t)
                a.pos=s.at+front(t*2.3999f)*(.5f+.057f*t);
            Vec dir=s.toward-a.pos;
            app.v.yaw=a.yaw=std::atan2(dir.x,-dir.z);
            a.pitch=app.v.pitch=s.pitch;
            app.scene.updateEffects(g,tick,0);
            app.scene.render(g,0,app.v,w,h);
            sheet.take((i%2)*(w+gap),(i/2)*(h+gap),w,h);
            i++;
        }
        sheet.save(folder+(district?"marsh":"kestrel")+"-growths");
    }
}
// The relay, the bonded store, a timber chapel and the barn. Pause
// the authority at three stages of opening, with the player outside.
inline void gateStills(App &app,const string &folder) {
    constexpr int w=720,h=405,gap=4;
    auto &g=app.game;
    Sheet sheet(3*(w+gap)-gap,4*(h+gap)-gap);
    int row=0;
    for(int district=0;district<districtCount;++district) {
        app.alive=false;
        g=Game(1986);
        if(!g.selectDistrict(district) || !app.dispatch({Action::Deploy}))
            throw std::runtime_error("Cannot load gate study");
        app.update(.01f);
        app.v.quality=3;app.v.ink=1;g.time=400;
        const auto &map=world(g.bits);
        for(int i:district?array<int,2>{0,5}:array<int,2>{1,4}) {
            const auto &d=map.doors[i];
            auto &a=app.me();
            float side=d.z>map.rooms[d.room].z?1.f:-1.f;
            a.pos={d.x+.43f,d.z+side*3.2f};
            if(blocked(a.pos,g.bits,.38f)) a.pos.x=d.x;
            if(blocked(a.pos,g.bits,.38f)) throw std::runtime_error("Blocked gate study "+std::to_string(i));
            app.v.yaw=a.yaw=std::atan2(d.x-a.pos.x,a.pos.z-d.z);
            app.v.pitch=a.pitch=-.018f;
            g.bits={uint16_t(0x3fff^(1<<i)),uint8_t(district)};
            g.shiftDoor(i);
            int column=0;
            for(int t=0;t<=WorldState::travel;++t) {
                if(t) g.slideDoors();
                if(t!=0 && t!=16 && t!=WorldState::travel) continue;
                app.v.time=6.71f+t*tick;
                app.scene.updateEffects(g,tick,0);
                app.scene.render(g,0,app.v,w,h);
                sheet.take((column++)*(w+gap),row*(h+gap),w,h);
            }
            row++;
        }
    }
    sheet.save(folder+"gates");
}
} // namespace dc
