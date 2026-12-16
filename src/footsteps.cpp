#include "foley.hpp"

namespace dc::foley {
namespace {
using Track = std::vector<float>;
constexpr int ms = rate / 1000;
constexpr float radians = 2 * pi / rate;
enum Motion { Walk, Quiet, Run, Crawl, Land };

struct Stride {
    int length;
    float roll, release, pitch, intensity, kit;
};
// Milliseconds from first touch to weight transfer and lift. In a quiet
// step the flexible forefoot touches first. A crawl is an elbow and knee.
constexpr Stride motions[] = {
    {365,  76, 162, 1.00f, 1.00f, .21f},
    {413, 112, 214,  .93f,  .72f, .16f},
    {304,  49, 112, 1.06f, 1.14f, .28f},
    {485, 176, 275,  .89f,  .69f, .72f},
    {451,  32, 141,  .82f, 1.38f, .37f}
};

struct Take {
    uint32_t state;
    float skid, flex, colour;
    float between(float low, float high) {
        state = state * 1664525u + 1013904223u;
        return low + (high - low) * (float(state >> 8) / 16777216.f);
    }

    // A finite impulse of band-limited friction noise. Two low-pass stages
    // round the top, and a slower follower takes away the low rumble.
    void rub(Track &out, float at, float gain, float low, float high, float attack, float decay) {
        const int start = int(ms * at);
        const int end = std::min(int(out.size()), start + int(6 * decay * ms));
        const float a = 1 - std::exp(-radians * high), b = 1 - std::exp(-radians * low);
        const float growth = std::exp(-1 / (attack * ms)), fall = std::exp(-1 / (decay * ms));
        float fast = 0, rounded = 0, slow = 0, onset = 1;
        float amp = gain * std::sqrt(9 / a);
        for (int i = start; i < end; ++i) {
            fast += a * (between(-1, 1) - fast);
            rounded += a * (fast - rounded);
            slow += b * (rounded - slow);
            out[i] += (rounded - slow) * (1 - onset) * amp;
            onset *= growth;
            amp *= fall;
        }
    }

    // A short decaying structural mode. Rotate a complex pair so the cost
    // per sample is independent of frequency and has no transcendental calls.
    static void knock(Track &out, float at, float gain, float hz, float decay) {
        const int start = int(ms * at);
        const int end = std::min(int(out.size()), start + int(ms * 6 * decay));
        const float fall = std::exp(-1 / (decay * ms));
        const float a = std::cos(radians * hz) * fall, b = std::sin(radians * hz) * fall;
        float x = gain, y = 0;
        for (int i = start; i < end; ++i) {
            out[i] += y;
            const float next = a * x - b * y;
            y = b * x + a * y;
            x = next;
        }
    }

    // Many small contacts distributed towards the start of a sliding
    // contact. Moving the particles individually prevents a static hiss.
    void grit(Track &out, float at, float width, int count, float level, float colour) {
        for (int n = 0; n < count; ++n) {
            const float t = between(0, 1);
            const float gain = between(.07f, 1) * level;
            const float hz = between(1250, 6400) * colour;
            const float tail = between(.65f, 4.1f);
            rub(out, at + width * t * t, gain, hz * .36f, hz, .13f, tail);
        }
    }

    // Each trapped air bubble contracts as it escapes. Its pitch rises
    // slightly, with a shorter life for the smallest bubbles.
    void bubbles(Track &out, float at, float width, float level, int count) {
        for (int n = 0; n < count; ++n) {
            const float f = between(390, 2480);
            const float life = between(4, 10) * std::sqrt(900 / f);
            const float chirp = between(.08f, .29f) / (life * ms);
            const int begin = int(ms * (at + between(0, width)));
            const int end = std::min(int(out.size()), begin + int(5 * life * ms));
            const float fall = std::exp(-1 / (life * ms));
            float amp = level * between(.21f, 1);
            for (int i = begin; i < end; ++i) {
                float t = float(i - begin);
                out[i] += amp * std::sin(radians * f * t * (1 + t * chirp));
                amp *= fall;
            }
        }
    }

