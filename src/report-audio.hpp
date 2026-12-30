#pragma once
#include "foley.hpp"
#include "pitch.hpp"

namespace dc {
// A remote listener hears several irregular pressure returns instead of
// the shooter's relays. These are short, independent renderings of each
// frame. Both perspectives start together at the first arrival. The room
// solver owns the travel delay. One shared set costs under 1.8 MiB.
struct ReportLibrary {
    static constexpr int rate=48000;
    using Clip=vector<float>;
    array<array<Clip,2>,frameCount+1> remote;
    array<array<Clip,2>,4> coil;
    array<array<Clip,3>,2> drive;
    ReportLibrary() {
        constexpr float low[]{62,97,119,78,59,137,84,64,93};
        constexpr float body[]{205,460,775,321,288,582,388,241,307};
        static_assert(std::size(low)==frameCount+1 && std::size(body)==frameCount+1);
        for(int f=0;f<=frameCount;++f)for(int n=0;n<2;++n) {
            auto &v=remote[f][n];
            v.resize(rate*31/100);
            uint32_t seed=12345+937*f+31249*n;
            auto noise=[&](){
                seed=seed*1664525u+1013904223u;
                return (seed>>8)/8388608.f-1;
            };
            float floor=0,shortWave=0,air=0,edge=0,peak=.001f;
            const float pitch=1+.032f*noise();
            const float length=clamp(88/low[f],.69f,1.34f);
            // A low pressure front, a characteristic body and the much
            // softer, scattered return. No specific room is baked in.
            for(int i=0;i<int(v.size());++i) {
                float t=float(i)/rate,u=t/length;
                float r=noise();
                floor+=.006f*(r-floor);
                shortWave+=.056f*(r-shortWave);
                air+=.22f*(r-air);
                edge+=.69f*(r-edge);
                const float pop=(edge-air)*1.25f*std::exp(-103*u);
                const float hiss=(air-shortWave)*.55f*std::exp(-31*u);
                const float boom=std::sin(2*pi*pitch*(low[f]*t+.22f*(1-std::exp(-96*t))));
                const float ring=std::sin(2*pi*pitch*body[f]*t+3*shortWave);
                float x=pop+hiss+(.36f*boom+.23f*ring)*std::exp(-48*u);
                x+=(2.6f*shortWave-2.2f*floor)*std::exp(-21*u);
                v[i]=x*std::min({1.f,t*1950,(v.size()-i)*.0009f});
                peak=std::max(peak,std::abs(v[i]));
            }
            for(float &x:v)x*=.84f/peak;
        }
        constexpr int tones[]{0,1,4,5};
        for(int j=0;j<4;++j)for(int n=0;n<2;++n) {
            auto &v=coil[j][n];
            int f=tones[j];
            v.resize(rate*(n?158:112)/1000);
            const float hz=body[f]*(n?1.21f:.66f);
            // A soft falling field in Dusk. A split, beating overtone
            // breaks through the pressure wave in Redline.
            for(int i=0;i<int(v.size());++i) {
                float t=float(i)/rate;
                float a=2*pi*hz*(t+.0044f*(1-std::exp(-157*t)));
                float field=std::sin(a)+.39f*std::sin(a*2.013f);
                if(n)field+=.58f*std::sin(a*1.037f)+.43f*std::sin(a*3.12f);
                v[i]=(n?.122f:.09f)*field*std::exp(-(n?23:31)*t)*
                     std::min({1.f,t*143,(v.size()-i)*.0016f});
            }
        }
        // Two motor signatures under automatic fire. Each starts under
        // the crack, holds across the nominal cycle and falls away once
        // the next round is overdue. Bake at startup, never in the callback.
        for(int j=0;j<2;++j)for(int mode=0;mode<3;++mode) {
            auto &v=drive[j][mode];
            Kit kit{j?Shrike:Vesper};
            kit.parts[coilSlot]=windings[mode].part;
            const float hold=kit.cooldown()+.017f;
            const float base=(j?267.f:149.f)*(mode==2?1.19f:mode==1?.79f:1.f);
            v.resize(rate*39/100);
            uint32_t seed=74591+73*j;
            float phase=0,rasp=0;
            for(int i=0;i<int(v.size());++i) {
                seed=seed*1664525u+1013904223u;
                rasp+=.31f*((seed>>8)/8388608.f-1-rasp);
                float t=float(i)/rate,off=std::max(0.f,t-hold);
                float run=1-.33f*std::exp(-t*57)-.75f*(1-std::exp(-off*29));
                phase+=2*pi*base*run*(1+.061f*rasp)/rate;
                float tooth=std::sin(phase*(j?2.99f:2.006f)+.44f*rasp);
                float whine=std::sin(phase*(j?4.23f:5.071f)+1.8f*tooth);
                float motor=std::sin(phase+1.42f*tooth+.79f*whine)+.49f*whine;
                float grit=rasp*(.86f+.65f*tooth);
                float gain=(j?.097f:.14f)*(mode==1?.61f:mode==2?1.14f:1.f);
                float env=std::min({1.f,t*65,(v.size()-i)*.0015f})*std::exp(-off*24);
                v[i]=gain*(motor+grit)*env;
            }
        }
    }
    static const ReportLibrary &get() {
        static const ReportLibrary library;
        return library;
    }
};

// The pressure front, induction field and motor stay on the sample clock.
// Retune only the short stop already present in the mix. No extra voice,
// allocation or additional travel delay, including on reflected paths.
struct ShotStops {
    const int16_t *samples=nullptr;
    float speed=1;
    int start=0;
    unsigned index=0,take=0;

