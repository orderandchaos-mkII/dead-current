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
    {591, 78,321,1260,.012f,.073f,.041f,.87f, .086f,.184f,.092f}, // Watch
    {700, 59,288,3530,.018f,.091f,.006f,.81f, .128f,.247f,.102f}, // Keel
    {406,137,582,2460,.010f,.046f,.019f,.88f, .095f,.159f,.066f}, // Shrike
    {545, 84,388,1830,.021f,.073f,.009f,.62f, .101f,.211f,.082f}, // Morrow
    {699, 64,241,1240,.031f,.108f,.014f,.94f, .131f,.288f,.098f}, // Breaker
    {566, 93,307,2110,.029f,.087f,.004f,.81f, .139f,.257f,.085f}  // Toll
};
static_assert(std::size(profiles)==calls-reports);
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
// A travelling pressure wave in a charged bore. The delay grows during
// discharge, sweeping a row of notches down through the actual crack.
// The pole and its inharmonic overtone fall together as the field collapses.
struct Induction {
    float hz,drop,life,sweep,fold,growl;
    float pressure(float t,float detune,float noise) const {
        float bend=life*.29f;
        float phase=2*pi*detune*(hz*t+drop*bend*(1-fall(t,bend)));
        float edge=std::sin(phase*2.419f+noise*.53f);
        return growl*fall(t,life)*std::min(1.f,t*490)*
               (std::sin(phase+1.06f*edge)+.49f*edge);
    }
};
constexpr Induction bores[]{
    { 84, 243,.081f, 98,.48f,.64f}, // Low, slow transformer
    {229,1040,.055f, 86,.88f,1.15f}, // Tearing double edge
    {523, 531,.027f, 42,.65f,.83f},
    {102, 119,.039f, 61,.13f,.16f}, // Watch still sounds mechanical
    {148,1840,.069f,126,.74f,.98f},
    {349, 773,.033f, 59,.81f,.97f},
    {127, 513,.052f, 80,.53f,.68f},
    { 76, 257,.084f,159,.39f,.64f},
    {185, 369,.047f,107,.58f,.85f}
};
static_assert(std::size(bores)==std::size(profiles));
struct Grain {
    float bass,low,mid,grit,air,metal,skin;
};
// The plates answer a short hard contact with two broader, duller
// vibrations. Movement is granular friction, loudest between the stops.
float knock(const Grain &g,float age,float life,float weight) {
    if(age<0 || age>life*10)return 0;
    const float edge=(g.air+.66f*g.grit)*fall(age,life*.39f);
    const float ring=(.81f*g.metal+.62f*g.mid)*fall(age,life);
    const float load=(g.low+.78f*g.skin)*fall(age,life*1.46f);
    return (edge+ring+weight*load)*std::min(1.f,age*6100);
}
float drag(const Grain &g,float start,float end,float time) {
    if(time<start || time>end)return 0;
    const float u=(time-start)/(end-start);
    const float travel=u*(1-u)*4;
    const float rail=.53f*g.skin+.26f*g.mid+.14f*g.grit+.17f*g.metal;
    return travel*rail*std::max(.18f,1+.51f*g.bass);
}
float release(int voice,const Grain &g,float t,float clock,float &move) {
    float rattle=.68f*g.mid+.8f*g.grit+.37f*g.air;
    float dirt=.91f*g.low+.76f*g.mid+.42f*g.grit;
    float arcs=(.56f*g.air+.44f*g.grit)*std::max(0.f,1+.89f*g.low);
    switch (voice) {
    case 0: { // Low transformer growl, then a heavy two-stage relay.
        float current=(.97f*g.bass+.6f*dirt+.1f*arcs)*std::min(1.f,t*31)*fall(t,.165f);
        float latch=1.30f*fall(clock-.142f,.008f)+fall(clock-.169f,.009f)+.67f*fall(clock-.200f,.009f);
        return current+(dirt+1.15f*rattle)*latch
               +.65f*knock(g,clock-.038f,.006f,.84f)
               +(.46f*g.bass+.19f*dirt)*fall(t-.227f,.088f)
               +(.26f*g.low+.08f*g.grit)*fall(t-.328f,.023f);
    }
    case 1: { // A short tearing blanket of overlapping contact sparks.
        float fritz=fall(t-.033f,.008f)+.92f*fall(t-.057f,.008f)+.82f*fall(t-.077f,.006f)
                    +.65f*fall(t-.094f,.005f)+.49f*fall(t-.107f,.004f)+.3f*fall(t-.117f,.004f);
        float fizz=.47f*fall(t-.133f,.017f)+.39f*fall(t-.163f,.021f)+.24f*fall(t-.219f,.02f);
        float relay=.52f*fall(clock-.142f,.013f)+.31f*fall(t-.282f,.009f);
        const float clack=knock(g,clock-.038f,.006f,.48f);
        const float pawl=.52f*g.low+.19f*rattle;
        move=.59f*clack+pawl*relay;
        return (arcs+.83f*rattle)*fritz+.33f*dirt*fall(t,.105f)
              +.59f*clack+(.5f*arcs+.51f*g.low+.36f*g.mid)*fizz+pawl*relay;
    }
    case 2: { // A slack plastic carriage clacks back against a second stop.
        float stop=fall(clock-.038f,.007f)+.82f*fall(t-.091f,.008f)+.39f*fall(clock-.142f,.008f);
        float latch=.57f*fall(t-.205f,.011f)+.24f*fall(t-.228f,.011f)+.13f*fall(t-.308f,.007f);
        move=(rattle+.16f*arcs+1.28f*g.low)*stop;
        return .24f*dirt*fall(t,.106f)+move+(dirt+.36f*rattle)*latch;
    }
    case 3: { // A worn motor shudders unevenly under a dry relay hammer.
        float judder=fall(t-.067f,.027f)+.76f*fall(t-.099f,.023f)+.5f*fall(t-.144f,.018f);
        float rotor=fall(t-.193f,.048f)+.51f*fall(t-.249f,.035f)+.47f*fall(t-.321f,.031f);
        const float hammer=fall(t-.142f,.009f);
        move=1.95f*rattle*hammer;
        return (1.35f*g.bass+dirt+.34f*arcs)*(fall(t,.078f)+judder)
              +(.49f*g.bass+.42f*g.low+.32f*g.mid+.12f*arcs)*rotor
              +1.95f*rattle*hammer;
    }
    case 4: { // Keel. Lift, drag the long bolt back, then drive it home.
        const float vent=(.53f*g.low+.42f*g.bass+.28f*g.air)*fall(t,.111f);
        return vent+.76f*knock(g,clock-.150f,.009f,.77f)
               +.39f*drag(g,.154f,.283f,clock)
               +knock(g,clock-.260f,.009f,.59f)
               +.81f*knock(g,clock-.288f,.008f,1.23f)
               +.48f*drag(g,.310f,.430f,clock)
               +1.36f*knock(g,clock-.430f,.011f,1.17f)
               +.35f*knock(g,clock-.448f,.006f,.55f);
    }
    case 5: { // Shrike. A short, fast ribbon shuttle with a sprung pawl.
        const float zip=fall(t-.026f,.011f)+.63f*fall(t-.052f,.008f)+.51f*fall(t-.066f,.005f);
        const float pawl=.84f*knock(g,clock-.028f,.006f,.61f);
        const float seat=.76f*knock(g,clock-.101f,.005f,1.19f);
        const float spring=.32f*knock(g,clock-.213f,.009f,.72f);
        move=pawl+seat+spring;
        return (.57f*rattle+.81f*g.mid+.27f*arcs)*zip
               +pawl+seat
               +(.34f*g.low+.21f*g.skin)*fall(t,.099f)
               +spring;
    }
    case 6: { // Morrow. A heavy stop and a softer rebound under spring load.
        const float stop=1.37f*knock(g,clock-.038f,.009f,.83f);
        const float seat=knock(g,clock-.142f,.013f,1.26f);
        const float rebound=.43f*knock(g,clock-.158f,.008f,.33f);
        const float spring=.29f*knock(g,clock-.283f,.014f,.71f);
        move=stop+seat+rebound+spring;
        return (.41f*g.bass+.33f*dirt+.17f*rattle)*fall(t,.121f)
               +stop+.35f*drag(g,.056f,.141f,clock)+seat+rebound+spring;
    }
    case 7: { // Breaker. Two strokes with a distinct clack at each end.
        const float vent=(g.bass+.69f*g.mid+.31f*g.grit)*fall(t,.083f);
        return vent+.97f*knock(g,clock-.155f,.012f,1.16f)
               +.79f*drag(g,.155f,.307f,clock)
               +.84f*knock(g,clock-.307f,.008f,.74f)
               +1.17f*knock(g,clock-.320f,.008f,.62f)
               +.48f*knock(g,clock-.339f,.009f,.98f)
               +.67f*drag(g,.339f,.485f,clock)
               +1.71f*knock(g,clock-.485f,.013f,1.34f)
               +.75f*knock(g,clock-.501f,.007f,.57f);
    }
    default: { // Toll. A rigid twin barrel, no cycling action until opened.
        const float bark=(.71f*g.bass+.93f*g.low+.46f*g.skin)*fall(t,.089f);
        const float vent=.68f*fall(t-.029f,.032f)+.37f*fall(t-.061f,.013f);
        return bark+(g.grit+.8f*g.air+.79f*g.mid)*vent
               +.81f*knock(g,clock-.013f,.021f,.52f)
               +(.29f*g.skin+.18f*g.low+.12f*g.metal)*fall(t-.106f,.107f);
    }
    }
}

