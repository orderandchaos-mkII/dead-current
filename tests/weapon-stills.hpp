#pragma once
#include "device-reel.hpp"

namespace dc {
// Same inputs in both the live renderer and the stereo mixer. Four frames
// for each take: ignition, projectile wake, debris, then firing through sights.
inline void weaponStills(App &app,const string &folder,const string &only,const string &mode) {
    using namespace deviceReel;
    const bool side=mode=="side" || mode=="side-film";
    const bool film=mode=="film" || mode=="burst" || mode=="side-film";
    if(!mode.empty() && !film && !side)throw std::runtime_error("Use film, burst, side or side-film");
    const int viewer=side?clients-1:0;
    bool found=false;
    for (Item gun:frames) {
        const string label=items[gun].name;
        if(!only.empty() && only!="all" && label!=only)continue;
        const string name=label+(side?"-side":"");
        found=true;
        const auto take=direction(gun,Firing);
        const int first=take.shots.front();
        auto &r=app.scene;
        r.fxRound=-1;
        Sheet review(width,height);
        std::ofstream sound;
        sound.exceptions(std::ios::failbit|std::ios::badbit);
        sound.open(folder+name+".f32le",std::ios::binary);
        // Isolate delayed cases and reflection tails across takes.
        Mixer mix(r.assetDir,false);
        int cell=0;
        play(gun,[&](Game &g,View v,int n){
            if(film && mode!="film" && n>=2*fps)return;
            auto &ear=g.a[viewer];
            if(side) {
                // The spare spectator has no body or hit volume. Sight,
                // listening position and pan all follow this camera.
                if(!n)range::observer(g,range::lanes[frameIndex(gun)],
                                      std::atan2(take.to.x-take.from.x,take.from.z-take.to.z));
                v.yaw=ear.yaw;
                v.pitch=ear.pitch;
                v.ads=0;
                v.gait={};
                v.cleanPlate=true;
            }
            r.updateEffects(g,tick,viewer);
            if(side && r.handling[0].frame==None)r.handling[0]={gun};
            mix.ambience(ear,g.p[viewer],g.time,viewer,g.bits,g.switchboard,&g);
            for(auto e:g.events)mix.sound(e,ear,viewer,g.bits,g.time);
            mix.impactsFor(g,ear,viewer);
            float pcm[2*Mixer::hz/fps];
            mix.mix(pcm,Mixer::hz/fps);
            sound.write(reinterpret_cast<const char *>(pcm),sizeof(pcm));
            if(film) {
                r.render(g,viewer,v,width,height);
                review.take(0,0,width,height);
                review.save(folder+name+"-"+std::to_string(n));
            } else if(n==first || n==first+2 || n==first+7 || n==take.shots.back()) {
                r.render(g,viewer,v,width/2,height/2);
                review.take((cell%2)*width/2,(cell/2)*height/2,width/2,height/2);
                ++cell;
            }
        },Firing);
        if(!film)review.save(folder+name);
    }
    if(!found)throw std::runtime_error("Unknown weapon study");
}
} // namespace dc
