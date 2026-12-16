#include "foley.hpp"

namespace dc::foley {
namespace {
// Three dry stems: tearing contact, displaced air, electrical/mechanical
// return. Every time below is measured in seconds from the same sample.
struct Patch {
    int ms;
    float weight, shell, bite, contact, air, kick, repeat;
    float attackLevel, bodyLevel, releaseLevel;
};
constexpr Patch profiles[]={
    {665, 62,205,1660,.022f,.112f,.010f,.48f, .099f,.244f,.093f}, // Lumen
    {416, 97,460,3190,.012f,.057f,.007f,.47f, .107f,.146f,.081f}, // Vesper
    {487,119,775,2090,.017f,.057f,.014f,.38f, .076f,.150f,.067f}, // Kite
    {591, 78,321,1260,.012f,.073f,.041f,.87f, .086f,.184f,.092f}  // Watch
};
struct Noise {
    uint32_t random;
    float operator()() {
        random^=random<<13;
        random^=random>>17;
        random^=random<<5;
        return float(random>>8)/8388608-1;
    }
};
// Broad bands with a short memory. Normalise the variance of the output
// for a uniform noise source, so a lower cutoff never costs bass weight.
struct Band {
    float a,b,g,old=0,older=0,y=0,z=0;
    Band(float hz,float q) {
        float w=2*pi*hz/rate, k=std::sin(w)/(2*q);
        a=2*std::cos(w)/(1+k);
        b=(k-1)/(1+k);
        g=std::sqrt(3*k/(1+k));
    }
    float operator()(float x) {
        float v=g*(x-older)+a*y+b*z;
        older=old; old=x; z=y;
        return y=v;
    }
};
float fall(float t,float life) {
    return t<0 || t>10*life ? 0 : std::exp(-t/life);
}
struct Grain {
    float bass,low,mid,grit,air;
};
float release(int voice,const Grain &g,float t) {
    float rattle=.68f*g.mid+.8f*g.grit+.37f*g.air;
    float dirt=.91f*g.low+.76f*g.mid+.42f*g.grit;
    float arcs=(.56f*g.air+.44f*g.grit)*std::max(0.f,1+.89f*g.low);
    switch (voice) {
    case 0: { // Low transformer growl, then a heavy two-stage relay.
        float current=(.97f*g.bass+.6f*dirt+.1f*arcs)*std::min(1.f,t*31)*fall(t,.165f);
        float latch=1.30f*fall(t-.155f,.008f)+fall(t-.169f,.009f)+.67f*fall(t-.200f,.009f);
        return current+(dirt+1.15f*rattle)*latch
               +(.46f*g.bass+.19f*dirt)*fall(t-.227f,.088f)
               +(.26f*g.low+.08f*g.grit)*fall(t-.328f,.023f);
    }
    case 1: { // A short tearing blanket of overlapping contact sparks.
        float fritz=fall(t-.033f,.008f)+.92f*fall(t-.057f,.008f)+.82f*fall(t-.077f,.006f)
                    +.65f*fall(t-.094f,.005f)+.49f*fall(t-.107f,.004f)+.3f*fall(t-.117f,.004f);
        float fizz=.47f*fall(t-.133f,.017f)+.39f*fall(t-.163f,.021f)+.24f*fall(t-.219f,.02f);
        float relay=.52f*fall(t-.187f,.013f)+.31f*fall(t-.282f,.009f);
        return (arcs+.83f*rattle)*fritz+.33f*dirt*fall(t,.105f)
              +(.5f*arcs+.51f*g.low+.36f*g.mid)*fizz+(.52f*g.low+.19f*rattle)*relay;
    }
    case 2: { // A slack plastic carriage clacks back against a second stop.
        float stop=fall(t-.079f,.007f)+.95f*fall(t-.091f,.008f)+.41f*fall(t-.133f,.010f);
        float latch=.57f*fall(t-.205f,.011f)+.24f*fall(t-.228f,.011f)+.13f*fall(t-.308f,.007f);
        return .24f*dirt*fall(t,.106f)+(rattle+.16f*arcs+1.28f*g.low)*stop
               +(dirt+.36f*rattle)*latch;
    }
    default: { // A worn motor shudders unevenly under a dry relay hammer.
        float judder=fall(t-.067f,.027f)+.76f*fall(t-.099f,.023f)+.5f*fall(t-.144f,.018f);
        float rotor=fall(t-.193f,.048f)+.51f*fall(t-.249f,.035f)+.47f*fall(t-.321f,.031f);
        return (1.35f*g.bass+dirt+.34f*arcs)*(fall(t,.078f)+judder)
              +(.49f*g.bass+.42f*g.low+.32f*g.mid+.12f*arcs)*rotor
              +1.95f*rattle*fall(t-.142f,.009f);
    }
    }
}
} // namespace

Layers pulse(int voice,int variation) {
    if (voice<0 || voice>=int(std::size(profiles)) || variation<0 || variation>=takes) return {};
    auto p=profiles[voice];
    int n=p.ms*(rate/1000);
    Layers out;
    for (auto &layer:out) layer.resize(n);
    Noise noise{0x72b48df9u+58119u*voice+737u*variation};
    const float stretch=std::array{1.f,.93f,1.059f,.972f}[variation];
    const float tune=std::array{.98f,1.062f,1.016f,.943f}[variation];
    Band chest(p.weight*tune,.89f),roll(167*tune,.71f),plate(p.shell*tune,1.8f);
    Band crack(p.bite*tune,1.15f),shred(4410/tune,.81f),sizzle(8360*tune,1.06f);
    Band motor(99/tune,.82f),relay(401*tune,1.3f),rub(913*tune,1.15f);
    Band spark(2660/tune,1.4f),edge(5450/tune,.85f);
    float dc[3]={};
    double energy[3]={};
    for (int i=0;i<n;++i) {
        float t=float(i)/(rate*stretch);
        float x=noise(), y=noise(), z=noise();
        float bass=chest(x), low=roll(y), mid=plate(x);
        float grain=crack(y),air=shred(x),hiss=sizzle(z);
        float second=p.repeat*fall(t-p.kick,p.contact*.79f);
        float split=fall(t,p.contact)+second;
        float edgeOnset=fall(t,.003f)+.61f*fall(t-p.kick,.0048f);
        float attack=(grain+.47f*air+.38f*mid)*split+(.55f*hiss+.73f*air)*edgeOnset;
        // A steep pressure front, one uneven reversal, then only turbulence.
        float pressure=2.9f*fall(t,.004f)-1.22f*fall(t-.0037f,.0095f);
        float swell=std::min(1.f,t*850)*fall(t,p.air);
        if (voice==3) pressure+=2.57f*fall(t-p.kick,.005f)-1.36f*fall(t-p.kick-.004f,.007f);
        float body=pressure+(.92f*bass+.61f*low+.57f*mid+.25f*grain)*swell
                  +second*(.73f*bass+.64f*low+.36f*mid);
        if (voice==3) body*=1-.82f*std::max(0.f,1-std::abs(t-.034f)*73);
        Grain g{motor(y),relay(z),rub(x),spark(z),edge(y)};
        float samples[]={attack,body,release(voice,g,t)};
        float fade=std::min({1.f,i/8.f,(n-1-i)/(rate*.021f)});
        for (int j=0;j<3;++j) {
            dc[j]+=.0031f*(samples[j]-dc[j]);
            float v=(samples[j]-dc[j])*fade;
            out[j][i]=v;
            energy[j]+=v*v;
        }
    }
    // Matched energy across takes. A linked gain for the final stage keeps
    // the dry sum at unity identical in the editor and in the sound bank.
    float gain[]={p.attackLevel,p.bodyLevel,p.releaseLevel};
    for (int j=0;j<3;++j) gain[j]*=std::sqrt(float(n/std::max(1.e-8,energy[j])));
    for (int i=0;i<n;++i) {
        float sum=0;
        for (int j=0;j<3;++j) sum+=(out[j][i]=.87f*std::tanh(out[j][i]*gain[j]/.87f));
        float level=1/std::sqrt(1+1.2f*sum*sum);
        for (auto &layer:out) layer[i]*=level;
    }
    return out;
}
} // namespace dc::foley
