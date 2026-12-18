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

// A reload is assembled on simulation ticks. The initial sleeve motion
// contains no latch or chamber sound, so an interrupted action stays honest.
Layers loading(Sound kind,int tone,int take) {
    constexpr int handles=int(Handle::Count);
    const bool draw=kind==Sound::Mag;
    const int idx=clamp(draw?tone:tone/handles,0,frameCount-1);
    const Item frame=frames[idx];
    constexpr float fundamental[]{223,313,407,167,358,274,178,137};
    const float shell=fundamental[idx];
    Kit s(draw?172:188,901+tone+draw*71,take);
    const float pull=s.between(.91f,1.09f);
    auto clack=[&](float t,float vol,float material) {
        // Short resonant impact and the chatter of the little spring behind it.
        s.rub(0,t,.017f,.89f*vol,material*2960,1.9f,-.43f,.041f);
        s.ring(1,t,vol*.51f,shell,62,.22f);
        s.ring(1,t+.002f,vol*.26f,shell*2.24f,85);
        s.rub(1,t,.054f,vol*1.58f,shell*1.8f,1.81f,-.47f,.05f);
        s.ring(2,t,vol*.31f,material*1686,94,-.035f);
        s.ring(2,t,vol*.19f,material*3921,126);
        s.ring(2,t+.006f,vol*.15f,shell*4.97f,43,-.03f);
    };
    if(draw) {
        s.rub(0,.001f,.148f,1.8f,666,1.8f,1.76f,.28f);
        s.rub(0,.044f,.113f,.54f,3351,2.1f,-.73f,.29f);
        for(int i=0;i<6;++i)s.rub(0,s.between(.012f,.091f),.039f,.24f,1872,3.4f,-.66f);
        clack(.08f*pull,.37f,.78f);
        s.rub(1,.032f,.13f,.91f,shell,2.7f,-.21f);
        if(isShotgun(frame))clack(.115f*pull,.23f,.84f);
        return s.finish(.75f);
    }
    Handle action=Handle(tone%handles);
    switch(action) {
    case Handle::Release:
        clack(0,.83f,1.18f);
        clack(.021f*pull,.47f,1.07f);
        s.rub(0,.015f,.135f,1.17f,1726,3.1f,-.63f,.3f);
        s.ring(2,.069f,.12f,shell*3.31f,49,-.21f);
        break;
    case Handle::Seat:
        clack(0,.86f,.91f);
        s.ring(1,.003f,.58f,shell*.52f,36,.51f);
        s.rub(1,.006f,.093f,1.51f,353,2.28f,-.44f,.089f);
        clack(.026f*pull,.63f,1.29f);
        clack(.052f*pull,.23f,1.46f);
        break;
    case Handle::Rack:
        clack(0,.76f,1.1f);
        s.rub(0,.006f,.111f,1.47f,2132,2.85f,-.69f,.24f);
        s.rub(1,.011f,.079f,1.16f,516,2.53f,1.39f,.29f);
        for(int i=0;i<7;++i)s.ring(2,(.01f+i*.009f)*pull,.092f,shell*7.23f,165,.035f);
        clack(.079f*pull,1.04f,.83f);
        clack(.09f*pull,.51f,1.25f);
        if(hasCoil(frame))s.ring(2,.084f,.084f,shell*1.98f,24,-.38f);
        break;
    case Handle::Hinge:
        clack(0,1,.81f);
        s.rub(0,.009f,.144f,.98f,561,3.31f,.91f,.31f);
        s.ring(2,.012f,.14f,982,29,-.21f);
        s.ring(2,.044f,.074f,1374,34,.06f);
        clack(.092f*pull,.49f,.79f);
        break;
    case Handle::Feed:
        s.rub(0,0,.114f,1.2f,1976,2.1f,-.73f,.16f);
        clack(.011f,.64f,1.13f);
        clack(.065f*pull,.77f,.82f);
        s.ring(1,.069f*pull,.32f,365,64,-.17f);
        s.ring(2,.079f*pull,.12f,2387,47);
        break;
    case Handle::Lock:
        clack(0,1.1f,.72f);
        s.ring(1,.003f,.6f,106,33,.58f);
        s.rub(1,.009f,.076f,2,243,2.4f,-.38f,.06f);
        clack(.021f*pull,.42f,.93f);
        clack(.056f*pull,.34f,1.18f);
        break;
    default: break;
    }
    return s.finish(action==Handle::Feed?.73f:.87f);
}