// Finite excursion of a broad pressure front. Each lobe passes smoothly
// through zero and dies, without leaving a sinusoid in the room response.
float thump(float t,float length) {
    if(t<0 || t>=length)return 0;
    const float u=t/length;
    return 10*u*(1-u)*(1-2*u);
}

// A fast crack can reconstruct above unity between two safe PCM values.
// Check the three intermediate phases at bank construction and dip just
// those peaks. Linking all three layers preserves a unity-gain remix.
void headroom(Layers &layers,vector<float> *movement) {
    constexpr int radius=12;
    static const auto phases=[] {
        std::array<std::array<float,2*radius>,3> kernel{};
        for(int k=0;k<3;k++) {
            float area=0;
            for(int j=0;j<2*radius;++j) {
                const float t=pi*(j+1-radius-.25f*(k+1));
                area+=(kernel[k][j]=std::sin(t)/t*(.5f+.5f*std::cos(t/radius)));
            }
            for(auto &w:kernel[k])w/=area;
        }
        return kernel;
    }();
    const int count=int(layers[0].size());
    vector<float> mix(count+2*radius),scale(count,1);
    for(int i=0;i<count;i++)
        mix[i+radius-1]=layers[0][i]+layers[1][i]+layers[2][i];
    for(int i=0;i<count-1;i++) {
        float peak=0;
        for(auto &curve:phases) {
            float v=0;
            for(int j=0;j<2*radius;++j)v+=mix[i+j]*curve[j];
            peak=std::max(peak,std::abs(v));
        }
        if(peak<.861f)continue;
        const float reduction=1-.861f/peak;
        for(int j=std::max(0,i-28);j<std::min(i+30,count);++j) {
            const float fade=clamp((28-std::abs(j-i-.5f))/20,0.f,1.f);
            scale[j]=std::min(scale[j],1-reduction*fade);
        }
    }
    for(auto &stem:layers)for(int i=0;i<count;i++)stem[i]*=scale[i];
    if(movement)for(int i=0;i<count;++i)(*movement)[i]*=scale[i];
}
} // namespace

