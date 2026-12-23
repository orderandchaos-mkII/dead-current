#include "foley.hpp"
#include <stdexcept>
#include <string_view>
#include <zlib.h>

namespace dc::foley {
// Generated from the three walk stems per take in art/audio/Live.
// The desktop baker and the missing-bank fallback share the same masters.
std::string_view packedWalk(unsigned index);

namespace {
constexpr int ms=rate/1000;
enum Motion {Walk,Quiet,Run,Crawl,Land};
using Track=vector<float>;

Layers master(Floor floor,unsigned take) {
    constexpr int frames=365*ms;
    const auto data=packedWalk(unsigned(floor)*takes+take);
    vector<uint8_t> pcm(frames*3*3);
    uLongf size=pcm.size();
    if(uncompress(pcm.data(),&size,reinterpret_cast<const Bytef *>(data.data()),data.size())!=Z_OK ||
       size!=pcm.size())throw std::runtime_error("Bad footstep master");
    Layers layers;
    const auto *p=pcm.data();
    for(auto &layer:layers) {
        layer.resize(frames);
        for(float &x:layer) {
            const int bits=p[0]+256*p[1]+65536*p[2];
            x=(bits-(bits&0x800000 ? 0x1000000 : 0))/8388607.f;
            p+=3;
        }
    }
    return layers;
}

// Offline only. Change the pressure and the length of the scrape
// independently. A short low-pass softens a gentle or covered contact.
void lay(Track &dst,const Track &src,int offset,float speed,float gain,float cutoff) {
    const float a=1-std::exp(-2*pi*cutoff/rate);
    float low=0;
    for(int j=offset*ms;j<int(dst.size());++j) {
        const float at=(j-offset*ms)*speed;
        const int i=int(at);
        if(i+1>=int(src.size()))break;
        const float x=src[i]+(src[i+1]-src[i])*(at-i);
        low+=a*(x-low);
        dst[j]+=gain*low;
    }
}

void finish(Layers &layers) {
    // A landing can add two coincident transients. Keep their relative
    // colour and preserve unity reconstruction in a stem export.
    auto &[boot,floor,cloth]=layers;
    const int n=int(boot.size());
    for(int i=0;i<n;i++) {
        const float peak=std::max({std::abs(boot[i]+floor[i]+cloth[i]),std::abs(boot[i]),
                                   std::abs(floor[i]),std::abs(cloth[i])});
        float scale=std::min(1.f,(n-1-i)/float(12*ms));
        if(peak>.72f) {
            const float over=peak-.72f;
            scale*=(.72f+.18f*over/(over+.18f))/peak;
        }
        boot[i]*=scale;
        floor[i]*=scale;
        cloth[i]*=scale;
    }
}
} // namespace

Layers footstep(Floor floor,int gait,int variation) {
    if(floor>Timber)floor=Road;
    if(gait<Walk || gait>Land)gait=Walk;
    const unsigned take=unsigned(variation)%takes;
    Layers step=master(floor,take);
    if(gait==Walk)return step;

    constexpr int length[]={365,410,300,480,440};
    Layers out;
    for(auto &track:out)track.resize(ms*length[gait]);
    auto &[boot,ground,kit]=out;
    const auto &[sole,surface,cloth]=step;
    const bool loose=floor==Waterway || floor==Earth;
    // Keep the same foot on the next stride. The opposite foot is used
    // only for the second contact when both feet land.
    constexpr int shift[]={0,9,4,13};
    const int drift=shift[take];
    if(gait==Quiet) {
        // Plant the toe softly and let the weight settle later.
        lay(ground,surface,0,.92f,loose?.52f:.60f,2650);
        lay(boot,sole,8+drift,.95f,.60f,1300);
        lay(kit,cloth,10,.91f,.85f,2600);
    } else if(gait==Run) {
        // Short stance. Loose material still scatters beyond toe-off.
        lay(boot,sole,0,1.085f,1.36f,14000);
        lay(ground,surface,0,loose?1.04f:1.115f,1.31f,16000);
        lay(kit,cloth,12+drift,1.14f,2.3f,8200);
    } else if(gait==Crawl) {
        // A forearm settles, cloth drags, then a much lighter toe pulls.
        // Avoid a sequence of normal upright steps at reduced volume.
        lay(kit,cloth,0,.78f,7.5f,4400);
        lay(ground,surface,21+drift,.82f,.26f,1650);
        lay(boot,sole,31+drift,.86f,.25f,970);
        lay(kit,cloth,137+drift,.91f,5.2f,2300);
        lay(ground,surface,217+drift,.97f,.15f,2050);
        lay(boot,sole,222+drift,.97f,.12f,1040);
    } else {
        const auto other=master(floor,take^1u);
        lay(boot,sole,0,.91f,1.72f,12000);
        lay(ground,surface,0,.93f,1.61f,13000);
        lay(kit,cloth,19,.96f,3.6f,5900);
        lay(boot,other[0],36+drift,.95f,1.12f,4700);
        lay(ground,other[1],36+drift,.97f,loose?1.12f:.87f,6500);
        lay(kit,other[2],67+drift,.98f,2.3f,4800);
    }
    finish(out);
    return out;
}
} // namespace dc::foley
