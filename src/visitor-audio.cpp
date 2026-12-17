#include "audio.hpp"
namespace dc {
namespace {
constexpr int rate=Mixer::hz/4;
constexpr float tau=2*pi;
float sat(float x){return clamp(x,0.f,1.f);}
float sn(float f){return std::sin(tau*f);}
float ping(float t,float pos,float decay) {
    float u=t-pos;
    return u<0?0.f:std::exp(-u*decay);
}
struct Mode {
    float y=0,old=0;
    float ring(float x,float hz,float decay) {
        const float next=x+2*decay*std::cos(tau*hz/rate)*y-decay*decay*old;
        old=y;y=next;
        return (next-old)*std::sqrt(1-decay);
    }
};
#include "kiln-audio.inc"
// Original performances. Each animal has a source, an acoustic body and its
// own cadence. The warning is cut to the simulation wind-up, even in an echo.
// Generate once below 6 kHz, then interpolate into the normal stereo engine.
vector<float> make(Visitor k,Call c) {
    if(k==Visitor::Kiln)return kilnVoice(c);
    constexpr float note[]{106,141,179,73,98,243,124,207,51};
    constexpr float duration[]{1.58f,1.08f,.79f,0,.71f,.56f,.42f,1.94f,.26f};
    const bool foot=c==Call::Foot, wind=c==Call::Wind, strike=c==Call::Strike,
        die=c==Call::Death, idle=c==Call::Idle, pain=c==Call::Pain, land=c==Call::Land;
    const float span=wind?profile(k).wind*tick:duration[int(c)];
    const int frames=int(rate*span+.5f);
    vector<float> out(4*frames);
    unsigned rng=0xd1986u+int(k)*811u+int(c)*317u;
    float slow=0,low=0,phase=0,beater=0,pre=0,peak=.001f,energy=.001f;
    Mode chest,voice,edge;
    for(int i=0;i<frames;++i) {
        float t=float(i)/rate,u=t/span;
        rng=rng*1664525u+1013904223u;
        const float white=(rng>>8)*(1.f/8388608.f)-1;
        slow+=.012f*(white-slow);
        low+=.171f*(white-low);
        float noise=white-low;
        float shape=die?1.31f-.93f*u:wind?.67f+.85f*u*u:pain?1.36f-.34f*u:
                    strike?1.22f-.56f*u:idle?.79f+.09f*sn(.89f*t):land?.62f:foot?.44f:1+.25f*sn(.75f*u);
        const float vibrato=sn((4.62f+.21f*int(k))*t+.21f*sn(2*t));
        phase+=note[int(k)]*shape*(1+.046f*vibrato+.24f*slow)/rate;
        beater+=(1.0167f*note[int(k)]*shape+2.13f)/rate;
        const float rasp=sn(phase+.17f*sn(2*phase)+.57f*slow)+.54f*sn(beater)+.29f*sn(3.03f*phase);
        float puff=ping(t,.001f,19)+.46f*ping(t,.089f,27)+.28f*ping(t,.141f,41);
        float hit=(foot || land || strike || pain)?puff:.23f*puff;
        float thud=sn(65.f*t-.57f*std::exp(-38*t));
        float f=0;
        switch(k) {
        case Visitor::Operator:{
            float sync=sn(49.92f*t), snow=sat(.96f-3.7f*std::abs(sn(t*3+slow)));
            float dial=.45f*sn(348*t+.1f*sync)+.35f*sn(439*t+.07f*vibrato);
            float tube=voice.ring(rasp+.74f*noise,769+188*vibrato,.971f);
            float relay=ping(t,.026f,55)+ping(t,.141f,74)+ping(t,.49f,64);
            f=.55f*sat(1.2f-snow*2)*(dial*(wind?1:.28f)+tube*.52f+sync*.2f)
              +(.12f+.76f*snow)*noise+.32f*sn(phase*2+sync*.17f)+relay*(noise+2*low);
            if(strike || die)f+=.44f*sn(phase*6+.6f*slow+.21f*sync);
            break;}
        case Visitor::Listener:{
            float flutter=.61f+.39f*sn((5.8f+u*3)*t);
            f=.74f*voice.ring(rasp+.35f*noise,640+143*vibrato,.969f)
             +.5f*edge.ring(white,1710-420*u,.929f)+.42f*rasp;
            f*=flutter;
            if(c==Call::Search)f+=3.f*(ping(t,.16f,21)+ping(t,.48f,24))*(low+thud*.56f);
            break;}
        case Visitor::Hart:
            f=.49f*sn(phase*1.53f+.14f*sn(beater))+.25f*sn(phase*3.98f)+
              .32f*voice.ring(rasp+low,1170-353*sn(t),.94f)+.15f*noise;
            f*=.31f+.69f*sat(2+3*sn(2.81f*t+.04f*sn(11*t)));
            f+=.37f*(sn(1281*t)+sn(1598*t))*ping(t,.14f,8);
            break;
        case Visitor::Porter:{
            const float zip=sat(3.f*sn(11*t+u*u*24))*sat(1.46f+sn(2.53f*t));
            f=.45f*rasp+1.36f*chest.ring(low,184+25*vibrato,.966f)
              +zip*(.51f*noise+.28f*sn(phase*7.8f))+.44f*sn(.47f*phase);
            break;}
        case Visitor::Bell:{
            float tone=note[int(k)]*(die?1-.27f*u:1);
            float shell=sn(tone*t)+.79f*sn(2.022f*tone*t)+.47f*sn(2.718f*tone*t)
                       +.29f*sn(4.175f*tone*t)+.24f*sn(6.248f*tone*t);
            f=.61f*shell*(wind?u*u:.26f+.74f*std::exp(-3*t))+.42f*sn(phase*.5f)
              +.49f*voice.ring(white,392,.996f)+.15f*rasp;
            break;}
        case Visitor::Moth:{
            // Porcelain insulator chatter above the thump of two overlapping
            // wing strokes. Four short contacts before the transformer trips.
            float flutter=sn(t*3.02f+.132f*sn(t*.61f));
            float wing=sat(.42f+.76f*flutter+.29f*sn(t*6.21f));
            float blast=ping(t,.019f,18)+.78f*ping(t,.128f,31)+.49f*ping(t,.158f,23);
            float air=chest.ring(white,164+51*flutter,.982f);
            float silk=voice.ring(noise,1598+350*vibrato,.945f);
            float hum=sn(50*t+.05f*sn(phase))+.71f*sn(99.7f*t+.13f*sn(beater));
            f=(.53f*sn(beater+.37f*sn(phase))+.46f*low+.31f*noise)*(.24f+wing)
             +.382f*hum+.36f*silk+.67f*air*wing;
            if(foot)f=(air+.54f*silk+.35f*noise+.59f*sn(62*t-.31f*u*u))*blast;
            if(wind) {
                float snap=ping(u,.057f,41)+ping(u,.203f,42)+ping(u,.327f,47)+ping(u,.431f,58);
                f+=snap*(2.44f*noise+1.64f*sn(428*t))+.74f*sn(339*t+633*t*t+.111f*vibrato);
            }
            if(strike)f=.52f*f+.71f*hum+1.33f*blast*(noise+.83f*air)
                +.54f*sn(411*t-229*t*t+.074f*flutter)+1.66f*ping(u,.692f,18)*(thud+.61f*low);
            break;}
        case Visitor::Collector:{
            float teeth=ping(t,.018f,41)+ping(t,.116f,65)+ping(t,.379f,55);
            f=.28f*sn(phase)+.26f*sn(phase*2.014f)+.32f*voice.ring(white,611+73*vibrato,.986f)
             +teeth*2.9f*(noise+.69f*sn(1130*t))+.33f*low;
            break;}
        case Visitor::Negative:{
            float shutter=ping(t,.012f,66)+ping(t,.078f,43)+ping(t,.20f,72);
            f=.33f*sn(phase*2+vibrato*.19f)+.51f*edge.ring(noise,2313-1171*u,.976f)
              +.32f*sn(beater)+shutter*(3.1f*noise+.53f*rasp);
            if(wind)f+=.44f*sn(phase*4+sn(phase)*.08f);
            break;}
        default:break;
        }
        const float attack=sat(t*(idle?5:wind?14:435));
        const float tail=sat((1-u)*(wind?19:die?2.1f:idle?3.5f:4.25f));
        const float envelope=attack*tail*(wind?.13f+.87f*u:foot?std::exp(-12*t):die?1-.52f*u:1);
        const float mass=k==Visitor::Bell || k==Visitor::Porter?1.5f:.92f;
        float signal=f*(foot?.22f:.78f)+hit*(thud*1.7f*mass+1.22f*low+.38f*noise);
        if(foot && k==Visitor::Moth)signal=f*.59f;
        float x=std::tanh(signal)*envelope;
        for(int j=0;j<4;++j)out[4*i+j]=pre+(x-pre)*(.25f*(j+1));
        pre=x;peak=std::max(peak,std::abs(x));energy+=x*x;
    }
    const float gain=std::min(.67f/peak,(foot?.084f:wind?.118f:idle?.093f:.138f)*std::sqrt(frames/energy));
    for(float &x:out)x*=gain;
    return out;
}
}
vector<float> bagEntrance() {
    // A ratcheting zip catches twice, then gives under tension. Time the
    // low transient to the break in the paving. Keep the top end for grit.
    constexpr float shut=BagWake::sealed*tick;
    const int n=int((shut+.215f)*rate);
    vector<float> clip(4*n);
    unsigned word=0xc0ffee87;
    auto roll=[&](){ word=word*1664525u+1013904223u;return (word>>8)*(1.f/16777216); };
    float prev=0,lo=0,low=0,peak=.001f,energy=.001f,zip=0,pull=0;
    Mode metal,throat,crack,sigh;
    for(int i=0;i<n;i++) {
        float t=i/float(rate),r=t-.28f,air=roll()*2-1;
        lo+=(air-lo)*.035f;low+=(lo-low)*.18f;
        float grit=air-lo;
        float tug=ping(t,.012f,29)+.6f*ping(t,.119f,31);
        float travel=sat((t-.056f)*14)*sat((.35f-t)*9);
        zip+=(36+395*t)/rate;
        float tooth=travel*(std::fmod(zip,1.f)<.17f?1:.09f);
        float zipper=.55f*metal.ring(grit*(tug+tooth),2145,.944f)+
                     .25f*(tooth+tug)*grit+1.73f*lo*tug;
        float jump=ping(r,0,3.4f),pressure=sat(t*4)*sat((1.39f-t)*3);
        float x=zipper;
        float snap=ping(r,-.059f,65)+.83f*ping(r,.036f,38)+ping(r,.086f,59);
        x+=crack.ring(grit*snap,896,.947f)+.38f*grit*snap;
        x+=jump*(.74f*sn(50*r+1.22f*(1-std::exp(-r*25)))+3.6f*low+
                   1.15f*throat.ring(air,148,.964f))+.49f*grit*ping(r,0,27);
        x+=pressure*(.85f*lo+.09f*grit);
        // Suction runs backwards through the stones as the aperture contracts.
        // The last clods clap together with the final frame of the dark slit.
        float seal=sat((t-BagWake::closing*tick)/(shut-BagWake::closing*tick));
        float airIn=seal*seal*sat((shut-t)*12);
        pull+=(58+136*seal*seal+19*lo)/rate;
        x+=airIn*(.18f*sn(pull+.26f*sn(1.49f*pull))+1.37f*low+
                  .48f*sigh.ring(grit,510+1620*seal,.965f));
        x+=ping(t,shut-.049f,19)*(.29f*grit+2.06f*lo+.42f*sn(77*(t-shut)));
        // Leather slaps the harness a beat after the load comes up.
        x+=(2.4f*lo+.35f*grit+.35f*sn(t*103))*(ping(t,.807f,29)+.62f*ping(t,1.021f,23));
        for(int k=0;k<4;++k)clip[4*i+k]=prev+(x-prev)*(.25f*(k+1));
        prev=x;
    }
    for(int j=0;j<49;++j) {
        int first=int(rate*(.367f+1.26f*roll()));
        float hz=298+2010*roll(),level=.11f+.32f*roll();
        for(int i=0;i<rate/10 && first+i<n;i++) {
            float t=i/float(rate);
            float f=level*std::exp(-t*55)*(sn(t*hz)+.47f*(roll()*2-1));
            for(int k=0;k<4;k++)clip[4*(first+i)+k]+=f;
        }
    }
    for(int i=0;i<4*n;i++) {
        float &v=clip[i];v=std::tanh(v*.85f)*sat((4*n-i)*.001f);
        energy+=v*v;peak=std::max(peak,std::abs(v));
    }
    float gain=std::min(.79f/peak,.143f*std::sqrt(4*n/energy));
    for(float &v:clip)v*=gain;
    return clip;
}
vector<float> porterFoley(bool slam) {
    // Downstroke at 150 ms. The second fist lands 27 ms after the
    // first. A few hard buckles continue to chatter in the tail.
    const int n=int(rate*(slam?1.37f:.468f));
    vector<float> out(n*4);
    unsigned word=slam?0x38d6501c:0x3e76b431;
    auto hiss=[&](){word=1664525u*word+1013904223u;return (word>>8)*(2.f/16777216)-1;};
    Mode leather,barrel,splinter,chain;
    float smooth=0,wind=0,prev=0,peak=.01f,energy=.001f;
    for(int i=0;i<n;++i) {
        float t=float(i)/rate,grain=hiss();
        smooth+=.132f*(grain-smooth); wind+=.061f*(smooth-wind);
        float v;
        if(slam) {
            float punch=ping(t,0,14)+.82f*ping(t,.027f,17);
            float snap=ping(t,0,125)+.68f*ping(t,.027f,101)+.32f*ping(t,.076f,56);
            float fall=ping(t,.038f,4.9f);
            v=punch*(.83f*sn(t*48+1.57f*(1-std::exp(-40*t)))+2.17f*wind)
             +snap*(.81f*grain+1.67f*leather.ring(grain,471,.949f))
             +fall*(.28f*sn(t*36.5f)+1.19f*barrel.ring(grain,76,.987f)+2.97f*wind);
            v+=splinter.ring(grain*snap,1160,.982f)*.73f;
        } else {
            float q=(t-.154f)*14.f,pass=1.f/(1.f+q*q);
            float tear=ping(t,.037f,12)+.51f*ping(t,.236f,17);
            float whiff=barrel.ring(grain,342-224*sat(t*3.77f),.96f);
            float rattle=chain.ring(grain,1310+230*sn(8*t),.953f);
            v=pass*(.91f*whiff+3.72f*wind+.61f*smooth+.076f*grain)
             +tear*(.48f*rattle+.28f*sn(67*t+1.4f*sn(9*t))+.37f*leather.ring(grain,536,.98f));
        }
        v=std::tanh(v*.79f)*sat(t*1741)*sat((n-i)*.003f);
        for(int k=0;k<4;k++)out[i*4+k]=prev+(v-prev)*(.25f*(k+1));
        prev=v;
    }
    for(int i=0;i<(slam?43:10);i++) {
        float pitch=930+(1+hiss())*1240;
        int start=int((.052f+(1+hiss())*(slam?.491f:.144f))*rate);
        float gain=(slam?.13f:.09f)*ping(start/float(rate),0,slam?2.7f:5.1f);
        for(int j=0;j<rate/13 && start+j<n;j++) {
            float u=float(j)/rate;
            float tap=gain*ping(u,0,67)*(sn(u*pitch)+.68f*hiss());
            for(int k=0;k<4;k++)out[(start+j)*4+k]+=tap;
        }
    }
    for(float x:out) {peak=std::max(peak,std::abs(x));energy+=x*x;}
    float gain=std::min(.87f/peak,(slam?.149f:.094f)*std::sqrt(out.size()/energy));
    for(float &x:out)x*=gain;
    return out;
}
const vector<float> &visitorClip(Visitor kind,Call cue,bool alternate) {
    static const auto bank=[]{
        array<array<vector<float>,int(Call::Count)>,visitorCount> clips;
        for(int i=0;i<visitorCount;++i)for(int j=0;j<int(Call::Count);++j)
            clips[i][j]=make(Visitor(i),Call(j));
        return clips;
    }();
    static const auto hoof=kilnVoice(Call::Foot,true),flame=kilnVoice(Call::Strike,true),
                      quenched=kilnVoice(Call::Land,true);
    if(kind==Visitor::Kiln && alternate) {
        if(cue==Call::Foot)return hoof;
        if(cue==Call::Strike)return flame;
        if(cue==Call::Land)return quenched;
    }
    return bank[int(kind)%visitorCount][int(cue)%int(Call::Count)];
}
} // namespace dc