    static ShotStops forEvent(const Event &e,const foley::Bank &bank) {
        if(e.kind!=Sound::Pulse || !e.pitchDraw || e.pitchDraw < -127 || bank.movements.size()!=foley::stopSamples)return {};
        for(unsigned k=0;k<std::size(foley::stops);++k) {
            const auto &stop=foley::stops[k];
            if(stop.tone!=e.tone)continue;
            const unsigned take=e.take%foley::takes;
            const int cents=e.tone==2 || e.tone==6 ? pitch::pistol : pitch::automatic;
            const auto *pcm=bank.movements.data()+(k*foley::takes+take)*foley::Stop::length;
            return {pcm,pitch::rate(e.pitchDraw,cents),stop.start(take),k,take};
        }
        return {};
    }
    float change(int i,float fraction) {
        constexpr int length=foley::Stop::length;
        while(i>=start+length) {
            if(index+1>=std::size(foley::stops) || foley::stops[index+1].tone!=foley::stops[index].tone) {
                samples=nullptr;
                return 0;
            }
            start=foley::stops[++index].start(take);
            samples+=length*foley::takes;
        }
        const int n=i-start;
        // Keep one millisecond in reserve for the faster read head and
        // crossfade back to the original release over the last six.
        constexpr int end=length-foley::rate/1000;
        if(n<0 || n>=end)return 0;
        const float cursor=(n+fraction)*speed;
        const int j=int(cursor);
        const float shifted=samples[j]+(samples[j+1]-samples[j])*(cursor-j);
        const float stock=samples[n]+(samples[n+1]-samples[n])*fraction;
        return (shifted-stock)*(1.f/32767)*std::min(1.f,(end-n-fraction)/(foley::rate*.006f));
    }
};

struct ShotColour {
    const vector<float> *field=nullptr, *coil=nullptr;
    float dry=1, outside=0, damper=0, filter=1, weight=0, stress=0, hot=0;
    const vector<float> *drive=nullptr;
    ShotStops stops;
    int shooter=-1, cut=ReportLibrary::rate;
    void set(const Event &e,float metres,bool direct=false,ShotStops action={}) {
        stops=action;
        const auto &library=ReportLibrary::get();
        int tone=clamp(int(e.tone),0,frameCount);
        field=&library.remote[tone][e.take&1];
        const int mode=e.timbre&3;
        if(direct && (tone==1 || tone==5)) {
            shooter=e.who;
            drive=&library.drive[tone==5][mode<3?mode:0];
        }
        if((mode==1 || mode==2) && (tone<2 || tone==4 || tone==5))
            coil=&library.coil[tone>=4?tone-2:tone][mode-1];
        // A suppressed report sheds the blast sooner but leaves a small
        // local mechanism. Avoid moving the pump, bolt or terminal seat.
        float s=clamp((metres-5.f)/57.f,0.f,1.f);
        outside=s*s*(3-2*s);
        dry=std::sqrt(1-.966f*outside);
        outside=std::sqrt(outside);
        // The fitting shapes both perspectives, including the far recording.
        // Leave the mechanism on its original clock and preserve the coil.
        filter=(e.muzzle==Veil?.115f:e.timbre&4?.285f:mode==1?.47f:.98f)*(e.timbre&64?.64f:1);
        weight=(e.timbre&16?.31f:e.timbre&8?-.19f:0)+(e.timbre&32?.22f:0);
        stress=(mode==2?.17f:0)+(e.timbre&8?.13f:0)+(e.timbre&32?.09f:0);
        if(e.muzzle==Surge){weight+=.37f;stress+=.074f;}
        if(e.muzzle==Choke){weight-=.22f;stress+=.14f;}
        if(e.timbre&4) {
            weight+=e.muzzle==Veil?.06f:.18f;
            if(mode==1)filter*=.76f;
        }
    }
    float sample(float x,int i,float fraction=0) {
        if(stops.samples && i>=stops.start)x+=stops.change(i,fraction);
        if(drive && i<int(drive->size())) {
            // Crossfade the drive alone. The pressure and case can still ring.
            float level=clamp(1.f+(cut-i)*(65.f/ReportLibrary::rate),0.f,1.f);
            x+=level*(*drive)[i];
        }
        if(coil && i<int(coil->size()))x+=(*coil)[i];
        x=x*dry+(i<int(field->size())?outside*(*field)[i]:0);
        damper+=filter*(x-damper);
        hot+=.041f*(damper-hot);
        return damper+weight*hot+stress*(damper-hot);
    }
};
} // namespace dc
