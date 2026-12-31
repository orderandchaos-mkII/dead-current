#include "audio.hpp"
#include "acoustic-space.hpp"
#include "puddles.hpp"
#include "impacts_audio.hpp"
#include "drips.hpp"
#include "brass.hpp"
#include "pitch.hpp"
namespace dc {
Paths acoustics(Vec l, float yaw, Vec s, WorldState bits,float listenerDeck,float sourceDeck) {
    const auto &doors = world(bits).barriers();
    Paths res;
    auto push = [&](Vec v, float length, float gain, float cutoff) {
        Vec d = v - l;
        float angle = std::atan2(d.x, -d.z) - yaw;
        float pan = d.len() < .1f ? 0 : std::sin(angle);
        const float unshaded=cutoff;
        if (std::cos(angle) < 0 && d.len() > .2f)
            cutoff = std::min(5400.f, cutoff);
        res.route[res.count++] = {pan, gain / (1 + .13f * length), cutoff, length / 343, v, unshaded};
    };
    auto distance3 = [](Vec a, Vec b, float dy) {
        Vec d = b - a;
        return std::sqrt(d.x * d.x + d.z * d.z + dy * dy);
    };
    const Ray ray=acoustic::segment(l,s,bits,listenerDeck,sourceDeck);
    float direct = distance3(l, s, ray.h - ray.y);
    if (direct < .4f) {
        push(s, direct, 1, 17000);
        return res;
    }
    int walls=acoustic::structures(ray,bits);
    float lo, hi;
    float opening=1;
    for (int j = 0; j < int(doors.size()); j++) {
        if (gateContact(bits,j,doors[j],[&](const Block &leaf){
                return !inside(s,leaf) && !inside(l,leaf) && ray.intersectWorld(leaf,bits,lo,hi);
            })) {
            ++walls;
        } else if (bits.moving() && bits.remaining(j)) {
            // A direct ray can escape through the first centimetre of a
            // moving gate. Open the high frequencies with the leaves.
            const Block frame=doors[j].shape();
            if (!inside(s,frame) && !inside(l,frame) && ray.intersectWorld(frame,bits,lo,hi))
                opening*=bits.aperture(j);
        }
    }
    float gain = walls ? .33f / walls : .33f+.67f*std::sqrt(opening);
    float cutoff = walls ? std::max(240.f, 850.f / walls) : 850.f+16150.f*opening;
    float length = direct;
    // Approximate a single diffracted path over the dominant ridge. Only
    // blocked paths need these extra samples. Using the excess path length
    // keeps the loss reciprocal and gives a deeper shadow behind steep hills.
    const bool ridge = ray.terrainHit(bits) < 1;
    if (ridge) {
        const int steps = clamp(int(direct * .75f), 4, 32);
        for (int j = 1; j < steps; ++j) {
            float t = float(j) / steps;
            Vec p = ray.a + (ray.b - ray.a) * t;
            float height = elevation(p, bits);
            if (height > ray.y + (ray.h - ray.y) * t)
                length = std::max(length, distance3(ray.a,p,height-ray.y) + distance3(p,ray.b,ray.h-height));
        }
        float extra = length - direct;
        gain *= .68f / (1 + 1.65f * std::sqrt(extra));
        cutoff = std::min(cutoff, 330.f + 2400.f / (1 + 6 * extra));
    }
    push(s, length, gain, cutoff);
    if (!walls && !ridge) return res;
    int a=acoustic::roomAt(ray.a,bits),b=acoustic::roomAt(ray.b,bits);
    if (a == b)
        return res;
    float best = direct + 30, cost=best, through=1;
    Vec via{};
    bool found = false;
    const auto &map=acoustic::plan(bits);
    const bool forward=l.x==ray.a.x && l.z==ray.a.z;
    const float deckA=forward ? listenerDeck : sourceDeck, deckB=forward ? sourceDeck : listenerDeck;
    // Entrances are at ground level. Outside a room the path begins
    // or ends at the actor, with no extra leg down to an imaginary door.
    const float doorA=a<0 ? deckA : 0, doorB=b<0 ? deckB : 0;
    auto openings=[&](int zone){return zone<0 ? 1 : map.spaces[zone].count;};
    auto portal=[&](int zone,int i,Vec p) {
        return zone<0 ? acoustic::Portal{p,0,-1} : map.portals[map.spaces[zone].first+i];
    };
    for (int i = 0; i < openings(a); i++)
        for (int j = 0; j < openings(b); j++) {
            auto first=portal(a,i,ray.a),last=portal(b,j,ray.b);
            float fraction=first.opening(bits)*last.opening(bits);
            if(fraction<=0)continue;
            Vec start=first.at,end=last.at;
            auto leg = [&](Vec x, Vec y,float dx,float dy) {
                return distance3(x,y,(elevation(x,bits)+dx)-(elevation(y,bits)+dy));
            };
            // A reveal has depth. A tight turn around the outside jamb
            // leaves at the outer lip instead of clipping the wall halfway
            // through the doorway. Check both legs and the opening itself.
            Vec outerA=start+first.outward*.26f,outerB=end+last.outward*.26f;
            float route=leg(ray.a,start,deckA,doorA)+leg(start,outerA,doorA,doorA)+
                        leg(outerA,outerB,doorA,doorB)+leg(outerB,end,doorB,doorB)+leg(end,ray.b,doorB,deckB);
            // Prefer a wider indirect opening when it is only a little
            // farther away. Keep the delay tied to the actual route.
            const float score=route+7.f*(1.f-fraction);
            if (score<cost && (a<0 || acoustic::audible(ray.a,start,bits,deckA,doorA)) &&
                (b<0 || acoustic::audible(end,ray.b,bits,doorB,deckB)) &&
                (a<0 || acoustic::audible(start,outerA,bits)) &&
                (b<0 || acoustic::audible(outerB,end,bits)) &&
                acoustic::audible(outerA,outerB,bits,doorA,doorB)) {
                cost=score;
                through=fraction;
                best = route;
                via=(a<0 || (!forward && b>=0)) ? end : start;
                found = true;
            }
        }
    if (found)
        push(via, best, .8f*std::sqrt(through),
             std::max(850.f,through*std::max(1250.f,8700 / (1 + .25f * (best - direct)))));
    return res;
}
Paths gunshotPaths(Vec listener,float yaw,const Event &shot,WorldState bits) {
    const float metres=dist(listener,shot.pos), reach=reportReach(shot);
    if (metres>=reach) return {};
    Paths paths=acoustics(listener,yaw,shot.pos,bits);
    if (metres<=20) return paths;
    auto smooth=[](float x) {
        x=clamp(x,0.f,1.f);
        return x*x*(3-2*x);
    };
    // Beyond the neighbouring rooms the broad, low report can reach the
    // street over roofs. Blend it into the direct arrival only. Keep the
    // distinct path through an open door and its real travel time.
    if (!(shot.timbre&4)) {
        auto &p=paths.route[0];
        const float d=p.delay*343;
        const float direct=clamp(p.gain*(1+.13f*d),0.f,1.f);
        float exterior=1;
        if (acoustic::roomAt(listener,bits)>=0) exterior*=.46f;
        if (acoustic::roomAt(shot.pos,bits)>=0) exterior*=.46f;
        const float mix=smooth((metres-20)/44);
        const float carry=(direct+.58f*exterior*(1-direct))/(3.6f+.042f*(d-20));
        p.gain+=mix*std::max(0.f,carry-p.gain);
        p.cutoff+=mix*std::max(0.f,360.f+630.f*exterior-p.cutoff);
        p.delay+=.016f*mix*(1-direct);
    }
    const float fade=smooth((reach-metres)/(.28f*reach));
    for (int i=0;i<paths.count;++i) paths.route[i].gain*=fade;
    return paths;
}
namespace {
// Secondary gameplay cues are short enough to synthesize at startup.
// Their private seed is independent of the weather and the gameplay RNG.
struct Resonance {
    float gain, a, b, x1=0, x2=0, y1=0, y2=0;
    Resonance(float frequency, float quality) {
        const float w=2*pi*frequency/Mixer::hz, alpha=std::sin(w)/(2*quality);
        gain=alpha/(1+alpha);
        a=2*std::cos(w)/(1+alpha);
        b=(alpha-1)/(alpha+1);
    }
    float operator()(float input) {
        float y=gain*(input-x2)+a*y1+b*y2;
        x2=x1; x1=input; y2=y1; y1=y;
        return y;
    }
};
struct Cue {
    int ms;
    float rms;
};
constexpr Cue cues[] = {
    {394,.151f}, {682,.172f}, {636,.149f}, {582,.157f},   // Impact, door, stun, lure
    {1160,.146f}, {942,.161f}, {737,.161f}, {439,.159f},  // Fog, alarm, poison, alert
};
static_assert(int(Sound::HollowHit)+std::size(cues)==int(Sound::PlateHit));

void bakeCue(vector<float> &sample, Sound kind) {
    constexpr Cue portal[]={{692,.103f},{1120,.151f},{461,.136f},{255,.173f},{954,.162f}};
    static_assert(int(Sound::PortalCharge)+std::size(portal)==int(Sound::PortalJump)+1);
    const Cue cue=kind>=Sound::PortalCharge?portal[int(kind)-int(Sound::PortalCharge)]:
        cues[int(kind)-int(Sound::HollowHit)];
    sample.resize(cue.ms * (Mixer::hz/1000));
    uint32_t state=1471u+unsigned(kind)*1337u;
    Resonance throat(428,4.1f), teeth(1250,6.6f), steam(3160,1.6f), body(145,2.4f);
    double energy=0;
    float dc=0;
    const float tau=2*pi;
    auto ring=[&](float t,float frequency,float decay,float bend=0.f) {
        return t<=0 ? 0.f : std::sin(tau*(frequency+bend*t)*t)*std::exp(-decay*t);
    };
    for (size_t i=0; i<sample.size(); ++i) {
        state=1664525u*state+1013904223u;
        const float noise=float(state>>8)/8388608-1;
        const float t=float(i)/Mixer::hz, u=float(i)/float(sample.size());
        const float airy=steam(noise), rumble=body(noise);
        float v=0;
        switch (kind) {
        case Sound::HollowHit:
            v=ring(t,107,16,-127)+.59f*ring(t,351,38)+.39f*ring(t-.039f,1477,56)
              +(9*rumble+3*throat(noise)+airy)*std::exp(-16*t);
            break;
        case Sound::DoorBatter:
            v=ring(t,66,9)+.78f*ring(t,107,13)+.48f*ring(t,273,18)+5*throat(noise)*std::exp(-19*t);
            for (float at : {.048f,.112f,.158f})
                v+=.32f*ring(t-at,1845,51)+.3f*ring(t-at,612,34);
            break;
        case Sound::Dazed: {
            float wobble=std::sin(tau*8*t);
            float winding=tau*t*(427-282*t)+1.2f*wobble;
            v=(.49f*std::sin(winding)+.22f*std::sin(winding*1.414f)+teeth(noise))*
              (.57f+.38f*wobble)*std::exp(-2.6f*t)+.43f*ring(t,203,25);
            break;
        }
        case Sound::LurePing:
            // Two ceramic resonators, an octave echo and a sticking relay.
            v=.75f*ring(t,746,12)+.27f*ring(t,1514,18)+ring(t-.142f,993,10)
              +.25f*ring(t-.142f,2021,15)+.36f*ring(t-.322f,746,18)+.45f*ring(t,297,96);
            break;
        case Sound::FogHiss: {
            float jet=std::min(1.f,std::max(0.f,(t-.046f)*24))*(1-u*u);
            v=.51f*ring(t,1122,74)+.33f*ring(t-.031f,514,79)
              +jet*(.731f*airy+1.25f*teeth(noise)+1.89f*throat(noise)+1.51f*rumble);
            break;
        }
        case Sound::Alarm:
            for (float at : {0.f,.292f,.586f}) {
                float d=t-at;
                if (d>=0 && d<.241f) {
                    float a=tau*d*(at==.292f ? 538 : 403)+.76f*std::sin(17*d);
                    float horn=std::sin(a)+.42f*std::sin(3*a)+.18f*std::sin(5*a);
                    v=horn*std::min({1.f,d*42,(.241f-d)*32});
                }
            }
            break;
        case Sound::Poisoned: {
            const float breath=throat(noise);
            for (float at : {0.f,.224f}) {
                float d=t-at;
                if (d>=0) {
                    float gasp=std::sin(tau*d*(132-70*d)+.47f*std::sin(86*d));
                    v+=(gasp+7*rumble+4*breath+.61f*airy)*std::exp(-9*d)*std::min(1.f,67*d);
                }
            }
            break;
        }
        case Sound::Alert:
            for (float at : {0.f,.146f}) {
                float d=t-at;
                if (d>=0) {
                    float a=tau*d*((at>0 ? 268 : 149)+271*d)+.74f*std::sin(91*d);
                    v+=(std::sin(a)+.47f*std::sin(2.11f*a)+1.5f*rumble)*std::exp(-12*d);
                }
            }
            break;
        case Sound::PortalCharge: {
            const float ac=tau*t*(55+38*t);
            v=(std::sin(ac)+.42f*std::sin(ac*2.03f)+.31f*std::sin(ac*4.01f)+2.1f*rumble)
                *std::sin(pi*u)+.43f*ring(t,623,34)+.33f*ring(t-.041f,1856,31);
            break;
        }
        case Sound::PortalOpen:
            v=ring(t,110,3)+.62f*ring(t,166,3)+.51f*ring(t-.071f,330,4)+
              .48f*ring(t-.114f,659,3)+.44f*ring(t-.187f,989,4)+2*rumble*(1-u);
            break;
        case Sound::PortalFade:
            v=(.72f*std::sin(tau*t*(495-496*t))+2.f*teeth(noise)+5.f*rumble)*(1-u)
               +.29f*ring(t-.31f,96,26);
            break;
        case Sound::PortalArc:
            v=(.76f*airy+1.11f*teeth(noise)+.63f*std::sin(tau*t*109))*
               (.49f+.48f*std::sin(tau*t*48))*std::exp(-11*t)+.53f*ring(t,129,31);
            break;
        case Sound::PortalJump:
            v=(4*rumble+teeth(noise))*std::exp(-4*t)+ring(t,72,5,-29)+.57f*ring(t-.063f,330,4,62)
               +.29f*ring(t-.13f,659,3,122);
            break;
        default: break;
        }
        dc+=.0031f*(v-dc);
        float envelope=std::min({1.f,t*288,(1-u)*cue.ms*.054f});
        sample[i]=(v-dc)*envelope;
        energy+=sample[i]*sample[i];
    }
    // Match perceived level across very different crest factors, then
    // soften peaks before the normal room, distance and master gain stages.
    float gain=cue.rms*std::sqrt(float(sample.size()/std::max(energy,1.e-8)));
    for (float &v:sample) {
        float x=v*gain;
        v=x/std::sqrt(1+1.37f*x*x);
    }
}
Path presencePath(Path p) {
    // Keep the middle distance audible over the rain. Retain every wall,
    // terrain and portal loss, then taper the actual path length to silence.
    const float metres=p.delay*343;
    const float far=clamp((metres-27)/13,0.f,1.f);
    p.gain*=(1+.64f*std::min(1.f,metres/25))*(1-far*far*(3-2*far));
    return p;
}
} // namespace
Mixer::Mixer(const string &assets,bool extended) : originals(foley::prepare(assets)) {
    static_assert(hz==foley::rate && hz==impacts::rate);
    impacts::prepare();
    loadAmbience(assets);
    if(!assets.empty())stormAudio.load(assets+"weather.dca");
    (void)ReportLibrary::get();
    if (extended && !assets.empty()) cast=dialogue::readLibrary(assets+"cast.dcv");
    if (!cast) readLines(assets+"dialogue.dcv");
    if (!assets.empty()) readCommands(assets+"patrol.dcv");
    if (!assets.empty()) readTelephones(assets+"telephone.dcl");
    for (int k = 0; k < int(bank.size()); k++) {
        auto kind = k >= firstStep ? Sound::Step : Sound(k);
        if(kind==Sound::Foliage)continue;
        int patch=foley::program(kind,0,k>=firstStep ? Floor(k-firstStep) : Road);
        if(patch>=0) {
            // Retain stable references for auditioning the first take in the archive.
            bank[k]=originals->clips[patch][0];
            continue;
        }
        if (kind==Sound::PlateHit || kind==Sound::PlateBreak) {
            bank[k]=impacts::clip(kind==Sound::PlateHit?impacts::Kind::Plate:impacts::Kind::Break);
            continue;
        }
        if(kind==Sound::BagSweep || kind==Sound::BagSlam) {
            bank[k]=porterFoley(kind==Sound::BagSlam);
            continue;
        }
        if(kind==Sound::BagBreak) {
            bank[k]=bagEntrance();
            continue;
        }
        if (kind==Sound::Visitor) {
            bank[k]=visitorClip(Visitor::Operator,Call::Idle);
            continue;
        }
        if (kind==Sound::Dialogue || kind==Sound::Retch) continue;
        if ((kind>=Sound::HollowHit && kind<Sound::PlateHit) ||
            (kind>=Sound::PortalCharge && kind<=Sound::PortalJump)) {
            bakeCue(bank[k],kind);
            continue;
        }
        float duration = kind == Sound::Cry || kind == Sound::Note ? 1.f : .78f;
        auto &data = bank[k];
        data.resize(int(hz * duration));
        for (int i = 0; i < int(data.size()); i++) {
            float t = float(i) / hz, n = random(), v = 0;
            switch (kind) {
            case Sound::Answer: {
                // A three-part glottal chirp, deliberately distinct from a human sole.
                float a = 2 * pi * (182 * t - 71 * t * t) + 1.4f * std::sin(61 * t);
                v = (std::sin(a) + .39f * std::sin(2.04f * a) + .16f * std::sin(3.01f * a) + .09f * n) *
                    std::exp(-10 * t) * std::min(1.f, t * 150);
                break;
            }
            case Sound::Cry:
                v = std::sin(610 * t + 4 * std::sin(33 * t) + std::sin(938 * t)) * .64f *
                        std::pow(std::sin(pi * t), 2) +
                    n * .12f * std::exp(-t * 6);
                break;
            case Sound::Note:
                v = std::sin(1650 * t + std::sin(3270 * t) * .31f) * std::exp(-t * 3) *
                        std::min(1.f, t * 60) +
                    n * .085f * std::exp(-t * 5);
                break;
            default: break; // Dedicated procedural bank above.
            }
            data[i] = v * std::min(1.f, (duration - t) * 70);
        }
    }
    // Two uneven brass bells struck alternately by a motor. Bake the overlapping
    // partials once, without advancing the shared weather and footsteps RNG.
#ifdef DC_FULL_DISTRICTS
    // One shared mains transformer plus off-station snow for the whole
    // display wall. Integral cycles over two seconds, no sampled dialogue.
    valveBank.resize(2*hz);
    uint32_t snow=0x78b09702;
    float smooth=0;
    for(int i=0;i<int(valveBank.size());++i){
        snow=1664525u*snow+1013904223u;
        const float t=2*pi*i/hz;
        const float white=float(snow>>8)*(2.f/16777216.f)-1;
        smooth+=.18f*(white-smooth);
        const float ripple=.15f*std::sin(.5f*t);
        const float buzz=.28f*std::sin(100*t)+.15f*std::sin(200*t+ripple)+.08f*std::sin(251*t);
        const float hiss=smooth*(.68f+.22f*std::sin(1.5f*t)+.12f*std::sin(50*t));
        valveBank[i]=buzz+hiss+.036f*std::sin(3125*t+ripple);
    }
#endif
    phoneRing.resize(hz * 3 / 4);
    for (int hit = 0; hit < 15; ++hit) {
        int start = hit * 1371 + (hit % 2) * 59;
        float pitch = hit % 2 ? 982.f : 781.f;
        for (int i = start; i < int(phoneRing.size()); ++i) {
            float t = float(i - start) / hz, a = 2 * pi * pitch * t;
            float bell = (.41f * std::sin(a) + .18f * std::sin(a * 2.63f)) * std::exp(-23 * t);
            float strike = .26f * std::sin(a * 4.13f) * std::exp(-117 * t);
            phoneRing[i] += (bell + strike) * std::min(1.f, t * 2100);
        }
    }
    // The spring underneath the hook comes free in two steps. On return
    // the lower cup seats first, followed by the heavier shell and a rattle.
    uint32_t noiseState=0x3e84f1a7;
    for(int down=0;down<2;++down) {
        auto &clip=receiverClicks[down];
        clip.resize(hz*(down?25:18)/100);
        auto tap=[&](float at,float f,float damping,float level) {
            float smooth=0;
            int first=int(hz*at);
            for(int i=first;i<int(clip.size());++i) {
                noiseState=noiseState*1664525U+1013904223U;
                float r=(noiseState>>8)*(2.f/16777216)-1;
                smooth+=.25f*(r-smooth);
                float t=float(i-first)/hz,w=2*pi*f*t;
                float casing=(.51f*std::sin(w)+.26f*std::sin(1.71f*w)+.15f*std::sin(3.24f*w))*
                             std::exp(-damping*t);
                float snap=(.58f*(r-smooth)+1.35f*smooth)*std::exp(-t*(damping*3+90));
                clip[i]+=level*(casing+snap)*std::min(1.f,3500*t);
            }
        };
        if(down) {
            tap(0,334,56,.58f);tap(.023f,206,39,.81f);
            tap(.034f,1124,148,.32f);tap(.073f,510,94,.17f);
        } else {
            tap(0,424,76,.39f);tap(.019f,1210,93,.49f);
            tap(.046f,837,80,.47f);tap(.052f,1922,136,.21f);
        }
    }
    coatDrop.resize(hz / 5);
    for (int i = 0; i < int(coatDrop.size()); ++i) {
        float t = float(i) / hz;
        float plip = std::sin(2 * pi * (846 + 5700 * t) * t) * std::exp(-43 * t);
        float splash = .33f * std::sin(2 * pi * 3140 * t) * std::exp(-180 * t);
        coatDrop[i] = (plip + splash) * std::min(1.f, t * 900);
    }
#ifndef DC_WEB
    // At chat range even a detour of 30 m takes less than eight frames.
    for (auto &speaker : speech)
        for (auto &path : speaker)
            path.reserve(speechBacklog + 9*speechFrame);
#endif
}
void Mixer::Voice::aim(Path path) {
    toAlpha = 1 - std::exp(-2 * pi * path.cutoff / Mixer::hz);
    toL = volume * path.gain * std::sqrt(.5f - .43f * path.pan);
    toR = volume * path.gain * std::sqrt(.5f + .43f * path.pan);
    lag = int(27 * path.pan);
}
void Mixer::Voice::plant(Path path,float rise,const Actor &ear) {
    source=path.apparent;
    stepCutoff=path.unshaded;
    stepGain=path.gain;
    stepRise=rise;
    faceStep(ear);
}
void Mixer::Voice::faceStep(const Actor &ear) {
    const Vec d=source-ear.pos, side=right(ear.yaw);
    // A source almost overhead should not jump between ears as it crosses
    // the listener. Keep both interaural cues on the same 3-D projection.
    const float length=std::max(.1f,std::sqrt(d.x*d.x+d.z*d.z+stepRise*stepRise));
    const float pan=clamp((d.x*side.x+d.z*side.z)/length,-1.f,1.f);
    const float rear=clamp((d.z*side.x-d.x*side.z)*3/length,0.f,1.f);
    const float low=std::min(stepCutoff,reflection?3080.f:5400.f);
    aim({pan,stepGain,stepCutoff+(low-stepCutoff)*rear,0});
    // There is no audible previous position until the wavefront arrives.
    if(cursor<=0) {
        l=toL; r=toR; alpha=toAlpha; earDelay=float(lag);
    }
}
Mixer::Voice *Mixer::play(const vector<float> &data, Path path, float volume, float speed, int owner,
                 int route, Vec source, bool presence, bool reflection,const Event *spoken,int rail) {
    float level = volume * path.gain;
    if (level < .002f)
        return nullptr;
    bool prop = &data == &phoneRing || &data == &coatDrop || &data == &valveBank;
    auto it = std::find_if(voices.begin(), voices.end(), [](auto &v) { return !v.data; });
    if (it == voices.end()) {
        if (prop || reflection) return nullptr; // Decorative cues must never displace a gameplay sound.
        // Prefer dropping a distant incidental sound over an imminent attack.
        // A very faint warning still cannot steal a nearby voice.
        auto score = [](const Voice &v) { return (v.l+v.r) * (v.route>=0 && !v.presence ? 2.6f : 1.f); };
        it = std::min_element(voices.begin(), voices.end(),
                              [&](auto &a, auto &b) { return score(a) < score(b); });
        if (score(*it) > level * (route>=0 && !presence ? 3.6f : 1.4f))
            return nullptr;
    }
    Voice &v = *it;
    v = {};
    v.data = &data;
    v.cursor = -path.delay * hz;
    v.rail = rail;
    v.initialDelay=path.delay;
    v.call=route>=0?currentCall:0;
    v.rate = speed;
    v.volume = volume;
    v.route = route;
    v.source = source;
    v.aim(path);
    v.alpha = v.toAlpha;
    v.l = v.toL;
    v.r = v.toR;
    v.earDelay = float(v.lag);
    v.reflection=reflection;
    v.send = reflection ? 0 : insideRoom ? .24f : .055f;
    // The lining deadens the reflections, keeping a nearby strike localised.
    if (&data == &bank[int(Sound::PlateHit)] || &data == &bank[int(Sound::PlateBreak)]) v.send *= .5f;
    else for (int i=1;i<impacts::takes;i++)
        if (&data==&impacts::clip(impacts::Kind::Plate,i) || &data==&impacts::clip(impacts::Kind::Break,i))
            v.send*=.5f;
    // Continuous calls would otherwise build up a diffuse tail that masks
    // their direction and the shorter attack warning.
    v.presence=presence;
    if (presence) v.send *= .46f;
    v.owner = owner;
    if(spoken) {
        v.performer=spoken->who;
        v.vocal.cover=Cover(spoken->mass);
        v.reach=dialogue::reach(*spoken);
        if (spoken->recording && cast) {
            v.held=prepare(spoken->recording);
            v.farewell=cast->find(spoken->recording)->cue==dialogue::Cue::Last;
        }
        if (spoken->swallowed) v.mouth=(route<0 && !reflection) ? 2 : 1;
    }
    v.background=prop || &data==&bank[int(Sound::Thunder)];
    for (const auto &clip:originals->clips[foley::stormCloud]) v.background|=(&clip==&data);
    return &v;
}
const vector<float> &Mixer::sampleFor(const Event &e) const {
    if(e.kind==Sound::Foliage)return leafSound::valid(e)?leaves[e.tone*leafSound::takes+e.take]:bank[int(e.kind)];
    if(e.kind==Sound::Retch)return retch::valid(e)?retches[retch::clip(e)]:bank[int(Sound::Retch)];
    if(e.kind==Sound::Clink && (e.tone==2 || e.tone==3))return receiverClicks[e.tone-2];
    if(e.kind==Sound::Visitor)return visitorClip(Visitor(e.tone),Call(e.take),e.mass==1);
    if(e.kind==Sound::Dialogue && dialogue::valid(e) && !e.bearing)
        return lines[dialogue::slots*e.take+e.tone];
    if ((e.kind==Sound::PlateHit || e.kind==Sound::PlateBreak) && e.take)
        return impacts::clip(e.kind==Sound::PlateHit ? impacts::Kind::Plate : impacts::Kind::Break,e.take);
    int base=e.kind==Sound::Step ? firstStep+int(e.floor) : int(e.kind);
    int patch=foley::program(e.kind,e.tone,e.floor);
    if (patch<0 || (!e.take && !e.tone && e.kind!=Sound::Casing)) return bank.at(base);
    return originals->clips[patch][e.take % foley::takes];
}
void Mixer::spent(const Event &e,const Actor &ear,WorldState bits,int time) {
    // One contact per actual ejection. The renderer follows this same
    // trajectory. Reflections and a second case may never steal a warning.
    if(dist(e.pos,ear.pos)>13) return;
    for(int i=0;i<(e.kind==Sound::Mag ? 2:1);i++) {
        const SpentCase h=shellContact(e,bits,time,i);
        if(h.frame==None)break;
        auto routes=acoustics(ear.pos,ear.yaw,h.contact,bits);
        if(!routes.count)continue;
        auto path=routes.route[0];
        if(routes.count>1 && routes.route[1].gain>path.gain)path=routes.route[1];
        float d=path.delay*343;
        if(d>=11)continue;
        path.delay+=h.delay();
        // A low strike is quieter on a crawling shooter's side. Plastic
        // shotshell hulls have a lower, shorter clatter than metal empties.
        float level=.37f*(1-d/11.f)*(e.kind==Sound::Pulse && e.mass==2?.71f:1.f);
        if(isShotgun(h.frame)) path.cutoff=std::min(3170.f,path.cutoff);
        const auto &clip=originals->clips[foley::casing+int(h.floor)][(e.take+i)%foley::takes];
        play(clip,path,level,isShotgun(h.frame)?.79f:1.f,-1,-1,h.contact,false,true);
    }
}
void Mixer::chime(bool confirm) {
    // Menu navigation has its own sequence. The complete confirmation
    // chord stays identical, including the click under the note.
    const float rate=confirm ? 1.f : pitch::rate(pitch::draw(++clicks),pitch::click);
    play(bank[int(Sound::Clink)],{0,1,3000,0},.105f,1.6f*rate);
    if(confirm)play(bank[int(Sound::Note)],{.15f,1,1900,.032f},.077f,1.5f);
}
void Mixer::sound(Event e, const Actor &ear, int id, WorldState bits,int time) {
    if (e.kind > Sound::LastSound || e.floor > Timber || !std::isfinite(e.pos.x+e.pos.z+e.volume) || e.volume<=0)
        return;
    if(e.kind==Sound::Dialogue) {line(e,ear,id,bits);return;}
    if(e.kind==Sound::Thunder && stormAudio.ready() && !originals->thunderOverride[e.take%foley::takes]){
        stormAudio.strike(e,ear);
        return;
    }
    const bool retching=e.kind==Sound::Retch;
    if(retching && !retch::valid(e))return;
    const bool brushing=e.kind==Sound::Foliage;
    if(brushing && !leafSound::valid(e))return;
    const bool special=e.kind==Sound::Visitor;
    const bool warning = (e.kind>=Sound::RushTell && e.kind<=Sound::BileTell) ||
                         (special && (e.take==int(Call::Wind) || e.take==int(Call::Alert)));
    const bool presence = (e.kind>=Sound::BreathRasp && e.kind<=Sound::BreathCanker) ||
                          (special && e.take<=int(Call::Search));
    const bool plate = e.kind==Sound::PlateHit || e.kind==Sound::PlateBreak;
    if (warning || presence || e.kind==Sound::Choir) ++currentCall;
    const bool gearCue=e.kind==Sound::Mag || e.kind==Sound::Handling;
    const bool rustle=gearCue || e.kind==Sound::Zip || e.kind==Sound::Casing;
    const bool melee=e.kind==Sound::Swipe || e.kind==Sound::Contact;
    const float reach = brushing ? leafSound::reach(e) : retching ? retch::reach(e.tone) : rustle ? (e.kind==Sound::Zip?15.f:12.f) :
        special && e.take==int(Call::Foot)?18.f:e.kind==Sound::Swipe ? 5.f : e.kind==Sound::Contact ?
        (e.tone==uint8_t(ContactSound::Metal)?14.f:10.f) : e.kind==Sound::Hurt ? (e.tone?10.f:6.f) : e.kind==Sound::Pulse ? reportReach(e) : presence ? 40.f : e.kind==Sound::PlateHit ? 12.f : e.kind==Sound::PlateBreak ? 16.f : 65.f;
    // A thrown lure, aerosol or alarm stays where it was deployed, even
    // for its owner. A plate on the listener stays centred through prediction.
    const bool personal = e.who == id && (e.kind < Sound::RushTell || e.kind == Sound::Poisoned || e.kind==Sound::Hurt || plate || gearCue || e.kind==Sound::Swipe ||
        brushing || (retching && !retch::wet(e.tone)));
    if (e.kind != Sound::Thunder && !personal && dist(ear.pos, e.pos)>reach)
        return;
    int rail=-1;
    if (e.kind==Sound::Door) {
        constexpr int stop=WorldState::travel*(hz/60);
        rail=std::min(stop,int(e.tone)*(hz/60));
        // Cancel an obsolete end stop on this gate only. Finished catches
        // can ring out under a new run. A partial run skips the old latch.
        for (auto &v:voices) {
            if (!v.data || v.rail<0 || v.fade || v.cursor+v.rail>=stop || dist(v.source,e.pos)>.05f)
                continue;
            if (v.cursor<0) v.data=nullptr;
            else v.fade=1440;
        }
    }
    const bool step=e.kind==Sound::Step, remoteStep=(step || brushing) && !personal;
    // The host uses the original terrain for hearing and water hazards.
    // Resolve the audible finish on this private copy of the event.
    if(step)e.floor=acoustic::stepFloor(e.pos,bits,e.floor,e.stepDeck());
    const bool useDeck=remoteStep || (retching && !personal);
    const float earDeck=useDeck ? ear.deck : 0, sourceDeck=useDeck ? e.stepDeck() : 0;
    auto routes = e.kind==Sound::Pulse && !personal ? gunshotPaths(ear.pos,ear.yaw,e,bits) :
        acoustics(ear.pos, ear.yaw, personal || e.kind==Sound::Thunder ? ear.pos : e.pos, bits,earDeck,sourceDeck);
    if (e.kind == Sound::Thunder) {
        routes.count = 1;
        auto delta=e.pos-ear.pos;
        float pan=.64f*std::sin(std::atan2(delta.x,-delta.z)-ear.yaw);
        float distance=delta.len();
        float far=storm::ease(350,810,distance);
        routes.route[0]={pan,(insideRoom?.65f:1.f)*(1-.31f*far),
                         (insideRoom?650.f:4200.f)*(1-.76f*far),distance/343};
    }
    constexpr float levels[] = {.82f, .84f, .38f, 1.49f, 1.3f, 1.03f, 1.02f, .29f, .57f, .86f, .65f, .87f,
                                .94f, .91f, .85f, .94f, .86f, .92f, .69f, .72f, .67f, .73f, .57f, .72f,
                                .94f, .9f, 1.04f, .99f, .97f, 1.08f, 1.f, 1.16f, .76f, 1.28f, 1.08f, 1.12f, .96f, 1.33f, .79f, .94f, .87f, .48f, .39f,
                                .74f,.93f,.78f,.88f,.99f,1.16f,.56f};
    static_assert(std::size(levels) == firstStep);
    reverb.select(ear.pos,bits);
    int k=int(e.kind);
    const auto &sample=sampleFor(e);
    const auto stops=ShotStops::forEvent(e,*originals);
    if(sample.empty())return;
    // Never pitch-shift an attack warning. Its envelope ends on the release tick.
    float speed = brushing || retching || warning || plate || presence || e.kind == Sound::Door || e.kind == Sound::LurePing || e.kind == Sound::Alarm
                  ? 1.f : 1 + random() * .082f;
    if (e.kind==Sound::Door && e.mass==44) speed=31.f/44; // lift shutter vs street rail
    if (special && e.take==int(Call::Wind) && e.mass) speed=profile(Visitor(e.tone%visitorCount)).wind/float(e.mass);
    if (e.kind==Sound::Step)
        speed=(1.f-.051f*clamp((e.mass-8)/26.f,0.f,1.f))*pitch::rate(e.pitchDraw,pitch::boot);
    else if(gearCue) {
        const unsigned index=e.kind==Sound::Mag ? e.tone : e.tone/int(Handle::Count);
        const auto frame=index<frameCount ? frames[index] : None;
        const int cents=isSidearm(frame) ? pitch::pistol : (frame==Vesper || frame==Shrike) ? pitch::automatic : 0;
        speed=pitch::rate(e.pitchDraw,cents);
    }
    else if(brushing)speed=leafSound::rate[e.mass]*pitch::rate(e.pitchDraw,81);
    else if(retching)speed=retch::rate(e);
    else if(melee || e.kind>=Sound::BagBreak || e.kind==Sound::Pulse || e.kind==Sound::Scrape || e.kind==Sound::Thunder || e.kind==Sound::Undertide) speed=1.f;
    if (e.kind==Sound::Choir) {
        // Melody indices are chosen by the host. Preserve timing and pitch
        // across every listener, including during a rapid turn or a rush.
        constexpr float pitches[]{.976f,1.13f,.89f,1.06f,1.4f,1.25f,.82f,1.019f,
                                  1.12f,1.24f,.96f,.94f,1.069f,1.22f,.91f,1.f};
        speed=pitches[e.mass%std::size(pitches)];
    }
    if (e.kind == Sound::Note) {
        constexpr float notes[] = {1, 1.19f, .75f, .71f};
        speed = notes[e.mass % 4];
    }
    for (int i = 0; i < routes.count; i++) {
        auto path = presence ? presencePath(routes.route[i]) : routes.route[i];
        if ((plate || e.kind==Sound::Hurt || melee || rustle || retching || brushing) && !personal) {
            // Include the extra distance around a doorway in the falloff.
            float d=path.delay*343/reach;
            if (d>=1) continue;
            path.gain*=.74f*(1-d*d);
        }
        if (e.kind == Sound::Undertide)
            path.cutoff = std::min(path.cutoff,e.tone ? 4210.f : 1110.f);
        if (e.kind==Sound::Breath) path.cutoff=std::min(path.cutoff,3640.f);
        if (personal && e.kind==Sound::Step && e.tone!=4) path.pan=(e.take&1) ? .079f : -.079f;
        if(brushing) {
            // Leave the last voices free for warnings and primary contacts.
            if(std::count_if(voices.begin(),voices.end(),[](const auto &v){return !v.data;})<4)break;
            if(personal)path.pan=(e.take&1) ? .14f : -.14f;
        }
        float gain=levels[k]*e.volume;
        if (e.kind==Sound::Pulse) {
            float metres=path.delay*343;
            path.cutoff=std::min(path.cutoff,18000/(1+.043f*metres));
            if(personal && (e.timbre&4))gain=levels[k]*std::sqrt(e.volume);
        } else if(personal && gearCue) {
            path.pan=e.kind==Sound::Mag?-.19f:.057f;
        }
        auto *voice=play(sample,path,gain,speed,-1,warning||presence||e.kind==Sound::Choir?i:-1,e.pos,presence,false,nullptr,rail);
        if(voice && retching) {
            voice->vocal.cover=Cover(e.mass);
            if(voice->vocal.cover!=Cover::Helmet)voice->sealStart=uint8_t(retch::breathStart(e.tone));
        }
        // For a diffracted step the audible origin is the opening, even
        // after the walker moves away. Never steer it to the new actor pose.
        const float rise=remoteStep ? elevation(path.apparent,bits)+(i==0?sourceDeck:0)-ear.floor(bits) : 0;
        if(voice && remoteStep)voice->plant(path,rise,ear);
        if (voice && e.kind==Sound::Pulse) {
            voice->shot.set(e,path.delay*343,i==0,stops);
            // Three guards can fire over one order. Track the strongest
            // nearby report without adding up their levels or muting a gun
            // when a player holds push-to-talk.
            if (i==0 && e.who>=0 && !personal && !(e.timbre&4) && path.cutoff>4000) {
                const float level=clamp((path.gain-.33f)*2.5f*e.volume*effects,0.f,1.f);
                if (level>0 && level>=nearbyShot.strength()) nearbyShot={hz*2/5,level};
            }
            // A guard often fires halfway through a one-word warning. Give
            // the consonants space in that shooter's direct muzzle crack.
            // Keep the low report, other shooters and reflected paths intact.
            if (i==0 && e.who>=clients && !personal && !(e.timbre&4) && path.cutoff>4000.f) {
                for (const auto &v:voices) {
                    if (!v.data || v.performer!=e.who || v.route!=0 || v.reflection || v.fade || v.toAlpha<.4f) continue;
                    const float power=v.toL*v.toL+v.toR*v.toR;
                    voice->shot.stress-=.72f*clamp((power-.09f)*1.15f,0.f,1.f);
                    break;
                }
            }
            if(voice->shot.drive && e.who>=0) {
                // At the next arrival, release just this shooter's previous
                // drive. Preserve room returns and overlapping distant shots.
                for(auto &old:voices) {
                    if(&old==voice || !old.data || old.shot.shooter!=e.who)continue;
                    int next=std::max(0,int(old.cursor-voice->cursor));
                    old.shot.cut=std::min(old.shot.cut,next);
                }
            }
            voice->source=path.apparent;
        }
        if (voice && e.kind==Sound::Choir) voice->chorister=true;
        // A buckle only uses a spare voice. It cannot evict another contact.
        if (voice && step && e.mass > 8 &&
            std::any_of(voices.begin(),voices.end(),[](const Voice &v){return !v.data;})) {
            path.delay+=.043f+.009f*(e.take%4);
            Event sway=e;sway.kind=Sound::Clink;sway.tone=0;
            // The new boot already carries cloth. Keep a heavy pack's
            // buckle behind the surface and out of a creeping toe plant.
            constexpr float rattle[]={.095f,.047f,.127f,.032f,.158f};
            float level=rattle[std::min(4,int(e.tone))]*e.volume*std::min(1.f,(e.mass-8)/18.f);
            auto *kit=play(sampleFor(sway),path,level,speed);
            if(kit && remoteStep)kit->plant(path,rise,ear);
        }
    }
    if(e.kind==Sound::Pulse || e.kind==Sound::Mag)spent(e,ear,bits,time);
    // A ground-floor image source must not bypass a slab between floors.
    if(e.kind==Sound::Pulse || (step && std::abs(earDeck-sourceDeck)<1.5f) || e.kind==Sound::Scrape || melee) {
        auto early=earlyReturns(ear.pos,ear.yaw,personal?ear.pos:e.pos,bits,e.kind,step?ear.deck:0);
        float volume=levels[k]*e.volume*(e.kind==Sound::Pulse ? 1.f : .49f);
        for(int i=0;i<early.count;i++) {
            const auto &r=early.echo[i];
            // Faint room reflections should disappear with the swing.
            float gain=r.gain;
            if(melee) {
                float d=r.delay*343.f/reach;
                if(d>=1)continue;
                gain*=1-d*d;
            }
            Path reflected{r.pan,gain,r.cutoff,r.delay,r.point,r.unshaded};
            auto *returning=play(sample,reflected,volume,speed,-1,-1,r.point,false,true);
            if(returning && remoteStep)returning->plant(reflected,0,ear);
            if(returning && e.kind==Sound::Pulse)returning->shot.set(e,r.delay*343,false,stops);
        }
    }
}
void Mixer::districtSounds(const Actor &ear, int time, WorldState bits,const Exchange &board) {
    if (bits.district != lastDistrict || time < lastDistrictTick - 60) {
        for (auto &v : voices)
            if (v.data == &phoneRing || v.data == &coatDrop || v.data == &valveBank || v.receiver>=0) v = {};
        listening.fill(-1);
        lastDistrict = bits.district;
        lastDistrictTick = time - 1;
    }
    // Tick crossings support low frame rates and repeated snapshots. Drop stale
    // events on a large jump instead of playing them all at once.
    if (time <= lastDistrictTick) return;
    int span = std::min(8, time - lastDistrictTick);
    lastDistrictTick = time;
    auto crossed = [&](int period, int offset) {
        return time >= offset && (time - offset) % period < span;
    };
    auto emit = [&](Vec at, const vector<float> &sample, float radius, float level, float pitch) {
        float d = dist(ear.pos, at) / radius;
        if (d >= 1) return;
        auto paths = acoustics(ear.pos, ear.yaw, at, bits);
        for (int i = 0; i < paths.count; ++i)
            play(sample, paths.route[i], level * (1 - d * d), pitch,-1,-1,at);
    };
#ifdef DC_FULL_DISTRICTS
    // The same occlusion, pan and route changes as a nearby actor. The
    // sound stays on the weather bus and must never steal a combat voice.
    for(const auto &rack:trial::layout(bits.district).receivers){
        const Vec source=rack.pos;
        constexpr float radius=13.f;
        const float distance=dist(source,ear.pos);
        bool active=false;
        for(auto &v:voices)if(v.data==&valveBank && dist(v.source,source)<.01f){
            if(distance>radius+.5f)v={};
            else active=true;
        }
        if(active||distance>=radius)continue;
        auto paths=acoustics(ear.pos,ear.yaw,source,bits);
        ++currentCall;
        for(int i=0;i<paths.count;i++){
            Path path=paths.route[i];
            const float f=path.delay*343.f/radius;
            if(f>=1)continue;
            path.gain*=1-f*f;
            if(auto v=play(valveBank,path,.084f,1,-1,i,source)){
                v->l=v->r=0;
                v->reach=radius;
                v->cursor+=float((time%120)*(hz/60));
            }
        }
    }
#endif
    for(int k=0;k<telephoneCount(bits);k++) {
        if(!board.ringing(k,time,bits))continue;
        const auto &t=exchanges[bits.district][k];
        const int back=board.returnAt;
        const bool ringing=k==board.callback ?
            (crossed(431,back) || crossed(431,back+46) || crossed(431,back+92)) :
            (crossed(t.period,t.first) || crossed(t.period,t.second));
        if(ringing)emit(t.pos,phoneRing,k==2 ? 19.f : 29.f,.34f-.03f*k,1.f-.066f*k);
    }
    if (bits.district==1 && ferryHasDrips) {
        for (int i = 0; i < int(std::size(ferryDrops)); ++i)
            if (crossed(ferryPeriod[i], ferryImpact[i]))
                emit(ferryDrops[i], coatDrop, 12, .13f, .84f + .18f * i);
    }
}
void Mixer::breathing(const Actor &ear,const Player &p,int time,int id) {
    // One performance per breath. The first two takes are short pants,
    // then a steadier breath and one longer, quieter release on recovery.
    static_assert(foley::takes==4);
    const auto &takes=originals->clips[foley::fatigue];
    if(time<breath.last || id!=breath.listener || ear.hp<=0 || ear.heave) {
        if(breath.take>=0)for(auto &v:voices)
            if(v.data==&takes[breath.take] && !v.fade)v.fade=1440;
        breath={};
        breath.listener=id;
        if(ear.hp<=0 || ear.heave)return;
    }
    if(p.stam>=45)breath.take=-1;
    const bool recovering=p.stam>=28;
    if(time<breath.next || (recovering && (breath.take<0 || breath.take==3)))return;
    // A render hitch can advance the raid clock ahead of audio playback.
    // Never stack two inhalations or evict a warning to catch up.
    int spare=0;
    for(const auto &v:voices) {
        if(!v.data)++spare;
        else if(breath.take>=0 && v.data==&takes[breath.take])return;
    }
    if(spare<4)return;
    const float effort=clamp((28.f-p.stam)/25.f,0.f,1.f);
    int take=breath.take==0 ? 1 : 0;
    if(recovering)take=3;
    else if(effort<.52f && breath.take!=2)take=2;
    const float speed=pitch::rate(pitch::draw(time),24);
    // The listener hears their own airflow inside the seal. Giving it
    // the room return makes it sound like a second actor in the space.
    auto *v=play(takes[take],{0,1,12500,0},recovering?.205f:.315f+.206f*effort,speed);
    if(!v)return;
    v->send=0;
    v->vocal.cover=dialogue::voiceCover(ear,p.gear.wear(Head));
    const int duration=int(std::ceil(takes[take].size()*60.f/(hz*speed)));
    breath={id,time,time+duration+int(11-8*effort),take};
}
void Mixer::ambience(const Actor &ear, const Player &p, int time, int id, WorldState bits,const Exchange &board,const Game *game) {
#ifndef DC_FULL_DISTRICTS
    const auto &rooms = world(bits).rooms;
#endif
    const int room=acoustic::roomAt(ear.pos,bits);
    insideRoom = room>=0;
    reverb.select(ear.pos,bits);
    underCover = underCanopy(ear.pos, bits);
    // Resolve direction and occlusion on the game thread at most 30 Hz.
    // Keep the original propagation delay, so a turn cannot retrigger a cry.
    if (time < lastWarningTick || time-lastWarningTick >= 2) {
        lastWarningTick = time;
        for (auto &v : voices) {
            if (!v.data || (v.route<0 && !v.shot.field && !v.stepCutoff)) continue;
            if ((lastDistrict>=0 && lastDistrict!=bits.district) || time<lastDistrictTick-60) {
                v={};
                continue;
            }
            if (v.stepCutoff) {
                v.faceStep(ear);
                continue;
            }
            if (v.shot.field) {
                // A distant shot may spend a second in flight. Turn the
                // stereo image with the ear until it arrives. No new rays.
                if (v.cursor<0 && v.initialDelay>.10f && !v.reflection) {
                    const Vec delta=v.source-ear.pos;
                    const float pan=std::sin(std::atan2(delta.x,-delta.z)-ear.yaw);
                    const float level=std::hypot(v.l,v.r);
                    v.l=level*std::sqrt(.5f-.43f*pan);
                    v.r=level*std::sqrt(.5f+.43f*pan);
                    v.earDelay=float(int(27*pan));
                }
                continue;
            }
            auto paths = acoustics(ear.pos,ear.yaw,v.source,bits);
            if(v.reach>0)for(int i=0;i<paths.count;i++) {
                const float d=paths.route[i].delay*343.f/v.reach;
                paths.route[i].gain*=std::max(0.f,1-d*d);
            }
            if (v.route<paths.count) {
                auto path=paths.route[v.route];
                v.aim(v.presence ? presencePath(path) : path);
            } else v.toL=v.toR=0;
            // A call that began behind a closed door may acquire a second
            // path when it opens. Join at the corresponding sample of the
            // original utterance, with a short fade, never at its attack.
            if (v.route!=0 || paths.count<2) continue;
            auto paired=[&](const Voice &s){return s.data && s.route==1 && s.call==v.call;};
            if (std::any_of(voices.begin(),voices.end(),paired)) continue;
            auto free=std::find_if(voices.begin(),voices.end(),[](const Voice &s){return !s.data;});
            if (free==voices.end()) continue;
            auto path=v.presence?presencePath(paths.route[1]):paths.route[1];
            if(v.volume*path.gain<.002f) continue;
            *free=v;
            free->route=1;
            free->aim(path);
            free->initialDelay=path.delay;
            free->cursor=v.cursor+(v.initialDelay-path.delay)*hz*(v.cursor<0?1.f:v.rate);
            free->l=free->r=free->shadow=free->lp=0;
            free->history.fill(0);
            free->earDelay=float(free->lag);
            free->alpha=free->toAlpha;
        }
    }
    const auto air=storm::sample(bits,time,ear.pos);
    stormAudio.listen(ear,time,bits,air,room);
    targetGust=air.gust;
    targetRain=air.rain;
    const Vec side=right(ear.yaw);
    targetCrosswind=-(air.wind.x*side.x+air.wind.z*side.z)*air.gust;
    targetAurora=air.aurora;
#ifdef DC_FULL_DISTRICTS
    targetHum = 0;
    localSounds(ear,time,bits,game);
#else
    (void)game;
    targetHum =
        .032f / (1.f + .09f * dist(ear.pos, rooms[1])) + .026f / (1.f + .14f * dist(ear.pos, rooms[6]));
    if (!bits.district) {
        // A transformer vibrates behind the till. Its buzz spills through
        // the open shop and fades before it can mask the nearby lanes.
        float d = dist(ear.pos, Vec{19.19f, -33.05f});
        if (d < 15)
            targetHum += .019f * (1 - d / 15) * (insideRoom ? 1.f : .48f);
    }
#endif
    districtSounds(ear, time, bits,board);
    handsets(ear,time,id,bits,board);
#ifndef DC_FULL_DISTRICTS
    int beat = time / 38;
    if (beat != lastBeat) {
        lastBeat = beat;
        if (beat % 15 < 4 && dist(ear.pos, rooms[0]) < 37)
            sound({{rooms[0].x + 5, rooms[0].z}, 1, Sound::Note, -1, Metal, uint8_t(beat % 15), 0}, ear, id, bits);
    }
#endif
    breathing(ear,p,time,id);
}
void Mixer::talk(int id,Vec pos,const Actor &ear,WorldState bits,const float *pcm,Cover cover,uint32_t pollMs) {
    if (id<0 || id>=clients || !pcm) return;
    ++nextSpeech[id];
    auto &speaker=speech[id];
    // Measure time queued at the source, before propagation. The two arrivals
    // must stay separated even when one render frame delivers several packets.
    int ahead=-1;
    array<Voice*,2> playing{};
    for (auto &v:voices) {
        if (!v.data || v.owner!=id) continue;
        const int path=v.data==&speaker[0] ? 0 : 1;
        playing[path]=&v;
        ahead=std::max(ahead,int(v.data->size())-int(std::lround(v.cursor+v.initialDelay*hz)));
    }
    // Leave one network poll and one frame of look-ahead for Opus repair.
    // Bound the queue even when gameplay stalls.
    if (ahead>speechBacklog) return;
    if (ahead<0) ahead=(hz/1000)*(20+clamp(int(std::min(pollMs,55u)),20,55));
    array<float,speechFrame> samples;
    auto &filter=microphone[id];
    filter.cover=cover;
    for (int n=0;n<speechFrame;++n) samples[n]=filter.filter(pcm[n]);
    const auto routes=acoustics(ear.pos,ear.yaw,pos,bits);
    for (int i=0;i<routes.count;++i) {
        auto &data=speaker[i];
        const auto path=routes.route[i];
        auto *v=playing[i];
        if (!v || v->data!=&data) {
            data.clear();
            v=play(data,path,1.52f,1,id);
            if (!v) continue;
            v->cursor=std::round(v->cursor)-ahead;
        } else {
            // Retain the ear delay, filter history and unread samples. Compact
            // on the game thread only when the reserved space is exhausted.
            if (data.size()+speechFrame>data.capacity()) {
                const int read=clamp(int(v->cursor),0,int(data.size()));
                data.erase(data.begin(),data.begin()+read);
                v->cursor-=read;
            }
            v->aim(path);
            v->send=insideRoom ? .24f : .055f;
        }
        data.insert(data.end(),samples.begin(),samples.end());
    }
}
void Mixer::mix(float *dst, int frames) {
    // Callback owns all cursors. No disk work, allocations or spatial queries here.
    const array<float,RoomTail::Buses> volume={effects,environment,chat};
    // Most blocks have only a few voices. Walk the occupied slots once
    // per callback instead of testing all 48 for each output sample.
    array<Voice*,std::tuple_size_v<decltype(voices)>+std::tuple_size_v<decltype(local)>> active;
    int count=0;
    for (auto &v:voices) if (v.data) active[count++]=&v;
    for (auto &v:local) if (v.data) active[count++]=&v;
    for (int i = 0; i < frames; i++) {
        float l=0, r=0, foreground=0;
        array<float,RoomTail::Buses> send{};
        for (int j=0;j<count;j++) {
            auto &v=*active[j];
            if (!v.data) continue;
            if (v.cursor < 0) {
                v.cursor++;
                continue;
            }
            if((v.data==&valveBank || v.looping) && v.cursor>=float(v.data->size()))
                v.cursor-=float(v.data->size());
            const int base=int(v.cursor), n=base+std::max(0,v.rail);
            if (n >= int(v.data->size()) ||
                (v.rail>=0 && v.fade && n>=WorldState::travel*(hz/60))) {
                v.data = nullptr;
                continue;
            }
            if (v.route>=0 || v.texture || v.stepCutoff || v.owner>=0) {
                float follow=v.looping?.00051f:.005f;
                v.l += follow * (v.toL-v.l);
                v.r += follow * (v.toR-v.r);
                if (v.looping && v.toL+v.toR==0 && v.l+v.r<.00012f) {
                    v.data=nullptr;
                    continue;
                }
                v.alpha += .005f * (v.toAlpha-v.alpha);
                v.earDelay += .005f * (v.lag-v.earDelay);
            }
            float x=(*v.data)[n];
            if(n+1<int(v.data->size())) x+=((*v.data)[n+1]-x)*(v.cursor-base);
            else if(v.looping)x+=((*v.data)[0]-x)*(v.cursor-base);
            if (v.shot.field)x=v.shot.sample(x,n,v.cursor-base);
            if (v.rail>0 && base<192) x*=base/192.f;
            if(v.performer!=-1) {
                x=v.vocal.performance(x);
                if (v.mouth) {
                    // A short overlap at closure and release prevents the
                    // resonant throat from switching abruptly to dry sound.
                    const float age=v.cursor*(60.f/dialogue::rate);
                    const float seal=(.44f+.56f*Haunting::curve(age/Haunting::draw))*
                                      (v.farewell?1.f:1-Haunting::curve((age-Haunting::spit)/13.f));
                    const bool inside=v.mouth==2;
                    v.damped+=(inside?.237f:.093f)*(x-v.damped);
                    v.cavity+=(inside?.156f:.081f)*(v.damped-v.cavity);
                    v.throat+=.029f*(v.cavity-v.throat);
                    const float muffled=inside ? .13f*x+.79f*v.damped+.69f*(v.cavity-v.throat)
                                               : .039f*x+.35f*v.damped+.41f*v.cavity-.14f*v.throat;
                    x+=seal*(muffled-x);
                }
            } else if(v.vocal.cover!=Cover::Open) {
                const float covered=v.vocal.filter(x);
                if(v.sealStart) {
                    const float frame=v.sealStart+v.cursor*(60.f/hz)/v.rate;
                    const float open=v.vocal.cover==Cover::Pressure?HeavePose::guardOpen(frame):
                                     HeavePose::unsealed(frame);
                    x=covered+open*(x-covered);
                } else x=covered;
            }
            if(v.fade>0) {
                x*=v.fade/1440.f;
                if(!--v.fade){v.data=nullptr;continue;}
            }
            v.lp+=v.alpha*(x-v.lp);
            v.cursor += v.rate;
            v.history[v.offset] = v.lp;
            int delay = int(std::abs(v.earDelay));
            float delayed = v.history[(v.offset + 32 - delay) & 31];
            if (v.route>=0 || v.stepCutoff || v.owner>=0)
                delayed += (std::abs(v.earDelay)-delay) * (v.history[(v.offset + 31 - delay) & 31]-delayed);
            v.offset = (v.offset + 1) & 31;
            // The head casts a frequency-dependent shadow on the far ear.
            // Retain all low frequencies and let the delay locate the source.
            v.shadow+=.174f*(delayed-v.shadow);
            delayed+=.025f*std::abs(v.earDelay)*(v.shadow-delayed);
            auto bus=v.owner>=0?RoomTail::Speech:v.background?RoomTail::Weather:RoomTail::Effects;
            float gain=volume[bus];
            const bool mic=v.owner>=0 && v.owner<clients && v.data==&speech[v.owner][0];
            const bool call=v.performer>=0 && v.route==0 && !v.reflection && !v.mouth &&
                            v.reach>dialogue::carry(dialogue::Quiet);
            if (mic || call) {
                // Only clear direct speech gets help. Leave whispers, distant
                // voices, sound coming around a corner and room returns alone.
                const float power=v.toL*v.toL+v.toR*v.toR;
                const float close=clamp((power-.035f)*4.f,0.f,1.f);
                const float target=v.toAlpha>.4f ? nearbyShot.strength(i)*close : 0.f;
                v.speechLift+=.011f*(target-v.speechLift);
                gain*=1.f+(mic?1.8f:1.25f)*v.speechLift/(1.f+7.f*v.lp*v.lp);
            }
            if(bus!=RoomTail::Weather)
                foreground=std::max(foreground,gain*(v.l+v.r)*std::abs(v.lp));
            l += gain * v.l * (v.earDelay > 0 ? delayed : v.lp);
            r += gain * v.r * (v.earDelay < 0 ? delayed : v.lp);
            send[bus]+=v.send*(v.l+v.r)*v.lp;
        }
        shelter += .00016f * ((insideRoom ? .22f : underCover ? .61f : 1.f) - shelter);
        gust += .00012f * (targetGust - gust);
        rain += .00012f * (targetRain - rain);
        crosswind += .00012f * (targetCrosswind - crosswind);
        aurora += .00012f * (targetAurora - aurora);
        hum += .00012f * (targetHum - hum);
        phase = (phase + 1) % 48000;
        float machine =
            hum * (std::sin(2 * pi * 48 * phase / hz) + .46f * std::sin(2 * pi * 97 * phase / hz));
        auto bed=weather.tick(shelter,gust,rain,crosswind,aurora);
        send[RoomTail::Weather]+=stormAudio.mix(bed,shelter,gust,rain,crosswind,aurora,foreground);
        auto wet=reverb.render(send,volume);
        for (int ch = 0; ch < 2; ch++) {
            float v = (ch?r:l)+wet[ch]+environment*(bed[ch]+machine);
            v *= master;
            dst[2 * i + ch] = muted ? 0 : v / (1 + std::abs(v));
        }
    }
    nearbyShot.remaining=std::max(0,nearbyShot.remaining-frames);
}
void Audio::setChatMuted(bool on) {
    if (on==muteChat) return;
    muteChat=on;
    if (!on) return;
    lock();
    for (auto &v:mixer.voices) if (v.owner>=0) v={};
    mixer.microphone={};
    received={};
    mixer.reverb.tank[RoomTail::Speech]={};
    unlock();
#ifndef DC_WEB
    for (auto *decoder:decoders) if (decoder) opus_decoder_ctl(decoder,OPUS_RESET_STATE);
#endif
}
#ifndef DC_WEB
static void SDLCALL fill(void *data, SDL_AudioStream *stream, int bytes, int) {
    float buf[1024];
    while (bytes > 0) {
        int n = std::min(512, (bytes + 7) / 8);
        static_cast<Mixer *>(data)->mix(buf, n);
        SDL_PutAudioStreamData(stream, buf, n * 8);
        bytes -= n * 8;
    }
}
void Audio::start() {
    SDL_AudioSpec spec{SDL_AUDIO_F32, 2, 48000};
    out = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, fill, &mixer);
    if (out)
        SDL_ResumeAudioStreamDevice(out);
}
bool Audio::capture(bool on) {
    if (!on) {
        if (mic)
            SDL_DestroyAudioStream(mic);
        mic = nullptr;
        return true;
    }
    if (mic)
        return true;
    int err;
    if (!encoder)
        encoder = opus_encoder_create(48000, 1, OPUS_APPLICATION_VOIP, &err);
    if (!encoder)
        return false;
    opus_encoder_ctl(encoder, OPUS_SET_BITRATE(24000));
    opus_encoder_ctl(encoder, OPUS_SET_INBAND_FEC(1));
    opus_encoder_ctl(encoder, OPUS_SET_PACKET_LOSS_PERC(8));
    SDL_AudioSpec spec{SDL_AUDIO_F32, 1, 48000};
    mic = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_RECORDING, &spec, nullptr, nullptr);
    return mic && SDL_ResumeAudioStreamDevice(mic);
}
int Audio::encode(unsigned char *packet) {
    float pcm[960];
    if (!mic || SDL_GetAudioStreamAvailable(mic) < int(sizeof(pcm)) ||
        SDL_GetAudioStreamData(mic, pcm, sizeof(pcm)) != sizeof(pcm))
        return 0;
    return opus_encode_float(encoder, pcm, 960, packet, 400);
}
void Audio::receive(int id,Vec pos,const Actor &ear,WorldState bits,const unsigned char *buf,int size,Cover cover,
                    uint32_t pollMs,int serial) {
    if (muteChat || id<0 || id>=clients) return;
    if (dist(ear.pos,pos)>23) {
        received[id]={};
        return;
    }
    int err;
    if (!buf || size<=0 || size>400 || opus_packet_get_nb_samples(buf,size,48000)!=960 ||
        opus_packet_get_nb_channels(buf)!=1) return;
    float pcm[960],prior[960];
    if (!decoders[id])
        decoders[id] = opus_decoder_create(48000, 1, &err);
    if (!decoders[id]) return;
    const auto now=SDL_GetTicks();
    auto &last=received[id];
    // Decode at most one missing frame from this packet's in-band redundancy.
    // Never wait for a retransmission or fill a pause between transmissions.
    const bool missed=serial>=0 && last.serial>=0 && uint16_t(serial-last.serial)==2 && now-last.at<160;
    const bool recovered=missed && opus_decode_float(decoders[id],buf,size,prior,960,1)==960;
    if (opus_decode_float(decoders[id],buf,size,pcm,960,0)==960) {
        last={serial,now};
        lock();
        if (recovered) mixer.talk(id,pos,ear,bits,prior,cover,pollMs);
        mixer.talk(id,pos,ear,bits,pcm,cover,pollMs);
        unlock();
    }
}
Audio::~Audio() {
    capture(false);
    if (out)
        SDL_DestroyAudioStream(out);
    if (encoder)
        opus_encoder_destroy(encoder);
    for (auto d : decoders)
        if (d)
            opus_decoder_destroy(d);
}
#endif
} // namespace dc