    // A foot drags before the heel loads, then creeps as the rubber
    // spreads. A smooth pressure curve drives a moving band of roughness.
    // The little ridges in the tread catch at uneven intervals throughout.
    void brush(Track &out,float at,float span,float weight,float low,float high,float apex) {
        const int start=int(at*ms), length=int(span*ms);
        const float a=1-std::exp(-radians*high), b=1-std::exp(-radians*low);
        const float gain=weight*std::sqrt(9/a);
        float fast=0,rounded=0,slow=0,drag=0,grain=0;
        int ridge=0;
        for (int i=0;i<length && i+start<int(out.size());++i) {
            float t=float(i)/length;
            float load=t<apex ? t/apex : (1-t)/(1-apex);
            load*=load*(3-2*load);
            if (--ridge<=0) {
                ridge=int(ms*between(.65f,5.2f));
                grain=between(.21f,1.25f);
            }
            drag+=.023f*(grain-drag);
            float f=a*(1.06f-.51f*t+.18f*drag);
            fast+=f*(between(-1,1)-fast);
            rounded+=f*(fast-rounded);
            slow+=b*(rounded-slow);
            out[start+i]+=gain*load*drag*(rounded-slow);
        }
    }

    // Separate clusters of grit, a stiff stem bending and a few brittle
    // fibres parting after it. They need space between them to read as
    // loose earth, even when the high end is muffled by a doorway.
    void crunch(Track &out,float at,float span,float weight,int clusters) {
        // Each grain is a distinct short slip. Density follows the curved
        // contact area, with isolated particles still rolling after release.
        const int grains=int(span*between(.32f,.71f));
        for (int j=0;j<grains;++j) {
            float u=between(.01f,1);
            float compression=4*u*(1-u);
            float where=at+u*span;
            float hz=between(1250,4100)*colour;
            float amp=between(.048f,.39f)*weight*compression;
            float decay=between(.38f,1.7f);
            rub(out,where,amp,hz*.32f,hz,.085f,decay);
            if (j%4==0) rub(out,where+between(1.8f,5.2f),amp*.61f,hz*.24f,hz,.17f,decay);
        }
        for (int j=0;j<clusters;++j) {
            float t=at+span*(j+between(.17f,.73f))/clusters;
            float grain=weight*between(.5f,1.14f);
            float pitch=between(.71f,1.12f)*colour;
            float scatter=between(5,18);
            // A stem flexes, splits then gives as the loose pieces land.
            float f=between(612,941)*pitch;
            knock(out,t,grain*.53f,f,between(.67f,2.2f));
            knock(out,t+.59f,grain*.48f,2.41f*f,between(.6f,1.4f));
            rub(out,t,grain*.27f,280,1690,1.4f,3.9f);
            for (int i=0;i<6;++i) {
                float hit=t+between(.2f,scatter);
                float hz=between(852,2780)*pitch;
                float loss=between(.31f,1.04f);
                knock(out,hit,grain*between(.22f,.62f),hz,loss);
                knock(out,hit+.08f,grain*.17f,hz*1.79f,loss*.63f);
                rub(out,hit,grain*.26f,hz*.49f,hz*2.3f,.082f,loss);
            }
        }
    }

