// Export full, unmodified reloads through the game's own event scheduler.
// Pass the built assets directory and a scratch directory, both with trailing slashes.
#include "audio.hpp"
#include <cctype>
#include <fstream>
#include <iostream>

int main(int argc,char **argv) {
    using namespace dc;
    if(argc!=3)return 2;
    Game game(1986);
    if(!game.command(0,{Action::Deploy}))return 1;
    for(const auto frame:frames) {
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