Layers zipOpen(int take) {
    // Accelerate through individual teeth, hang on a fold, then stop hard.
    Kit s(482,9241,take);
    s.ring(0,0,.39f,2340,82);
    s.ring(0,.008f,.24f,1392,61);
    s.rub(0,.005f,.031f,.74f,3251,2.4f);
    float travel=s.between(.272f,.332f);
    float t=.036f;
    while(t<.036f+travel) {
        const float u=(t-.036f)/travel;
        float speed=(.22f+.82f*std::sin(pi*u))*(1-.44f*std::exp(-600*(u-.64f)*(u-.64f)));
        const float hz=740+1270*speed;
        float gain=s.between(.69f,1.f)*(.41f+.59f*speed);
        s.ring(1,t,.23f*gain,hz,540,.07f);
        s.rub(1,t,.007f,.63f*gain,hz*1.94f,2.41f,-.14f,.08f);
        s.rub(0,t,.021f,.4f*gain,hz*.56f,2.58f,-.31f);
        t+=s.between(.0034f,.0041f)/speed;
    }
    s.rub(2,.014f,.372f,1.33f,546,2.7f,.78f,.49f);
    s.rub(2,t-.07f,.158f,1.25f,490,1.8f,-.56f,.56f);
    s.rub(0,t,.031f,.86f,2305,2.18f,-.56f,.055f);
    s.ring(0,t,.18f,2155,58);
    s.ring(0,t+.024f,.133f,1230,45);
    return s.finish(.83f);
}

Layers shellDrop(Floor floor,int take) {
    // A pitched, irregular series decays into a roll on a hard surface.
    Kit s(362,1918+int(floor),take);
    bool wet=floor==Waterway, dirt=floor==Earth;
    float age=0, interval=s.between(.075f,.121f),energy=1;
    int bounce=0;
    while(age<.306f && energy>.035f && bounce<10) {
        float level=energy*s.between(.82f,1.f);
        float detune=s.between(.975f,1.05f);
        int part=bounce ? 2 : 0;
        s.rub(part,age,.014f,.72f*level,3895,1.9f,-.39f,.037f);
        for(float f:{1834.f,3120.f,4570.f,5647.f}) {
            float amp=level*(1810/f);
            s.ring(part,age,.28f*amp,detune*f,54+(wet||dirt?211:0)+f*.008f);
        }
        if(floor==Metal) {
            s.ring(1,age,.32f*level,819,29);
            s.ring(1,age,.16f*level,1702,19);
            s.ring(1,age,.19f*level,2805,43);
        } else if(floor==Timber) {
            s.ring(1,age,.53f*level,354,49,.039f);
            s.ring(1,age,.32f*level,562,91);
        } else if(wet) {
            for(int i=0;i<19;++i) {
                float p=s.between(.001f,.111f);
                s.ring(1,p,.18f,s.between(490,1995),92,-.6f);
                s.rub(1,p,.046f,.23f,2257,2.8f,.51f);
            }
            s.rub(2,.02f,.241f,.39f,1160,2.1f,-.49f);
        } else {
            s.rub(1,age,.041f,(dirt?1.9f:.91f)*level,dirt?596:1530,2.28f,-.31f,.06f);
            if(dirt)s.rub(2,.028f,.145f,.53f,1575,1.7f,.28f);
        }
        if(wet||dirt)break;
        age+=interval;
        interval*=s.between(.53f,.82f);
        energy*=floor==Timber?.47f:.69f;
        ++bounce;
    }
    if(!wet&&!dirt)s.rub(2,age-.04f,.11f,.082f,1703,2.1f,-.15f);
    return s.finish(dirt?.32f:wet?.55f:floor==Timber?.62f:.77f);
}