    void boot(Track &out,float at,float weight,float pitch,float hardness) {
        // Rubber deflects under load. Its short pitch drop is followed by
        // the quieter stretch of the upper as the foot rolls forwards.
        float pressure=between(9,16), span=between(78,111)*flex;
        float centre=between(68,105)*pitch;
        float bend=between(.33f,.65f);
        int start=int((at+pressure)*ms);
        for (int i=start;i<start+ms*64 && i<int(out.size());++i) {
            float t=(i-start)/float(rate);
            float phase=2*pi*(centre*t+bend*(1-std::exp(-175*t)));
            float x=std::sin(phase+.31f*std::sin(2.17f*phase));
            float force=std::min(1.f,530*t)*std::exp(-68*t);
            out[i]+=weight*force*(x+.39f*std::sin(1.71f*phase)+.14f*std::sin(3.6f*phase));
        }
        brush(out,at,span,.41f*weight,77,196*pitch,.29f);
        brush(out,at+7,span,.32f*weight,163,438*pitch,.42f);
        brush(out,at+11,span*.85f,.17f*weight*hardness,343,1030*pitch,.45f);
        rub(out,at+pressure,.34f*weight,48,113*pitch,5,23);
    }

    void surface(Track &out, Floor floor, float at, float weight, float pitch, float slide) {
        const float edge = between(.1f, 1.7f);
        const float tune = pitch * between(.946f, 1.051f) * colour;
        switch (floor) {
        case Road: { // Rubber lug flex followed by fine, continuous abrasion.
            float span=between(76,109)*slide;
            float face=at+between(8,17);
            brush(out,at,span,weight*.44f,731,4560*tune,.33f);
            brush(out,at+span*.18f,span*.73f,weight*.57f,480,1390*tune,.42f);
            rub(out,face,weight*.48f,160,944,2,13);
            knock(out,face+1,weight*.61f,283*tune,7);
            grit(out,face+5,span*.49f,6,weight*.14f,1.11f);
            for (float offset=span*.35f;offset<span*.83f;offset+=between(2.4f,6.8f)) {
                float where=at+offset;
                float wrinkle=offset*.29f;
                float pressure=weight*between(.02f,.36f);
                knock(out,where,pressure,(512+94*std::sin(wrinkle))*pitch,4.6f);
                rub(out,where,pressure*.51f,820,2460,.52f,2.1f);
            }
            break;
        }
        case Metal: { // Short irregular contacts on a heavy tread plate.
            float touch=at+between(8,18);
            brush(out,at,114*slide,weight*.27f,476,2580*tune,.43f);
            rub(out,touch,weight*.53f,221,1270,2.24f,12);
            constexpr float hz[]={418,793,1484,2532,3761};
            for (float h:hz) {
                float f=h*tune*between(.94f,1.07f);
                knock(out,touch+between(1.5f,5),weight*between(.26f,.54f),f,between(8.7f,12.8f));
            }
            float rattle=touch+between(13,27);
            rub(out,rattle,weight*.26f,710,4350,.71f,6);
            knock(out,rattle,weight*.17f,1237*tune,9);
            break;
        }
        case Waterway:
            brush(out,at,113,.47f*weight,113,1146,.39f);
            brush(out,at+11,103*slide,.29f*weight,747,6330,.37f);
            bubbles(out, at + 12, 95 * slide, weight * .17f, 14);
            grit(out, at + 19, 107, 17, weight * .18f, 1.47f);
            break;
        case Earth: {
            float span=between(107,147)*slide;
            brush(out,at,span,.27f*weight,145,465*tune,.39f);
            brush(out,at+7,span,.12f*weight,320,1320*tune,.49f);
            int stems=int(between(2,4));
            crunch(out,at+5,span*.96f,.96f*weight,stems);
            break;
        }
        case Timber:
            knock(out, at, weight, 119 * tune, 33);
            knock(out, at + edge, weight * .62f, 274 * tune, 22);
            knock(out, at, weight * .47f, 663 * tune, 13);
            knock(out, at + 2, weight * .26f, 1273 * tune, 7);
            rub(out, at, weight * .63f, 247, 1850, 1, 12);
            // The far edge slaps the bearer just after the tread flexes.
            knock(out, at + 18 + edge, weight * .47f, 198 * tune, 29);
            rub(out, at + 19, weight * .34f, 356, 2200, .51f, 7);
            break;
        }
    }

