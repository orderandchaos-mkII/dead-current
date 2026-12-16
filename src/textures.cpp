#include "foley.hpp"

namespace dc::foley {
namespace {
constexpr float tau=2*pi;
struct Kit {
    Layers part;
    uint32_t seed;
    float pitch;
    Kit(int ms,uint32_t id,int take):seed(1129u+id*313u+14399u*take),
        pitch(array<float,4>{.977f,1.053f,1.006f,.921f}[take]) {
        for(auto &v:part) v.resize(ms*(rate/1000));
    }
    float noise() {
        seed=1664525u*seed+1013904223u;
        return (seed>>8)/8388608.f-1;
    }
    float between(float a,float b) { return a+(b-a)*(.5f+.5f*noise()); }
    // A short series of coupled oscillators, each starting on a zero crossing.
    void ring(int k,float at,float amp,float hz,float damping,float bend=0) {
        auto &v=part[k];
        int n=int(rate*at),end=std::min(int(v.size()),n+int(8.5f*rate/damping));
        hz*=pitch*between(.993f,1.007f);
        for(int i=n;i<end;i++) {
            float t=float(i-n)/rate;
            float phase=tau*hz*t*(1+bend*std::exp(-12*t));
            v[i]+=amp*std::sin(phase)*std::exp(-t*damping)*std::min(1.f,5600*t);
        }
    }
    // Broad sliding moments use a slow envelope and several tiny, uneven
    // slips. Two resonances give the same motion different contact materials.
    void rub(int k,float onset,float seconds,float amp,float centre,float q,float change=0,float swell=.13f) {
        int start=int(rate*onset),end=std::min(int(part[k].size()),int(rate*(onset+seconds)));
        float low=0,mid=0,slow=0,fast=0;
        float phase=between(0,tau), cycles=between(2,6);
        for(int i=start;i<end;++i) {
            float u=(i-start)/float(end-start);
            float w=2*std::sin(pi*clamp(pitch*centre*(1+change*u),40.f,8700.f)/rate);
            float r=noise();
            float high=r-low-mid/q;
            mid+=w*high;
            low+=w*mid;
            slow+=.013f*(r-slow);
            fast+=.39f*(r-fast);
            float envelope=std::min(1.f,u/swell)*std::pow(1-u,1.36f);
            float friction=.81f+.1f*std::sin(tau*cycles*u+phase)+.09f*std::sin(6.39f*cycles*u+5*slow);
            part[k][i]+=amp*envelope*friction*(mid/std::sqrt(q)+.25f*(fast-slow));
        }
    }
    Layers finish(float maxLevel) {
        float peak=0;
        float mean[3]={};
        for(int i=0;i<int(part[0].size());i++) {
            float sum=0;
            float fade=std::min({1.f,i/28.f,float(part[0].size()-1-i)/460.f});
            for(int k=0;k<3;k++) {
                float &x=part[k][i];
                mean[k]+=.0034f*(x-mean[k]);
                x=(x-mean[k])*fade;
                sum+=x;
                peak=std::max(peak,std::abs(x));
            }
            peak=std::max(peak,std::abs(sum));
        }
        for(auto &track:part) for(auto &v:track) v*=maxLevel/std::max(.001f,peak);
        return std::move(part);
    }
};

Layers buckle(int take) {
    Kit s(346,0,take);
    s.rub(0,.001f,.29f,.48f,615,2.9f,-.51f,.22f);
    s.rub(0,.026f,.17f,.21f,2115,1.8f);
    float at=s.between(.021f,.044f);
    for(float delay:{0.f,.014f,.051f}) {
        float level=delay==0?.25f:.116f;
        float t=at+delay*s.pitch;
        s.ring(1,t,level,786,66);
        s.ring(1,t,.52f*level,1539,43);
        s.ring(1,t,.19f*level,4205,122);
        s.rub(1,t,.048f,level,2700,1.61f,0,.02f);
    }
    for(int j=0;j<6;j++) {
        float t=s.between(.059f,.198f);
        s.ring(2,t,.071f,1549+103*j,81);
        s.ring(2,t,.03f,2172+341*j,129);
        s.rub(2,t,.023f,.075f,3403,2.3f,0,.04f);
    }
    s.rub(2,.11f,.21f,.12f,493,3.9f,-.41f);
    return s.finish(.61f);
}
Layers rummage(int take) {
    // Fingertips dragging across canvas, a short run of uneven teeth, then
    // the loose contents being lifted and settling. Leave gaps in the pull.
    Kit s(563,8,take);
    float lift=s.between(.154f,.224f);
    s.rub(0,0,.17f,.53f,475,2.7f,.41f,.19f);
    s.rub(0,.016f,.121f,.19f,2270,1.9f,-.43f);
    s.rub(0,lift,.276f,.45f,638,2.3f,-.58f,.26f);
    s.rub(0,lift+.08f,.138f,.17f,3140,1.8f,-.42f);
    const int teeth=11+take*2;
    float at=.072f;
    for (int i=0;i<teeth;i++) {
        float u=float(i)/teeth;
        float level=s.between(.065f,.173f)*std::sin(pi*(.08f+.87f*u));
        s.rub(1,at,.014f,level,2560-740*u,1.6f,.47f,.05f);
        s.ring(1,at,level*.48f,803+312*u,190);
        at+=s.between(.006f,.012f)*(1.6f-.85f*std::sin(pi*u));
    }
    s.ring(2,lift+.071f,.26f,142,35,-.18f);
    for (int i=0;i<8;i++) {
        float t=lift+s.between(.01f,.24f);
        float hz=s.between(360,1350);
        s.rub(2,t,.055f,.097f,1365,1.72f,-.35f,.04f);
        s.ring(2,t,.105f,hz,67);
        s.ring(2,t,.052f,2.34f*hz,88);
    }
    return s.finish(.73f);
}
Layers door(int take) {
    Kit s(967,4,take);
    s.rub(0,0,.079f,.51f,754,1.32f,.5f,.032f);
    s.ring(0,.001f,.34f,277,49);
    s.ring(0,.002f,.21f,1399,88);
    float click=s.between(.041f,.062f);
    s.ring(0,click,.36f,622,43);
    s.ring(0,click,.138f,1542,39);
    s.rub(0,click,.071f,.39f,2420,1.7f,0,.037f);
    // Locked to the cubic used for the leaves. Motor speed follows its
    // derivative. The rack has equal tooth spacing, not equal time spacing.
    constexpr float hit=WorldState::travel*tick;
    const float drive=s.between(119.f,137.f)*s.pitch;
    for(int i=0;i<int(hit*rate);++i) {
        const float u=i/(hit*rate), stroke=u*u*(3-2*u), load=4*u*(1-u);
        const float phase=tau*(62.f*hit*u+drive*hit*stroke);
        s.part[1][i]+=load*(.127f*std::sin(phase)+.049f*std::sin(2.03f*phase)+
                            .035f*std::sin(4.f*phase+.77f*std::sin(phase)));
    }
    s.rub(1,.036f,hit-.048f,.61f,380,4.2f,.73f,.35f);
    s.rub(1,hit-.071f,.244f,.29f,1653,1.4f,-.75f,.18f);
    float level=s.between(.66f,1.04f);
    for(int i=0;i<23;i++) {
        float phase=i/22.f;
        const float stroke=(i+.5f+.14f*s.noise())/23.f;
        const float t=hit*(.5f-std::sin(std::asin(1-2*stroke)/3.f));
        float f=358+260*std::sin(phase*2.86f)+43*s.noise();
        float v=level*.09f*(.5f+.5f*std::sin(phase*12.8f));
        s.ring(1,t,v,f,44,.24f);
        s.ring(1,t,v*.28f,f*2.8f,58,.22f);
    }
    s.rub(2,hit,.234f,.65f,466,2.1f,-.85f,.014f);
    s.rub(2,hit,.087f,.265f,3002,1.71f,0,.034f);
    s.ring(2,hit,.61f,87,11,.37f);
    s.ring(2,hit,.33f,138,20);
    s.ring(2,hit,.196f,243,23);
    s.ring(2,hit+.031f,.17f,83,30);
    for(float age:{.036f,.064f,.087f,.163f}) {
        s.ring(2,hit+age,.125f*std::exp(-age*6),1287,62);
        s.rub(2,hit+age,.043f,.17f,1673,2.57f);
    }
    return s.finish(.816f);
}
Layers breath(int take) {
    Kit s(879,2,take);
    s.rub(0,0,.326f,.94f,1541,4.9f,.36f,.45f);
    s.rub(0,.017f,.32f,1.23f,617,3.1f,.21f,.27f);
    s.rub(0,.092f,.201f,.38f,3667,3.71f,-.44f,.45f);
    float t=s.between(.313f,.371f);
    s.rub(1,t,.48f,1.47f,816,4.7f,-.553f,.24f);
    s.rub(1,t+.029f,.408f,.71f,1839,3.4f,-.37f,.31f);
    s.rub(1,t+.017f,.48f,1.92f,278,2.2f,-.28f,.19f);
    // Rubber valve flex and the irregular voiced part of an exhale.
    s.rub(2,t+.002f,.073f,.23f,735,1.7f);
    s.ring(2,t,.052f,304,62);
    auto &mask=s.part[2];
    float phase=0,v=0;
    for(int n=int(t*rate);n<int((t+.39f)*rate);n++) {
        float u=(n/float(rate)-t)/.39f;
        v+=.043f*(s.noise()-v);
        phase+=tau*s.pitch*(143-77*u+39*v)/rate;
        mask[n]+=.073f*std::sin(pi*u)*(.85f*std::sin(phase+v)+.36f*std::sin(2.02f*phase+v));
    }
    return s.finish(.55f);
}
Layers stride(int form,int take) {
    Kit s(590,8+form,take);
    const float body[]={79,116,96,58}, scale[]={1,.51f,.77f,1.17f};
    const float mass=scale[form], hz=body[form];
    for(int j=0;j<(form==1?3:2);j++) {
        float at=j==0 ? 0 : j*(form==1?.083f:.139f)*s.pitch;
        float amp=j?mass*.61f:mass;
        s.ring(0,at,amp*.37f,hz,19,.52f);
        s.ring(0,at,amp*.22f,hz*2.27f,41,.12f);
        s.rub(0,at,.203f,amp*.79f,hz*2.5f,2.7f,-.52f,.033f);
    }
    if(form==Rasp) {
        s.rub(1,.061f,.46f,.63f,998,3.6f,-.62f,.23f);
        s.rub(1,.1f,.316f,.21f,3617,2.4f,-.4f);
    } else if(form==Venin) {
        s.rub(1,.068f,.256f,.54f,2714,3.4f,-.31f,.1f);
        for(int i=0;i<8;++i) {
            float at=s.between(.08f,.271f),hz=s.between(761,2305),power=s.between(.084f,.16f);
            s.rub(1,at,.031f,power,hz,4.7f,.12f,.06f);
            s.ring(1,at,.024f,hz,115);
        }
    } else if(form==Halo) {
        s.rub(1,.013f,.458f,.36f,744,5.1f,1.19f,.32f);
        for(float f:{197.f,313.f,411.f}) s.rub(1,.045f,.397f,.17f,f,11.f,.39f,.26f);
    } else {
        s.rub(1,.09f,.456f,.86f,371,2.2f,-.42f,.35f);
        for(int i=0;i<13;++i) {
            float at=s.between(.041f,.39f),hz=s.between(217,641);
            s.rub(1,at,.083f,.34f,hz,5.35f,.48f,.19f);
            s.ring(1,at,.032f,hz,67);
        }
    }
    for(int i=0;i<6;i++) {
        float t=.012f+i*s.between(.026f,.045f);
        s.rub(2,t,.047f,.21f,1635,2,0,.027f);
        s.ring(2,t,.083f,s.between(442,997),54,.26f);
        s.ring(2,t,.053f,s.between(1514,2277),123,-.28f);
    }
    return s.finish(array<float,4>{.772f,.604f,.64f,.82f}[form]);
}
}
Layers texture(Sound kind,int tone,int take) {
    if(kind==Sound::Clink) return tone==1 ? rummage(take) : buckle(take);
    if(kind==Sound::Door) return door(take);
    if(kind==Sound::Breath) return breath(take);
    return stride(tone,take);
}
} // namespace dc::foley
