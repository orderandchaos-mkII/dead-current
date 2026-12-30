#include "audio.hpp"
#include "atmosphere.hpp"
#include "utility-clock.hpp"
#include <fstream>
#include <type_traits>

namespace dc {
namespace {
constexpr int sampleRate=22050;
enum Texture { Leaves, Draft, Lapping, TinRoof, Compressor, Idle, Fan, Ballast, Arc, Starter };
static_assert(Arc==Mixer::localLoops);
struct Patch {float reach,level;};
constexpr Patch patch[]={
    {16,.22f},{16,.14f},{23,.21f},{11,.21f},{13,.19f},{15,.16f},
    {7,.16f},{6,.093f},{14,.19f},{8,.083f}
};
}

void Mixer::loadAmbience(const string &root){
    // All reads happen during loading. The web client preloads the identical
    // little-endian DCA1 bytes. Source clips 0..5 are mono at 22.05 kHz.
    if(!root.empty()){
        std::ifstream file(root+"ambience.dca",std::ios::binary);
        auto read=[&](void *p,size_t n){return bool(file.read(static_cast<char*>(p),n));};
        uint32_t magic=0;
        uint16_t rate=0,count=0;
        hasFieldBank=read(&magic,4) && magic==0x31414344 && read(&rate,2) && rate==sampleRate &&
                     read(&count,2) && count==6;
        for(int i=0;hasFieldBank && i<count;i++){
            uint32_t n=0;
            hasFieldBank=read(&n,4) && n>=sampleRate && n<=10*sampleRate;
            if(!hasFieldBank)break;
            vector<int16_t> pcm(n);
            if(!read(pcm.data(),2*n)){hasFieldBank=false;break;}
            auto &dest=textures[i];
            dest.resize(n);
            for(uint32_t j=0;j<n;j++)dest[j]=pcm[j]*(1.f/32768);
        }
    }
    // Short one-shots share the native mix rate. Commit a bank only after
    // every length and sample has checked out, including the final tail.
    auto props=[&](const char *fileName,auto &clips,uint32_t minimum){
        if(root.empty())return;
        std::ifstream file(root+fileName,std::ios::binary);
        uint32_t magic=0;
        uint16_t rate=0,count=0;
        auto read=[&](void *p,size_t size){return bool(file.read(static_cast<char*>(p),size));};
        if(!read(&magic,4) || magic!=0x31414344 || !read(&rate,2) || rate!=hz ||
           !read(&count,2) || count!=clips.size())return;
        std::decay_t<decltype(clips)> pending;
        for(auto &dst:pending){
            uint32_t n=0;
            if(!read(&n,4) || n<minimum || n>3*hz)return;
            vector<int16_t> pcm(n);
            if(!read(pcm.data(),n*2))return;
            dst.resize(n);
            for(uint32_t i=0;i<n;++i)dst[i]=pcm[i]*(1.f/32768);
        }
        if(file.peek()==std::char_traits<char>::eof())clips=std::move(pending);
    };
    array<vector<float>,1> glass;
    array<vector<float>,2> tin;
    props("window.dca",glass,hz/4);
    props("tin.dca",tin,hz/10);
    props("retch.dca",retches,hz/10);
    props("foliage.dca",leaves,hz/10);
    windowBreak=std::move(glass[0]);
    tinClink=std::move(tin[0]);
    tinRoll=std::move(tin[1]);
    // Integer cycles across two seconds. No phase jump on the mains buzz or
    // in the little three-bladed desk fan. Noise uses its own deterministic seed.
    uint32_t seed=92615437;
    auto noise=[&](){seed=seed*1664525+1013904223;return (seed>>8)/8388608.f-1.f;};
    const int n=sampleRate*2;
    textures[Fan].resize(n);
    textures[Ballast].resize(n);
    float low=0,slow=0,high=0;
    for(int i=0;i<n;i++){
        float phase=2*pi*i/sampleRate;
        float join=clamp(float(std::min(i,n-1-i))/380,0.f,1.f);
        float hiss=noise();
        low+=.22f*(hiss-low);
        slow+=.07f*(low-slow);
        high+=.72f*(hiss-high);
        float blade=.79f+.21f*std::sin(phase*61.5f+.23f*std::sin(phase*1.5f));
        textures[Fan][i]=(.067f*std::sin(phase*61.5f)+.042f*std::sin(phase*123)+
                          .36f*join*(low-slow))*blade+.018f*std::sin(phase*245.5f);
        textures[Ballast][i]=.082f*std::sin(phase*100)+.061f*std::sin(phase*200)+
            .033f*std::sin(phase*400)*(.78f+.22f*std::cos(phase*2))+
            .026f*std::sin(phase*1300)+.017f*join*(hiss-high);
    }
    for(int id:{Arc,Starter}){
        auto &data=textures[id];
        data.resize(id==Arc?1660:2620);
        for(int j=0;j<int(data.size());j++){
            float t=float(j)/sampleRate;
            float x=noise();
            low+=.46f*(x-low);
            float snap=std::sin(2*pi*t*(id==Arc?2920:1870));
            float body=std::sin(2*pi*t*(id==Arc?340:620));
            float env=std::min(1.f,j/8.f)*std::exp(-(id==Arc?84:62)*t);
            data[j]=env*(id==Arc?.64f*(x-low)+.21f*snap+.075f*body:
                                    .31f*(x-low)+.19f*snap+.33f*body);
        }
    }
}
// Consume the strongest contact since the last mix. Neither the rolling
// loop nor the short strike can displace a gunshot or an attack cue.
void Mixer::debris(const Actor &ear,WorldState bits,atmosphere::CanSound &can){
    const float hit=can.impact;
    can.impact=0;
    auto &rolling=local[canLoop];
    const float speed=can.rollSpeed;
    if(tinRoll.empty() || tinClink.empty() || (!rolling.data && speed<=.24f && !hit))return;
    Path path{};
    if(speed>.13f || hit){
        const auto routes=acoustics(ear.pos,ear.yaw,can.can,bits,ear.deck,0);
        for(int i=0;i<routes.count;i++)if(routes.route[i].gain>path.gain)path=routes.route[i];
    }
    auto start=[&](Voice &v,const vector<float> &clip,float level,float pitch,bool loop){
        if(level*path.gain<.002f)return;
        v={};
        v.data=&clip;
        v.background=v.texture=true;
        v.looping=loop;
        v.volume=level;
        v.rate=pitch;
        v.source=can.can;
        v.cursor=-path.delay*hz;
        v.send=insideRoom?.17f:.04f;
        v.aim(path);
        v.alpha=v.toAlpha;
        v.earDelay=float(v.lag);
        if(!loop){v.l=v.toL;v.r=v.toR;}
    };
    const float gain=std::min(1.5f,.41f+.72f*speed);
    const float pitch=std::min(1.38f,.57f+speed*.37f);
    if(!rolling.data && speed>.24f)start(rolling,tinRoll,gain,pitch,true);
    if(rolling.data){
        rolling.volume=speed>.13f?gain:0;
        rolling.rate=pitch;
        rolling.source=can.can;
        rolling.aim(path);
    }
    if(hit)start(local[canHit],tinClink,.63f*std::min(1.f,hit),.81f+.06f*(can.contacts%5),false);
}
void Mixer::stopLocal(){
    if(fieldMap<0 && !local[canLoop].data && !local[canHit].data)return;
    for(auto &v:local)v={};
    for(auto &v:voices)if(v.data==&valveBank)v={};
    fieldTick=fieldMap=-1;
}

void Mixer::localSounds(const Actor &ear,int now,WorldState bits,const Game *game){
#ifdef DC_FULL_DISTRICTS
    if(bits.district!=fieldMap || now<fieldTick)stopLocal();
    if(now==fieldTick)return;
    const int elapsed=fieldTick<0?1:std::min(8,now-fieldTick);
    const bool refresh=fieldTick<0 || fieldTick/2!=now/2;
    fieldMap=bits.district;
    fieldTick=now;
    struct Pick {int index=-1;float weight=0;};
    array<Pick,localLoops> nearest{};
    const auto &sources=trial::layout(fieldMap).sources;
    const float y=ear.floor(bits)+1.45f;
    const float wind=targetGust;
    auto route=[&](Vec pos){
        const auto paths=acoustics(ear.pos,ear.yaw,pos,bits);
        Path best=paths.route[0];
        for(int i=1;i<paths.count;i++)if(paths.route[i].gain>best.gain)best=paths.route[i];
        return best;
    };
    auto start=[&](Voice &v,int id,int index,Path path,float level){
        const auto &s=sources[index];
        v={};
        v.data=&textures[id];
        v.looping=id<localLoops;
        v.background=v.texture=true;
        v.sourceIndex=index;
        v.source=s.pos;
        v.send=insideRoom?.17f:.04f;
        v.rate=(sampleRate/float(hz))*(id==Ballast ? 1.f : .961f+.00062f*(s.seed&127));
        v.volume=level;
        v.aim(path);
        v.alpha=v.toAlpha;
        v.earDelay=float(v.lag);
        if(v.looping){
            const float length=float(v.data->size());
            v.cursor=std::fmod((now*(hz/60.f)+s.seed*17171.f)*v.rate,length);
        } else{
            v.cursor=-path.delay*hz;
            v.l=v.toL;v.r=v.toR;
        }
    };
    for(int i=0;i<int(sources.size());++i){
        const auto &s=sources[i];
        float dx=ear.pos.x-s.pos.x,dz=ear.pos.z-s.pos.z;
        if(std::abs(dx)>23 || std::abs(dz)>23)continue;
        const bool wire=s.kind==utility::cable, tube=s.kind==utility::tube;
        if(!wire && !tube && (s.kind<8 || s.kind>14))continue;
        if((wire || tube || s.kind>=12) && game && game->outage(s.pos))continue;
        float r2=dx*dx+dz*dz+(y-s.height)*(y-s.height);
        // The same 60 Hz clock drives the emissive strip, the light falling
        // on the wall, the arc particles and these brief starter transients.
        if((tube || wire) && utility::faulty(s.kind,s.seed)){
            const int id=wire?Arc:Starter;
            const auto p=patch[id];
            if(r2<p.reach*p.reach) for(int j=elapsed-1;j>=0;j--){
                const int cue=utility::cue(now-j,s.kind,s.seed);
                if(!cue)continue;
                auto path=route(s.pos);
                float level=p.level*(1-r2/(p.reach*p.reach))*(cue==1?1.f:cue==2?.53f:.75f);
                if(level*path.gain>.002f)start(local[localLoops+cue-1],id,i,path,level);
            }
        }
        if(wire || !refresh)continue;
        int id=tube ? int(Ballast) : s.kind-8;
        if(textures[id].empty())continue;
        const float scale=patch[id].reach;
        float weight=1-r2/(scale*scale);
        if(weight<=0)continue;
        float held=local[id].data && local[id].sourceIndex==i ? 1.055f:1.f;
        if(weight*held>nearest[id].weight) nearest[id]={i,weight*held};
    }
    if(!refresh)return;
    for(int id=0;id<localLoops;id++) {
        Voice &v=local[id];
        int i=nearest[id].index;
        if(i<0){v.toL=v.toR=0;continue;}
        auto &s=sources[i];
        float level=patch[id].level*std::min(1.f,nearest[id].weight);
        switch(id){
        case Ballast: level*=utility::level(now,s.kind,s.seed);break;
        case Leaves: level*=.16f+wind*wind;break;
        case Draft: level*=wind*(.54f+.40f*std::sin(.0061f*now+s.seed));break;
        case Lapping: level*=.57f+.42f*wind;break;
        case TinRoof: level*=targetRain;break;
        case Idle: level*=.72f+.27f*std::sin(.0021f*now+s.seed);break;
        default:break;
        }
        auto path=route(s.pos);
        if(level*path.gain<.001f){v.toL=v.toR=0;continue;}
        if(!v.data || v.sourceIndex!=i){
            if(v.data){
                auto &tail=local[localLoops+3+(id%2)];
                tail=v;tail.toL=tail.toR=0;
            }
            start(v,id,i,path,level);
        }else{
            v.volume=level;
            v.aim(path);
        }
    }
#else
    (void)ear;(void)now;(void)bits;(void)game;
#endif
}
} // namespace dc