    void release(Track &out, Floor floor, float at, float slide, float pitch) {
        switch (floor) {
        case Road:
            brush(out,at-32,between(72,113)*slide,.28f*skid,720,4510*colour,.32f);
            brush(out,at-43,between(88,126)*slide,.28f*skid,352,1670,.35f);
            grit(out,at+16,68,10,.11f,1.23f);
            break;
        case Metal:
            brush(out,at-21,between(82,115)*slide,.38f*skid,726,3894,.45f);
            knock(out,at+1,.23f,1325*pitch,9);
            knock(out,at+6,.12f,2489*pitch,6);
            rub(out,at+5,.24f,1173,3810,2,8);
            break;
        case Waterway:
            brush(out,at-17,132,.83f,168,1730,.31f);
            bubbles(out,at+11,129,.38f,22);
            grit(out,at+19,171,30,.24f,1.18f);
            break;
        case Earth:
            brush(out,at-17,128*slide,.24f,147,911,.35f);
            crunch(out,at-17,between(96,158)*slide,.69f*skid,2);
            if (skid>1) {
                float split=at+between(17,49);
                rub(out,split,.57f,391,2765,.17f,1.5f);
                knock(out,split+.2f,.72f,977*pitch,2.6f);
                knock(out,split+2.3f,.35f,1570*pitch,1.8f);
            }
            break;
        case Timber: {
            // Stick-slip chatter, slowing down as the plank unloads.
            float t = at - 26;
            for (int i = 0; i < 13; ++i) {
                const float strength = between(.15f, .35f) * (1 - i * .062f);
                knock(out, t, strength, pitch * (428 - 7 * i), 6);
                rub(out, t, .095f, 650, 3620, .08f, 1.5f);
                t += between(2.2f, 3.f) + i * .47f;
            }
            break;
        }
        }
    }
};

// Match the energy of different takes, preserving the level and dynamic
// differences between gaits. Remove DC and leave a clean edge for editing.
void trim(Track &out, float gain) {
    float bias = 0;
    double energy = 0;
    const int length = int(out.size());
    for (int i = 0; i < length; ++i) {
        bias += .0038f * (out[i] - bias);
        const float fade = std::min(1.f, float(length - i - 1) / (ms * 16));
        out[i] = (out[i] - bias) * fade * fade;
        energy += out[i] * out[i];
    }
    const float scale = gain * std::sqrt(float(rate * .35 / std::max(energy, .000001)));
    for (auto &sample : out) sample *= scale;
}
} // namespace

Layers footstep(Floor floor, int gait, int variation) {
    if (floor > Timber) floor = Road;
    if (gait < Walk || gait > Land) gait = Walk;
    const auto &motion = motions[gait];
    unsigned index = unsigned(variation) % takes;
    // The game chooses a take without repeating it. Give both left
    // and right a heel-led plant and a softer, sliding return.
    constexpr float skid[]={.62f,.89f,1.37f,1.17f};
    constexpr float flex[]={1.12f,.83f,.97f,1.27f};
    constexpr float colour[]={.91f,1.13f,1.06f,.86f};
    constexpr float toe[]={.91f,.72f,1.06f,1.39f};
    Take make{0x11cab80fu ^ (index + 1 + takes * (gait + 5 * unsigned(floor))) * 0x92d68ca1u, skid[index], flex[index], colour[index]};
    constexpr float hardness[] = {.98f, 1.1f, .57f, .63f, .91f};
    constexpr float texture[] = {.69f,.74f,.98f,.89f,.8f};
    const bool crawl = gait == Crawl, light = gait == Quiet, land = gait == Land;
    const float at = make.between(1.6f, 4.5f);
    const float transfer = at + motion.roll * (floor==Timber ? make.between(.93f,1.f) : flex[index] * make.between(.92f, 1.09f));
    const float lift = at + motion.release * make.between(.95f, 1.24f);
    const float pitch = motion.pitch * make.between(.94f, 1.06f);
    const float slide = (crawl ? 1.65f : light ? 1.19f : gait == Run ? .69f : 1.f)
                        * make.between(.85f,1.18f);
    const float edge = hardness[floor] * (light || crawl ? .67f : 1.f);
    const float first = (light ? .56f : crawl ? .77f : 1) * make.between(.89f,1.12f) / (floor==Timber?1.f:std::sqrt(skid[index]));
    const float second = (light || land ? .94f : crawl ? .75f : .71f) * make.between(.87f, 1.15f)
                         * (floor==Timber ? 1.f : toe[index]);

    Layers layers;
    const int frames = ms * (motion.length + (floor == Waterway ? 80 : floor == Metal ? 39 : 0));
    for (auto &layer : layers) layer.resize(frames);
    auto &[body, grain, kit] = layers;
    make.boot(body, at, first, pitch, edge);
    make.boot(body, transfer, second, pitch * (light ? .92f : 1.16f), edge);
    make.surface(grain, floor, at, first, pitch, slide);
    make.surface(grain, floor, transfer, second, pitch * 1.03f, slide);
    make.release(grain, floor, lift, slide * make.between(.83f,1.2f), pitch);
    if (floor == Earth && index == 1) {
        // A buried twig gives late under the ball of the boot.
        float snap=transfer+make.between(21,46);
        make.knock(grain,snap,.89f,709*pitch,2.8f);
        make.rub(grain,snap+.38f,.74f,811,3510,.12f,1.8f);
        make.knock(grain,snap+4,.62f,1269*pitch,2.2f);
        make.grit(grain,snap+4,23,8,.46f,.84f);
    }
    if (floor==Road || floor==Earth || floor==Metal) {
        if (floor!=Earth) make.brush(grain,transfer*.61f,lift-transfer*.39f,.18f*skid[index],388,1480,.45f);
        make.brush(body,transfer*.41f,lift,.21f,128,380,.48f);
    }
    if (land) {
        make.boot(body, transfer + 47, .69f, pitch * .92f, edge * .7f);
        make.surface(grain, floor, transfer + 47, .53f, pitch, slide);
    }
    // The cloth lags the first contact. Straps move again as weight
    // comes off the sole. A crawl has a sustained fabric drag instead.
    make.brush(kit,at,142*flex[index],.54f,402,2140,.37f);
    make.brush(kit,transfer,126*flex[index],.46f,712,3690,.39f);
    make.brush(kit,lift-18,161*flex[index],.58f,280,2100,.32f);
    if (crawl) {
        make.rub(kit, at + 15, .7f, 310, 1847, 52, 128);
        make.rub(grain, transfer - 103, .45f, 484, 2110 * hardness[floor], 36, 73);
        make.grit(kit, transfer - 48, 196, 41, .53f, .6f);
    } else if (!light) {
        const float buckle = transfer + make.between(26, 67);
        make.grit(kit, buckle, 22, 8, .45f, 1.09f);
        make.knock(kit, buckle + 2, .29f, 1765 * pitch, 8);
        make.knock(kit, buckle + 17, .13f, 2775 * pitch, 4);
    }
    const float level = .071f * motion.intensity * make.between(.9f,1.1f);
    trim(body, level * (crawl ? .47f : floor == Waterway || floor == Earth ? .64f : .74f));
    trim(grain, level * texture[floor]);
    trim(kit, level * motion.kit * (floor==Timber?1.f:1.16f));
    // One soft knee shared by the stems. Their unity sum is ready for
    // the dry bus and matches a three-track session without a limiter.
    for (int i = 0; i < frames; ++i) {
        const float peak = std::max({std::abs(body[i] + grain[i] + kit[i]), std::abs(body[i]),
                                     std::abs(grain[i]), std::abs(kit[i])});
        if (peak > .54f) {
            const float excess = peak - .54f;
            const float scale = (.54f + .36f * excess / (excess + .36f)) / peak;
            body[i] *= scale;
            grain[i] *= scale;
            kit[i] *= scale;
        }
    }
    return layers;
}
} // namespace dc::foley
