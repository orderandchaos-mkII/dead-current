#include "foley.hpp"

namespace dc::foley {
namespace {
constexpr float tau=2*pi;
struct Band {
    // Constant peak band-pass for the mouth, chitin and air cavities.
    float g,a,b,x1=0,x2=0,y1=0,y2=0;
    Band(float frequency,float q) {
        float w=tau*frequency/rate, k=std::sin(w)/(2*q);
        g=k/(1+k);
        a=2*std::cos(w)/(1+k);
        b=(k-1)/(1+k);
    }
    float operator()(float x) {
        float y=g*(x-x2)+a*y1+b*y2;
        x2=x1; x1=x; y2=y1; y1=y;
        return y;
    }
};
// Nonlinear voiced airflow. Each fold has an asymmetric pressure pulse,
// random cycle length and alternating weak closures. Pressure leaking through
// the slits drives independent, moving chest and mouth resonances.
struct Formant {
    float low=0, band=0;
    float excite(float x,float hz,float loss) {
        float w=2*std::sin(pi*hz/rate);
        low+=w*band;
        band+=w*(x-low-loss*band);
        return band*std::sqrt(loss);
    }
};
struct Fold {
    float phase=0, pressure=0, jitter=0,offset=0,width=.67f;
    int cycle=0;
    float drive(float hz,float rough,float random) {
        phase+=hz/rate*(1+jitter);
        if(phase>=1) {
            phase-=1;
            jitter=rough*.41f*random;
            offset+=(random-offset)*.38f;
            width=.623f+.167f*offset-.15f*rough*random;
            cycle++;
        }
        float x=phase/width;
        float flow=x<1 ? 2.4f*x*x*std::sin(pi*x) : 0;
        float strength=1+rough*(.35f*offset-(cycle%3==1?.83f:0));
        float impulse=pressure;
        pressure+=.52f*(flow*strength-pressure);
        return (pressure-impulse)*rate/(hz*4.7f);
    }
};
struct Organ {
    Fold a,b;
    Formant trachea, gullet, jaw, nose, bone;
    float flutter=0, rasp=0;
    float sing(float hz,float gape,float harsh,float breath,float noise,float other) {
        flutter+=.012f*(noise-flutter);
        rasp+=.14f*(other-rasp);
        float x=a.drive(hz*(1+.51f*flutter),harsh,noise);
        float y=b.drive(hz*(.509f+.31f*flutter),harsh,other);
        float leak=.57f+std::abs(x)*1.8f+.32f*std::abs(y);
        float raw=std::tanh(2.f*harsh*x+harsh*y+3*flutter)+.98f*x+1.26f*y;
        float inhale=breath*(.9f*noise+1.9f*rasp)*leak;
        float source=raw+inhale;
        float low=trachea.excite(source,87+48*gape,.39f);
        float mass=gullet.excite(source,124+168*gape,.35f);
        float first=jaw.excite(source,289+410*gape+46*flutter,.225f);
        float second=nose.excite(.72f*source+inhale,626+505*gape+215*rasp,.186f);
        float edge=bone.excite(.32f*source+inhale,1490+990*gape,.27f);
        return .43f*low+.53f*mass+.74f*first+.38f*second+.18f*edge;
    }
};
float rush(float t,float at,float attack,float time) {
    float d=t-at;
    if (d<=0 || d>time) return 0;
    float n=d<attack ? d/attack : 1-(d-attack)/(time-attack);
    return n*n*(3-2*n);
}
struct Source {
    Organ organ, echo;
    Formant liquid, tract, spray;
    uint32_t seed;
    float pitch, shape;
    Band chest,mouth,teeth,air,reed;
    float noise=0, rumble=0, hiss=0,aux=0;
    Source(int species,bool warning,int take)
        : seed(0x3088d12du+species*1321u+warning*39331u+take*73891u),
          pitch(array<float,4>{1,.934f,1.071f,.976f}[take]),
          shape(array<float,4>{0,.79f,-.61f,-.95f}[take]),
          chest(146*pitch,2.4f), mouth(421-29*shape,4.2f),
          teeth(1270+87*shape,6.1f), air(3220*pitch,1.7f), reed(1880-120*shape,4) {}
    float random() {
        seed=1664525u*seed+1013904223u;
        return float(seed>>8)/8388608-1;
    }
    void step() {
        noise=random();aux=random();
        rumble=chest(noise);
        hiss=air(noise);
    }
};
// Short damped impacts with a pitch glide. Segmenting the decay keeps
// accents inexpensive even for the fastest call.
float knock(float age,float hz,float loss,float glide=0) {
    if (age<=0 || age*loss>10) return 0;
    return std::exp(-loss*age)*std::sin(tau*(hz+glide*age)*age);
}
struct Parts {
    float body,contact,uncanny;
};

// Rasp drags its body on two long strokes. The attack replaces that rub
// with six increasingly close tooth strikes over a rapid split glottis.
Parts rasp(Source &s,bool warning,float t,float u) {
    float scrape=std::sin(tau*(13.35f*t-1.77f*t*t)+1.32f*std::sin(34*t+s.shape));
    float edge=std::tanh(2.9f*scrape+5*s.rumble);
    float stroke=warning ? .24f+.68f*u+.46f*rush(u,.338f,.492f,1.066f)
                         : .11f+.92f*rush(t,-.17f,.34f,.9f)+.65f*rush(t,.58f,.46f,.98f);
    float hz=warning ? 52.f+37*stroke+59*rush(u,.338f,.5f,.769f) : 57.f+18*stroke;
    hz+=5.4f*scrape+2.1f*std::sin(73*t+s.shape)+7.2f*s.rumble;
    float gape=warning ? .07f+.83f*u : .22f+.23f*stroke;
    float voice=s.organ.sing(hz*s.pitch,gape,.83f,.82f,s.noise,s.random())*stroke;
    float rub=0;
    if (warning) {
        for (float at:{0.f,.151f,.283f,.397f,.492f,.564f}) {
            float d=t-at*(tellTicks[Rasp]/39.f)*(1+.014f*s.shape);
            if (d>=0 && d<.12f)
                rub+=knock(d,215*s.pitch,34,-425)+.31f*knock(d,1296*s.pitch,57)
                     +(s.hiss*3.9f+s.teeth(s.random())*4.81f)*std::exp(-63*d)
                     +s.rumble*4.6f*std::exp(-17*d);
        }
    } else {
        rub=(.95f*s.hiss+2.7f*s.rumble)*(.69f+.31f*edge)*stroke;
        for (float at:{.041f,.779f}) {
            float d=t-at*(1-.029f*s.shape);
            rub+=.43f*knock(d,267*s.pitch,9,-76)+.18f*knock(d,728,22);
        }
    }
    float pharynx=s.tract.excite(s.noise+.73f*s.aux,s.pitch*(2050.f+410*gape),.31f);
    float snarl=s.liquid.excite(s.rumble+.34f*pharynx,670.f+233*scrape,.114f);
    voice+=(.31f*pharynx+1.89f*snarl)*stroke*(.93f+.73f*edge);
    float split=s.echo.sing((warning ? 101+129*u : 48+18*stroke)*s.pitch,.57f*gape,.93f,.96f,s.aux,s.random());
    return {voice,rub,split*stroke*(.82f+.27f*edge)};
}

// Venin expels air through a narrow reed. Different leak rates stagger
// the two sacs, then converge to a single rapid series of wet clicks.
Parts venin(Source &s,bool warning,float t,float u) {
    float fast=tau*(2*t+2.9f*t*t);
    float leak=warning ? .49f+.31f*std::sin(fast)+.42f*u
                       : .52f+.48f*std::sin(tau*(1.17f*t+.11f)+.31f*std::sin(7*t));
    float flutter=.73f+.24f*std::sin(88*t+2.3f*std::sin(19*t)+s.shape)+.19f*std::sin(137*t);
    float voice=(s.hiss+1.53f*s.teeth(s.noise)+.48f*s.mouth(s.noise))*leak*flutter;
    float spit=0;
    if (warning) {
        for (float at:{.014f,.093f,.262f,.321f,.516f,.662f,.723f,.782f}) {
            float d=t-at*(tellTicks[Venin]/51.f)*(1+.016f*s.shape);
            if (d>=0 && d<.12f)
                spit+=.11f*knock(d,(544+131*std::sin(at*57))*s.pitch,87,-271)
                    +(.88f*s.hiss+1.68f*s.reed(s.aux))*std::exp(-53*d)
                    +(.77f*s.tract.excite(s.random(),851+628*std::sin(at*37),.22f)+.11f*s.noise)*std::exp(-18*d);
        }
    } else {
        spit=s.reed(s.random())*std::abs(std::sin(tau*(1.29f*t+.12f)+s.shape))*1.3f*leak
             +.2f*knock(t-.367f,1363*s.pitch,16,332)+.19f*knock(t-1.19f,1094,21,-552);
    }
    float reed=s.organ.sing((121+39*leak+36*u)*s.pitch,.43f+.26f*flutter,.73f,1.51f,s.random(),s.noise);
    float tremor=std::sin(tau*153*t+1.33f*std::sin(76*t)+7*s.rumble);
    float stridor=s.spray.excite(reed+.54f*s.aux,2301+567*leak,.168f);
    return {voice+.275f*stridor*leak,spit,((.36f+.32f*tremor)*reed+.74f*stridor)*leak*flutter};
}

// Halo sustains a low alternating hum. On warning the pair of detuned
// partials climbs through it and individual arcs merge into a buzz.
Parts halo(Source &s,bool warning,float t,float u) {
    float swell=warning ? .24f+.73f*u*u+.11f*std::sin(16*t)
                        : .48f+.23f*std::cos(tau*(2.29f*t-.53f*t*t))+.29f*rush(t,.45f,.39f,1.17f);
    float pitch=warning ? 189+180*u*u+143*rush(u,.617f,.262f,.60f) : 228+28*swell;
    float carrier=s.organ.sing(pitch*s.pitch,.477f+.357f*u,.33f,.31f,s.noise,s.random());
    float throat=s.echo.sing((pitch*.713f+7*std::sin(11*t))*.94f,.14f+.3f*swell,.43f,.51f,s.random(),s.noise);
    float duet=.74f*carrier+.51f*throat;
    float wail=s.tract.excite(duet,592+227*u,.173f)+.53f*s.spray.excite(duet,1301-405*u,.147f);
    float body=(.61f*duet+.38f*wail)*swell+.07f*s.mouth(s.noise);
    float spark=std::max(0.f,std::sin(tau*(6*t+9*t*t)+s.shape)-.78f+.51f*u);
    float arc=(1.47f*s.hiss+.29f*s.noise)*(warning ? .037f+spark : .21f*swell+.38f*spark);
    arc+=.24f*knock(t,631*s.pitch,11)+.19f*knock(t-.415f,945*s.pitch,12);
    float phase=warning ? tau*s.pitch*t*(238+93*t+72*t*t) : tau*s.pitch*t*319.f;
    float field=std::sin(phase+.81f*std::sin(24*t+s.shape)+4*s.rumble)
                +.7f*std::sin(phase*1.545f+3.45f*std::sin(7*t))+.41f*std::sin(phase*2.417f+2*s.rumble);
    return {body,arc,field*swell};
}

// Canker has a partially obstructed airway. A low wet, uneven inhale
// collapses into three distinct constrictions on the warning.
Parts canker(Source &s,bool warning,float t,float u) {
    float flow=0, closing=0, shake=0;
    if(warning) {
        for(float at:{-.025f,.313f,.679f}) {
            float d=u*1.05f-at*(1+.012f*s.shape);
            flow+=rush(d,0,.061f,.294f)+.28f*rush(d,.118f,.097f,.206f);
            closing+=rush(d,.051f,.026f,.114f);
            shake+=rush(d,.104f,.025f,.132f);
        }
    } else {
        flow=rush(t,-.158f,.454f,.89f)+.81f*rush(t,.41f,.296f,.78f)+.73f*rush(t,1.02f,.24f,.72f);
        closing=rush(t,.428f,.062f,.194f)+rush(t,.87f,.031f,.112f)+rush(t,1.35f,.056f,.116f);
        shake=rush(t,.151f,.116f,.251f)+rush(t,1.11f,.129f,.186f);
    }
    float turbulence=.76f+.22f*std::sin(89*t+2.1f*std::sin(29*t))+.09f*std::sin(167*t)+.43f*s.rumble;
    float pressure=(.19f+flow)*turbulence;
    float pitch=(43+27*flow+13*std::sin(26*t+s.shape)+31*closing)*s.pitch;
    float lumen=.046f+.22f*flow;
    float raw=s.organ.sing(pitch,lumen,.873f,1.2f,s.noise,s.random());
    float gulp=pressure*(.67f*raw+1.34f*s.tract.excite(raw,95+66*flow,.54f)+2.48f*s.rumble);
    float bubble=s.liquid.excite(s.aux+1.7f*s.rumble,278+241*flow+268*shake,.13f);
    float saliva=s.spray.excite(s.noise,778+419*flow,.34f);
    float catchInThroat=std::max(0.f,std::abs(std::sin(86*t+2.16f*std::sin(30*t)+3*s.rumble))-.38f);
    float splutter=(3.1f*bubble+.25f*saliva+1.51f*s.rumble)*(.14f+1.31f*closing+shake+.16f*flow)
                  *(.21f+1.75f*catchInThroat);
    float backflow=s.echo.sing((54+26*std::sin(10*t)+18*u)*s.pitch,.097f,.92f,.84f,s.random(),s.noise);
    backflow=(backflow+3.6f*s.rumble)*(.26f+shake+.52f*flow);
    if(warning) {
        for(float at:{.098f,.436f,.791f}) {
            float d=t-at*(1+.012f*s.shape);
            if(d<0) backflow+=s.rumble*11*std::exp(d*22);
            else {
                backflow+=2.2f*knock(d,115,36,-168)+.52f*knock(d,255,69);
                gulp+=.33f*knock(d,91,12);
            }
        }
    }
    return {gulp,splutter,backflow};
}
} // namespace

Layers hollow(int species,bool warning,int variation) {
    if (species<Rasp || species>Canker || variation<0 || variation>=takes) return {};
    constexpr int idleMs[]={1540,1690,1620,1730};
    constexpr auto render=std::array{rasp,venin,halo,canker};
    constexpr Parts balance[]={{.83f,.42f,.33f},{.91f,.29f,.26f},{.83f,.24f,.42f},{.91f,.21f,.38f},
                               {.80f,.53f,.27f},{.88f,.36f,.28f},{.8f,.23f,.45f},{.92f,.19f,.39f}};
    constexpr float levels[]={.171f,.163f,.158f,.176f,.193f,.172f,.174f,.196f};
    int count=warning ? tellTicks[species]*(rate/60) : idleMs[species]*(rate/1000);
    int patch=species+4*int(warning);
    auto [body,contact,uncanny]=balance[patch];
    float gain[]={body,contact,uncanny};
    Layers out;
    for (auto &layer:out) layer.resize(count);
    Source s(species,warning,variation);
    float dc[3]={};
    double energy[3]={};
    for (int i=0;i<count;++i) {
        s.step();
        float t=float(i)/rate, u=float(i)/count;
        auto [v,c,x]=render[species](s,warning,t,u);
        float parts[]={v,c,x};
        float fade=std::min({1.f,t*288,(count-1-i)*(warning ? 54.f:4.5f)/rate});
        for (int j=0;j<3;++j) {
            dc[j]+=.0031f*(parts[j]-dc[j]);
            float value=(parts[j]-dc[j])*fade;
            energy[j]+=value*value;
            out[j][i]=value;
        }
    }
    // Link gain reduction across all stems so summing the three dry files
    // at unity in an editor reproduces the bank, including transient peaks.
    for (int j=0;j<3;++j)
        gain[j]*=levels[patch]*std::sqrt(float(count/std::max(energy[j],1.e-8)));
    for (int i=0;i<count;++i) {
        float sum=0;
        for (int j=0;j<3;++j) sum+=(out[j][i]*=gain[j]);
        float limit=1/std::sqrt(1+1.37f*sum*sum);
        for (auto &layer:out) layer[i]*=limit;
    }
    return out;
}

// Additional gestures are dry, phase-aligned three-track performances.
// The envelope follows the moving anatomy, separately from the attack tell.
Layers grunt(bool broken,int take) {
    // The voice contracts to a closed mouth before a sharp intake. The
    // underlayer is independent so the break has a distinct double report.
    Source s(0,broken,take);
    const float length=(broken?.485f:.336f)+.027f*take;
    Layers out;
    for(auto &v:out)v.resize(int(length*rate));
    Fold fold;
    Formant throat, palate, air;
    float peak=.001f;
    for(int i=0;i<int(out[0].size());i++) {
        float t=float(i)/rate;
        s.step();
        float f=rush(t,.021f,.041f,length*.68f);
        float gasp=rush(t,length*.34f,.058f,length*.64f);
        float pitch=(broken?133.f:103.f)*s.pitch*(1+.58f*f-.17f*t/length);
        float drive=fold.drive(pitch,.27f,s.aux)+.18f*s.noise;
        float vowels=throat.excite(drive,370+223*f,.22f)+
                     .52f*palate.excite(drive,1050+185*f,.17f);
        out[0][i]=.26f*f*vowels;
        out[1][i]=(.46f*gasp+.19f*f)*air.excite(s.hiss,1850+910*gasp,.45f);
        float smack=knock(t,121,36,70)+.46f*s.rumble*rush(t,0,.003f,.12f);
        if (broken) for(float delay:{.003f,.024f+.002f*take})
            smack+=rush(t,delay,.001f,.037f)*(2.2f*s.noise+.45f*std::sin(tau*t*923*s.pitch));
        out[2][i]=.49f*smack;
        peak=std::max(peak,std::abs(out[0][i]+out[1][i]+out[2][i]));
    }
    for(auto &channel:out) for(auto &v:channel)v*=.86f/peak;
    return out;
}
Layers creature(int patch,int variation) {
    if (patch<challenge || patch>=programs || variation<0 || variation>=takes) return {};
    int species=(patch-challenge)%4;
    Source s(species,patch>=launch,variation);
    s.seed^=unsigned(patch)*0xa791c4cdu;
    const int ms=patch==chorus?1590:patch==tide?3000:patch==breach?1720:patch==bite?496:patch==expel?683:patch==landing?472:
                 patch>=launch?402:patch>=listen?246:518;
    const int count=patch==lash ? Haunting::warning*(rate/60) : ms*(rate/1000);
    Layers out;
    for (auto &v:out) v.resize(count);
    double energy[3]{};
    float dc[3]{};
    constexpr float throats[]{71,154,249,54};
    constexpr float peaks[]{.19f,.26f,.32f,.178f};
    const float root=throats[species]*s.pitch;
    float phase=0, mod=0;
    for (int i=0;i<count;i++) {
        float t=float(i)/rate, u=float(i)/count;
        s.step();
        const float grit=s.aux, air=s.hiss;
        float weight=0,edge=0,extra=0;
        if (patch==chorus) {
            // Mismatched cassette heads. A cracked second throat enters a
            // little later, while the previous singer is still audible.
            float note=rush(u,-.01f,.068f,.991f);
            float opening=.38f+.45f*note+.095f*std::sin(9*t);
            float hz=(134+17*std::exp(-12*t)+2.16f*std::sin(31*t+s.shape)+.95f*s.rumble)*s.pitch;
            float lead=s.organ.sing(hz,opening,.21f,.091f,grit,s.random());
            float reply=s.echo.sing(hz*1.499f+1.37f,.17f+.48f*note,.44f,.26f,s.noise,s.random());
            weight=(lead*.82f+reply*.58f*rush(t,.057f,.183f,1.423f))*note;
            edge=(.39f*air+.71f*s.mouth(grit))*(.12f*note+rush(t,0,.013f,.147f));
            extra=s.tract.excite(lead+reply,644+223*opening,.077f)*note;
        } else if (patch==tide) {
            float lift=.13f+.78f*u*u;
            float wave=.6f+.4f*std::sin(5.1f*t+s.shape+1.27f*u);
            float call=s.organ.sing((44+32*u*u)*s.pitch,.16f+.38f*lift,.69f,.58f,grit,s.random());
            weight=(call+.62f*s.chest(s.noise))*(lift+.18f*wave);
            for (int k=0;k<9;k++) {
                float d=t-(.12f+k*.418f-.011f*k*k);
                edge+=knock(d,(372+51*std::sin(k*3.f))*s.pitch,28,43)+.67f*knock(d-.017f,785,38);
            }
            extra=s.liquid.excite(grit,106+44*wave+123*u,.29f)*(wave+.18f)*lift;
        } else if (patch==breach) {
            float erupt=rush(t,-.012f,.034f,.76f);
            weight=knock(t,74*s.pitch,6,-36)+.691f*knock(t-.048f,55,4.8f,-9)+.86f*s.rumble*erupt;
            edge=(air*.43f+s.tract.excite(grit,487+616*erupt,.29f)+s.noise*.23f)*rush(t,0,.047f,1.64f);
            float gape=rush(t,.026f,.159f,1.514f);
            extra=s.organ.sing((43+36*gape)*s.pitch,.4f+.47f*gape,.95f,.49f,grit,s.random())*gape;
        } else if (patch==bite) {
            const float snap=rush(t,-.003f,.016f,.21f);
            weight=knock(t,88*s.pitch,13,-184)+.52f*knock(t-.031f,59,14,-16)+s.rumble*.7f*snap;
            for (int k=0;k<6;k++) {
                const float d=t-(.003f+.009f*k+.0015f*k*k);
                edge+=knock(d,(901+121*k)*s.pitch,112,-635)+air*rush(d,0,.003f,.021f);
            }
            extra=s.liquid.excite(s.noise,129+409*snap,.21f)*rush(t,.01f,.058f,.456f);
        } else if (patch==expel) {
            const float thrust=rush(t,-.008f,.085f,.506f);
            weight=s.organ.sing((51+49*thrust)*s.pitch,.63f,.54f,.7f,grit,s.random())*thrust;
            edge=(air+.6f*s.spray.excite(s.noise,684+963*thrust,.17f))*rush(t,.034f,.104f,.599f);
            extra=s.mouth(grit)*rush(t,0,.127f,.624f)+.45f*knock(t,.93f*123,12,-257);
        } else if (patch==lash) {
            // A wet intake, ratcheting chain and the passing whip. The
            // impact is spatialised separately at the committed point.
            const float load=rush(u,-.013f,.16f,.98f);
            weight=(s.organ.sing((82+126*u*u)*s.pitch,.63f-.49f*u,.55f,.38f,grit,s.random())
                    +.47f*s.liquid.excite(grit,169+387*u,.19f))*load;
            for (int k=0;k<6;++k) {
                float d=u-(.034f+.199f*k-.011f*k*k);
                edge+=knock(d,(624+73*k)*s.pitch,46,-119)+.71f*air*rush(d,0,.012f,.098f);
            }
            extra=(air*.41f+s.tract.excite(grit,380+1786*u*u,.18f))*rush(u,.36f,.924f,1);
        } else if (patch==landing) {
            weight=knock(t,96*s.pitch,12,-123)+.82f*knock(t-.043f,62,11,-18)+.34f*s.rumble*rush(t,0,.013f,.33f);
            float accent=0;
            for (float at:{.003f,.013f,.041f,.076f,.118f,.177f}) {
                float d=t-at*(1+.098f*s.shape);
                accent+=rush(d,0,.002f,.054f);
                edge+=knock(d,886*s.pitch+at*1667,94,-768);
            }
            edge+=.85f*air*accent;
            extra=s.mouth(grit)*rush(t,0,.02f,.301f)+.24f*knock(t-.027f,319*s.pitch,15,63);
        } else {
            bool roar=patch<listen, hearing=patch>=listen && patch<launch;
            float gape=rush(u,-.016f,roar?peaks[species]:hearing?.55f:.091f,1.f);
            float pitch=root*(roar?.926f+gape*.968f:hearing?1.92f-.88f*gape:2.37f-1.6f*u);
            float pitchWaver=s.shape*2.11f+2.13f*std::sin(73*t)+1.99f*s.rumble;
            phase+=tau*(pitch+pitchWaver)/rate;
            mod+=tau*root*(1+u*2.3f)/rate;
            float mouth=s.organ.sing(pitch+pitchWaver,.12f+.75f*gape,hearing?.34f:.91f,
                                     species==Venin?1.42f:hearing?.86f:.344f,grit,s.random());
            const float valve=.54f+.46f*std::sin(tau*(12*t+31*t*t)+s.shape);
            const float rub=s.mouth(grit)*.71f+.29f*s.noise;
            weight=(hearing ? .18f*mouth+rub : mouth)*gape;
            // Independent tremor, bone ticks and secondary cavity.
            float click=0;
            for (int k=0;k<4;k++) {
                float d=t-(.012f+.037f*k+.014f*k*k)*(1+.12f*s.shape)*(hearing?.593f:1.f);
                click+=(.78f*air+.26f*grit)*rush(d,0,.002f,.036f)+knock(d,(1320-116*k)*s.pitch,99,512);
            }
            if (species==Rasp) {
                edge=click+.63f*s.teeth(grit)*gape*valve;
                extra=(.56f*s.rumble+std::sin(.52f*phase+.5f*valve))*gape;
            } else if (species==Venin) {
                edge=air*gape*(.32f+valve)+.16f*click;
                extra=s.spray.excite(s.noise+.36f*mouth,782+1235*gape,.13f)*gape;
            } else if (species==Halo) {
                edge=click*.39f+air*gape*std::max(0.f,1.2f*valve-.71f);
                extra=(std::sin(phase*1.491f+.42f*std::sin(mod))+.49f*std::sin(2.473f*phase))*gape;
            } else {
                edge=click*.18f+rub*.84f*gape*valve;
                extra=s.liquid.excite(mouth+grit*.55f,116+247*valve,.147f)*gape;
            }
            if (!roar && !hearing) {
                float attack=rush(t,0,.011f,.152f);
                weight+=attack*(s.rumble*1.46f-.63f*std::sin(phase*1.97f));
                edge+=2.47f*attack*s.hiss;
            }
        }
        const float values[]{weight,edge,extra};
        float fade=std::min({1.f,t*456,(count-1-i)*51.f/rate});
        for (int j=0;j<3;j++) {
            dc[j]+=.0023f*(values[j]-dc[j]);
            float y=(values[j]-dc[j])*fade;
            energy[j]+=y*y;
            out[j][i]=y;
        }
    }
    const float rms=patch==chorus?.143f:patch==tide?.178f:patch>=landing?.191f:patch>=launch?.156f:
                    patch>=listen?.121f:.186f;
    float gain[]={.837f,patch==chorus?.143f:species==Venin?.55f:.318f,patch==landing?.21f:.381f};
    for (int j=0;j<3;++j) gain[j]*=rms*std::sqrt(float(count/std::max(energy[j],1.e-8)));
    for (int i=0;i<count;i++) {
        float sum=0;
        for (int j=0;j<3;j++) sum+=(out[j][i]*=gain[j]);
        const float limit=1/std::sqrt(1+1.37f*sum*sum);
        for (auto &v:out) v[i]*=limit;
    }
    return out;
}
} // namespace dc::foley
