#pragma once
#include "dialogue.hpp"

namespace dc::dialogue {
// Stretch a voiced instant of this character's own performance. Several
// overlapping grains preserve the vowel through the first contraction,
// even when a compact bank only has a brief shout. The rest is built from
// collapsing air pockets, interrupted vocal folds and escaping breath.
// One clip per fatal catch on the game thread. All paths share its storage.
inline std::shared_ptr<const vector<float>> lastBreath(const vector<float> &input,unsigned role) {
    auto pcm=std::make_shared<vector<float>>(rate*Haunting::swallow/60);
    constexpr int hop=rate/13;
    const int length=int(input.size());
    float loud=0;
    int peak=0;
    for(int k=0;k+hop<length;k+=hop/3) {
        float energy=0;
        for(int n=0;n<hop;n+=3) energy+=input[k+n]*input[k+n];
        if(energy>loud){loud=energy;peak=k;}
    }
    const float level=clamp(.26f/std::sqrt(.0001f+loud*(3.f/hop)),.57f,3.4f);
    const float pitch=role==Lamp || role==Climber ? 1.19f : .94f+.039f*(role%5);
    unsigned word=0x5a3b97u+37*role;
    auto rand=[&](){word=word*1664525u+1013904223u;return float(word>>9)/4194304-1;};
    auto curve=Haunting::curve;
    float breath=0,throat=0,air=0,bubble=0,depth=0,larynx=0,jitter=0,osc=0;
    float pitchRock=0;
    // Crossfade independent strips instead of slowing a whole sentence.
    auto strip=[&](int start,int at) {
        const float age=clamp((start+at)/float(rate),0.f,2.f);
        const float speed=1.12f-.54f*curve((age-.21f)/.811f);
        const float source=peak-hop*.51f+std::min(1.f,age)*hop*.61f+at*speed;
        int index=clamp(int(source),0,std::max(0,length-1));
        if(!length)return 0.f;
        float x=input[index];
        if(index+1<length)x+=clamp(source-index,0.f,1.f)*(input[index+1]-x);
        return x*level;
    };
    for(int n=0;n<int(pcm->size());++n) {
        const float t=n/float(rate),age=60*t;
        const int j=n%hop;
        float k=curve(j/float(hop));
        float cry=strip(n-j-hop,j+hop)*(1-k)+strip(n-j,j)*k;
        const float one=curve((age-30)/9)*(1-curve((age-41)/7));
        const float two=curve((age-65)/7)*(1-curve((age-73)/13));
        const float clench=one+.8f*two;
        float noise=rand();
        jitter+=.012f*(noise-jitter);
        pitchRock+=.0011f*(noise-pitchRock);
        const float dying=curve((t-.29f)/1.38f);
        osc+=2*pi*(20.f-14*dying+28*pitchRock)/rate;
        float beat=.47f+.36f*std::sin(osc)+.17f*std::sin(osc*1.62f);
        larynx+=2*pi*pitch*(195-132*dying-58*clench+18*beat+67*jitter)/rate;
        float growl=std::sin(larynx)+.53f*std::sin(2.53f*larynx+.43f)+.31f*std::sin(4*larynx);
        float puff=noise*(.24f+beat)+growl*.29f;
        breath+=.24f*(puff-breath);
        throat+=.038f*(breath-throat);
        air+=.63f*(puff-air);
        // Each damped pocket starts with an irregular, pitch-bending click.
        if(rand()>.9972f-.003f*clench) {
            depth=(82+117*(rand()+1))*(1-.54f*dying);
            bubble=.52f+.23f*rand();
        }
        depth*=.9984f;
        bubble*=.994f;
        float gulp=bubble*std::sin(depth);
        float scream=(cry+.109f*growl+.17f*air)*(1-curve((t-.29f)/.71f));
        float rasp=(.294f*growl*beat+(.33f+beat)*(breath-.63f*throat)+gulp)*curve(t/.59f);
        const float fade=curve(t/.037f)*(1-curve((t-1.40f)/.42f));
        float x=(scream+.67f*rasp)*(.91f-.71f*clench)+.19f*gulp*clench;
        (*pcm)[n]=fade*x/(.79f+std::abs(x));
    }
    return pcm;
}
} // namespace dc::dialogue
