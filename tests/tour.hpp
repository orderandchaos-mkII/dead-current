#pragma once
// Deterministic photographs from playable locations. Uses the shipping High
// quality preset, normal field of view, game HUD, loot and first-person rig.
// Only the player position, camera aim and clock are staged for repeatability.
#include "stills.hpp"
namespace dc {
inline void districtTour(App &app,const string &folder,const string &mode) {
    const bool eco=mode=="--eco", clean=mode=="--clean", overview=mode=="--overview";
    const int w=overview?768:1600,h=w*9/16;
    const int gap=5;
    Sheet selection(overview?(w+gap)*3-gap:1,overview?(h+gap)*4-gap:1);
    int cell=0;
    struct Frame {
        const char *name;
        Vec at,focus;
        float pitch;
        bool crouch=false;
    };
    auto shoot=[&](int district,std::initializer_list<Frame> frames){
        app.game=Game(1986u);
        app.alive=false;
        auto &g=app.game;
        if(!g.selectDistrict(district)||!app.dispatch({Action::Deploy}))
            throw std::runtime_error("Cannot deploy for district tour");
        app.update(.001f);
        if(!app.alive||app.page!=Raid)throw std::runtime_error("Expected active raid");
        app.message=0;
        app.v.time=21.83f;
        app.v.quality=eco?0:clean||overview?3:2;
        app.v.ink=1;
        g.time=1310;
        for(auto &f:frames){
            auto &a=app.me();
            a.pos=f.at;
            a.yaw=app.v.yaw=std::atan2(f.focus.x-f.at.x,f.at.z-f.focus.z);
            a.pitch=app.v.pitch=f.pitch;
            a.pose=f.crouch?1:0;
            if(blocked(a.pos,g.bits))throw std::runtime_error(string("Tour position obstructed at ")+f.name);
            app.scene.updateEffects(g,tick,0);
            app.scene.render(g,0,app.v,w,h);
            if (overview) {
                const int slot=cell%12;
                selection.take((slot%3)*(w+gap),(slot/3)*(h+gap),w,h);
                if (++cell%12==0)
                    selection.save(folder+"field-"+std::to_string(cell/12));
            } else {
                if(!clean)app.draw();
                Sheet photo(w,h);
                photo.take(0,0,w,h);
                photo.save(folder+(eco?"eco-":clean?"clean-":"raid-")+f.name);
            }
        }
    };
    shoot(0,{
      {"forecourt",{9.14f,-18.9f},{16.75f,-28.46f},.079f},
      {"pumps",{16.15f,-24.11f},{18.38f,-27.94f},-.093f,true},
      {"terminal",{17.99f,-34.783f},{19.72f,-33.06f},-.254f},
      {"mains",{15.778f,-34.62f},{16.151f,-37.24f},.117f},
      {"relay",{7.1f,71.83f},{.18f,54.45f},.166f},
      {"relay-shell",{-12.82f,59.41f},{-17.817f,50.583f},.099f},
      {"waveforms",{-3.61f,48.587f},{-4.56f,46.661f},-.168f},
      {"spindle",{12.11f,29.18f},{-1.176f,5.426f},.214f},
      {"flywheel",{4.75f,-5.26f},{12.756f,.17f},.276f},
      {"parts-rack",{-38.82f,11.647f},{-36.62f,14.69f},.172f},
      {"store",{-35.58f,33.69f},{-38,24},.173f},
      {"lamp",{36.384f,-14.627f},{34.74f,-17.991f},.085f},
      {"vent-box",{28.77f,-23.535f},{26.75f,-24.96f},.065f},
      {"pump-house",{46.825f,43.542f},{54,34.6f},.149f},
      {"generator",{51.416f,27.14f},{50.492f,24.77f},-.158f},
      {"exchange",{-3.26f,-37.163f},{-4.02f,-53.03f},.148f}
    });
    shoot(1,{
      {"chapel",{.5f,74.78f},{-3.216f,50.793f},.313f},
      {"rose-window",{-4.598f,50.745f},{-4.44f,40.024f},.093f},
      {"television",{-55.64f,-38.107f},{-55.966f,-38.877f},-.17f},
      {"drain",{14.846f,10.969f},{14.49f,-1.938f},.204f},
      {"pipe-elbow",{11.386f,-13.346f},{9.18f,-15.08f},-.086f},
      {"drum",{-42.578f,26.52f},{-43.25f,24.62f},-.106f},
      {"ferry",{45.63f,68.625f},{41.529f,57.881f},.078f},
      {"oilskins",{39.558f,53.33f},{35.172f,51.28f},.119f}
    });
    // Kestrel. Follow the relay cables to the last bus and the freight ring.
    shoot(0,{
      {"relay-road",{-32.14f,58.73f},{-17.67f,58.85f},-0.058f},
      {"power-lines",{-11.35f,75.57f},{-10.12f,69.04f},0.386f},
      {"lost-property",{-12.93f,49.85f},{-9.58f,47.68f},-0.015f,true},
      {"night-line",{-2,37.9f},{-6.8f,34.2f},-0.074f},
      {"parking-meter",{-3.15f,28.84f},{-4.81f,30.81f},-0.03f,true},
      {"newsstand",{-5.7f,18.4f},{-2.45f,14.3f},0.02f},
      {"refuse",{-23.01f,-0.57f},{-18.65f,-3.82f},0.037f},
      {"haulage",{-36.3f,30.1f},{-31.4f,26.7f},-0.045f},
      {"farm-diesel",{-48.3f,-28.9f},{-51.75f,-32.8f},0.027f,true},
      {"service-van",{-9.6f,-39.46f},{-13,-44.34f},0.04f},
      {"motorbike",{8.2f,-23.5f},{10.4f,-25.83f},-0.035f,true},
      {"west-ridge",{-77.12f,43.06f},{-70.14f,30.22f},0.091f}
    });
    // Kestrel. Work stations, storerooms and the shop counters.
    shoot(0,{
      {"switchboard",{-6.21f,54.2f},{-7.49f,55.88f},-0.25f},
      {"blackout",{-2.89f,46.04f},{-2.91f,43.23f},0.06f},
      {"relay-lockers",{4.15f,47.17f},{6.91f,44.51f},-0.024f,true},
      {"boiler",{-6.2f,-6.96f},{-10.3f,-11.7f},0.09f},
      {"wire-run",{-6.23f,-8.11f},{-5.66f,-6.14f},0.348f},
      {"machine-shop",{-9.22f,4.91f},{-11.96f,3.15f},0.068f,true},
      {"shift-change",{-3.12f,9.91f},{-1.74f,12.43f},-0.013f,true},
      {"pallets",{-42.71f,18.77f},{-45.66f,15.43f},-0.04f,true},
      {"shortwave",{34.98f,-31.11f},{35.05f,-33.33f},-0.003f,true},
      {"after-hours",{2.05f,-59.87f},{1.25f,-63.2f},-0.054f,true},
      {"market-scale",{-0.39f,-52.824f},{-0.14f,-51.53f},-0.365f},
      {"bottles",{21.44f,-34.35f},{21.31f,-33.04f},-0.283f}
    });
    // Silt Marsh. From the chapel grounds to the timber walks.
    shoot(1,{
      {"cellar",{-11.85f,60.82f},{-7.16f,57.23f},0.014f,true},
      {"lectern",{-6.12f,44.44f},{-5.52f,42.27f},-0.081f},
      {"pews",{-9.31f,46.2f},{-5.86f,44.8f},-0.007f,true},
      {"forest-track",{-24.04f,43.39f},{-35.15f,46.29f},-0.029f},
      {"parlour",{-54.18f,-35.65f},{-55.96f,-33.63f},-0.086f,true},
      {"cassette",{-49.34f,-40.89f},{-50.77f,-42.32f},-0.059f,true},
      {"pipe-gallery",{16.83f,-5.89f},{13.09f,-20.34f},0.18f},
      {"gate-controls",{42.43f,11.67f},{43.46f,9.86f},-0.253f},
      {"sluice",{43,29.7f},{42.3f,23},0.007f},
      {"causeway",{62,38.9f},{44,38.9f},0.087f},
      {"left-luggage",{43.17f,54.12f},{44.24f,57.19f},0.009f,true},
      {"boardwalk",{52.4f,65},{40,63.5f},-0.011f,true}
    });
}
} // namespace dc
