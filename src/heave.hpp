#pragma once
#include "specimens.hpp"

namespace dc {
// One sampled performance drives the spine, hand release, camera and both
// bursts. Smooth holds keep the pose continuous when the update rate varies.
struct HeavePose {
    float brace=0, breath=0, bend=0, squeeze=0, reach=0;
    static float ease(float frame,float a,float b) {
        float t=std::clamp((frame-a)/(b-a),0.f,1.f);
        return t*t*(3-2*t);
    }
    // Shared with sampled voice playback, whose breath tails cross the
    // release and refit even when the audio plays at a different pitch.
    static float unsealed(float f) {return ease(f,14,24)*(1-ease(f,138,149));}
    static float guardOpen(float f) {return ease(f,1,14)*(1-ease(f,149,166));}
    // Fingers close before the seal breaks. Keep the mask to the left of
    // both jets until the second one drains, then seat it before letting go.
    bool masked=false;
    float release=0, aside=0, guardLift=0, grasp=0, gape=0;
    explicit HeavePose(float f=0,bool mask=false) {
        if(f<=0)return;
        auto arc=[&](float a,float b,float c,float d){return ease(f,a,b)*(1-ease(f,c,d));};
        brace=arc(1,26,129,heaveFrames);
        breath=arc(2,14,16,30)+.54f*arc(56,72,74,86)+.33f*arc(118,142,145,heaveFrames);
        squeeze=arc(firstHeave-11,firstHeave+3,firstHeave+12,firstHeave+35)
              +.84f*arc(secondHeave-10,secondHeave+2,secondHeave+8,secondHeave+31);
        bend=.63f*arc(12,35,108,159)+.37f*squeeze;
        guardLift=guardOpen(f);
        gape=arc(26,35,50,65)+.91f*arc(80,89,100,116);
        masked=mask;
        if(masked) {
            reach=arc(1,14,149,167);
            grasp=arc(10,15,149,155);
            release=unsealed(f);
            aside=arc(17,33,121,140);
        } else reach=arc(6,23,126,159);
    }
    float headDrop(bool prone) const {
        return prone ? .047f*bend : .13f*bend+.175f*bend*bend+.07f*squeeze-.022f*breath;
    }
    float cameraPitch(float pitch) const {
        const float down=-.89f-.24f*squeeze+.07f*breath;
        return std::clamp(pitch+(down-pitch)*std::clamp(.5f*brace+.53f*bend,0.f,1.f)
                          +.036f*breath,-1.46f,1.46f);
    }
};
} // namespace dc