Layers pulse(int voice,int variation,vector<float> *movement) {
    if (voice<0 || voice>=int(std::size(profiles)) || variation<0 || variation>=takes) return {};
    auto p=profiles[voice];
    int n=p.ms*(rate/1000);
    Layers out;
    for (auto &layer:out) layer.resize(n);
    Noise noise{0x72b48df9u+58119u*voice+737u*variation};
    const float stretch=Stop::stretch[variation];
    float moveDC=0;
    if(movement)movement->resize(n);
    const float tune=std::array{.98f,1.062f,1.016f,.943f}[variation];
    Band chest(p.weight*tune,.89f),roll(167*tune,.71f),plate(p.shell*tune,1.8f);
    Band crack(p.bite*tune,1.15f),shred(4410/tune,.81f),sizzle(8360*tune,1.06f);
    Band motor(99/tune,.82f),relay(401*tune,1.3f),rub(913*tune,1.15f);
    Band spark(2660/tune,1.4f),edge(5450/tune,.85f);
    Band steel((1500+p.shell*2.36f)*tune,5.3f),skin(p.shell*1.7f/tune,2.55f);
    const auto bore=bores[voice];
    float boreWave[256]={};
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
        float body=pressure+(.92f*bass+.61f*low+.57f*mid+.25f*grain)*swell
                  +second*(.73f*bass+.64f*low+.36f*mid);
        // Distinct pressure shapes at the muzzle. Distance, reflections
        // and the loose case striking the ground belong to the mixer.
        switch(voice) {
        case 0:
            body+=.72f*thump(t-.004f,.019f);
            break;
        case 1:
            attack+=.59f*(hiss+.93f*grain)*fall(t-.016f,.009f);
            break;
        case 2:
            attack+=.68f*(mid+.94f*air)*fall(t-.0047f,.006f);
            break;
        case 3:
            body+=2.57f*fall(t-p.kick,.005f)-1.36f*fall(t-p.kick-.004f,.007f);
            body*=1-.82f*std::max(0.f,1-std::abs(t-.034f)*73);
            break;
        case 4: // Needle crack just ahead of the large low-frequency front.
            attack+=1.51f*(hiss+.48f*air)*fall(t,.0021f)
                    +.53f*(grain+.71f*air)*fall(t-.024f,.008f);
            body+=1.81f*thump(t-.005f,.021f)-1.28f*thump(t-.019f,.014f);
            break;
        case 5: // Bright two-tooth report with a notch between the contacts.
            attack*=1-.72f*std::max(0.f,1-std::abs(t-.014f)*176);
            body+=1.7f*thump(t-.018f,.008f);
            break;
        case 6: // A short outward slap and a much lower, slower reversal.
            attack+=.58f*(hiss+.72f*air)*fall(t,.0024f)+.89f*(mid+.58f*grain)*fall(t-.008f,.014f);
            body+=1.93f*thump(t-.002f,.012f)-1.13f*thump(t-.012f,.017f);
            break;
        case 7: // Air tears around the wad. The stock kicks a little later.
            attack+=.81f*(air+.68f*hiss)*fall(t-.007f,.017f)
                    +.63f*(grain+.75f*mid)*fall(t-.029f,.012f);
            body+=2.13f*thump(t-.003f,.023f)+1.21f*thump(t-.026f,.015f)
                  +.57f*(bass+.75f*low)*fall(t-.034f,.048f);
            break;
        case 8: // One very close, wide blast including the unused barrel.
            attack+=1.24f*(hiss+.81f*grain)*fall(t,.011f)
                    +.67f*(air+.47f*mid)*fall(t-.021f,.016f);
            body+=1.61f*thump(t,.013f)+.93f*(low+mid)*fall(t-.012f,.023f);
            break;
        }
        float delay=8+bore.sweep*(1-fall(t,bore.life*.68f));
        int tap=int(delay);
        boreWave[i&255]=attack;
        float echo=boreWave[(i-tap)&255],older=boreWave[(i-tap-1)&255];
        // Keep the initial pressure spike clear of its own reflection.
        attack+=bore.fold*std::min(1.f,t*243)*(echo+(older-echo)*(delay-tap));
        body+=bore.pressure(t,tune,mid);
        Grain g{motor(y),relay(z),rub(x),spark(z),edge(y),steel(z),skin(x)};
        // Contact and pressure vary slightly in duration between takes. The
        // mechanical stops stay locked to the on-screen mechanism in seconds.
        float move=0;
        float samples[]={attack,body,release(voice,g,t,float(i)/rate,move)};
        float fade=std::min({1.f,i/8.f,(n-1-i)/(rate*.021f)});
        if(movement) {
            moveDC+=.0031f*(move-moveDC);
            (*movement)[i]=(move-moveDC)*fade;
        }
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
        const float fixed=movement ? out[2][i]-(*movement)[i] : 0;
        for (int j=0;j<3;++j) sum+=(out[j][i]=.87f*std::tanh(out[j][i]*gain[j]/.87f));
        float level=1/std::sqrt(1+1.2f*sum*sum);
        for (auto &layer:out) layer[i]*=level;
        // Compare with and without the stop through the same limiter.
        // Subtracting this contribution later leaves the field and air intact.
        if(movement)(*movement)[i]=out[2][i]-.87f*std::tanh(fixed*gain[2]/.87f)*level;
    }
    headroom(out,movement);
    return out;
}
} // namespace dc::foley
