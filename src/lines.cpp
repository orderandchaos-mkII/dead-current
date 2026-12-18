#include "audio.hpp"
#include "last-breath.hpp"
#include <fstream>
#include <zlib.h>

namespace dc {
bool Mixer::readTelephones(const string &path) {
    std::ifstream file(path,std::ios::binary);
    auto u32=[&](uint32_t &value){return bool(file.read(reinterpret_cast<char*>(&value),4));};
    uint32_t tag,count,expected;
    if(!u32(tag) || tag!=0x314c4344 || !u32(count) || count!=handset::Count || !u32(expected))return false;
    decltype(phoneBank) next;
    uLong crc=0;
    for(unsigned i=0;i<count;i++) {
        uint32_t n;
        if(!u32(n) || n!=handset::lengths[i])return false;
        next[i].resize(n);
        if(!file.read(reinterpret_cast<char*>(next[i].data()),n))return false;
        crc=crc32(crc,reinterpret_cast<const Bytef*>(&n),4);
        crc=crc32(crc,next[i].data(),n);
    }
    if(crc!=expected || file.peek()!=std::char_traits<char>::eof())return false;
    phoneBank.swap(next);
    return true;
}

void Mixer::handsets(const Actor &ear,int time,int id,WorldState bits,const Exchange &board) {
    for(int k=0;k<telephoneCount(bits);++k) {
        auto &line=board.lines[k];
        const Vec at=exchanges[bits.district][k].pos;
        int call=line.connected() ? line.speech() : -1;
        if(listening[k]==call)continue;
        for(auto &v:voices)if(v.data && !v.fade &&
            (v.receiver==k || (v.data==&phoneRing && dist(v.source,at)<.1f)))v.fade=1440;
        listening[k]=-1;
        if(call<0 || time<call || time>=line.end())continue;
        const bool own=line.listener==id;
        if(!own && dist(ear.pos,at)>7.f)continue;
        listening[k]=call;
        const auto &raw=phoneBank[line.recording];
        if(raw.empty())continue;
        // Only expand a clip that's actually audible. Each path keeps the
        // same block alive until it and its short disconnect fade are over.
        auto samples=std::make_shared<vector<float>>(raw.size());
        for(size_t n=0;n<raw.size();n++) {
            float x=(raw[n]-128)/127.f;
            (*samples)[n]=x*std::abs(x);
        }
        ++currentCall;
        auto paths=acoustics(ear.pos,ear.yaw,at,bits);
        if(own) {paths.count=1; paths.route[0]={.64f,1.f,3400,0};}
        for(int i=0;i<paths.count;i++) {
            auto path=paths.route[i];
            if(!own)path.gain*=std::max(0.f,1-path.delay*343.f/7);
            auto *v=play(*samples,path,own?1.17f:.31f,8000.f/hz,-1,own?-1:i,at);
            if(!v)continue;
            v->receiver=k;
            v->held=samples;
            v->reach=own?0.f:7.f;
            v->send=own?.016f:.11f;
            // A late join or an approaching eavesdropper hears the middle
            // of the conversation, never another copy of its beginning.
            if(time>call)v->cursor=std::max(0.f,((time-call)/60.f-path.delay)*8000);
        }
    }
}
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
Mixer::Clip Mixer::prepare(uint32_t key) {
    if (!cast || !key) return {};
    for (const auto &clip:cache) if (clip.key==key) return clip.pcm;
    auto pcm=cast->decode(key);
    if (pcm) cache[replace++%cache.size()]={key,pcm};
    return pcm;
}
void Mixer::line(const Event &e,const Actor &ear,int id,WorldState bits) {
    if(!dialogue::valid(e) || (cast ? !cast->accepts(e) : e.recording!=0)) return;
    const bool own=e.who==id;
    float reach=dialogue::reach(e);
    if(!own && dist(ear.pos,e.pos)>=reach)return;
    auto owned=prepare(e.recording);
    if (cast && !owned && e.swallowed!=2) return;
    static const vector<float> quiet;
    const auto &source=owned ? *owned : cast ? quiet : sampleFor(e);
    const auto dying=e.swallowed==2 ? dialogue::lastBreath(source,e.take) : Clip{};
    const auto &sample=dying?*dying:source;
    if(sample.empty())return;
    auto speak=[&](Path p,float level,int route,Vec origin,bool reflection=false) {
        auto *v=play(sample,p,level,float(dialogue::rate)/hz,-1,route,origin,false,reflection,&e);
        if(v && dying) {
            v->held=dying;
            v->farewell=true;
        }
    };
    // Short fade if an attack breaks off an unfinished sentence.
    for(auto &v:voices)if(v.data && v.performer==e.who && !v.fade)v.fade=1440;
    insideRoom=acoustic::roomAt(ear.pos,bits)>=0;
    reverb.select(ear.pos,bits);
    ++currentCall;
    auto paths=acoustics(ear.pos,ear.yaw,own?ear.pos:e.pos,bits);
    for(int i=0;i<paths.count;i++) {
        Path p=paths.route[i];
        float d=p.delay*343.f/reach;
        p.gain*=std::max(0.f,1-d*d);
        speak(p,e.volume*(own?.92f:1.48f),own?-1:i,e.pos);
    }
    if (own && e.swallowed) {
        // Hard, asymmetric returns inside the shell instead of reflections
        // from the listener's room. The throat opens up again on release.
        speak({-.62f,.22f,1510.f,.0093f},e.volume,-1,e.pos);
        speak({.61f,.17f,1180.f,.0178f},e.volume,-1,e.pos);
        return;
    }
    // Keep the direction of the first arrival clear. A room's first wall
    // and ceiling returns get their own interaural delays. Across a closed
    // doorway, only the muffled path can excite the listener's room.
    const auto early=earlyReturns(ear.pos,ear.yaw,own?ear.pos:e.pos,bits,e.kind);
    for(int i=0;i<early.count;++i) {
        const auto &r=early.echo[i];
        const float d=r.delay*343.f/reach;
        if (d>=1)continue;
        speak({r.pan,r.gain*(1-d*d),r.cutoff,r.delay},e.volume*(own?.72f:.92f),-1,r.point,true);
    }
}
void Mixer::followCast(const Game &g,bool inRaid) {
    if(!inRaid)listening.fill(-1);
    for(auto &v:voices)if(v.data && !v.fade) {
        if(!inRaid && (v.receiver>=0 || v.chorister || v.data==&phoneRing))v.fade=1440;
        if(v.chorister && g.choir.alive())v.source=g.choir.pos;
        if(v.chorister && g.choir.stage==Choir::Gone)v.fade=1440;
    }
    for(auto &v:voices)if(v.data && v.performer!=-1 && !v.fade) {
        if(v.performer<0) {
            if(inRaid)v.fade=1440;
        } else if(!inRaid || (g.a[v.performer].hp<=0 && !v.farewell)) v.fade=1440;
        else if (!v.farewell) v.source=g.a[v.performer].pos;
    }
}
void Mixer::monitor(int role,int cue,Cover cover,uint32_t key) {
    for(auto &v:voices)if(v.data && v.performer==-2 && !v.fade)v.fade=1440;
    if(role<0 || role>=dialogue::roles || cue<0 || cue>=dialogue::slots || cover>Cover::Pressure)return;
    auto take=cast ? (key ? cast->find(key) : cast->wheel(role,cue)) : nullptr;
    if (cast && (!take || take->role!=role || take->tone!=cue)) return;
    auto clip=take ? prepare(take->key) : Clip{};
    if ((take && !clip) || (!cast && key)) return;
    const auto &sample=clip ? *clip : lines[role*dialogue::slots+cue];
    if(sample.empty())return;
    Event e{};
    e.who=-2;
    e.recording=take?take->key:0;
    e.tone=uint8_t(cue);
    e.mass=uint8_t(cover);
    play(sample,{0,1,17000,0},.94f,float(dialogue::rate)/hz,-1,-1,{},false,false,&e);
}
} // namespace dc
