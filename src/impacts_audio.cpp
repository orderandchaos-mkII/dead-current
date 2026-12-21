#include "impacts_audio.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <utility>

namespace dc::impacts {
namespace {
using Samples = std::vector<float>;
constexpr float pi = 3.14159265359f;
constexpr int ms = rate / 1000;
constexpr int duration[] = {362,420,390,287,324,215,220,435,227,226,337,312,568,678,451};
static_assert(std::size(duration) == int(Kind::Count));

// All timings are in milliseconds. Short damped modes carry material identity.
// Independent noise bursts excite much broader resonances, including the
// shifting bands of turbulent air that precede a passing charge.
struct Patch {
    Samples mix;
    uint32_t state;
    float tuning;
    Patch(Kind kind, int take) : mix(duration[int(kind)]*ms),
        state(0x52a15bf3u + 293729u*int(kind) + 349951u*take),
        tuning(std::array{1.f, .923f, 1.079f}[take]) {}

    float random() {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return float(state >> 8) / 8388608 - 1;
    }
    float vary(float v, float fraction) { return v * (1 + random()*fraction); }

    void ring(float at, float decay, float hz, float gain, float sweep = 1) {
        const int start = int(at*ms), end = std::min(int(mix.size()), start + int(6*decay*ms));
        float amplitude = gain, fade = std::exp(-1/(ms*decay)), phase = 0;
        float delta = 2*pi*hz*tuning/rate;
        for (int i=start; i<end; ++i) {
            mix[i] += amplitude*std::sin(phase);
            phase += delta*(1+(sweep-1)*std::min(1.f,(i-start)/(ms*decay*2)));
            amplitude *= fade;
        }
    }
    void grain(float at, float decay, float hz, float q, float gain, float rise = .18f, float sweep = 1) {
        const int start = int(at*ms), end = std::min(int(mix.size()), start + int(6*decay*ms));
        float a=0, b=0, g=0, y=0, z=0, old=0, older=0;
        float envelope = gain, fall = std::exp(-1/(ms*decay));
        float attack = 1, smooth = std::exp(-1/(ms*rise));
        const float omega = 2*pi*hz*tuning/rate;
        for (int i=start; i<end; ++i) {
            // Update the swept band in small blocks. Variance compensation
            // keeps the low end present even on a very narrow resonance.
            int n=i-start;
            if (!n || (sweep!=1 && !(n&15))) {
                float w = omega*(1+(sweep-1)*std::min(1.f,n/(ms*decay*2)));
                float k = std::sin(w)/(2*q);
                a=2*std::cos(w)/(1+k);
                b=(k-1)/(1+k);
                g=std::sqrt(3*k/(1+k));
            }
            float x=random();
            float v=g*(x-older)+a*y+b*z;
            older=old; old=x; z=y; y=v;
            mix[i] += v*envelope*(1-attack);
            envelope *= fall;
            attack *= smooth;
        }
    }
    void debris(int count, float start, float span, float size, float hz, float q, float gain) {
        for (int i=0;i<count;++i) {
            float u=(i+.5f+.47f*random())/count;
            float when=start+span*u*u;
            float pitch=vary(hz,.52f), level=vary(gain,.56f)*(1-.78f*u);
            grain(when,vary(size,.55f),pitch,q,level);
            ring(when,size*1.47f,pitch*.67f,level*.71f);
        }
    }
    void weight(float at, float decay, float hz, float gain) {
        grain(at,decay,hz,.94f,gain,1.4f,.66f);
        grain(at,decay*.73f,hz*2.45f,.85f,gain*.63f,.8f,.81f);
        ring(at,decay*.49f,hz*1.31f,gain,.63f);
    }
    void wet(float at, float span, int count, float hz, float gain) {
        for (int i=0;i<count;++i) {
            float u=(i+.5f+.43f*random())/count;
            float when=at+span*u;
            float f=vary(hz,.49f)*(.72f+.88f*u), level=vary(gain,.5f)*(1-.65f*u);
            ring(when,vary(7,.37f),f,level,1.59f);
            grain(when,5,f*2,1.8f,level*.6f,.35f,1.27f);
        }
    }
    void build(Kind kind) {
        switch (kind) {
        case Kind::Stone:
            // Chipped aggregate, then a few larger fragments landing.
            grain(0,7,3570,1.12f,1.1f);
            grain(0,16,1050,1.47f,.86f);
            weight(1,29,187,.85f);
            debris(13,6,108,4,3670,2.5f,.47f);
            debris(8,49,237,6,1607,3.2f,.32f);
            break;
        case Kind::Sheet:
            // A flexing panel with a loose edge. The wash of inharmonic
            // modes decays under a short slap as it returns to its frame.
            grain(0,9,4810,1,.85f);
            weight(0,35,170,.83f);
            for (float h:{283.f, 494.f, 837.f, 1381.f, 2345.f, 3727.f}) {
                float t=112/(1+h/2700);
                ring(0,t,h,.32f,.979f);
                grain(1,t*.95f,h*1.055f,11,.24f);
            }
            grain(53,11,512,2.1f,.48f);
            grain(94,54,259,6.3f,.18f);
            debris(5,68,89,8,2470,3.9f,.23f);
            // A heated fragment skates away from the contact, then a
            // second partial catches the vibrating sheet on its return.
            ring(7,52,3250,.51f,.29f);
            ring(13,35,2280,.32f,.46f);
            grain(11,41,3490,13,.32f,4,.35f);
            break;
        case Kind::Water:
            weight(0,29,143,.87f);
            grain(0,23,1040,1.3f,.72f,.72f,.38f);
            grain(7,46,5140,1.8f,.55f,3.7f,.54f);
            grain(44,45,1760,1.5f,.35f,8,1.59f);
            wet(17,116,27,636,.49f);
            wet(134,179,13,1360,.21f);
            grain(111,62,2416,1.4f,.18f,21,1.23f);
            break;
        case Kind::Soil:
            weight(0,33,111,1.2f);
            grain(0,17,708,1,.84f);
            grain(2,29,2090,.91f,.31f);
            debris(13,23,136,3.9f,1037,1.2f,.3f);
            break;
        case Kind::Wood:
            grain(0,11,2176,1.5f,.95f);
            grain(0,23,485,1.93f,.92f);
            ring(0,36,244,.99f);
            ring(0,24,682,.72f);
            ring(0,19,1493,.54f);
            grain(15,8,3190,2,.64f);
            grain(37,12,328,2.9f,.55f);
            debris(8,56,192,4,2150,4.1f,.36f);
            break;
        case Kind::Contact:
            weight(0,22,126,1.22f);
            grain(0,7,1650,1.2f,.74f);
            grain(5,17,749,1.6f,.71f,1,.41f);
            grain(20,24,1732,1.3f,.29f,2);
            wet(14,67,11,561,.47f);
            grain(11,36,553,.89f,.31f,7,.42f);
            break;
        case Kind::Plate:
            // Ceramic under padding. The shell is audible for a few ms
            // before the compressed backing takes over.
            weight(0,32,116,1.23f);
            grain(0,8,1303,1.4f,.3f);
            ring(0,21,462,.71f);
            ring(0,14,915,.25f);
            grain(18,17,237,2.9f,.67f);
            ring(0,22,174,1.17f,.82f);
            grain(37,13,655,2,.18f);
            ring(4,16,1434,.38f,.48f);
            ring(9,19,867,.36f,.76f);
            break;
        case Kind::Break:
            weight(0,37,142,1.08f);
            grain(0,13,4150,1.06f,1.59f);
            grain(18,13,2130,1.6f,1.18f);
            grain(51,17,622,1.6f,.94f);
            ring(51,22,481,.62f);
            // The same ceramic note splits as the plate fails.
            ring(4,32,1434,.59f,.34f);
            ring(9,46,1476,.43f,1.27f);
            ring(33,28,2661,.46f,.51f);
            debris(13,72,111,5,2910,3.3f,.41f);
            for (auto [at,level]:{std::pair{267,.21f},std::pair{352,.119f}}) {
                grain(at,5,3460,2.3f,level);
                grain(at,12,972,2.1f,level*.83f);
                ring(at,8,1943,level*.72f);
            }
            break;
        case Kind::Flyby:
            grain(0,45,2170,6,.73f,15,.21f);
            grain(4,47,1219,3.07f,.8f,16,.21f);
            grain(14,15,5630,1,.55f,5,.56f);
            grain(24,37,243,1.53f,.82f,7,.57f);
            grain(29,33,4170,1.07f,.29f,4,.24f);
            // A short supersonic crack inside a descending electrical wake.
            grain(19,2.9f,6110,1.67f,.91f);
            ring(18,27,1590,.49f,.24f);
            ring(21,19,3070,.34f,.32f);
            break;
        case Kind::Venin:
            grain(0,43,3660,3.4f,.64f,19,.32f);
            grain(19,44,906,2.3f,.73f,12,.39f);
            grain(21,61,4880,1.6f,.27f,11,.67f);
            wet(30,137,28,1271,.36f);
            break;
        case Kind::Halo:
            grain(0,62,1793,7.1f,.65f,12,.23f);
            grain(11,45,4980,1.67f,.48f,6,.25f);
            grain(15,57,440,1.43f,.51f,7,.31f);
            // Irregular micro-arcs shed into a quieter, sputtering wake.
            for (float at: {18,21,25,32,39,47,56,68,83,99,116,135,157,182,211}) {
                float level=(1-at/276)*vary(.91f,.23f);
                grain(at,2,6310,1.35f,level);
                grain(at,4.1f,vary(1650,.31f),1.63f,.73f*level);
            }
            break;
        case Kind::Canker:
            grain(0,69,296,2.41f,.88f,25,.21f);
            grain(18,61,642,2.7f,.69f,16,.31f);
            wet(34,146,24,346,.46f);
            grain(66,43,1350,1.5f,.26f,12,.47f);
            break;
        case Kind::Fall:
            // Clothing drags, a shoulder hits, then the carried gear
            // swings forward. Smaller loose buckles settle independently.
            grain(0,63,1564,1.43f,.34f,14,.49f);
            grain(0,48,328,.91f,.35f,9);
            weight(48,51,76,1.12f);
            grain(49,23,630,1.3f,.56f);
            weight(125,40,124,.54f);
            grain(129,25,2184,1.9f,.24f);
            grain(166,77,779,1.1f,.16f,33,.54f);
            debris(12,128,263,8,2490,3.62f,.25f);
            weight(246,31,122,.28f);
            break;
        case Kind::Spurt:
            // Two pressure releases and a loose spray arriving on hard
            // surfaces. Leave space for the separate contact and body fall.
            for(float at:{0,139}) {
                float level=at>0?.63f:1.f;
                grain(at,35,881,1.6f,level,2.2f,.31f);
                grain(at+8,44,2750,1.26f,.74f*level,7,.46f);
                grain(at+4,39,345,1.73f,.87f*level,4,.51f);
                wet(at+11,74,21,415,.84f*level);
                wet(at+42,75,12,931,.39f*level);
            }
            grain(191,42,2196,.97f,.29f,11,1.12f);
            wet(221,157,17,732,.41f);
            wet(291,81,7,362,.54f);
            break;
        case Kind::Collapse:
            // Six uneven contacts around a wet, low, folding mass.
            for (float at:{0,22,62,101,194,316}) {
                float level=vary(.44f,.35f)*(1-at/540);
                grain(at,11,1530,1.82f,level);
                grain(at,17,474,1.42f,level);
            }
            weight(61,85,68,1.27f);
            grain(67,65,572,2.2f,.52f,9,.32f);
            grain(140,95,1178,1.3f,.24f,26,.31f);
            wet(80,222,27,351,.69f);
            weight(208,48,143,.49f);
            wet(305,216,9,540,.28f);
            break;
        default: break;
        }
    }
    Samples finish() {
        double power=0;
        float dc=0;
        for (size_t i=0;i<mix.size();++i) {
            float &x=mix[i];
            dc+=.0031f*(x-dc);
            x=(x-dc)*std::min({1.f,i/8.f,(mix.size()-1-i)/(16.f*ms)});
            power+=x*x;
        }
        const float gain=.181f*std::sqrt(float(mix.size()/power));
        for (auto &x:mix) {
            x*=gain;
            x/=std::sqrt(1+1.4f*x*x);
        }
        return std::move(mix);
    }
};

struct Bank {
    std::array<std::array<Samples,takes>,int(Kind::Count)> clips;
    Bank() {
        for (int k=0;k<int(Kind::Count);++k) for (int t=0;t<takes;++t) {
            Patch p(Kind(k),t);
            p.build(Kind(k));
            clips[k][t]=p.finish();
        }
    }
};
const Bank &bank() {
    static const Bank all;
    return all;
}
} // namespace

void prepare() { (void)bank(); }

const std::vector<float> &clip(Kind kind, uint32_t seed) {
    static const Samples silence;
    if (kind>=Kind::Count) return silence;
    return bank().clips[int(kind)][seed%takes];
}
} // namespace dc::impacts
