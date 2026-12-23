// Isolated cues only. There is no raid dialogue, radio or NPC track.
#include "audio.hpp"
#include "foley.hpp"
#include "impacts_audio.hpp"
#include <fstream>
#include <stdexcept>
using namespace dc;
namespace {
string destination="captures/local/throughborn/samples/";
void save(string key,const vector<float> &source) {
    std::ofstream f(destination+key+".f32",std::ios::binary);
    f.write(reinterpret_cast<const char*>(source.data()),source.size()*sizeof(float));
    if(!f || source.empty())throw std::runtime_error(key+" empty");
}
}
int main(int argc,char **argv) {
    if(argc>2)destination=string(argv[2])+"/";
    Mixer m(argc>1?argv[1]:"build/assets/");
    // The Choir has its own set of layered nonverbal cries.
    for(int k=0;k<foley::takes;++k){
        save("choir-wail-"+std::to_string(k),m.originals->clips[foley::chorus][k]);
        save("choir-sob-"+std::to_string(k),m.originals->clips[foley::sob][k]);
    }
    for(int k=0;k<foley::forms;k++) {
        save("hollow-"+std::to_string(k)+"-call",m.originals->clips[foley::challenge+k][1]);
        save("hollow-"+std::to_string(k)+"-strike",m.originals->clips[foley::launch+k][1]);
    }
    save("breach",m.originals->clips[foley::breach][1]);
    save("bite",m.originals->clips[foley::bite][1]);
    for(int k=0;k<visitorCount;k++)
        for(Call c:{Call::Alert,Call::Wind,Call::Strike,Call::Land,Call::Idle,Call::Search})
            save("visitor-"+std::to_string(k)+"-"+std::to_string(int(c)),visitorClip(Visitor(k),c));
    using K=impacts::Kind;
    for(auto p:{K::Stone,K::Sheet,K::Contact,K::Break,K::Flyby,
                K::Fall,K::Collapse,K::Spurt})save("hit-"+std::to_string(int(p)),impacts::clip(p,247));
    save("rustle",m.coatDrop);
    auto thunder=foley::storm(2);
    for(size_t i=0;i<thunder[0].size();++i)thunder[0][i]=thunder[0][i]+thunder[1][i]+thunder[2][i];
    save("thunder",thunder[0]);
}
