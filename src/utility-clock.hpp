#pragma once
// The sound mixer, emissive mesh, pools of light and particles all sample
// the simulation clock. No render-frame history or gameplay RNG is needed.
namespace dc::utility {
constexpr int tube=2, cable=3;
constexpr bool faulty(int kind,int seed) {
    return kind==cable || (kind==tube && (seed&128));
}
// A pair of uneven intervals keeps neighbouring starters out of step.
// The returned age includes the last falling embers / recovering ballast.
constexpr int age(int tick,int kind,int seed) {
    if(tick<0 || !faulty(kind,seed)) return -1;
    const int first=kind==tube ? 791+(seed*89)%523 : 1207+(seed*113)%619;
    const int period=2*first+191+(seed*67)%457;
    const int at=(tick%period+(seed*1789+971)%period)%period;
    const int t=at<first ? at : at-first;
    return t<(kind==tube ? 82 : 51) ? t : -1;
}
constexpr int onset(int kind,int seed,int i) {
    return i==1 ? 0 : kind==tube ? (i==2 ? 16+seed%6 : 43+seed%13)
                                 : (i==2 ? 5+seed%4 : 13+seed%6);
}
// Edge triggers. Query each simulation tick crossed by the audio clock.
// The tube stumbles, tries to strike, then catches. The three spits from a
// cable share one soft envelope for the light on the nearby surfaces.
constexpr int cue(int tick,int kind,int seed) {
    const int t=age(tick,kind,seed);
    if(t<0) return 0;
    for(int i=1;i<=3;i++) if(t==onset(kind,seed,i)) return i;
    return 0;
}
constexpr float ease(int t,int start,int end) {
    const float f=t<=start ? 0.f : t>=end ? 1.f : float(t-start)/float(end-start);
    return f*f*(3-2*f);
}
constexpr float level(int tick,int kind,int seed) {
    const int t=age(tick,kind,seed);
    if(kind==cable) return t<0 ? 0.f : ease(t,0,6)*(1-ease(t,14,34));
    if(t<0) return 1.f;
    const int attempt=onset(kind,seed,2), caught=onset(kind,seed,3);
    const float retry=ease(t,attempt,attempt+5)*(1-ease(t,attempt+5,attempt+14));
    const float sag=ease(t,0,9)*(1-ease(t,caught,caught+14));
    return 1-.75f*sag+.29f*retry;
}
}
