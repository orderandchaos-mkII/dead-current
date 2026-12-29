// Export full reloads, or fitted reports, through the game's event scheduler.
// Pass the built assets directory and a scratch directory, both with trailing slashes.
#include "audio.hpp"
#include <cctype>
#include <fstream>
#include <iostream>

int main(int argc,char **argv) {
    using namespace dc;
    const bool reports=argc==4 && string(argv[3])=="--reports";
    if(argc!=3 && !reports)return 2;
    Game game(1986);
    if(!game.command(0,{Action::Deploy}))return 1;
    for(const auto frame:frames) {
        if(reports) {
            auto stem=[](Item k){
                string s;
                for(char c:string(items[k].name))if(c!=' ')s+=char(std::tolower(static_cast<unsigned char>(c)));
                return s;
            };
            for(auto coil:{None,DuskCoil,RedlineCoil})for(auto muzzle:{None,Hush,Veil,Surge,Choke}) {
                Kit gun{frame};
                gun.parts[coilSlot]=coil;
                gun.parts[2]=muzzle;
                if(!gun.valid())continue;
                string key=stem(frame);
                if(coil!=None)key+="-"+stem(coil);
                if(muzzle!=None)key+="-"+stem(muzzle);
                // One fixed take per frame. Preserve the native relative
                // levels and timing, including the mechanical sound up close.
                Mixer out(argv[1],false);
                out.environment=0;
                auto &gear=game.p[0].gear;
                gear.active=fits(frame);
                gear.arms[gear.active]=gun;
                game.events.clear();
                game.emit(Sound::Pulse,0,game.a[0].pos,gun.reportGain(),0);
                auto event=game.events.back();
                event.take=0;
                out.sound(event,game.a[0],0,game.bits,0);
                std::ofstream pcm(string(argv[2])+key+".pcm",std::ios::binary);
                float peak=0;
                for(int i=0;i<72;++i) {
                    float buffer[2*Mixer::hz/60];
                    out.mix(buffer,Mixer::hz/60);
                    for(float v:buffer) {
                        peak=std::max(peak,std::abs(v));
                        auto sample=int16_t(clamp(v,-1.f,1.f)*32767);
                        pcm.write(reinterpret_cast<const char*>(&sample),sizeof(sample));
                    }
                }
                std::cout<<key<<" peak "<<peak<<"\n";
                if(!pcm || !(peak>.01f && peak<=1))return 1;
            }
            continue;
        }
        Mixer mixer(argv[1],false);
        mixer.environment=0;
        const Kit kit{frame};
        const int n=kit.capacity();
        const float duration=kit.reloadSeconds(n);
        game.events.clear();
        game.magazine(0,frame,duration,n);
        string label=items[frame].name;
        for(auto &c:label)c=char(std::tolower(static_cast<unsigned char>(c)));
        std::ofstream file(string(argv[2])+"reload-"+label+".pcm",std::ios::binary);
        float peak=0;
        for(int t=0;t<(duration+.27f)*60;++t) {
            game.handling(0,frame,t*tick/duration,(t+1)*tick/duration,n);
            for(const auto &event:game.events)mixer.sound(event,game.a[0],0,game.bits,t);
            game.events.clear();
            float buffer[2*Mixer::hz/60];
            mixer.mix(buffer,Mixer::hz/60);
            for(float v:buffer) {
                peak=std::max(peak,std::abs(v));
                auto sample=int16_t(clamp(v,-1.f,1.f)*32767);
                file.write(reinterpret_cast<const char*>(&sample),sizeof(sample));
            }
        }
        std::cout<<label<<" "<<duration<<"s peak "<<peak<<"\n";
        if(!file || !(peak>.01f && peak<=1))return 1;
    }
}
