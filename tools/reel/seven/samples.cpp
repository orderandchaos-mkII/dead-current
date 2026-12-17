// Isolated cues only. There is no raid dialogue, radio or NPC track.
#include "audio.hpp"
#include "foley.hpp"
#include "impacts_audio.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <algorithm>
#include <filesystem>
using namespace dc;
namespace {
void save(string key,const vector<float> &source) {
    std::ofstream f("captures/local/seven/samples/"+key+".f32",std::ios::binary);
    f.write(reinterpret_cast<const char*>(source.data()),source.size()*sizeof(float));
    if(!f || source.empty())throw std::runtime_error(key+" empty");
}
}
int main(int argc,char **argv) {
    Mixer m(argc>1?argv[1]:"build/assets/");
    // The Choir has its own set of layered nonverbal cries.
    for(int k=0;k<foley::takes;++k){
        save("choir-wail-"+std::to_string(k),m.originals->clips[foley::chorus][k]);
        save("choir-sob-"+std::to_string(k),m.originals->clips[foley::sob][k]);
    }
    for(int k:{1,2,3,4,5,7})
        for(Call c:{Call::Alert,Call::Wind,Call::Strike,Call::Land,Call::Idle})
            save("visitor-"+std::to_string(k)+"-"+std::to_string(int(c)),visitorClip(Visitor(k),c));
    using K=impacts::Kind;
    for(auto p:{K::Stone,K::Sheet,K::Contact,K::Break,K::Flyby,
                K::Fall,K::Collapse,K::Spurt})save("hit-"+std::to_string(int(p)),impacts::clip(p,247));
    save("rustle",m.coatDrop);
    // Only the isolated cries and curses. Trim at the source, before
    // time stretching, slapback or room tails could bring in dialogue.
    struct Take { const char *id; int ms; };
    for(auto t:{Take{"mire-fight-02",1180},Take{"wire-terror-01",500},
                Take{"mire-terror-05",592},Take{"wire-fight-04",830},
                Take{"switch-terror-04",660}}) {
        // A rebuild without a cast must not use a previous voice take.
        std::filesystem::remove(string("captures/local/seven/samples/")+t.id+".f32");
        if(!m.cast)continue;
        auto &takes=m.cast->entries;
        auto it=std::find_if(takes.begin(),takes.end(),[&](auto &v){return v.id==t.id && v.role<5;});
        if(it==takes.end())continue;
        auto x=m.cast->decode(it->key);
        if(!x || int(x->size())<24*t.ms)throw std::runtime_error(t.id);
        save(t.id,vector<float>(x->begin(),x->begin()+24*t.ms));
        std::cout<<"Player "<<t.id<<" / "<<t.ms<<"ms\n";
    }
}
