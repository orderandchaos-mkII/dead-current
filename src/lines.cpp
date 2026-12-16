#include "audio.hpp"
#include <fstream>

namespace dc {
bool Mixer::readLines(const string &path) {
    std::ifstream in(path,std::ios::binary);
    auto get=[&](auto &n){return bool(in.read(reinterpret_cast<char *>(&n),sizeof(n)));};
    uint32_t tag,rate;
    uint16_t actors,each;
    if(!get(tag) || tag!=0x31435644u || !get(actors) || actors!=dialogue::roles ||
       !get(each) || each!=dialogue::slots || !get(rate) || rate!=dialogue::rate)return false;
    decltype(lines) next;
    vector<int16_t> pcm;
    for(size_t i=0;i<lines.size();++i) {
        uint32_t n;
        if(!get(n) || n!=uint32_t(dialogue::takes[i].samples))return false;
        pcm.resize(n);
        if(!in.read(reinterpret_cast<char *>(pcm.data()),2*n))return false;
        next[i].resize(n);
        for(uint32_t j=0;j<n;++j)next[i][j]=pcm[j]/32768.f;
    }
    if(in.peek()!=std::char_traits<char>::eof())return false;
    lines.swap(next);
    return true;
}
void Mixer::line(const Event &e,const Actor &ear,int id,WorldState bits) {
    if(!dialogue::valid(e))return;
    const auto &sample=sampleFor(e);
    if(sample.empty())return;
    const bool own=e.who==id;
    float reach=dialogue::carry(e.tone);
    if(!own && dist(ear.pos,e.pos)>=reach)return;
    // Short fade if an attack breaks off an unfinished sentence.
    for(auto &v:voices)if(v.data && v.performer==e.who && !v.fade)v.fade=1440;
    insideRoom=shelterRoom(ear.pos,bits)>=0;
    reverb.select(ear.pos,bits);
    ++currentCall;
    auto paths=acoustics(ear.pos,ear.yaw,own?ear.pos:e.pos,bits);
    for(int i=0;i<paths.count;i++) {
        Path p=paths.route[i];
        float d=p.delay*343.f/reach;
        p.gain*=std::max(0.f,1-d*d);
        play(sample,p,e.volume*(own?.92f:1.48f),float(dialogue::rate)/hz,-1,own?-1:i,
             e.pos,false,false,&e);
    }
    // Keep the direction of the first arrival clear. A room's first wall
    // and ceiling returns get their own interaural delays. Across a closed
    // doorway, only the muffled path can excite the listener's room.
    const auto early=earlyReturns(ear.pos,ear.yaw,own?ear.pos:e.pos,bits,e.kind);
    for(int i=0;i<early.count;++i) {
        const auto &r=early.echo[i];
        const float d=r.delay*343.f/reach;
        if (d>=1)continue;
        play(sample,{r.pan,r.gain*(1-d*d),r.cutoff,r.delay},e.volume*(own?.72f:.92f),
             float(dialogue::rate)/hz,-1,-1,r.point,false,true,&e);
    }
}
void Mixer::followCast(const Game &g,bool inRaid) {
    for(auto &v:voices)if(v.data && v.performer!=-1 && !v.fade) {
        if(v.performer<0) {
            if(inRaid)v.fade=1440;
        } else if(!inRaid || g.a[v.performer].hp<=0) v.fade=1440;
        else v.source=g.a[v.performer].pos;
    }
}
void Mixer::monitor(int role,int cue,Cover cover) {
    for(auto &v:voices)if(v.data && v.performer==-2 && !v.fade)v.fade=1440;
    if(role<0 || role>=dialogue::roles || cue<0 || cue>=dialogue::slots || cover>Cover::Pressure)return;
    const auto &sample=lines[role*dialogue::slots+cue];
    if(sample.empty())return;
    Event e{};
    e.who=-2;
    e.mass=uint8_t(cover);
    play(sample,{0,1,17000,0},.94f,float(dialogue::rate)/hz,-1,-1,{},false,false,&e);
}
} // namespace dc