Layers detent(int mode,int take) {
    Kit s(158,3121+mode,take);
    s.rub(0,0,.071f,.72f,1971,2.7f,-.45f);
    for(int j=0;j<4;++j)
        s.ring(0,.009f*j,.24f,1739+92.f*j,272);
    s.rub(1,.03f,.038f,1.07f,798,2.3f,-.57f,.08f);
    s.ring(1,.031f,.38f,392,71,.31f);
    s.ring(1,.038f,.27f,2621,92);
    const float pitch=mode==1?369.f:mode==2?1108.f:739.f;
    s.ring(2,.043f,.131f,pitch,23,mode==1?.42f:mode==2?-.34f:.04f);
    s.ring(2,.056f,.058f,2.007f*pitch,33);
    return s.finish(.73f);
}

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
    // A tooth backs out of the keeper, followed by the two loose stops in
    // the latch. Leave these in the first ticks so a reversal skips them.
    s.ring(0,.004f,.22f,129,39,.18f);
    s.rub(0,.006f,.045f,.31f,3890,1.66f,-.41f,.044f);
    for(float delay:{.008f,.023f}) {
        s.ring(0,click+delay,.105f,1784,83,-.038f);
        s.ring(0,click+delay,.117f,378,53);
        s.rub(0,click+delay,.036f,.24f,1347,3.1f,-.39f,.04f);
    }
    // Locked to the cubic used for the leaves. Motor speed follows its
    // derivative. The rack has equal tooth spacing, not equal time spacing.
    constexpr float hit=WorldState::travel*tick;
    const float drive=s.between(119.f,137.f)*s.pitch;
    // Dry roller pins seize and slip against a bent channel. Each slip
    // excites both the pin and the steel leaf. The crowded impulses during
    // travel thin out into a creak as the mechanism comes to a stop.
    struct Bearing {
        float low=0,mid=0;
        float rub(float x,float hz,float damping) {
            const float w=2*std::sin(pi*hz/rate);
            mid+=w*(x-low-damping*mid);
            low+=w*mid;
            return mid;
        }
    } pin,leaf;
    const float tooth=array<float,4>{477,584,421,656}[take]*s.pitch;
    const float bind=s.between(.144f,.29f),release=s.between(.69f,.85f);
    float strain=0,limit=1,roughness=0;
    for(int i=0;i<int(hit*rate);++i) {
        const float u=i/(hit*rate), stroke=u*u*(3-2*u), load=4*u*(1-u);
        const float phase=tau*(62.f*hit*u+drive*hit*stroke);
        const float grain=s.noise();
        roughness+=.013f*(grain-roughness);
        const auto stress=[&](float point,float duration) {
            const float d=(u-point)/duration;
            return std::max(0.f,1-d*d);
        };
        const float force=stress(bind,.146f)+.61f*stress(bind+.21f,.094f)
                         +1.18f*stress(release,.181f);
        const float bend=1+.18f*load-.25f*stroke+.053f*std::sin(51*stroke)+.28f*roughness;
        strain+=(53+tooth*.54f*load)*(1+.086f*grain)/rate;
        float friction=.083f*grain;
        if(strain>=limit) {
            strain-=limit;
            limit=s.between(.82f,1.21f);
            friction+=s.between(.64f,1.35f);
        }
        const float creak=pin.rub(friction,tooth*bend,.073f)
                         +.46f*leaf.rub(friction,tooth*(1.46f+bend),.119f);
        s.part[1][i]+=load*(.087f*std::sin(phase)+.041f*std::sin(2.03f*phase)+
                            .026f*std::sin(4.f*phase+.77f*std::sin(phase)))+
                            1.17f*creak*force*std::min(1.f,4*load);
    }
    s.rub(1,.036f,hit-.048f,.73f,380,4.2f,.73f,.35f);
    s.rub(1,.017f,hit-.014f,.69f,174,2.17f,.31f,.27f);
    s.rub(1,hit*.48f,hit*.55f,.74f,837,3.4f,-.62f,.46f);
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
        // Unequal joints in the track kick the two leaves a few ms apart.
        if(i%4==1 || i==22) {
            s.ring(1,t,.109f,298,63,.11f);
            s.rub(1,t,.028f,.257f,2347,1.45f,-.28f,.046f);
            s.ring(1,t+s.between(.006f,.012f),.069f,1243,51,-.22f);
        }
    }
    // The heavy lower edge lands first. The folded slats answer in a
    // diminishing sequence of higher impacts before the frame goes quiet.
    s.rub(2,hit,.234f,.65f,466,2.1f,-.85f,.014f);
    s.rub(2,hit,.087f,.265f,3002,1.71f,0,.034f);
    s.ring(2,hit,.55f,87,11,.37f);
    s.ring(2,hit,.33f,138,20);
    s.ring(2,hit,.196f,243,23);
    s.ring(2,hit+.031f,.17f,83,30);
    s.ring(2,hit+.016f,.23f,312,31,-.055f);
    s.rub(2,hit+.019f,.061f,.48f,949,2.31f,-.19f,.051f);
    for(float age:{.036f,.064f,.087f,.114f,.163f,.221f}) {
        const float level=std::exp(-age*8);
        s.ring(2,hit+age,.145f*level,1287,62);
        s.ring(2,hit+age,.137f*level,527,37);
        s.rub(2,hit+age,.043f,.471f*level,1673,2.57f,-.32f,.084f);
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

// The air crest anticipates contact. It tails away on a miss, leaving
// room for the onset of a separate, spatialised material transient.
Layers swish(int type,int take) {
    Kit s(221+26*type,111+type,take);
    const float wind=swings[type].air/60.f;
    s.rub(1,0,wind*.92f,.4f,1178,1.8f,.65f,.18f);
    s.rub(1,wind*.29f,wind,.34f,2200,1.9f,-.34f,.31f);
    for(int j=0;j<3;++j)
        s.rub(0,.009f+.009f*j,wind*(1.41f+.125f*type),2.9f-j*.78f,
            (657+167*j-type*154)*s.between(.94f,1.06f),1.6f+.8f*j,-.81f,.46f);
    s.rub(0,wind*.43f,wind*1.28f,3.7f,206-25*type,1.55f,-.53f,.23f);
    for(int j=0;j<=type;++j) {
        float at=.011f+j*wind*.4f+s.between(0,.016f);
        s.rub(2,at,.029f,.49f,3460,1.36f,0,.08f);
        if(type)s.ring(2,at,.071f,s.between(709,1015),110);
    }
    if(type==2)s.rub(0,.067f,.154f,4.8f,271,3.25f,-.81f,.19f);
    return s.finish(.39f+.061f*type);
}
Layers knock(int type,int take) {
    const auto voice=ContactSound(type);
    const bool metal=voice==ContactSound::Metal,hard=voice==ContactSound::Hard;
    const bool wet=voice==ContactSound::Horror;
    if(voice==ContactSound::Water) {
        Kit s(386,131+type,take);
        s.rub(0,0,.071f,1.8f,1956,1.06f,-.62f,.06f);
        s.ring(1,.001f,.48f,148,27,.92f);
        s.rub(1,.007f,.197f,2.1f,208,1.07f,-.71f,.08f);
        // The splash opens out into a handful of rising bubbles.
        for(int i=0;i<27;++i) {
            float at=s.between(.009f,.232f);
            s.ring(2,at,.17f,s.between(437,2415),83,.72f);
            s.rub(2,at,.072f,.53f,s.between(1090,4400),1.82f,.51f,.16f);
        }
        return s.finish(.69f);
    }
    if(voice==ContactSound::Dirt) {
        Kit s(260,131+type,take);
        s.rub(0,0,.038f,1.1f,1324,1.16f,-.62f,.054f);
        s.rub(1,.001f,.133f,2.2f,159,1.21f,-.56f,.066f);
        s.ring(1,.004f,.51f,86,48,.68f);
        for(int i=0;i<21;++i) {
            float at=s.between(.009f,.164f);
            s.rub(2,at,.014f,s.between(.1f,.36f),s.between(1320,5810),1.72f,.12f,.2f);
        }
        return s.finish(.56f);
    }
    Kit s(metal?494:wet?374:286,131+type,take);
    float weight=type<3?float(type):1.7f;
    s.rub(0,0,.034f,.94f,2445+453*weight,1.28f,-.59f,.048f);
    s.rub(0,.003f,.07f,1.63f,937,1.96f,-.69f,.07f);
    s.ring(0,.001f,.25f,395-47*weight,95,.68f);
    s.ring(1,.001f,.61f,103-13*weight,35,.97f);
    s.ring(1,.007f,.39f,67-6*weight,24,.43f);
    s.rub(1,.004f,.139f,1.89f,245,1.6f,-.4f,.06f);
    if(metal) {
        for(float f:{251.f,422.f,735.f,1704.f,2956.f})
            s.ring(2,.002f,.17f,f,15+f*.012f);
        for(int j=0;j<5;++j)
            s.rub(2,s.between(.016f,.145f),.031f,.32f,3460,2.3f,-.08f,.04f);
    } else if(voice==ContactSound::Wood) {
        // Short uneven, hollow body. Keep the splinters below the knock.
        for(float f:{173.f,306.f,548.f,808.f})s.ring(2,.001f,.39f,f,34+f*.016f);
        s.ring(1,.017f,.35f,251,53);
        for(int i=0;i<6;++i)
            s.rub(2,s.between(.004f,.071f),.022f,.57f,s.between(1071,3801),3.2f,-.4f,.12f);
    } else if(hard) {
        s.ring(2,.002f,.22f,554,53,-.17f);
        s.rub(2,.025f,.21f,.48f,1420,1.24f,.58f);
        for(int j=0;j<4;++j)s.rub(2,s.between(.02f,.111f),.034f,.4f,2451,3,.14f);
    } else {
        s.rub(2,.029f,.105f,.48f,652,2.1f,-.46f);
        for(int j=0;j<(wet?25:4);++j) {
            float at=wet?s.between(.008f,.219f):s.between(.006f,.042f);
            float hz=s.between(519,2658);
            s.ring(2,at,wet?.18f:.07f,hz,wet?114:176,wet?.76f:.05f);
            s.rub(2,at,.026f,wet?.38f:.26f,hz*1.39f,2.4f,-.48f,.05f);
        }
        if(wet)s.rub(2,.03f,.31f,1.18f,519,3,.83f);
        else if(type)s.ring(2,.022f,.15f,type==1?1051:362,63,.05f);
    }
    if(voice==ContactSound::Fist) {
        for(auto &v:s.part[0])v*=.68f;
        s.rub(0,.002f,.026f,1.41f,1796,1.43f,-.44f,.078f);
        s.ring(1,.011f,.47f,127,33,.14f);
        s.rub(2,.005f,.125f,1.19f,367,1.45f,-.45f,.08f);
    } else if(voice==ContactSound::Grip) {
        s.rub(0,.001f,.022f,1.14f,2560,1.35f,-.38f,.097f);
        s.rub(2,.015f,.048f,1.51f,3411,1.6f,-.55f,.036f);
        s.ring(2,.019f,.3f,1720,85);
        s.ring(2,.034f,.21f,647,63,-.12f);
        s.ring(2,.067f,.068f,1556,43);
        s.rub(2,.056f,.038f,.31f,3407,1.6f,0,.06f);
    } else if(voice==ContactSound::Stock) {
        s.rub(0,.002f,.033f,1.48f,1377,1.27f,-.39f,.052f);
        s.ring(1,.006f,.74f,58,15,.91f);
        s.ring(1,.031f,.33f,129,26,.14f);
        s.rub(0,.039f,.072f,.88f,539,2.6f,-.39f,.05f);
        s.rub(2,.059f,.041f,.57f,1607,1.8f,.39f,.037f);
        s.ring(2,.053f,.22f,331,52);
    }
    return s.finish(.86f);
}
}
Layers texture(Sound kind,int tone,int take) {
    if(kind==Sound::Mag || kind==Sound::Handling)return loading(kind,tone,take);
    if(kind==Sound::Selector)return detent(tone,take);
    if(kind==Sound::Casing)return shellDrop(Floor(tone),take);
    if(kind==Sound::Zip)return zipOpen(take);
    if(kind==Sound::Swipe)return swish(tone,take);
    if(kind==Sound::Contact)return knock(tone,take);
    if(kind==Sound::Clink) return tone==1 ? rummage(take) : buckle(take);
    if(kind==Sound::Door) return door(take);
    if(kind==Sound::Breath) return breath(take);
    return stride(tone,take);
}
} // namespace dc::foley
